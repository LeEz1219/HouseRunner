#include "HouseRunnerGame.h"
#include "RunnerAudioSpatial.h"
#include "RunnerGraphics.h"
#include "RunnerGraphicsTest.h"
#include "RunnerQualitySettings.h"
#include "RunnerWorld.h"
#include "RunnerCharacters.h"
#if WITH_EDITOR
#include "RunnerCharacterGeometry.h"
#endif
#include "RunnerPawn.h"
#include "Engine/Light.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Engine/PointLight.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Components/LightComponent.h"
#include "Engine/PostProcessVolume.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "Engine/Canvas.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Sound/SoundGenerator.h"
#include "UnrealClient.h"
#include "UnrealEngine.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "RHI.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogHouseRunner,Log,All);

namespace
{
class FRunnerAudioGenerator final : public ISoundGenerator
{
    std::shared_ptr<Runner::Session> Session;
    const bool bProbe=FParse::Param(FCommandLine::Get(),TEXT("RunnerAudioProbe"));
    int32 Measured=0;
    float Peak=0;
public:
    explicit FRunnerAudioGenerator(std::shared_ptr<Runner::Session> InSession):Session(std::move(InSession)){}
    virtual int32 GetNumChannels() const override {return 2;}
    virtual int32 OnGenerateAudio(float* Samples, int32 Num) override
    {
        if(Session) Session->audio(Samples,Num);
        else FMemory::Memzero(Samples,Num*sizeof(float));
        if(bProbe)
        {
            if(Measured<24000)
            {
                for(int32 I=0;I<Num;++I)
                    Peak=FMath::IsFinite(Samples[I])?FMath::Max(Peak,FMath::Abs(Samples[I])):2.f;
                Measured+=Num;
                if(Measured>=24000)
                {
                    if(Peak>0.00001f&&Peak<=1.f)
                    {
                        UE_LOG(LogHouseRunner,Display,TEXT("PASS RunnerAudioProbe: %d samples, peak %.6f before test silence"),Measured,Peak);
                    }
                    else
                    {
                        UE_LOG(LogHouseRunner,Error,TEXT("Invalid generator peak %.6f"),Peak);
                    }
                }
            }
            FMemory::Memzero(Samples,Num*sizeof(float));
        }
        return Num;
    }
};

// Profile key IDs are stable across the two editions. Use the UE key names
// rather than hardware-specific Windows scan numbers or translated text.
int32 PhysicalCode(FKey Key)
{
    static const TMap<FName,int32> Codes=[]{
        TMap<FName,int32> Map;
        const TCHAR* Standard[]={
            TEXT("A"),TEXT("B"),TEXT("C"),TEXT("D"),TEXT("E"),TEXT("F"),TEXT("G"),TEXT("H"),TEXT("I"),
            TEXT("J"),TEXT("K"),TEXT("L"),TEXT("M"),TEXT("N"),TEXT("O"),TEXT("P"),TEXT("Q"),TEXT("R"),
            TEXT("S"),TEXT("T"),TEXT("U"),TEXT("V"),TEXT("W"),TEXT("X"),TEXT("Y"),TEXT("Z"),
            TEXT("One"),TEXT("Two"),TEXT("Three"),TEXT("Four"),TEXT("Five"),TEXT("Six"),TEXT("Seven"),
            TEXT("Eight"),TEXT("Nine"),TEXT("Zero"),TEXT("Enter"),TEXT("Escape"),TEXT("BackSpace"),
            TEXT("Tab"),TEXT("SpaceBar"),TEXT("Hyphen"),TEXT("Equals"),TEXT("LeftBracket"),TEXT("RightBracket"),
            TEXT("Backslash"),TEXT("NonUSHash"),TEXT("Semicolon"),TEXT("Apostrophe"),TEXT("Tilde"),
            TEXT("Comma"),TEXT("Period"),TEXT("Slash"),TEXT("CapsLock"),TEXT("F1"),TEXT("F2"),TEXT("F3"),
            TEXT("F4"),TEXT("F5"),TEXT("F6"),TEXT("F7"),TEXT("F8"),TEXT("F9"),TEXT("F10"),TEXT("F11"),
            TEXT("F12"),TEXT("PrintScreen"),TEXT("ScrollLock"),TEXT("Pause"),TEXT("Insert"),TEXT("Home"),
            TEXT("PageUp"),TEXT("Delete"),TEXT("End"),TEXT("PageDown"),TEXT("Right"),TEXT("Left"),
            TEXT("Down"),TEXT("Up"),TEXT("NumLock"),TEXT("Divide"),TEXT("Multiply"),TEXT("Subtract"),
            TEXT("Add"),TEXT("NumPadEnter"),TEXT("NumPadOne"),TEXT("NumPadTwo"),TEXT("NumPadThree"),
            TEXT("NumPadFour"),TEXT("NumPadFive"),TEXT("NumPadSix"),TEXT("NumPadSeven"),TEXT("NumPadEight"),
            TEXT("NumPadNine"),TEXT("NumPadZero"),TEXT("Decimal"),TEXT("NonUSBackslash"),TEXT("Menu")
        };
        static_assert(UE_ARRAY_COUNT(Standard)==98);
        for(int32 I=0;I<UE_ARRAY_COUNT(Standard);++I) Map.Add(Standard[I],I+4);
        Map.Add(EKeys::LeftControl.GetFName(),224);Map.Add(EKeys::LeftShift.GetFName(),225);
        Map.Add(EKeys::LeftAlt.GetFName(),226);Map.Add(EKeys::LeftCommand.GetFName(),227);
        Map.Add(EKeys::RightControl.GetFName(),228);Map.Add(EKeys::RightShift.GetFName(),229);
        Map.Add(EKeys::RightAlt.GetFName(),230);Map.Add(EKeys::RightCommand.GetFName(),231);
        Map.Add(EKeys::LeftMouseButton.GetFName(),513);Map.Add(EKeys::MiddleMouseButton.GetFName(),514);
        Map.Add(EKeys::RightMouseButton.GetFName(),515);Map.Add(EKeys::ThumbMouseButton.GetFName(),516);
        Map.Add(EKeys::ThumbMouseButton2.GetFName(),517);
        return Map;
    }();
    return Codes.FindRef(Key.GetFName());
}
void FailRunner(const char* Error)
{
    UE_LOG(LogHouseRunner,Error,TEXT("Runner failed: %s"),UTF8_TO_TCHAR(Error));
    if(!GIsEditor) FPlatformMisc::RequestExitWithStatus(false,1);
}
}

