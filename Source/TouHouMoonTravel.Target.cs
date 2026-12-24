// Copyright TouHou MoonTravel. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class TouHouMoonTravelTarget : TargetRules
{
	public TouHouMoonTravelTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("TouHouMoonTravel");
	}
}
