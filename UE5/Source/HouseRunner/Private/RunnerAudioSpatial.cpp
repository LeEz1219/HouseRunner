#include "RunnerAudioSpatial.h"
#include "RunnerBed.h"
#include "AudioDevice.h"
#include "CollisionQueryParams.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Sound/SoundGenerator.h"

DEFINE_LOG_CATEGORY_STATIC(LogRunnerSpatial, Log, All);

namespace
{
FVector WorldPosition(const Runner::AcousticPoint& P)
{
    return FVector(P.x,-P.y,P.z)*1000.;
}

using Runner::Transmission;
constexpr Transmission Structure{.59f,.15f};

Transmission Barrier(const FHitResult& Hit)
{
    const auto* Mesh=Cast<UStaticMeshComponent>(Hit.GetComponent());
    if(!Mesh||!Mesh->GetStaticMesh())return Structure;
    int32 Section=0;
    const UMaterialInterface* Mat=Mesh->GetMaterialFromCollisionFaceIndex(Hit.FaceIndex,Section);
    if(!Mat&&Mesh->GetNumMaterials()==1)Mat=Mesh->GetMaterial(0);
    if(!Mat)return Structure;
    const FName Name=Mat->GetFName();
    // These are authored transmission profiles. A pane can transmit more
    // highs than a drape. Plaster partitions share slot 12 with soft props.
    if(Name==TEXT("MI_Pane")||Name==TEXT("MI_DryGlass")||Name==TEXT("MI_Room_06"))
        return {.78f,.44f};
    if(Name==TEXT("MI_Room_03"))return {.70f,.26f};
    if(Name==TEXT("MI_Room_05"))return {.64f,.22f};
    if(Name==TEXT("MI_Room_11"))return {.93f,.69f};
    if(Name==TEXT("MI_Room_04")||(Name==TEXT("MI_Room_12")&&
        !Mesh->GetStaticMesh()->GetName().StartsWith(TEXT("SM_Architecture_"))))return {.83f,.23f};
    return Structure;
}

// The central ray is supplemented by four short paths around a nearby edge.
// Static room collision follows damage/repair. Ignore the avatar, simulated
// chips, deactivated clothing, paper posters and all other cosmetics.
Transmission Paths(UWorld* World,const FVector& Listener,const FVector& Point)
{
    const FVector Delta=Point-Listener;
    const double Length=Delta.Size();
    if(Length<4.)return {};
    const FVector Direction=Delta/Length;
    const FVector Start=Listener+Direction*.55,End=Point-Direction*.55;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(RunnerAcoustics),true);
    Params.bReturnFaceIndex=true;
    FCollisionObjectQueryParams Static(ECC_WorldStatic);
    Static.IgnoreMask=Runner::BedSection::QueryMask;
    FHitResult Hit;
    auto Blocked=[&](const FVector& A,const FVector& B){
        return World->LineTraceSingleByObjectType(Hit,A,B,Static,Params);
    };
    std::array<Transmission,5> Samples{};
    double Fraction=.5;
    if(Blocked(Start,End)){
        Samples[0]=Barrier(Hit);
        Fraction=FMath::Clamp(double(Hit.Time),.12,.88);
    }
    FVector Right,Up;
    Direction.FindBestAxisVectors(Right,Up);
    const FVector Pivot=FMath::Lerp(Start,End,Fraction);
    // Bend by at most 35 source mm, less in the near field.
    const double Bend=FMath::Min(35.,Length*.135);
    const FVector Axes[]={Right,-Right,Up,-Up};
    for(int32 I=0;I<4;++I){
        const FVector Edge=Pivot+Axes[I]*Bend;
        if(Blocked(Start,Edge)||Blocked(Edge,End))Samples[I+1]=Barrier(Hit);
    }
    return Transmission::combine(Samples);
}

void UpdatePath(URunnerWorldEmitter* Source,const Runner::AcousticFrame& Frame,const FVector& Position)
{
    UWorld* World=Source->GetWorld();
    if(!World||World->GetTimeSeconds()<Source->NextTrace)return;
    Source->NextTrace=World->GetTimeSeconds()+.04;
    const auto Pass=Paths(World,WorldPosition(Frame.listener),Position);
    Source->Voice->path.store(Pass.packed(),std::memory_order_relaxed);
}

