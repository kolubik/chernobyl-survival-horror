using UnrealBuildTool;

public class ZeroAsh : ModuleRules
{
	public ZeroAsh(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Корень модуля в путях поиска: #include "Core/ZeroCoreTypes.h" работает из любой папки.
		PublicIncludePaths.Add(ModuleDirectory);

		// Минимум для папки Core/.
		// GameplayTags нужен для FGameplayTag; UDataTable и UDataAsset лежат в Engine.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags"
		});

		// Добавим вместе с кодом, который их использует:
		//   Gameplay/ : InputCore, EnhancedInput, PhysicsCore
		//   AI/       : AIModule, NavigationSystem
		//   UI/       : UMG, Slate, SlateCore
	}
}
