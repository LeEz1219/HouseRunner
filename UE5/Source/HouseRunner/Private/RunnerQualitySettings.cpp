#include "RunnerQualitySettings.h"
#include "RunnerQuality.h"
#include "DynamicRHI.h"
#include "Engine/Scene.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "RHIGlobals.h"
#include "RHIStats.h"

DEFINE_LOG_CATEGORY_STATIC(LogRunnerQuality,Log,All);

namespace
{
// GpuInfo.DedicatedVideoMemory is only filled in by D3D11 and D3D12. Vulkan
// and Metal leave it at zero, which would put every card on the reduced tables.
uint64 GraphicsMemory()
{
#if PLATFORM_MAC
    // Apple silicon has one shared pool. Metal recommends a working set of
    // roughly two thirds of it on the smaller machines, so budget for that.
    static const uint64 Bytes=FPlatformMemory::GetConstants().TotalPhysical/3*2;
    return Bytes;
#elif PLATFORM_LINUX
    // An integrated GPU lists system RAM as its own. Stay on the reduced
    // tables there, and when the driver does not report a size (-1).
    static const uint64 Bytes=[]() -> uint64
    {
        if(GRHIGlobals.DeviceIsIntegrated)return 0;
        FTextureMemoryStats Stats;
        RHIGetTextureMemoryStats(Stats);
        return uint64(FMath::Max<int64>(Stats.DedicatedVideoMemory,0));
    }();
    return Bytes;
#else
    return GRHIGlobals.GpuInfo.DedicatedVideoMemory;
#endif
}
}

bool Runner::ReducedMemory(int Tier)
{
    // Dedicated memory can be reported slightly below the card label.
    // Never count shared RAM or change settings in response to fluctuating use.
    constexpr uint64 ThresholdMiB[]={3584,7680,11264};
    return GraphicsMemory() < ThresholdMiB[Tier]*1024*1024;
}

int Runner::ScenePercent(int Tier)
{
    constexpr int ReducedPercent[]={50,80,100};
    return ReducedMemory(Tier)?ReducedPercent[Tier]:RenderPercent[Tier];
}