#include "RunnerAudioProbe.inl"

class FPositionedGenerator final : public ISoundGenerator
{
    const std::shared_ptr<Runner::SpatialVoice> Voice;
    Runner::SpatialCursor Cursor;
    const bool bProbe;
    bool bReported=false;
    float Peak=0;
    int32 Samples=0,SilentFrames=0;
public:
    FPositionedGenerator(const std::shared_ptr<Runner::SpatialVoice>& Source,bool Test)
        :Voice(Source),bProbe(Test){}
    virtual int32 GetNumChannels() const override {return 1;}
    virtual int32 GetDesiredNumSamplesToRenderPerCallback() const override {return 512;}
    virtual int32 OnGenerateAudio(float* Out,int32 Count) override
    {
        // USynthSound is an indefinitely looping asset. Returning true from
        // IsFinished() would make the audio device start a fresh generator.
        // Drain queued device buffers, then let the game thread release it.
        if(Cursor.finished){
            FMemory::Memzero(Out,Count*sizeof(float));
            if(SilentFrames<8192&&(SilentFrames+=Count)>=8192)Voice->drained.store(true,std::memory_order_relaxed);
            return Count;
        }
        Cursor.render(*Voice,Out,Count);
        if(bProbe){
            if(!bReported){
                for(int32 I=0;I<Count;++I)
                    Peak=FMath::IsFinite(Out[I])?FMath::Max(Peak,FMath::Abs(Out[I])):2.f;
                Samples+=Count;
                if((Samples>=4096 && Peak>0.f)||Cursor.finished){
                    bReported=true;
                    if(Peak>0.f && Peak<=1.f){
                        UE_LOG(LogRunnerSpatial,Display,TEXT("PASS RunnerSpatialProbe: species %d event %d, %d mono samples, peak %.8f before test silence"),
                            Voice->cue.species,Voice->cue.event,Samples,Peak);
                    }else{
                        UE_LOG(LogRunnerSpatial,Error,TEXT("RunnerSpatialProbe invalid mono peak %.8f"),Peak);
                    }
                }
            }
            FMemory::Memzero(Out,Count*sizeof(float));
        }
        return Count;
    }
};

void Release(URunnerWorldEmitter* Source)
{
    if(!IsValid(Source))return;
    Source->Voice->volume.store(-1,std::memory_order_relaxed);
    Source->Stop();
    Source->DestroyComponent();
}
}

bool URunnerWorldEmitter::Init(int32& Rate)
{
    Rate=48000;
    NumChannels=1;
    PreferredBufferLength=512;
    return true;
}
ISoundGeneratorPtr URunnerWorldEmitter::CreateSoundGenerator(const FSoundGeneratorInitParams& Params)
{
    return MakeShared<FPositionedGenerator,ESPMode::ThreadSafe>(Voice,bProbe);
}

void FRunnerSpatialAudio::Begin(AActor* InOwner)
{
    Owner=InOwner;
    bProbe=FParse::Param(FCommandLine::Get(),TEXT("RunnerAudioProbe"));
    if(!FParse::Param(FCommandLine::Get(),TEXT("RunnerStereo"))){
        if(const FAudioDeviceHandle Device=InOwner->GetWorld()->GetAudioDevice())
            Capacity=FMath::Clamp(Device->GetMaxChannels()-1,0,32);
    }
    Sources.Reserve(Capacity);
    if(bProbe&&Capacity>0)ProbePaths(InOwner->GetWorld());
    UE_LOG(LogRunnerSpatial,Display,TEXT("World routing: up to %d UE mono voices plus stereo bus. Wildlife radius 1500 UE units."),Capacity);
}

void FRunnerSpatialAudio::Stop()
{
    for(const auto& Source:Sources)Release(Source.Get());
    Sources.Reset();
    Owner.Reset();
    Capacity=0;
}

