// Copyright: original work for ClawHunt #14732. See ../../../SOURCE_AND_RIGHTS.md.
using UnrealBuildTool;

public class LumingCampFighter : ModuleRules
{
	public LumingCampFighter(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput"
		});
	}
}
