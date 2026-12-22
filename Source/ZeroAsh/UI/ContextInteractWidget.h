#pragma once

#include "CoreMinimal.h"
#include "UI/ZeroTouchWidget.h"
#include "ContextInteractWidget.generated.h"

class UImage;
class UTextBlock;
class UTexture2D;

UENUM(BlueprintType)
enum class EActionButtonMode : uint8
{
	ContextPrompt,		// Видна, только когда игрок смотрит на предмет (ТЗ-56)
	AlwaysVisible,		// Динамо, фонарик, присед, бег
	OnlyInShelter		// Задержка дыхания (ТЗ-16)
};

// Кнопка действия: иконка и текст из ST_UI. Один класс для контекстной иконки и постоянных кнопок.
UCLASS()
class ZEROASH_API UContextInteractWidget : public UZeroTouchWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|UI")
	EActionButtonMode Mode = EActionButtonMode::ContextPrompt;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|UI")
	EZeroInputAction Action = EZeroInputAction::Interact;

	// Рука, глаз и шестерёнка.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|UI")
	TMap<EInteractIcon, TObjectPtr<UTexture2D>> Icons;

	// Для режимов, кроме ContextPrompt: ключ в ST_UI, например Action.Dynamo.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|UI", meta = (EditCondition = "Mode != EActionButtonMode::ContextPrompt"))
	FString StaticTextKey;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual ETouchRole GetTouchRole() const override { return ETouchRole::Action; }
	virtual void OnPointerPressed(IInputRouter& Router, int32 PointerIndex, const FVector2D& LocalPosition) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> IconImage = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LabelText = nullptr;

private:
	UFUNCTION()
	void HandlePromptChanged(const FInteractPrompt& Prompt);

	UFUNCTION()
	void HandleShelterChanged(bool bIsInShelter);

	void SetLabel(const FString& TextKey);
	void SetButtonVisible(bool bIsVisible);
};
