using UnrealBuildTool;
using System.Collections.Generic;

public class PigstyPanicTarget : TargetRules
{
    public PigstyPanicTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V2;
        ExtraModuleNames.Add("PigstyPanic");
        if (Target.Platform == UnrealTargetPlatform.Mac)
        {
            bOverrideBuildEnvironment = true;
            AdditionalCompilerArguments = "-Wno-deprecated-literal-operator -fno-access-control";
        }
    }
}
