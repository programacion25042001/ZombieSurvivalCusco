// Zombie Survival Cusco - reglas de compilación del módulo principal.

using UnrealBuildTool;

public class ZombieSurvivalCusco : ModuleRules
{
	public ZombieSurvivalCusco(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"RenderCore",
			"RHI",
			"EngineSettings",
			"InputCore",
			"EnhancedInput",
			"AnimGraphRuntime",
			"AIModule",
			"NavigationSystem",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate",
			"SlateCore"
		});

		// Cada subsistema vive en su propia carpeta. Se añaden aquí a medida que
		// se crean en cada fase, para no declarar carpetas vacías.
		PublicIncludePaths.AddRange(new string[] {
			"ZombieSurvivalCusco",
			"ZombieSurvivalCusco/Core",
			"ZombieSurvivalCusco/Controllers",
			"ZombieSurvivalCusco/Characters",
			"ZombieSurvivalCusco/Cameras",
			"ZombieSurvivalCusco/Multiplayer",
			"ZombieSurvivalCusco/Animation",
			"ZombieSurvivalCusco/Interaction",
			"ZombieSurvivalCusco/Zombies",
			"ZombieSurvivalCusco/AI",
			"ZombieSurvivalCusco/Weapons",
			"ZombieSurvivalCusco/UI",
			"ZombieSurvivalCusco/Survival",
			"ZombieSurvivalCusco/World",
			"ZombieSurvivalCusco/Missions",
			"ZombieSurvivalCusco/Sound"
		});
	}
}
