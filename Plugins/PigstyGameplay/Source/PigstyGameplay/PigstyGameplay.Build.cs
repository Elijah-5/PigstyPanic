using UnrealBuildTool;

public class PigstyGameplay : ModuleRules
{
    public PigstyGameplay(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput",
            "UMG", "Slate", "SlateCore", "Json", "JsonUtilities", "AnimGraphRuntime"
        });
        if (Target.Platform == UnrealTargetPlatform.Mac)
        {
            PrivateDependencyModuleNames.Add("ApplicationCore");
            PublicFrameworks.Add("AppKit");
        }
    }
}
