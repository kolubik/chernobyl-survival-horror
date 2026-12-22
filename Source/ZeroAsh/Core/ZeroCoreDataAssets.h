#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "Core/ZeroCoreTypes.h"
#include "ZeroCoreDataAssets.generated.h"

// ---------------------------------------------------------------------------
// Пороги «Пустотника» (П-03, П-16). Используются в Alpha
// ---------------------------------------------------------------------------

USTRUCT(BlueprintType)
struct ZEROASH_API FGazeThresholds
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Gaze", meta = (ClampMin = "0.0", Units = "s"))
	float SafeGazeSeconds = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Gaze", meta = (ClampMin = "0.0", Units = "s"))
	float PenaltyGazeSeconds = 3.0f;

	// Взгляд краем экрана копится медленнее.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Gaze", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PeripheralGazeRate = 0.5f;

	// Осознанная разница: отворот на 0.7 с уже даёт скачок, но таймер взгляда сбрасывают только 1.5 с.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Gaze", meta = (ClampMin = "0.0", Units = "s"))
	float TeleportAfterUnseenSeconds = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Gaze", meta = (ClampMin = "0.0", Units = "s"))
	float GazeResetSeconds = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Gaze", meta = (ClampMin = "0.0", Units = "s"))
	float TeleportIntervalSeconds = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Gaze", meta = (ClampMin = "0.0", Units = "cm"))
	float TeleportMinCm = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Gaze", meta = (ClampMin = "0.0", Units = "cm"))
	float TeleportMaxCm = 1000.0f;

	// Ближе не телепортируется. На этой дистанции срабатывает штраф «вплотную».
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Gaze", meta = (ClampMin = "0.0", Units = "cm"))
	float CloseDistanceCm = 300.0f;

	// Отсчёт разрыва и телепортации начинаются только после первого обнаружения игроком.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Gaze", meta = (ClampMin = "0.0", Units = "cm"))
	float ContactBreakDistanceCm = 1200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Gaze", meta = (ClampMin = "0.0", Units = "s"))
	float ContactBreakSeconds = 4.0f;

	// Незамеченный «Пустотник» уходит сам.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Gaze", meta = (ClampMin = "0.0", Units = "s"))
	float UnnoticedLeaveSeconds = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Gaze", meta = (ClampMin = "0.0", Units = "cm"))
	float SpawnMinCm = 1800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Gaze", meta = (ClampMin = "0.0", Units = "cm"))
	float SpawnMaxCm = 2400.0f;

	// Откат после ухода и после штрафа.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Gaze", meta = (ClampMin = "0.0", Units = "s"))
	float ReappearCooldownSeconds = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Gaze", meta = (ClampMin = "0.0"))
	float PenaltyDoseSv = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Gaze", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	float PenaltyPsiPercent = 100.0f;
};

// ---------------------------------------------------------------------------
// Профиль твари. Значения по умолчанию: «Светляк»
// ---------------------------------------------------------------------------

UCLASS(BlueprintType)
class ZEROASH_API UCreatureProfile : public UDataAsset
{
	GENERATED_BODY()

public:
	UCreatureProfile()
	{
		AllowedStates = {
			ECreatureState::Patrol,
			ECreatureState::Investigate,
			ECreatureState::Hunt,
			ECreatureState::Stunned,
			ECreatureState::Retreat
		};
	}

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Creature")
	FGameplayTag CreatureTag;

	// --- Состояния ---

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|States")
	TArray<ECreatureState> AllowedStates;

	// Row Structure таблицы: FStateTransitionRow. Пусто: переходы «Светляка» из AI/FireflyTransitions.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|States")
	TObjectPtr<UDataTable> TransitionTable = nullptr;

	// InvestigateDurationDefault = 8 с, InvestigateDurationShelter = 6 с.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|States", meta = (ShowOnlyInnerProperties))
	FInvestigateTimings InvestigateTimings;

	// Охота без новых сигналов. «Эхо-Мать»: 6 с.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|States", meta = (ClampMin = "0.1", Units = "s"))
	float HuntLostSeconds = 8.0f;

