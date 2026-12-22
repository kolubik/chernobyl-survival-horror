#include "UI/ContextInteractWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Core/ZeroCoreHub.h"
#include "Core/ZeroCoreInterfaces.h"

void UContextInteractWidget::NativeConstruct()
{
	Super::NativeConstruct();
	UZeroCoreHub* Hub = GetHub();
	if (!Hub)
	{
		return;
	}

	switch (Mode)
	{
	case EActionButtonMode::ContextPrompt:
		Hub->OnInteractPromptChanged.AddUniqueDynamic(this, &UContextInteractWidget::HandlePromptChanged);
		HandlePromptChanged(Hub->GetInteractPrompt());
		break;
	case EActionButtonMode::OnlyInShelter:
		Hub->OnPlayerShelterChanged.AddUniqueDynamic(this, &UContextInteractWidget::HandleShelterChanged);
		SetLabel(StaticTextKey);
		HandleShelterChanged(Hub->IsPlayerInShelter());
		break;
	case EActionButtonMode::AlwaysVisible:
		SetLabel(StaticTextKey);
		break;
	}
}

void UContextInteractWidget::NativeDestruct()
{
	if (UZeroCoreHub* Hub = GetHub())
	{
		Hub->OnInteractPromptChanged.RemoveDynamic(this, &UContextInteractWidget::HandlePromptChanged);
		Hub->OnPlayerShelterChanged.RemoveDynamic(this, &UContextInteractWidget::HandleShelterChanged);
	}
	Super::NativeDestruct();
}

void UContextInteractWidget::OnPointerPressed(IInputRouter& Router, int32 PointerIndex, const FVector2D& LocalPosition)
{
	Router.PressAction(PointerIndex, Action);
}

void UContextInteractWidget::HandlePromptChanged(const FInteractPrompt& Prompt)
{
	SetButtonVisible(Prompt.Icon != EInteractIcon::None);
	if (Prompt.Icon == EInteractIcon::None)
	{
		return;
	}
	const TObjectPtr<UTexture2D>* Texture = Icons.Find(Prompt.Icon);
	if (IconImage && Texture)
	{
		IconImage->SetBrushFromTexture(*Texture);
	}
	SetLabel(Prompt.TextKey);
}

void UContextInteractWidget::HandleShelterChanged(bool bIsInShelter)
{
	SetButtonVisible(bIsInShelter);
}

void UContextInteractWidget::SetLabel(const FString& TextKey)
{
	if (LabelText)
	{
		LabelText->SetText(TextKey.IsEmpty() ? FText::GetEmpty() : FText::FromStringTable(FName(ZeroStringTables::UI), TextKey));
	}
}

void UContextInteractWidget::SetButtonVisible(bool bIsVisible)
{
	if (!bIsVisible)
	{
		// Скрытый виджет не получит отпускания пальца.
		ReleaseActivePointer();
	}
	SetVisibility(bIsVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}
