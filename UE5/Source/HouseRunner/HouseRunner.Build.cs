using UnrealBuildTool;
public class HouseRunner : ModuleRules
{
    public HouseRunner(ReadOnlyTargetRules Target) : base(Target)
    {
        // Keep the deterministic simulation free of engine macros.
        PCHUsage = PCHUsageMode.NoPCHs;
        bUseUnity = false;
        bEnableExceptions = true;
        FPSemantics = FPSemanticsMode.Precise;
        IWYUSupport = IWYUSupport.None;
        if (Target.bBuildEditor) PrivateDependencyModuleNames.Add("UnrealEd");
        if (Target.Platform == UnrealTargetPlatform.Win64)
            PrivateDefinitions.Add("_CRT_SECURE_NO_WARNINGS=1");
        PrivateDependencyModuleNames.AddRange(new [] {
            "Core", "CoreUObject", "Engine", "InputCore", "Slate", "SlateCore",
            "RHI", "RenderCore", "Renderer", "AudioMixer", "ApplicationCore", "PhysicsCore", "ProceduralMeshComponent"
        });
    }
}