	// Радиус проверки укрытия и дыхания.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|States", meta = (ClampMin = "0.0", Units = "cm"))
	float ShelterCheckRadiusCm = 300.0f;

	// --- Движение ---

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Movement", meta = (ClampMin = "0.0", Units = "cm/s"))
	float PatrolSpeed = 90.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Movement", meta = (ClampMin = "0.0", Units = "cm/s"))
	float InvestigateSpeed = 180.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Movement", meta = (ClampMin = "0.0", Units = "cm/s"))
	float HuntSpeed = 320.0f;

	// Поимка возможна только в Hunt.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Movement", meta = (ClampMin = "0.0", Units = "cm"))
	float CatchDistanceCm = 100.0f;

	// --- Слух ---

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Hearing")
	bool bReactsToNoise = true;

	// Глубина слышимости для мгновенной охоты. Динамо 18 м даёт Hunt до 10 м.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Hearing", meta = (ClampMin = "0.0", Units = "cm"))
	float HuntNoiseDepthCm = 800.0f;

	// Любой слышимый шум ближе этого расстояния, кроме болта, вызывает Hunt.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Hearing", meta = (ClampMin = "0.0", Units = "cm"))
	float HuntNoiseDistanceCm = 150.0f;

	// Повторный нетихий шум во время поиска. 0: правило выключено. «Эхо-Мать»: 600.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Hearing", meta = (ClampMin = "0.0", Units = "cm"))
	float RepeatNoiseHuntDistanceCm = 0.0f;

	// --- Свет. «Эхо-Мать» слепа: bReactsToLightBeam = false ---

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Light")
	bool bReactsToLightBeam = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Light", meta = (ClampMin = "0.0", Units = "cm"))
	float BeamPointBlankDistanceCm = 600.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Light", meta = (ClampMin = "0.0", Units = "cm"))
	float BeamFarDistanceCm = 1500.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Light", meta = (ClampMin = "0.0", ClampMax = "90.0", Units = "deg"))
	float BeamMaxAngleDegrees = 10.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Light", meta = (ClampMin = "0.0", Units = "s"))
	float BeamHoldSeconds = 0.3f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Light", meta = (ClampMin = "0.0", Units = "s"))
	float StunDurationSeconds = 1.5f;

	// Отсчёт от выхода из Stunned.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Light", meta = (ClampMin = "0.0", Units = "s"))
	float StunCooldownSeconds = 8.0f;

	// --- Рывок: фаза внутри Hunt, запускается ТОЛЬКО переходом Stunned -> Hunt ---

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Rush")
	bool bRushAfterStun = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Rush", meta = (ClampMin = "0.0", Units = "cm/s"))
	float RushSpeed = 700.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Rush", meta = (ClampMin = "0.0", Units = "cm"))
	float RushMaxDistanceCm = 800.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Rush", meta = (ClampMin = "0.0", Units = "s"))
	float RushRecoverySeconds = 2.0f;

	// --- Дозиметр ---

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Dosimeter", meta = (ClampMin = "0.0", Units = "cm"))
	float NeedleReactionRadiusCm = 1200.0f;

	// --- Взгляд: только «Пустотник», Alpha ---

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Gaze")
	bool bReactsToGaze = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Gaze", meta = (EditCondition = "bReactsToGaze"))
	FGazeThresholds GazeThresholds;

	// --- Правила. Чистые функции: одинаковый вход всегда даёт одинаковый ответ ---

	// Переход в то же состояние запрещён, поэтому Hunt -> Hunt не может перезапустить рывок.
	bool IsTransitionAllowed(ECreatureState FromState, ECreatureState ToState) const
	{
		return FromState != ToState && AllowedStates.Contains(ToState);
	}

	bool ShouldStartRush(ECreatureState FromState, ECreatureState ToState) const
	{
		return bRushAfterStun && FromState == ECreatureState::Stunned && ToState == ECreatureState::Hunt;
	}

