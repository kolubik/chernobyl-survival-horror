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

		// Gameplay/
		// EnhancedInput: одноимённый плагин должен быть включён в .uproject.
		// InputCore: типы клавиш в заголовках ввода. PhysicsCore: UPhysicalMaterial.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"EnhancedInput",
			"InputCore",
			"PhysicsCore"
		});

		// AI/
		// AIModule: AAIController и движение по NavMesh. NavigationSystem напрямую код не вызывает.
		PublicDependencyModuleNames.Add("AIModule");

		// UI/
		// UMG: виджеты. SlateCore: FReply, FGeometry, FPointerEvent. Slate: типы в заголовках UMG.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"UMG",
			"Slate",
			"SlateCore"
		});
	}
}