void FRunnerSpatialAudio::update(const Runner::AcousticFrame& Frame)
{
    Last=Frame;
    for(int32 I=Sources.Num()-1;I>=0;--I){
        auto* Source=Sources[I].Get();
        if(!Source||!Frame.playing||Source->Voice->drained.load(std::memory_order_relaxed)||
            (!Frame.wildlife&&Source->Voice->cue.species>=0)||
            !Source->GetAudioComponent()||!Source->GetAudioComponent()->IsPlaying()){
            Release(Source);
            Sources.RemoveAtSwap(I,1,EAllowShrinking::No);
            continue;
        }
        Source->Voice->set(Frame);
        if(Source->Voice->cue.species>=0)
            Source->SetWorldLocation(WorldPosition(Frame.source[Source->Voice->cue.species]));
        UpdatePath(Source,Frame,Source->GetComponentLocation());
    }
}

bool FRunnerSpatialAudio::emit(const Runner::SpatialCue& Cue)
{
    if(!Owner.IsValid()||!Last.playing||Sources.Num()>=Capacity)return false;
    auto* Source=NewObject<URunnerWorldEmitter>(Owner.Get(),NAME_None,RF_Transient);
    Source->bAutoActivate=false;
    Source->bAlwaysPlay=false;
    Source->bProbe=bProbe;
    Source->Voice=std::make_shared<Runner::SpatialVoice>(Cue);
    Source->Voice->set(Last);
    Source->bAllowSpatialization=true;
    Source->bOverrideAttenuation=true;
    auto& Settings=Source->AttenuationOverrides;
    Settings.bSpatialize=true;
    Settings.NonSpatializedRadiusStart=3.f;
    Settings.NonSpatializedRadiusEnd=1.f;
    // UE supplies camera-relative direction. The game-thread paths below
    // replace the binary UE occlusion switch to avoid attenuating twice.
    Settings.bAttenuate=false;
    Settings.bAttenuateWithLPF=false;
    Settings.bEnableReverbSend=false;
    Settings.bEnableOcclusion=false;
    auto Point=Cue.location(Last);
    // A relocation and a hit can occur in the same tick. Seed attenuation
    // with the distance at contact until the next complete pose snapshot.
    if(Cue.triggerDistance>=0.f){
        Point.metres=Cue.triggerDistance;
        Source->Voice->distance.store(Cue.triggerDistance,std::memory_order_relaxed);
    }
    const FVector Position=WorldPosition(Point);
    Source->SetWorldLocation(Position);
    Source->RegisterComponent();
    UpdatePath(Source,Last,Position);
    Source->NextTrace=0.; // Refresh after any travel that shared this event's tick.
    Source->Start();
    auto* Audio=Source->GetAudioComponent();
    if(!Audio||!Audio->IsPlaying()){
        Release(Source);
        return false;
    }
    if(Cue.species<0){
        // Match the short release of an earlier take when the same event retriggers.
        for(const auto& Prior:Sources)
            if(Prior.IsValid()&&Prior->Voice->cue.species<0&&Prior->Voice->cue.event==Cue.event)
                Prior->Voice->releasing.store(true,std::memory_order_relaxed);
    }
    Sources.Add(Source);
    if(bProbe){
        const bool bLocated=Audio->GetComponentLocation().Equals(Position,.01)&&Audio->bAllowSpatialization&&
            Audio->bOverrideAttenuation&&Audio->AttenuationOverrides.bSpatialize&&!Audio->AttenuationOverrides.bEnableOcclusion;
        if(!bLocated){
            UE_LOG(LogRunnerSpatial,Error,TEXT("RunnerSpatialProbe missing spatialization or incorrect source location"));
        }else{
            const auto Pass=Transmission::unpack(Source->Voice->path.load(std::memory_order_relaxed));
            UE_LOG(LogRunnerSpatial,Display,TEXT("RunnerSpatialProbe placed species %d at %s, %.4f m, %d simultaneous sources, occlusion enabled, low/high %.4f/%.4f"),
                Cue.species,*Position.ToString(),Point.metres,Sources.Num(),Pass.bass,Pass.treble);
        }
    }
    return true;
}
