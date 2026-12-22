#pragma once

#include "CoreMinimal.h"
#include "Core/ZeroCoreTypes.h"

// Параметры материала оверлея, 0..1. Имена совпадают с Scalar Parameters в M_DiegeticOverlay.
struct FZeroOverlayVisuals
{
	float FilmGrain = 0.0f;
	float Vignette = 0.0f;
	float WhiteDots = 0.0f;
	float Redness = 0.0f;
	float GlassDrops = 0.0f;
};

namespace ZeroOverlayRules
{
	// ТЗ-37: зерно и виньетка растут с дозой. ТЗ-19: белые точки с 0.5 Зв.
	// ТЗ-53: красные края ниже 60 HP, капли на стекле ниже 30 HP.
	inline FZeroOverlayVisuals FromCondition(const FPlayerConditionState& Condition)
	{
		const float DoseShare = FMath::Clamp(Condition.DoseSv / 4.0f, 0.0f, 1.0f);
		FZeroOverlayVisuals Visuals;
		Visuals.FilmGrain = FMath::Lerp(0.15f, 1.0f, DoseShare);
		Visuals.Vignette = FMath::Lerp(0.2f, 1.0f, DoseShare);
		Visuals.WhiteDots = Condition.DoseSv >= 0.5f ? FMath::Lerp(0.2f, 1.0f, (FMath::Min(Condition.DoseSv, 4.0f) - 0.5f) / 3.5f) : 0.0f;
		Visuals.Redness = FMath::Clamp((60.0f - Condition.Health) / 60.0f, 0.0f, 1.0f);
		Visuals.GlassDrops = FMath::Clamp((30.0f - Condition.Health) / 30.0f, 0.0f, 1.0f);
		return Visuals;
	}
}