	// DepthCm: результат FNoiseEvent::ComputeDepthCm, преграды уже учтены.
	//
	// Правило болта (ТЗ-18):
	//   Patrol, Stalk, Investigate, Retreat: отвлекает к месту удара, но не вызывает Hunt даже ближе 1.5 м.
	//   Hunt: игнорируется, бесконечные болты не должны сбивать погоню.
	//   Прямое попадание в тварь: Hunt, а если она уже охотится, то HuntRefresh.
	ECreatureTrigger ClassifyNoise(ECreatureState CurrentState, const FNoiseEvent& NoiseEvent, float DepthCm, float DistanceCm) const
	{
		if (!bReactsToNoise || CurrentState == ECreatureState::Stunned)
		{
			return ECreatureTrigger::None;
		}

		const bool bIsBolt = NoiseEvent.Action == ENoiseAction::BoltImpact;
		const bool bBoltHitCreature = bIsBolt && NoiseEvent.bDirectHit;
		if (DepthCm <= 0.0f && !bBoltHitCreature)
		{
			return ECreatureTrigger::None;
		}

		if (CurrentState == ECreatureState::Hunt)
		{
			return bIsBolt && !bBoltHitCreature ? ECreatureTrigger::None : ECreatureTrigger::HuntRefresh;
		}
		if (bBoltHitCreature)
		{
			return ECreatureTrigger::NoiseHunt;
		}

		const bool bIsSearching = CurrentState == ECreatureState::Investigate;
		if (!bIsBolt)
		{
			const bool bDeep = DepthCm >= HuntNoiseDepthCm;
			const bool bTouching = DistanceCm < HuntNoiseDistanceCm;
			const bool bRepeated = bIsSearching
				&& NoiseEvent.Loudness != ENoiseLoudness::Quiet
				&& DistanceCm < RepeatNoiseHuntDistanceCm;
			if (bDeep || bTouching || bRepeated)
			{
				return ECreatureTrigger::NoiseHunt;
			}
		}

		return bIsSearching ? ECreatureTrigger::SearchRefresh : ECreatureTrigger::NoiseHeard;
	}

	// Сенсор вызывает это, только если между фонариком и тварью нет преград.
	// В Hunt луч всегда лишь обновляет цель: ни нового ослепления, ни нового рывка.
	ECreatureTrigger ClassifyBeam(ECreatureState CurrentState, float DistanceCm, float AngleDegrees, float HeldSeconds, bool bStunOnCooldown) const
	{
		if (!bReactsToLightBeam
			|| CurrentState == ECreatureState::Stunned
			|| DistanceCm > BeamFarDistanceCm
			|| AngleDegrees > BeamMaxAngleDegrees)
		{
			return ECreatureTrigger::None;
		}
		if (CurrentState == ECreatureState::Hunt)
		{
			return ECreatureTrigger::HuntRefresh;
		}
		if (DistanceCm > BeamPointBlankDistanceCm)
		{
			return CurrentState == ECreatureState::Investigate
				? ECreatureTrigger::SearchRefresh
				: ECreatureTrigger::BeamFar;
		}
		if (HeldSeconds < BeamHoldSeconds)
		{
			return ECreatureTrigger::None;
		}
		return bStunOnCooldown ? ECreatureTrigger::BeamDuringCooldown : ECreatureTrigger::BeamPointBlank;
	}
};

// ---------------------------------------------------------------------------
// Общие настройки шума для NoiseEmissionSystem
// ---------------------------------------------------------------------------

UCLASS(BlueprintType)
class ZEROASH_API UNoiseProfileSet : public UDataAsset
{
	GENERATED_BODY()

public:
	// DT_NoiseProfiles. Row Structure таблицы: FNoiseProfileRow.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Noise")
	TObjectPtr<UDataTable> NoiseProfileTable = nullptr;

	// Пока игрок крутит динамо, шум повторяется с этим шагом.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Noise", meta = (ClampMin = "0.1", Units = "s"))
	float DynamoNoiseIntervalSeconds = 0.5f;
};
