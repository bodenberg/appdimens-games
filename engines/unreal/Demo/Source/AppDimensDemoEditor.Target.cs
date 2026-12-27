using UnrealBuildTool;

public class AppDimensDemoEditorTarget : TargetRules
{
    public AppDimensDemoEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("AppDimensDemo");
    }
}
