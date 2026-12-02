using UnrealBuildTool;

public class Chronicles2DHD : ModuleRules
{
	public Chronicles2DHD(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"Paper2D",
			"UMG",
			"Slate",
			"SlateCore",
			"CinematicCamera"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
		});
	}
}
