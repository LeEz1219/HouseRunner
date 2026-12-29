#pragma once
#include "CoreMinimal.h"

struct FPostProcessSettings;

// One local viewport. Cache the resolved size separately from the persistent
// preference so a preset switch can never compound a previous resolution scale.
class FRunnerQualitySettings
{
    int32 LastTier=INDEX_NONE;
    float LastPercent=-1.f;
    TSet<IConsoleVariable*> Modified;
    void Set(const TCHAR* Name,float Value);
public:
    ~FRunnerQualitySettings();
    void Apply(int32 Tier,float TargetRatio);
    static void ApplyLook(FPostProcessSettings& P,int32 Tier);
};