namespace
{
// Only change runtime-scalable options. Keep apartment geometry, OIT passes,
// materials, gameplay visibility, eye adaptation and the display UI intact.
struct FOption
{
    const TCHAR* Name;
    float Values[3];
    float SmallerGPU[3]={Values[0],Values[1],Values[2]};
};
constexpr FOption Options[]={
    //                                          Performance, Balanced, High
    { TEXT("r.Lumen.DiffuseIndirect.Allow"),             {0,1,1} },
    { TEXT("r.Lumen.Reflections.Allow"),                 {0,1,1} },
    // Balanced aims at 8 GB cards, High at 12-16 GB at 1920x1200.
    // Scale actual scene work and cache capacities. Keep DXGI budget reporting
    // intact and restore the inactive Lumen defaults on return to Performance.
    { TEXT("r.LumenScene.SurfaceCache.AtlasSize"),        {4096,4096,6144}, {4096,4096,4096} },
    { TEXT("r.LumenScene.SurfaceCache.CardTexelDensityScale"),{100,100,150}, {100,100,100} },
    { TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"),{32,16,8}, {32,24,16} },
    { TEXT("r.Lumen.ScreenProbeGather.NumAdaptiveProbes"),{8,8,4}, {8,8,8} },
    { TEXT("r.Lumen.ScreenProbeGather.FullResolutionJitterWidth"),{1,1,.5f}, {1,1,1} },
    { TEXT("r.Lumen.ScreenProbeGather.RadianceCache.NumProbesToTraceBudget"),{150,180,350}, {150,150,150} },
    { TEXT("r.Lumen.TranslucencyVolume.TracingOctahedronResolution"),{3,3,4}, {3,3,3} },
    { TEXT("r.Lumen.TranslucencyVolume.RadianceCache.ProbeResolution"),{8,8,16}, {8,8,8} },
    { TEXT("r.Lumen.TranslucencyVolume.RadianceCache.NumProbesToTraceBudget"),{100,150,350}, {100,100,100} },
    { TEXT("r.Lumen.Reflections.DownsampleFactor"),      {2,1,1}, {2,2,1} },
    { TEXT("r.Lumen.TranslucencyReflections.FrontLayer.Allow"),{0,0,1} },
    { TEXT("r.Shadow.Virtual.MaxPhysicalPages"),         {1024,3072,6144}, {512,1536,2560} },
    { TEXT("r.Shadow.Virtual.ResolutionLodBiasLocal"),    {1.5f,0,-.5f}, {2,.75f,-.5f} },
    { TEXT("r.Shadow.Virtual.ResolutionLodBiasLocalMoving"),{1,.5f,0}, {1.5f,1,1} },
    { TEXT("r.Shadow.Virtual.SMRT.RayCountLocal"),       {2,8,16}, {2,4,12} },
    { TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayLocal"),  {2,4,8}, {2,3,6} },
    { TEXT("r.OIT.SortedPixels.MaxSampleCount"),         {4,4,9} },
    { TEXT("r.AmbientOcclusionLevels"),                  {1,-1,-1} },
    { TEXT("r.AmbientOcclusionMaxQuality"),              {35,75,100} },
    { TEXT("r.BloomQuality"),                            {2,3,5} },
    { TEXT("r.DepthOfFieldQuality"),                     {0,1,2} },
    { TEXT("r.TemporalAA.Upsampling"),                   {1,1,1} },
    { TEXT("r.TemporalAA.Quality"),                      {1,2,2} },
    { TEXT("r.TemporalAACurrentFrameWeight"),            {.16f,.12f,.09f} },
    { TEXT("r.Tonemapper.Sharpen"),                      {.6f,.5f,.32f} },
};
}

void FRunnerQualitySettings::Set(const TCHAR* Name,float Value)
{
    auto* Var=IConsoleManager::Get().FindConsoleVariable(Name);
    if(!Var)
    {
        UE_LOG(LogRunnerQuality,Warning,TEXT("Unavailable: %s"),Name);
        return;
    }
    // GameOverride outranks the project's ini/scalability defaults, while
    // leaving explicit console and command-line debugging overrides intact.
    Var->Set(Value,ECVF_SetByGameOverride);
    Modified.Add(Var);
    if(!FMath::IsNearlyEqual(Value,Var->GetFloat(),.001f))
    {
        UE_LOG(LogRunnerQuality,Warning,TEXT("%s requested %.3f actual %.3f"),Name,Value,Var->GetFloat());
    }
    else UE_LOG(LogRunnerQuality,Log,TEXT("%s = %.3f"),Name,Var->GetFloat());
}

FRunnerQualitySettings::~FRunnerQualitySettings()
{
    // Do not leave the editor's global rendering settings at the last PIE tier.
    if(GIsEditor)for(auto* Var:Modified)Var->Unset(ECVF_SetByGameOverride);
}

void FRunnerQualitySettings::Apply(int32 Tier,float TargetRatio)
{
    Tier=FMath::Clamp(Tier,0,2);
    const int Scale=Runner::ScenePercent(Tier);
    const float Percent=FMath::Clamp(Scale*TargetRatio,25.f,200.f);
    if(Tier==LastTier&&FMath::IsNearlyEqual(Percent,LastPercent,.001f))return;
    if(Tier!=LastTier)
    {
        const bool Reduced=Runner::ReducedMemory(Tier);
        UE_LOG(LogRunnerQuality,Display,TEXT("Graphics memory %llu MiB, reduced memory %d"),
            GraphicsMemory()/1048576, int(Reduced));
        for(auto& Option:Options)Set(Option.Name,Reduced?Option.SmallerGPU[Tier]:Option.Values[Tier]);
        if(!GIsEditor)Set(TEXT("r.SecondaryScreenPercentage.GameViewport"),100.f);
    }
    Set(TEXT("r.ScreenPercentage"),Percent);
    LastPercent=Percent;LastTier=Tier;
    UE_LOG(LogRunnerQuality,Display,TEXT("Preset %d, target scale %d%%, screen %.3f%%"),Tier,Scale,Percent);
}

void FRunnerQualitySettings::ApplyLook(FPostProcessSettings& P,int32 Tier)
{
    const bool High=Tier==2;
    const bool Reduced=Runner::ReducedMemory(Tier);
    P.bOverride_DynamicGlobalIlluminationMethod=true;
    P.DynamicGlobalIlluminationMethod=Tier?EDynamicGlobalIlluminationMethod::Lumen:EDynamicGlobalIlluminationMethod::None;
    P.bOverride_ReflectionMethod=true;
    P.ReflectionMethod=Tier?EReflectionMethod::Lumen:EReflectionMethod::None;
    P.bOverride_LumenSceneLightingQuality=true;P.LumenSceneLightingQuality=High?(Reduced?2.f:3.f):Tier&&!Reduced?1.6f:1.f;
    P.bOverride_LumenSceneDetail=true;P.LumenSceneDetail=High?(Reduced?2.f:4.f):Tier&&!Reduced?2.f:1.f;
    P.bOverride_LumenSceneLightingUpdateSpeed=true;P.LumenSceneLightingUpdateSpeed=High&&!Reduced?2.f:1.f;
    P.bOverride_LumenFinalGatherQuality=true;P.LumenFinalGatherQuality=High?2.f:1.f;
    P.bOverride_LumenReflectionQuality=true;P.LumenReflectionQuality=High?2.f:1.f;
    // Mirror-quality first-surface reflections on the apartment's layered glass.
    P.bOverride_LumenFrontLayerTranslucencyReflections=true;
    P.LumenFrontLayerTranslucencyReflections=High;
}
