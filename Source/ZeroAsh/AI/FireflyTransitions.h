#pragma once

#include "CoreMinimal.h"
#include "Core/ZeroCoreTypes.h"

// Связи состояний «Светляка» (ТЗ-22). Числовые пороги лежат в UCreatureProfile.
// Используются, если в профиле не задана своя таблица TransitionTable.
namespace ZeroFirefly
{
	ZEROASH_API TArray<FStateTransitionRow> MakeTransitions();
}
