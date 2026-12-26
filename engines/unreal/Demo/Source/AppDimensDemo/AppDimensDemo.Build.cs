using UnrealBuildTool;

public class AppDimensDemo : ModuleRules
{
    public AppDimensDemo(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "RHI", "AppDimens" });
    }
}
