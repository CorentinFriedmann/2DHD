using UnrealBuildTool;
using System.Collections.Generic;

public class Chronicles2DHDTarget : TargetRules
{
	public Chronicles2DHDTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
		ExtraModuleNames.Add("Chronicles2DHD");
	}
}
