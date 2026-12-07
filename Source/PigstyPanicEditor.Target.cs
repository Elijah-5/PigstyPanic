using UnrealBuildTool;
using System.Collections.Generic;

public class PigstyPanicEditorTarget : TargetRules
{
    public PigstyPanicEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V2;
        ExtraModuleNames.Add("PigstyPanic");
        if (Target.Platform == UnrealTargetPlatform.Mac)
        {
            bOverrideBuildEnvironment = true;
            AdditionalCompilerArguments = "-Wno-deprecated-literal-operator -fno-access-control";
        }
    }
}
