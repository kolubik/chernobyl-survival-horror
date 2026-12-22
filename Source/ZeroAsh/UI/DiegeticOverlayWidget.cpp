#include "UI/DiegeticOverlayWidget.h"

#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Core/ZeroCoreHub.h"
#include "Core/ZeroOverlayRules.h"

void UDiegeticOverlayWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	// Оверлей закрывает весь экран и не должен перехватывать касания.
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UDiegeticOverlayWidget::NativeConstruct()
{
	Super::NativeConstruct();
	HandleBreathChanged(1.0f, false);
	if (UZeroCoreHub* Hub = UZeroCoreHub::Get(this))
	{
		Hub->OnPlayerConditionChanged.AddUniqueDynamic(this, &UDiegeticOverlayWidget::HandleConditionChanged);
		Hub->OnBreathChanged.AddUniqueDynamic(this, &UDiegeticOverlayWidget::HandleBreathChanged);
		HandleConditionChanged(Hub->GetPlayerCondition());
	}
}

void UDiegeticOverlayWidget::NativeDestruct()
{
	if (UZeroCoreHub* Hub = UZeroCoreHub::Get(this))
	{
		Hub->OnPlayerConditionChanged.RemoveDynamic(this, &UDiegeticOverlayWidget::HandleConditionChanged);
		Hub->OnBreathChanged.RemoveDynamic(this, &UDiegeticOverlayWidget::HandleBreathChanged);
	}
	Super::NativeDestruct();
}

void UDiegeticOverlayWidget::HandleConditionChanged(const FPlayerConditionState& Condition)
{
	UMaterialInstanceDynamic* Material = OverlayImage ? OverlayImage->GetDynamicMaterial() : nullptr;
	if (!Material)
	{
		return;
	}
	const FZeroOverlayVisuals Visuals = ZeroOverlayRules::FromCondition(Condition);
	Material->SetScalarParameterValue(TEXT("FilmGrain"), Visuals.FilmGrain);
	Material->SetScalarParameterValue(TEXT("Vignette"), Visuals.Vignette);
	Material->SetScalarParameterValue(TEXT("WhiteDots"), Visuals.WhiteDots);
	Material->SetScalarParameterValue(TEXT("Redness"), Visuals.Redness);
	Material->SetScalarParameterValue(TEXT("GlassDrops"), Visuals.GlassDrops);
}

void UDiegeticOverlayWidget::HandleBreathChanged(float NormalizedReserve, bool bIsHolding)
{
	if (BreathBar)
	{
		BreathBar->SetPercent(NormalizedReserve);
		BreathBar->SetVisibility(bIsHolding ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}