struct FApartmentRuntime
{
    FRunnerQualitySettings Quality;
    FRunnerSpatialAudio Spatial;
    Runner::FCharacterPresenter Characters;
    struct FDaySource
    {
        float Power,Specular,ContactLength,ContactStrength;
        bool IsPanel;
    };
    TMap<TWeakObjectPtr<ULightComponent>,FDaySource> Day;
    int32 LastLightTier=INDEX_NONE;
    // Runtime overrides only. The world's original editable materials and
    // all authored lighting actors keep their saved values.
    TWeakObjectPtr<UMaterialInstanceDynamic> Luminous[16];
    float BaseGain[16]{};
    float LastBright=-1.f,LastWarm=-1.f;
    TWeakObjectPtr<APostProcessVolume> Look;
    TWeakObjectPtr<UPointLightComponent> Key,Rim;
    TArray<FString> Review;
    TWeakObjectPtr<ACameraActor> Lens;
    TWeakObjectPtr<AStaticMeshActor> Sample;
    void ReviewMesh(APlayerController* Owner,int Frame){
        auto* World=Owner->GetWorld();
        const FVector Origin(-15000,0,4750);
        if(Frame==0){
            FFileHelper::LoadFileToStringArray(Review,*(FPaths::ProjectDir()/TEXT("Verification/Repair.txt")));
            if(Review.IsEmpty()){FailRunner("Missing repair list");return;}
            auto* Camera=World->SpawnActor<ACameraActor>(Origin,FRotator::ZeroRotator);
            Camera->GetCameraComponent()->SetFieldOfView(54);
            Camera->GetCameraComponent()->bConstrainAspectRatio=false;Lens=Camera;
            Owner->SetViewTarget(Camera);
            auto* Actor=World->SpawnActor<AStaticMeshActor>(Origin,FRotator::ZeroRotator);
            auto* Component=Actor->GetStaticMeshComponent();
            Component->SetMobility(EComponentMobility::Movable);
            Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Sample=Actor;
            auto Lamp=[&](FVector P,float Intensity,FLinearColor Color){
                auto* Light=CastChecked<UPointLightComponent>(World->SpawnActor<APointLight>(Origin+P,FRotator::ZeroRotator)->GetLightComponent());
                Light->SetMobility(EComponentMobility::Movable);
                Light->SetIntensityUnits(ELightUnits::Candelas);
                Light->SetAttenuationRadius(1600); Light->SetSourceRadius(145);
                Light->SetIntensity(Intensity);Light->SetLightColor(Color);Light->SetCastShadows(false);
            };
            Lamp({460,-290,350},6100,{1,.84f,.69f});
            Lamp({170,490,130},3500,{.59f,.84f,1});
            Lamp({-540,350,440},7200,{.73f,.91f,1});
        }
        const int Index=Frame/8;
        if(Index>=Review.Num()){FPlatformMisc::RequestExit(false);return;}
        if(Frame%8==0){
            UStaticMesh* Mesh=nullptr;
            for(TActorIterator<AStaticMeshActor> It(World);It;++It){
                UStaticMesh* Candidate=It->GetStaticMeshComponent()->GetStaticMesh();
                if(Candidate&&Candidate->GetName()==Review[Index]){Mesh=Candidate;break;}
            }
            if(!Mesh){FailRunner("Review mesh is absent from apartment");return;}
            Sample->GetStaticMeshComponent()->SetStaticMesh(Mesh);
            const auto Bounds=Mesh->GetBounds();
            const double Scale=142./FMath::Max(1.,double(Bounds.SphereRadius));
            Sample->SetActorScale3D(FVector(Scale));
            const FVector Target=Origin+Bounds.Origin*Scale;
            const FVector Eye=Target+FVector(402,215,191);
            Lens->SetActorLocationAndRotation(Eye,(Target-Eye).Rotation());
        }
        if(Frame%8==6)FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir()/(Review[Index]+TEXT(".png"))),false,false);
    }
    float Exposure=0.f,LastDay=-1.f;
    explicit FApartmentRuntime(UWorld* World)
    {
        auto Softbox=[&](const FLinearColor& Color,float Power){
            auto* Lamp=World->SpawnActor<APointLight>();
            Lamp->SetActorEnableCollision(false);
            auto* L=CastChecked<UPointLightComponent>(Lamp->GetLightComponent());
            L->SetMobility(EComponentMobility::Movable); L->SetLightingChannels(false,false,true);
            L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(Power);
            L->SetSourceRadius(13.f); L->SetAttenuationRadius(115.f);L->SetCastShadows(false);
            L->SetLightColor(Color,false);L->SetIndirectLightingIntensity(0.f);
            return L;
        };
        Key=Softbox(FLinearColor(1,.87f,.69f),27.f);
        Rim=Softbox(FLinearColor(.44f,.84f,1.f),43.f);
        int32 Sources=0;
        for(TActorIterator<AStaticMeshActor> It(World);It;++It){
            auto* C=It->GetStaticMeshComponent();
            if(!C||!C->IsVisible()||!C->GetStaticMesh())continue;
            for(int32 i=0;i<C->GetNumMaterials();i++){
                auto* Mat=C->GetMaterial(i);
                if(!Mat)continue;
                const FString Name=Mat->GetName();
                if(!Name.StartsWith(TEXT("MI_Room_")))continue;
                const int32 K=FCString::Atoi(*Name.Right(2));
                if((K<7||K>10)&&K!=15)continue;
                if(!Luminous[K].IsValid()){
                    Mat->GetScalarParameterValue(FMaterialParameterInfo(TEXT("EmissiveGain")),BaseGain[K]);
                    Luminous[K]=UMaterialInstanceDynamic::Create(Mat,World);
                    if(K==10)Luminous[K]->SetScalarParameterValue(TEXT("PanelResponse"),1.f);
                }
                C->SetMaterial(i,Luminous[K].Get());
                ++Sources;
            }
        }
        UE_LOG(LogHouseRunner,Display,TEXT("Day and dusk emission bound to %d room slots"),Sources);
        for(TActorIterator<ALight> It(World);It;++It)
            if(It->ActorHasTag(TEXT("Day")))
            {
                auto* L=It->GetLightComponent();
                Day.Add(L,FDaySource{L->Intensity,L->SpecularScale,L->ContactShadowLength,
                    L->ContactShadowCastingIntensity,L->IsA<URectLightComponent>()});
            }
        for(TActorIterator<APostProcessVolume> It(World);It;++It)
            if(It->ActorHasTag(TEXT("RunnerLook"))){Look=*It;Exposure=It->Settings.AutoExposureBias;}
    }
    void Update(UWorld* World,const Runner::WorldFrame& S)
    {
        Characters.Update(World,S.characters,S.quality==0);
        auto Pos=[](const Runner::Vec& v){return FVector(v[0],-v[1],v[2]);};
        const FVector Origin=Pos(S.center)*1000.;
        if(Key.IsValid()&&Rim.IsValid()){
            Key->SetWorldLocation(Origin-Pos(S.forward)*29+Pos(S.right)*31+Pos(S.up)*19);
            Rim->SetWorldLocation(Origin+Pos(S.forward)*30-Pos(S.right)*21+Pos(S.up)*22);
        }
        const bool Night=S.mode==2;
        // Source room shader: the warm practicals take over from the white
        // covers as dusk progresses. Night vision has a separate light path.
        const float Bright=Night?0.f:S.daylightBlend<0?float(S.mode==0):
            (FMath::Exp2(3.f*(1.f-FMath::Clamp(S.daylightBlend,0.f,1.f)))-1.f)/7.f;
        const float Warm=Night?0.f:1.f-Bright;
        if(LastBright!=Bright||LastWarm!=Warm){
            for(int k:{7,8,9,10,15})if(auto* Mat=Luminous[k].Get()){
                const float Mult=k==9?(7.5f*Warm+2.26f*Bright)/3.f:k==10?Warm/.18f:
                                 k==15?Bright+.064f/.54f*Warm:Bright;
                Mat->SetScalarParameterValue(TEXT("EmissiveGain"),BaseGain[k]*Mult);
            }
            LastBright=Bright;LastWarm=Warm;
        }
        const float Sun=Night?.28f:S.daylightBlend<0?(S.mode==1?.145f:1.f):
            .145f+.855f*(FMath::Exp2(3.f*(1.f-S.daylightBlend))-1.f)/7.f;
        const bool Physical=S.quality==2&&!Night;
        const int32 LightTier=Physical?2:0;
        if(!FMath::IsNearlyEqual(LastDay,Sun)||LightTier!=LastLightTier){
            if(Key.IsValid())Key->SetIntensity(24.f*(.28f+.72f*Sun));
            if(Rim.IsValid())Rim->SetIntensity(38.f*(.36f+.64f*Sun));
            // The panels are real emitters. The Day point lights approximate
            // bounce. Under detailed GI, avoid a second bright specular dot
            // from each of those invisible fills. Preserve night vision.
            for(auto& Entry:Day)if(auto* L=Entry.Key.Get()){
                const auto& Base=Entry.Value;
                L->SetIntensity(Base.Power*Sun*(Physical&&!Base.IsPanel?.82f:1.f));
                if(LightTier==LastLightTier)continue;
                if(Base.IsPanel){
                    // A short contact trace adds grounding at the tiny player's
                    // scale, while the broad light still casts soft penumbras.
                    L->ContactShadowLength=Physical?.018f:Base.ContactLength;
                    L->ContactShadowCastingIntensity=Physical?.48f:Base.ContactStrength;
                    L->MarkRenderStateDirty();
                }else L->SetSpecularScale(Base.Specular*(Physical?.30f:1.f));
            }
            LastLightTier=LightTier;
            LastDay=Sun;
        }
        if(!Look.IsValid())return;
        auto& P=Look->Settings;
        P.bOverride_DepthOfFieldFocalDistance=true;P.bOverride_DepthOfFieldFstop=true;
        P.DepthOfFieldFocalDistance=S.lens&&S.quality&&!Lens.IsValid()?FMath::Clamp(float((Origin-Pos(S.eye)*1000.).Size())+6.f,11.f,195.f):0.f;
        P.DepthOfFieldFstop=S.front?2.2f:S.quality==2?11.f:7.1f;
        P.AutoExposureBias=Exposure+S.exposure+(Night?2.75f:(1.f-Sun)*1.35f);
        P.bOverride_ColorSaturation=Night;
        P.ColorSaturation=FVector4(1,1,1,.04);
        P.bOverride_ColorGain=Night;
        P.ColorGain=S.greenNVG?FVector4(.16,1.32,.44,1):FVector4(.57,1.04,1.39,1);
        P.VignetteIntensity=Night?.67f:.23f;
        P.bOverride_ColorOffset=true;P.ColorOffset=Physical?FVector4(.0015,.0025,.004,0):FVector4(.004,.006,.008,0);
        P.bOverride_SceneFringeIntensity=true;P.SceneFringeIntensity=0;
        P.bOverride_ColorContrast=true;P.ColorContrast=FVector4(1,1,1,Physical?1.01:.985);
        P.bOverride_FilmGrainIntensity=Night; P.FilmGrainIntensity=.28f;
    }
};

