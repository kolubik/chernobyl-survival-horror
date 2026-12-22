#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/ZeroCoreTypes.h"
#include "DiegeticOverlayWidget.generated.h"

class UImage;
class UProgressBar;

// Оверлей поверх сцены (ТЗ-19, ТЗ-37, ТЗ-53): один материал в домене User Interface.
// SceneTexture он не читает, поэтому не заставляет GPU выгружать кадр из тайловой памяти.
UCLASS()
class ZEROASH_API UDiegeticOverlayWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// Scalar Parameters материала: FilmGrain, Vignette, WhiteDots, Redness, GlassDrops.
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> OverlayImage = nullptr;

	// Единственная полоска на экране, видна только при задержке дыхания (К-05).
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> BreathBar = nullptr;

private:
	UFUNCTION()
	void HandleConditionChanged(const FPlayerConditionState& Condition);

	UFUNCTION()
	void HandleBreathChanged(float NormalizedReserve, bool bIsHolding);
};
