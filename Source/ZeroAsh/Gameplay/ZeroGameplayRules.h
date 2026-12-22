#pragma once

#include "CoreMinimal.h"
#include "Core/ZeroCoreTypes.h"

// Чистая математика Gameplay: без состояния и без движка, поэтому тестируется отдельно.
namespace ZeroGameplayRules
{
	// Обратный квадрат с жёстким нижним порогом. RateAtOneMeter в Зв/с.
	inline float ComputeDoseRate(float DistanceCm, float RateAtOneMeter, float MinDistanceCm, float MaxDistanceCm)
	{
		if (DistanceCm > MaxDistanceCm)
		{
			return 0.0f;
		}
		const float ClampedMeters = FMath::Max(DistanceCm, FMath::Max(MinDistanceCm, 1.0f)) / 100.0f;
		return RateAtOneMeter / FMath::Square(ClampedMeters);
	}

	// 0..1. Корень делает отклонение обратно пропорциональным расстоянию до очага.
	inline float DoseRateToNeedle(float DoseRate, float FullScaleRate)
	{
		return FullScaleRate > 0.0f ? FMath::Clamp(FMath::Sqrt(FMath::Max(DoseRate, 0.0f) / FullScaleRate), 0.0f, 1.0f) : 0.0f;
	}

	// 1 вплотную, 0 на границе радиуса.
	inline float CreatureToNeedle(float DistanceCm, float ReactionRadiusCm)
	{
		return ReactionRadiusCm > 0.0f ? FMath::Clamp(1.0f - DistanceCm / ReactionRadiusCm, 0.0f, 1.0f) : 0.0f;
	}

	// Яркость фонарика без мерцания (ТЗ-52).
	inline float FlashlightBrightness(float Charge, float LowCharge, float LowBrightness)
	{
		if (Charge <= 0.0f)
		{
			return 0.0f;
		}
		return Charge < LowCharge ? LowBrightness : 1.0f;
	}

	inline EDoseSymptom GetSymptom(float DoseSv)
	{
		if (DoseSv >= 4.0f)
		{
			return EDoseSymptom::Death;
		}
		if (DoseSv >= 2.0f)
		{
			return EDoseSymptom::Bleeding;
		}
		if (DoseSv >= 1.0f)
		{
			return EDoseSymptom::Cough;
		}
		return DoseSv >= 0.5f ? EDoseSymptom::WhiteDots : EDoseSymptom::None;
	}

	// Следующая доза, при которой снова откроется кровотечение: 2.0, 2.5, 3.0, 3.5...
	inline float NextBleedThreshold(float DoseSv)
	{
		float Threshold = 2.0f;
		while (Threshold <= DoseSv)
		{
			Threshold += 0.5f;
		}
		return Threshold;
	}
}
