// Copyright: original work for ClawHunt #14732. See ../../SOURCE_AND_RIGHTS.md.
using UnrealBuildTool;
using System.Collections.Generic;

public class LumingCampFighterTarget : TargetRules
{
	public LumingCampFighterTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "LumingCampFighter" });
	}
}
