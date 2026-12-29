using UnrealBuildTool;
using System.Collections.Generic;

public class ChamberOfFatesTarget : TargetRules
{
	public ChamberOfFatesTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("ChamberOfFates");
	}
}