AHouseRunnerGameMode::AHouseRunnerGameMode()
{
    PlayerControllerClass=AHouseRunnerController::StaticClass();
    HUDClass=AHouseRunnerHUD::StaticClass();
    DefaultPawnClass=ARunnerPawn::StaticClass();
}
bool UHouseRunnerAudio::Init(int32& Rate)
{
    Rate=48000;NumChannels=2;PreferredBufferLength=1024;return true;
}
ISoundGeneratorPtr UHouseRunnerAudio::CreateSoundGenerator(const FSoundGeneratorInitParams& Params)
{
    UE_LOG(LogHouseRunner,Log,TEXT("UE mixer attached, %.0f Hz, %d channels"),Params.SampleRate,Params.NumChannels);
    return MakeShared<FRunnerAudioGenerator, ESPMode::ThreadSafe>(Session);
}
void AHouseRunnerController::BeginPlay()
{
    Super::BeginPlay();
    if(!IsLocalController())return;
    try
    {
        const bool bChecks=FParse::Param(FCommandLine::Get(),TEXT("RunnerChecks"))&&!GIsEditor;
        bTour=FParse::Param(FCommandLine::Get(),TEXT("RunnerTour"))&&!GIsEditor;
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("RunnerData"));
        FString Profile;
        FString TestMode;
        if(!bChecks&&!bTour&&!GIsEditor&&FParse::Value(FCommandLine::Get(),TEXT("RunnerGraphicsTest="),TestMode))
        {
            const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("GraphicsTest"));
            IFileManager::Get().MakeDirectory(*Folder,true);
            Profile=Folder/TEXT("demo3.conf");
            GraphicsTest=MakeShared<FRunnerGraphicsTest>(TestMode);
        }
        else if(!bChecks&&!bTour&&!FParse::Param(FCommandLine::Get(),TEXT("RunnerTestProfile")))
        {
            FString Saved=FPaths::ProjectSavedDir();
#if PLATFORM_LINUX || PLATFORM_MAC
            // A Development build can live in a read-only install or signed
            // bundle. Respect UE's redirected Saved directory and -UserDir.
            if(!GIsEditor && FPaths::IsSamePath(FPaths::ProjectUserDir(),FPaths::ProjectDir()))
            {
                Saved=FPaths::Combine(FPlatformProcess::UserSettingsDir(),TEXT("HouseRunner/Saved"));
            }
#endif
            const FString Folder=FPaths::ConvertRelativePathToFull(Saved/TEXT("HouseRunner"));
            IFileManager::Get().MakeDirectory(*Folder,true);
            Profile=Folder/TEXT("demo3.conf");
        }
        if(!bChecks)Apartment=MakeShared<FApartmentRuntime>(GetWorld());
        Session=std::make_shared<Runner::Session>(TCHAR_TO_UTF8(*Root),TCHAR_TO_UTF8(*Profile),
            TCHAR_TO_UTF8(*GRHIAdapterName),bChecks||GEngine->UseSound());
        if(!GIsEditor&&!Profile.IsEmpty()&&FParse::Param(FCommandLine::Get(),TEXT("Runner1920")))Session->use1920Window();
        if(!Session->warning().empty())UE_LOG(LogHouseRunner,Warning,TEXT("%s"),UTF8_TO_TCHAR(Session->warning().c_str()));
        UE_LOG(LogHouseRunner,Display,TEXT("Apartment loaded, hero and wildlife rigs ready. Content: %s"),*Root);
        if(bChecks)
        {
            const bool FullDay=FParse::Param(FCommandLine::Get(),TEXT("RunnerDay"));
            std::string DaySummary;
            const std::string Result=Session->checks(FullDay,&DaySummary);
            if(!Result.empty()){FailRunner(Result.c_str());return;}
            UE_LOG(LogHouseRunner,Display,TEXT("PASS RunnerChecks: simulation, input, menus, banks, profiles and survival"));
            if(FullDay)UE_LOG(LogHouseRunner,Display,TEXT("PASS RunnerDay: 72000 consecutive fixed steps, %s"),UTF8_TO_TCHAR(DaySummary.c_str()));
            Session.reset();
            FPlatformMisc::RequestExit(false);
            return;
        }
        if(GEngine->UseSound())
        {
            Sound=NewObject<UHouseRunnerAudio>(this);
            Sound->bAutoActivate=false;
            Sound->Session=Session;
            Sound->RegisterComponent();
            Sound->Start();
            Apartment->Spatial.Begin(this);
            Session->spatial(&Apartment->Spatial);
        }
        ApplyDisplay();
    }
    catch(const std::exception& E){Session.reset();FailRunner(E.what());}
}
void AHouseRunnerController::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Session)Session->spatial(nullptr);
    GraphicsTest.Reset();
    if(Apartment)Apartment->Spatial.Stop();
    if(Apartment){Apartment->Characters.Release();Apartment.Reset();}
    if(Session) Session->save();
    if(Sound) Sound->Stop();
    Session.reset();
    Super::EndPlay(Reason);
}
void AHouseRunnerController::ApplyDisplay()
{
    const Runner::Display D=Session->display();
    bTyping=D.typing;
    if(!D.playing)
    {
        UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
        return;
    }
    if(!bModeSet||bShowMouseCursor==D.capture)
    {
        bShowMouseCursor=!D.capture;
        if(D.capture) SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
        else SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
        LastMouse=FIntPoint(-1,-1);
        Remainder=FVector2D::ZeroVector;
        bModeSet=true;
    }
    const bool OwnsWindow=!GIsEditor&&!bTour&&!FParse::Param(FCommandLine::Get(),TEXT("RunnerTestProfile"));
    if(OwnsWindow)
    {
        if(D.syncChanged)
            if(auto* Sync=IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync"))) Sync->Set(int32(D.vsync),ECVF_SetByCode);
        if(D.resize)
        {
            const int32 Width=FMath::Min(D.width,FMath::Max(640,int32(GSystemResolution.ResX)));
            const FIntPoint Screen=GEngine->GetGameUserSettings()->GetDesktopResolution();
            const float Fit=FMath::Min3(1.f,(Screen.X-24.f)/D.width,(Screen.Y-64.f)/D.height);
            const int32 W=Fit>0?FMath::RoundToInt(D.width*Fit):Width;
            const int32 H=Fit>0?FMath::RoundToInt(D.height*Fit):D.height;
            FSystemResolution::RequestResolutionChange(D.fullscreen?Screen.X:W,D.fullscreen?Screen.Y:H,
                D.fullscreen?EWindowMode::WindowedFullscreen:EWindowMode::Windowed);
            UE_LOG(LogHouseRunner,Display,TEXT("Desktop %dx%d requested %dx%d fit %dx%d fullscreen %d"),Screen.X,Screen.Y,D.width,D.height,W,H,int(D.fullscreen));
        }
    }
    // A resize is asynchronous and can be constrained by Windows or UE.
    // Use the actual viewport, including after a resize with no preset change.
    int32 X=0,Y=0;GetViewportSize(X,Y);
    float Ratio=1.f;
    if(OwnsWindow&&X>0&&Y>0)
    {
        Ratio=FMath::Min(float(D.width)/X,float(D.height)/Y);
        if(!D.fullscreen)Ratio=FMath::Max(1.f,Ratio);
    }
    if(Apartment)
    {
        Apartment->Quality.Apply(D.quality,Ratio);
        if(Apartment->Look.IsValid())FRunnerQualitySettings::ApplyLook(Apartment->Look->Settings,D.quality);
    }
}
bool AHouseRunnerController::InputKey(const FInputKeyEventArgs& Params)
{
    if(GraphicsTest)return true;
    if(!Session||Params.Key==EKeys::F12) return Super::InputKey(Params);
    if(Params.Key==EKeys::MouseX||Params.Key==EKeys::MouseY)
    {
        if(!bShowMouseCursor)
        {
            // Accumulate fractional deltas per axis. Independent rounding
            // discarded slow input and biased small negative movements.
            double& Accumulator=Params.Key==EKeys::MouseX?Remainder.X:Remainder.Y;
            Accumulator+=Params.AmountDepressed;
            const int32 Delta=int32(FMath::TruncToInt(Accumulator));
            Accumulator-=Delta;
            if(Delta)Session->pointer(0,0,Params.Key==EKeys::MouseX?Delta:0,Params.Key==EKeys::MouseY?-Delta:0);
        }
        return true;
    }
    if(Params.Key==EKeys::MouseScrollUp||Params.Key==EKeys::MouseScrollDown)
    {
        if(Params.Event==IE_Pressed) Session->wheel(Params.Key==EKeys::MouseScrollUp?1:-1);
        return true;
    }
    const int32 Code=PhysicalCode(Params.Key);
    if(Code==0) return Super::InputKey(Params);
    float X=0,Y=0;GetMousePosition(X,Y);
    const uint64 Time=Params.EventTimestamp?Params.EventTimestamp:FPlatformTime::Cycles64();
    const uint32 Ms=uint32(uint64(FPlatformTime::ToSeconds64(Time)*1000.0));
    Session->key(Code,Params.Event!=IE_Released,Params.Event==IE_Repeat,int32(X),int32(Y),Ms);
    return true;
}
void AHouseRunnerController::TickTour()
{
    if(FParse::Param(FCommandLine::Get(),TEXT("RunnerBedTest"))){
        // Run only in an isolated tour, after the real pawn and world have synchronized.
        if(TourFrame==0)Session->scene(1);
        if(TourFrame==8){
            auto* PlayerBody=Cast<ARunnerPawn>(GetPawn());
            if(!PlayerBody||!Runner::Collision||PlayerBody->RegisteredPieces!=4838){FailRunner("No live apartment collision");return;}
            const int32 StartMoves=PlayerBody->NativeMoveCount;
            std::string Report;
            const bool Passed=Session->bedChecks(Report);
            UE_LOG(LogHouseRunner,Display,TEXT("RunnerBedTest %s, native moves %d"),UTF8_TO_TCHAR(Report.c_str()),PlayerBody->NativeMoveCount-StartMoves);
            if(!Passed||PlayerBody->NativeMoveCount<=StartMoves){FailRunner("Dog bed collision");return;}
        }
        if(TourFrame==26){
            const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir()/TEXT("DogBed.png"));
            FScreenshotRequest::RequestScreenshot(Path,false,false);
        }
        if(++TourFrame==30){
            UE_LOG(LogHouseRunner,Display,TEXT("PASS RunnerBedTest"));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
#if WITH_EDITOR
    // Same game, stage and animation frame before, during and after a
    // temporary data asset edit. This path cannot run in interactive PIE.
    if(FParse::Param(FCommandLine::Get(),TEXT("RunnerEditProof"))){
        static constexpr int Specimens[]={47,49,75,99};
        static TArray<FTransform> SavedOffsets;
        const int N=TourFrame/30, Part=TourFrame%30;
        if(N>=UE_ARRAY_COUNT(Specimens)){
            UE_LOG(LogHouseRunner,Display,TEXT("PASS RunnerEditProof: four live rig edits restored"));
            FPlatformMisc::RequestExit(false);return;
        }
        const int Index=Specimens[N];
        Session->scene(100+Index);
        if(Part==10||Part==20){
            const FString Package=Runner::Rig::Package(Index,TEXT("DA"));
            auto* Rig=LoadObject<URunnerRigData>(nullptr,*(Package+TEXT(".")+FPackageName::GetLongPackageAssetName(Package)));
            if(!Rig||Rig->JointOffsets.IsEmpty()){FailRunner("Missing studio rig");return;}
            if(Part==10){
                SavedOffsets=Rig->JointOffsets;
                for(FTransform& Joint:Rig->JointOffsets)Joint.SetScale3D(Joint.GetScale3D()*.61);
            }else{
                Rig->JointOffsets=SavedOffsets;
                SavedOffsets.Reset();
            }
            UE_LOG(LogHouseRunner,Display,TEXT("Edit proof %s joints %d %s"),*Package,Rig->JointOffsets.Num(),Part==10?TEXT("scaled"):TEXT("restored"));
        }
        if(Part%10==8){
            if(Session->world().characters.Studio.Index!=Index){FailRunner("Unexpected specimen");return;}
            const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir()/FString::Printf(TEXT("Edit-%03d-%d.png"),Index,Part/10));
            FScreenshotRequest::RequestScreenshot(Path,false,false);
        }
        ++TourFrame;return;
    }
#endif
    if(FParse::Param(FCommandLine::Get(),TEXT("RunnerReview"))){
        Apartment->ReviewMesh(this,TourFrame++);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("RunnerRoster"))){
        const int Index=TourFrame/7;
        if(Index>=Runner::CharacterCount){FPlatformMisc::RequestExit(false);return;}
        if(TourFrame%7==0)Session->scene(100+Index);
        if(TourFrame%7==5){
            if(Session->world().characters.Studio.Index!=Index){FailRunner("Wrong model in studio");return;}
            const FString File=FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir()/FString::Printf(TEXT("Roster-%03d.png"),Index));
            FScreenshotRequest::RequestScreenshot(File,false,false);
        }
        ++TourFrame;
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("RunnerProof"))){
        auto* Viewport=GetWorld()->GetGameViewport();
        if(TourFrame==0)Session->scene(1);
        if(TourFrame==61)Viewport->SetViewMode(VMI_Wireframe);
        if(TourFrame==72){ Viewport->SetViewMode(VMI_Lit);Session->scene(17); }
        if(TourFrame==109)Session->scene(18);
        if(TourFrame==147)Session->scene(19);
        if(TourFrame==186)Session->scene(20);
        if(TourFrame==225)Session->scene(21);
        if(TourFrame>=265&&(TourFrame-265)%30==0)Session->scene(22+(TourFrame-265)/30);
        if((TourFrame>=265&&(TourFrame-265)%30==27)||TourFrame==57||TourFrame==68||TourFrame==106||TourFrame==144||TourFrame==183||TourFrame==222||TourFrame==262){
            const FString File=FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir()/FString::Printf(TEXT("Native-%03d.png"),TourFrame));
            FScreenshotRequest::RequestScreenshot(File,false,false);
            if(auto* Avatar=Cast<ARunnerPawn>(GetPawn()))UE_LOG(LogHouseRunner,Display,TEXT("No HUD. %s, registered %d, hits %d, moves %d, world lighting %d, wireframe %d."),*File,Avatar->RegisteredPieces,Avatar->NativeHitCount,Avatar->NativeMoveCount,int(Viewport->EngineShowFlags.Lighting),int(Viewport->EngineShowFlags.Wireframe));
        }
        if(++TourFrame>=565)FPlatformMisc::RequestExit(false);
        return;
    }
    constexpr int32 Frames=20;
    const int32 Step=TourFrame/Frames;
    if(Step>=16)
    {
        UE_LOG(LogHouseRunner,Display,TEXT("PASS RunnerTour: 16 rendered scenes"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    if(TourFrame%Frames==0)Session->scene(Step);
    if(TourFrame%Frames==Frames-2)
    {
        const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir()/FString::Printf(TEXT("Runner-%02d.png"),Step));
        FScreenshotRequest::RequestScreenshot(Path,false,false);
        UE_LOG(LogHouseRunner,Log,TEXT("Recording viewport %d at %s"),Step,*Path);
    }
    ++TourFrame;
}
void AHouseRunnerController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    if(!Session)return;
    int32 W=0,H=0;GetViewportSize(W,H);Session->setSize(W,H);
    if(bTour)TickTour();
    if(GraphicsTest)GraphicsTest->Tick(*Session,W,H);
    float X,Y;
    if(!bTour&&!GraphicsTest&&bShowMouseCursor&&GetMousePosition(X,Y))
    {
        FIntPoint At{int32(X),int32(Y)};
        if(At!=LastMouse&&LastMouse.X>=0) Session->pointer(At.X,At.Y,At.X-LastMouse.X,At.Y-LastMouse.Y);
        LastMouse=At;
    }
    const float Delta=bTour?1.f/60.f:DeltaSeconds;
    Session->advance(Delta);
    if(Sound&&Apartment)Session->spatial(&Apartment->Spatial,bTour&&Apartment->Spatial.Probe());
    if(W>1&&H>1&&Apartment)
    {
        Session->prepare(W,H);
        const auto& S=Session->world();
        if(ARunnerPawn* P=Cast<ARunnerPawn>(GetPawn()))P->Sync(S,Delta);
        Apartment->Update(GetWorld(),S);
    }
    ApplyDisplay();
}

