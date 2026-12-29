#include "RunnerGraphicsTest.h"
#include "RunnerSession.h"
#include "RunnerWorld.h"
#include "Game/sdl.hpp"
#include "SceneViewExtension.h"
#include "SceneView.h"
#include "FXRenderingUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogRunnerTest,Log,All);
void VerifyRunnerProfile();

// Inspect the resolved view, including any DPI/secondary scaling and post-process
// overrides. A log of requested console variable values alone cannot verify this.
class FRunnerViewProbe final : public FSceneViewExtensionBase
{
    FString Previous;
public:
    FRunnerViewProbe(const FAutoRegister& AutoReg):FSceneViewExtensionBase(AutoReg){}
    void PrePostProcessPass_RenderThread(FRDGBuilder&,const FSceneView& View,const FPostProcessingInputs&) override
    {
        if(View.bIsSceneCapture || !View.bIsViewInfo)return;
        const FIntPoint Render=UE::FXRenderingUtils::GetRawViewRectUnsafe(View).Size();
        const FIntPoint Out=View.UnscaledViewRect.Size();
        const auto& P=View.FinalPostProcessSettings;
        FString Current=FString::Printf(TEXT("Scene %dx%d output %dx%d AA=%d GI=%d reflections=%d gather=%.2f detail=%.2f glass=%d DOF=%d"),
            Render.X,Render.Y,Out.X,Out.Y,int(View.AntiAliasingMethod),int(P.DynamicGlobalIlluminationMethod),
            int(P.ReflectionMethod),P.LumenFinalGatherQuality,P.LumenSceneDetail,int(P.LumenFrontLayerTranslucencyReflections),int(P.DepthOfFieldFocalDistance>0));
        if(Current!=Previous)
        {
            UE_LOG(LogRunnerTest,Display,TEXT("%s"),*Current);
            Previous=MoveTemp(Current);
        }
    }
};

namespace
{
const TCHAR* Views[]={TEXT("Table"),TEXT("Kitchen"),TEXT("Lounge"),TEXT("Desk"),TEXT("Survival25"),TEXT("Survival40")};
FString OutputPath(const FString& Name)
{
    return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("GraphicsTest")/Name);
}
}

FRunnerGraphicsTest::FRunnerGraphicsTest(FString InMode):Mode(MoveTemp(InMode))
{
    Probe=FSceneViewExtensions::NewExtension<FRunnerViewProbe>();
    FParse::Value(FCommandLine::Get(),TEXT("RunnerWarm="),Warm);
    FParse::Value(FCommandLine::Get(),TEXT("RunnerSeconds="),Duration);
    Warm=FMath::Clamp(Warm,1.f,60.f);
    Duration=FMath::Clamp(Duration,1.f,120.f);
    Samples.Reserve(16000);
    if(Mode==TEXT("Menu"))
    {
        VerifyRunnerProfile();
        UE_LOG(LogRunnerTest,Display,TEXT("PASS isolated preset write, reload, merge and recovery"));
    }
    UE_LOG(LogRunnerTest,Display,TEXT("%s | %s | warm %.1fs per view, sample %.1fs"),*Mode,*GRHIAdapterName,Warm,Duration);
}

