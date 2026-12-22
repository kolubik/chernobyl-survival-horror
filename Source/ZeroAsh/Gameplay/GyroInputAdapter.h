#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GyroInputAdapter.generated.h"

class APlayerController;

// Поворот телефона наводит луч фонарика (ТЗ-55). По умолчанию выключен.
// Крен зарезервирован под выглядывание (ТЗ-17, Alpha) и здесь намеренно не используется.
UCLASS(BlueprintType)
class ZEROASH_API UGyroInputAdapter : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Input")
	bool bGyroEnabled = false;

	// Градусы поворота камеры на единицу скорости вращения за секунду.
	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Input")
	float DegreesPerUnit = 40.0f;

	// Дрожание рук ниже порога не двигает камеру.
	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Input")
	float DeadZone = 0.02f;

	// Какие оси RotationRate дают поворот и наклон.
	// Порядок и знак осей зависят от платформы и ориентации экрана: СВЕРИТЬ на устройстве.
	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Input")
	FVector YawAxisWeights = FVector(0.0, 1.0, 0.0);

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Input")
	FVector PitchAxisWeights = FVector(1.0, 0.0, 0.0);

	// X: поворот, Y: наклон вверх, в градусах за кадр.
	FVector2D ReadLookDegrees(const APlayerController* PlayerController, float DeltaTime) const;
};
