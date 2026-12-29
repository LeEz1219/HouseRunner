using UnrealBuildTool;
public class HouseRunnerEditorTarget : TargetRules
{
    public HouseRunnerEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.AddRange(new [] { "HouseRunner", "HouseRunnerAuthor" });
    }
}

