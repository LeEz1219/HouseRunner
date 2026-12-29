#pragma once

#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "RunnerAudioFrame.h"
#include "RunnerAudioSpatial.generated.h"

// Each active call has its own mono procedural source. Independent UE
// transforms, occlusion traces and speaker mapping follow each animal.
UCLASS(Transient)
class URunnerWorldEmitter final : public USynthComponent
{
    GENERATED_BODY()
public:
    std::shared_ptr<Runner::SpatialVoice> Voice;
    double NextTrace=0.;
    bool bProbe=false;
    virtual bool Init(int32& Rate) override;
    virtual ISoundGeneratorPtr CreateSoundGenerator(const FSoundGeneratorInitParams& Params) override;
};

class FRunnerSpatialAudio final : public Runner::SpatialOutput
{
public:
    void Begin(AActor* InOwner);
    void Stop();
    bool Probe() const {return bProbe;}
    virtual void update(const Runner::AcousticFrame& Frame) override;
    virtual bool emit(const Runner::SpatialCue& Cue) override;

private:
    TWeakObjectPtr<AActor> Owner;
    TArray<TWeakObjectPtr<URunnerWorldEmitter>> Sources;
    Runner::AcousticFrame Last;
    bool bProbe=false;
    int32 Capacity=0;
};
