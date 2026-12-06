// Zombie Survival Cusco - objetivo de compilación para el editor de Unreal.

using UnrealBuildTool;
using System.Collections.Generic;

public class ZombieSurvivalCuscoEditorTarget : TargetRules
{
	public ZombieSurvivalCuscoEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("ZombieSurvivalCusco");
	}
}
