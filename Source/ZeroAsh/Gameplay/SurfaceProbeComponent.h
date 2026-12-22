#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/ZeroCoreTypes.h"
#include "SurfaceProbeComponent.generated.h"

// Луч под ноги по каналу ZeroCollision::SurfaceProbe.
// Project Settings -> Physics: SurfaceType1 = Water_Deep, SurfaceType2 = Concrete_Dry.
UCLASS(ClassGroup = (ZeroAsh), meta = (BlueprintSpawnableComponent))
class ZEROASH_API USurfaceProbeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USurfaceProbeComponent();

	// Луч начинается ВЫШЕ центра капсулы: при приседании центр опускается под плоскость воды (0.45 м).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Noise", meta = (Units = "cm"))
	float StartOffsetCm = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Noise", meta = (Units = "cm"))
	float ProbeLengthCm = 250.0f;

	// Без попадания или без физического материала: Concrete_Dry.
	UFUNCTION(BlueprintCallable, Category = "ZeroAsh|Noise")
	ENoiseSurface ProbeSurface() const;

	// Тот же луч из произвольной точки, например из места падения болта.
	// OutPoint меняется, только если луч во что-то попал.
	static ENoiseSurface ProbeDown(const UWorld* World, const FVector& Start, float LengthCm, const AActor* IgnoredActor, FVector& OutPoint);
};
