using UnrealBuildTool;
using System.Collections.Generic;

public class Chronicles2DHDEditorTarget : TargetRules
{
	public Chronicles2DHDEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
		ExtraModuleNames.Add("Chronicles2DHD");
	}
}
