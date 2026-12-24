// Copyright TouHou MoonTravel. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class TouHouMoonTravelEditorTarget : TargetRules
{
	public TouHouMoonTravelEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("TouHouMoonTravel");
	}
}