bool UHouseRunnerViewport::InputChar(FViewport* InViewport,int32 ControllerId,TCHAR Character)
{
    auto* Controller=GetWorld()?GetWorld()->GetFirstPlayerController<AHouseRunnerController>():nullptr;
    if(Controller&&Controller->Session&&Controller->bTyping&&Character>=32&&Character<127)
    {
        Controller->Session->text(char(Character));return true;
    }
    return Super::InputChar(InViewport,ControllerId,Character);
}
void UHouseRunnerViewport::LostFocus(FViewport* InViewport)
{
    auto* Controller=GetWorld()?GetWorld()->GetFirstPlayerController<AHouseRunnerController>():nullptr;
    if(Controller&&Controller->Session&&!Controller->bTour&&!Controller->GraphicsTest)Controller->Session->focusLost();
    Super::LostFocus(InViewport);
}

void AHouseRunnerHUD::DrawHUD()
{
    if(FParse::Param(FCommandLine::Get(),TEXT("RunnerProof"))||FParse::Param(FCommandLine::Get(),TEXT("RunnerReview")))return;
    auto* Controller=Cast<AHouseRunnerController>(PlayerOwner);
    if(!Controller||!Controller->Session||!Canvas||Canvas->SizeX<2||Canvas->SizeY<2)return;
    const int32 W=Canvas->SizeX,H=Canvas->SizeY;
    if(!Graphics)Graphics=NewRunnerGPU();
    if(!Surface||Surface->SizeX!=W||Surface->SizeY!=H)
    {
        Surface=NewObject<UTextureRenderTarget2D>(this);
        Surface->ClearColor=FLinearColor::Transparent;
        Surface->InitCustomFormat(W,H,PF_B8G8R8A8,false);
        Surface->UpdateResourceImmediate(true);
    }
    try
    {
        UTextureRenderTarget2D* Studio=Controller->Apartment?Controller->Apartment->Characters.Portrait():nullptr;
        DrawRunnerFrame(Graphics,Surface->GameThread_GetRenderTargetResource(),
            Studio?Studio->GameThread_GetRenderTargetResource():nullptr,Controller->Session->paint(W,H));
        DrawTexture(Surface,0,0,float(W),float(H),0,1,1,-1,FLinearColor::White,BLEND_AlphaComposite);
    }
    catch(const std::exception& E){Controller->Session.reset();FailRunner(E.what());}
}
