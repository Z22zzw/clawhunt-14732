// Copyright: original work for ClawHunt #14732. See ../../SOURCE_AND_RIGHTS.md.
using UnrealBuildTool;
using System.Collections.Generic;

public class LumingCampStarterEditorTarget : TargetRules
{
	public LumingCampStarterEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "LumingCampStarter" });
	}
}
