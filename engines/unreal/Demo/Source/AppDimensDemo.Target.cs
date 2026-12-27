using UnrealBuildTool;

public class AppDimensDemoTarget : TargetRules
{
    public AppDimensDemoTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("AppDimensDemo");
    }
}