void FRunnerGraphicsTest::Finish()
{
    bDone=true;
    if(Samples.Num())
    {
        FString Csv=TEXT("view,tier,width,height,ms,game_ms,render_ms,gpu_ms,animals,effects,phase_s,budget_mib,used_mib,demoted_mib\n");
        for(const auto& S:Samples)
        {
            const FString Label=Mode==TEXT("Route")?FString(Views[S.View]):FString::Printf(TEXT("Phase%d"),S.View);
            Csv+=FString::Printf(TEXT("%s,%d,%d,%d,%.5f,%.4f,%.4f,%.4f,%d,%d,%.5f,%.2f,%.2f,%.2f\n"),
                *Label,S.Tier,S.Width,S.Height,S.Ms,S.Game,S.Render,S.Gpu,S.Animals,S.Effects,
                S.PhaseSeconds,S.BudgetMiB,S.UsedMiB,S.DemotedMiB);
        }
        if(!FFileHelper::SaveStringToFile(Csv,*OutputPath(TEXT("Frames.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        {
            UE_LOG(LogRunnerTest,Error,TEXT("Unable to save frame times"));
            FPlatformMisc::RequestExitWithStatus(false,1);
            return;
        }
    }
    UE_LOG(LogRunnerTest,Display,TEXT("PASS RunnerGraphicsTest %s samples=%d"),*Mode,Samples.Num());
    FPlatformMisc::RequestExit(false);
}

void FRunnerGraphicsTest::Tick(Runner::Session& Session,int32 Width,int32 Height)
{
    if(bDone||Width<=0||Height<=0)return;
    const double Now=FPlatformTime::Seconds();
    const double Step=Now-Last;
    Last=Now;
    auto KeyEvent=[&](int Code,bool Down){ Session.key(Code,Down,false,0,0,uint32(uint64(Now*1000))); };
    auto Tap=[&](int Code){KeyEvent(Code,true);KeyEvent(Code,false);};
    auto Shot=[&](const FString& Label){FScreenshotRequest::RequestScreenshot(OutputPath(Label+TEXT(".png")),false,false);};
    const auto& World=Session.world();
    if(Index<0)
    {
        Index=0;Start=Now;
        if(Mode==TEXT("Menu"))
        {
            for(int I=0;I<3;++I)Tap(Key::Down);
            Tap(Key::Enter);
            for(int I=0;I<3;++I)Tap(Key::Down);
            Tap(Key::Right);
        }
        else
        {
            Session.scene(1);
            if(Mode==TEXT("Switch"))Tap(Key::F4);
        }
        return;
    }
    ++Frames;
    const double Elapsed=Now-Start;
    if(Frames==3)
    {
        UE_LOG(LogRunnerTest,Display,TEXT("Phase %d screen=%s tier=%d hero=%d location=%d viewport=%dx%d vsync=%d"),
            Index,UTF8_TO_TCHAR(Session.screenName()),World.quality,World.hero,World.location,Width,Height,
            IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync"))->GetInt());
    }
    if(!World.playing&&Mode!=TEXT("Menu"))
    {
        bDone=true;
        UE_LOG(LogRunnerTest,Error,TEXT("Expected live play, got %s"),UTF8_TO_TCHAR(Session.screenName()));
        FPlatformMisc::RequestExitWithStatus(false,1);
        return;
    }
    auto Record=[&](){
        // D3D12 caches these counters at frame end. DemotedLocal is the same
        // DXGI value UE uses for its video-memory-exhausted overlay.
        FRHIMemoryStats Memory;
        RHIGetMemoryStats(Memory);
        constexpr double MiB=1048576.;
        Samples.Add({Index,World.quality,Width,Height,Step*1000.,FPlatformTime::ToMilliseconds(GGameThreadTime),
            FPlatformTime::ToMilliseconds(GRenderThreadTime),FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),
            int(World.characters.Wildlife.size()),int(World.effects.size()),Elapsed,
            Memory.BudgetLocal/MiB,Memory.UsedLocal/MiB,Memory.DemotedLocal/MiB});
    };
    // Separate from the warmed route. Include the switch itself, the old
    // render queue draining, and the steady state, with no screenshot stalls.
    if(Mode==TEXT("Memory")||Mode==TEXT("Hold"))
    {
        Record();
        if(Elapsed<Duration||Frames<24)return;
        if(Mode==TEXT("Hold")||Index==3){Finish();return;}
        ++Index;Start=Now;Frames=0;
        Tap(Key::F4);
        return;
    }
    if(!Measured)
    {
        if(Elapsed<Warm||Frames<24)return;
        Measured=Now;
        if(Mode!=TEXT("Route"))
        {
            Shot(FString::Printf(TEXT("%s-%d-%d"),*Mode,Index,World.quality));
            return;
        }
    }
    const double T=Now-Measured;
    if(Mode==TEXT("Route"))
    {
        // Exclude the interval straddling the warmup boundary. Never filter
        // slow frames during sampling. Buffer all output until after play.
        if(T>0)Record();
        if(T<Duration)
        {
            switch(Index)
            {
            case 1:case 4:case 5: // full horizontal sweeps with the gameplay turn key
                if(!Event){KeyEvent(Key::Right,true);++Event;}
                break;
            case 2: // walk forward and turn in the living room
                if(!Event){KeyEvent(Key::W,true);++Event;}
                if(Event==1&&T>=1.2){KeyEvent(Key::W,false);KeyEvent(Key::Left,true);++Event;}
                break;
            case 3: // real primary fire, followed by a player repair
                if(Event==0&&T>=.25){KeyEvent(Key::Q,true);++Event;}
                if(Event==1&&T>=.95){KeyEvent(Key::Q,false);++Event;}
                if(Event==2&&T>=2.7){Tap(Key::T);Event=3;}
                break;
            }
            return;
        }
        UE_LOG(LogRunnerTest,Display,TEXT("%s frames=%d elapsed=%.3f fps=%.2f"),Views[Index],Samples.Num()-FirstSample,T,(Samples.Num()-FirstSample)/T);
        FirstSample=Samples.Num();
        KeyEvent(Key::W,false);KeyEvent(Key::Right,false);KeyEvent(Key::Left,false);KeyEvent(Key::Q,false);
    }
    else if(T<.45)return;

    ++Index;Frames=Event=0;Start=Now;Measured=0;
    if(Mode==TEXT("Cycle")&&Index<=3){Tap(Key::F4);return;}
    if(Mode==TEXT("Shots")||Mode==TEXT("Route"))
    {
        switch(Index)
        {
        case 1:Tap(Key::Keypad1+7);return;
        case 2:Tap(Key::Keypad1);return;
        case 3:Tap(Key::Keypad1+4);return;
        case 4:
            if(Mode==TEXT("Route"))Session.scene(32);
            else {Tap(Key::Keypad1+1);Tap(Key::Two);}
            return;
        case 5:
            if(Mode==TEXT("Route"))Session.scene(33);
            else {Tap(Key::Keypad1+7);Tap(Key::Three);}
            return;
        }
    }
    Finish();
}
