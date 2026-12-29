using UnrealBuildTool;
using System.IO;
public class HouseRunnerAuthor : ModuleRules
{
    public HouseRunnerAuthor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;
        bEnableExceptions = true;
        PrivateIncludePaths.Add(Path.Combine(ModuleDirectory, "..", "HouseRunner", "Private"));
        PrivateDependencyModuleNames.AddRange(new [] {
            "Core", "CoreUObject", "Engine", "ImageCore", "HouseRunner", "UnrealEd", "EditorFramework",
            "AssetRegistry", "MaterialEditor", "MeshDescription", "StaticMeshDescription",
            "MeshUtilitiesCommon", "MeshUtilities", "RenderCore", "RHI", "PhysicsCore",
            "ProceduralMeshComponent","Projects","Slate","SlateCore","InputCore"
        });
    }
}
