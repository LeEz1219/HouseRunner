using UnrealBuildTool;
public class HouseRunnerTarget : TargetRules
{
    public HouseRunnerTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("HouseRunner");
    }
}
