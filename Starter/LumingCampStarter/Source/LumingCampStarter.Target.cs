// Copyright: original work for ClawHunt #14732. See ../../SOURCE_AND_RIGHTS.md.
using UnrealBuildTool;
using System.Collections.Generic;

public class LumingCampStarterTarget : TargetRules
{
	public LumingCampStarterTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.AddRange(new string[] { "LumingCampStarter" });
	}
}
