#pragma once
#include "CoreMinimal.h"

namespace Runner { class Session; }
class FRunnerViewProbe;

// Opt-in, standalone client only. Runs the normal clock, renderer, audio and HUD.
struct FRunnerGraphicsTest
{
    explicit FRunnerGraphicsTest(FString Mode);
    void Tick(Runner::Session& Session,int32 Width,int32 Height);
private:
    struct FSample
    {
        int32 View,Tier,Width,Height;
        double Ms,Game,Render,Gpu;
        int32 Animals,Effects;
        double PhaseSeconds,BudgetMiB,UsedMiB,DemotedMiB;
    };
    TArray<FSample> Samples;
    TSharedPtr<FRunnerViewProbe,ESPMode::ThreadSafe> Probe;
    FString Mode;
    double Last=0,Start=0,Measured=0;
    float Warm=4,Duration=12;
    int32 Index=-1,Frames=0,FirstSample=0,Event=0;
    bool bDone=false;
    void Finish();
};
