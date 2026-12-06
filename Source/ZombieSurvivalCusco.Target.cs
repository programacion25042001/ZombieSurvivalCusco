// Zombie Survival Cusco - objetivo de compilación del juego (ejecutable).

using UnrealBuildTool;
using System.Collections.Generic;

public class ZombieSurvivalCuscoTarget : TargetRules
{
	public ZombieSurvivalCuscoTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("ZombieSurvivalCusco");
	}
}
