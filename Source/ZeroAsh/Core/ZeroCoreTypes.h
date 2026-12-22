#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/EngineTypes.h"
#include "GameplayTagContainer.h"
#include "ZeroCoreTypes.generated.h"

class AActor;

// Единицы: расстояния в сантиметрах (суффикс Cm), время в секундах, доза в зивертах.

// ---------------------------------------------------------------------------
// Коллизии
// ---------------------------------------------------------------------------

namespace ZeroCollision
{
	// Project Settings -> Collision -> New Trace Channel:
	//   Name = SurfaceProbe, Default Response = Block.
	// Block выбран намеренно: при Ignore обычный пол с профилем BlockAll пропускал бы луч.
	//
	// ОБЯЗАТЕЛЬНО, иначе луч остановится раньше пола или воды:
	//   Плоскость Water_Deep: Collision Enabled = Query Only, SurfaceProbe = Block,
	//                         Pawn и Visibility = Ignore (или Overlap).
	//   Сухой пол:            профиль BlockAll, отдельная настройка не нужна.
	//   Капсула персонажа, ВСЕ триггерные объёмы и невидимые блокираторы: SurfaceProbe = Ignore.
	// Луч под ноги встречает воду раньше пола, а капсула проходит сквозь воду.
	//
	// ECC_GameTraceChannel1 верен, только если SurfaceProbe создан первым из каналов проекта.
	// Сверить с Config/DefaultEngine.ini: Channel=ECC_GameTraceChannel1, Name="SurfaceProbe".
	inline constexpr ECollisionChannel SurfaceProbe = ECC_GameTraceChannel1;
}

// ---------------------------------------------------------------------------
// Перечисления
// ---------------------------------------------------------------------------

// Поверхности шума. Соответствие Physical Surface -> ENoiseSurface задаёт USurfaceProbeComponent.
UENUM(BlueprintType)
enum class ENoiseSurface : uint8
{
	ConcreteDry	UMETA(DisplayName = "Concrete_Dry"),
	WaterDeep	UMETA(DisplayName = "Water_Deep")
};

UENUM(BlueprintType)
enum class ENoiseAction : uint8
{
	StepCrouch,
	StepWalk,
	StepRun,
	Dynamo,
	BoltImpact
};

UENUM(BlueprintType)
enum class ENoiseLoudness : uint8
{
	Quiet,	// Присед: во время поиска только уточняет точку
	Normal,	// Шаг, болт
	Loud	// Бег, динамо
};

UENUM(BlueprintType)
enum class ECreatureState : uint8
{
	Patrol,
	Investigate,
	Hunt,
	Stalk,
	Stunned,
	Retreat
};

UENUM(BlueprintType)
enum class ECreatureStimulusType : uint8
{
	Noise,
	LightBeam,
	Gaze
};

// Причина перехода. Числовые пороги лежат в UCreatureProfile, таблица переходов хранит только связи.
UENUM(BlueprintType)
enum class ECreatureTrigger : uint8
{
	None,

	// Шум
	NoiseHeard,			// Обычный шум: Investigate
	NoiseHunt,			// Глубокий, вплотную, повторный или прямое попадание болтом: Hunt

	// Луч
	BeamFar,			// Луч издалека: Investigate
	BeamPointBlank,		// Луч в упор: Stunned
	BeamDuringCooldown,	// Луч в упор во время отката ослепления: Hunt БЕЗ рывка

	// Обновления без смены состояния, строк в таблице переходов для них нет
	SearchRefresh,		// Новая точка поиска, таймер поиска заново
	HuntRefresh,		// Новая цель и таймер охоты, рывок НЕ перезапускается

	// Таймеры и события
	StunFinished,
	SearchFinished,
	HuntLost,
	RetreatFinished,
	ForcedInhale,		// Дыхание кончилось, тварь ближе 3 м

	// Alpha
	AmbushReached,		// «Эхо-Мать» дошла до точки засады
	AppearanceReady,	// «Пустотник» может появиться
	GazePenalty,		// Слишком долгий взгляд или вплотную к «Пустотнику»
	ContactBroken		// Преграда между игроком и «Пустотником» держится достаточно долго
};

// Роль пальца закрепляется за PointerIndex до его отпускания.
UENUM(BlueprintType)
enum class ETouchRole : uint8
{
	None,
	Move,
	Look,
	Action
};

UENUM(BlueprintType)
enum class EZeroInputAction : uint8
{
	Move,
	Look,
	Crouch,
	Run,
	HoldBreath,
	Flashlight,
	Dynamo,
	Interact
};

UENUM(BlueprintType)
enum class EZeroInputPhase : uint8
{
	Started,
	Ongoing,
	Ended
};

// Контекстные иконки (ТЗ-56).
UENUM(BlueprintType)
enum class EInteractIcon : uint8
{
	None,
	Hand,
	Eye,
	Gear
};

// Симптомы накопленной дозы (ТЗ-19) по возрастанию.
UENUM(BlueprintType)
enum class EDoseSymptom : uint8
{
	None,
	WhiteDots,
	Cough,
	Bleeding,
	Death
};

UENUM(BlueprintType)
enum class EPlayerLossReason : uint8
{
	CaughtByCreature,
	RadiationDose,
	BloodLoss
};

// ---------------------------------------------------------------------------
// Тексты
// ---------------------------------------------------------------------------

// Id таблицы строк, созданной как ассет, равен её пути. Папка /Game/Localization
// должна быть в Directories to Always Cook, иначе тексты не попадут в сборку.
namespace ZeroStringTables
{
	inline const TCHAR* const UI = TEXT("/Game/Localization/ST_UI.ST_UI");
	inline const TCHAR* const Items = TEXT("/Game/Localization/ST_Items.ST_Items");
	inline const TCHAR* const Subtitles = TEXT("/Game/Localization/ST_Subtitles.ST_Subtitles");
}

// Подсказка взаимодействия. Готового текста здесь нет, только ключ в ST_UI.
USTRUCT(BlueprintType)
struct ZEROASH_API FInteractPrompt
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ZeroAsh|UI")
	EInteractIcon Icon = EInteractIcon::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ZeroAsh|UI")
	FString TextKey;

	bool IsSameAs(const FInteractPrompt& Other) const
	{
		return Icon == Other.Icon && TextKey == Other.TextKey;
	}
};

// ---------------------------------------------------------------------------
// Мультитач
// ---------------------------------------------------------------------------

USTRUCT(BlueprintType)
struct ZEROASH_API FTouchPointerBinding
{
	GENERATED_BODY()

	// FPointerEvent::GetPointerIndex(), приведённый к int32.
	UPROPERTY(BlueprintReadOnly, Category = "ZeroAsh|Input")
	int32 PointerIndex = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, Category = "ZeroAsh|Input")
	ETouchRole Role = ETouchRole::None;

	UPROPERTY(BlueprintReadOnly, Category = "ZeroAsh|Input")
	FVector2D StartPosition = FVector2D::ZeroVector;
};

// Единственное место, где палец получает роль.
// Move и Look занимает только один палец, Action могут держать несколько (динамо и присед).
USTRUCT(BlueprintType)
struct ZEROASH_API FTouchPointerMap
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "ZeroAsh|Input")
	TArray<FTouchPointerBinding> Bindings;

	ETouchRole FindRole(int32 PointerIndex) const
	{
		for (const FTouchPointerBinding& Binding : Bindings)
		{
			if (Binding.PointerIndex == PointerIndex)
			{
				return Binding.Role;
			}
		}
		return ETouchRole::None;
	}

	// false: палец уже занят или роль Move/Look держит другой палец.
	bool TryBind(int32 PointerIndex, ETouchRole Role, const FVector2D& StartPosition)
	{
		if (PointerIndex < 0 || Role == ETouchRole::None)
		{
			return false;
		}
		for (const FTouchPointerBinding& Binding : Bindings)
		{
			if (Binding.PointerIndex == PointerIndex)
			{
				return false;
			}
			if (Role != ETouchRole::Action && Binding.Role == Role)
			{
				return false;
			}
		}

		FTouchPointerBinding NewBinding;
		NewBinding.PointerIndex = PointerIndex;
		NewBinding.Role = Role;
		NewBinding.StartPosition = StartPosition;
		Bindings.Add(NewBinding);
		return true;
	}

	bool Release(int32 PointerIndex)
	{
		return Bindings.RemoveAll([PointerIndex](const FTouchPointerBinding& Binding)
		{
			return Binding.PointerIndex == PointerIndex;
		}) > 0;
	}

	// Вызывать при потере фокуса: Android может не прислать отпускание пальцев.
	void ReleaseAll()
	{
		Bindings.Reset();
	}
};

// ---------------------------------------------------------------------------
// Шум
// ---------------------------------------------------------------------------

// Строка DT_NoiseProfiles: действие и поверхность -> радиус и громкость.
USTRUCT(BlueprintType)
struct ZEROASH_API FNoiseProfileRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Noise")
	ENoiseAction Action = ENoiseAction::StepWalk;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Noise")
	ENoiseSurface Surface = ENoiseSurface::ConcreteDry;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Noise", meta = (ClampMin = "0.0", Units = "cm"))
	float RadiusCm = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Noise")
	ENoiseLoudness Loudness = ENoiseLoudness::Normal;
};

USTRUCT(BlueprintType)
struct ZEROASH_API FNoiseEvent
{
	GENERATED_BODY()

	// Кто шумит. На правила не влияет, нужен для отладки и звука.
	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Noise")
	FGameplayTag SourceTag;

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Noise")
	ENoiseAction Action = ENoiseAction::StepWalk;

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Noise")
	ENoiseSurface Surface = ENoiseSurface::ConcreteDry;

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Noise")
	ENoiseLoudness Loudness = ENoiseLoudness::Normal;

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Noise")
	FVector Location = FVector::ZeroVector;

	// Радиус из таблицы, ДО учёта преград.
	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Noise", meta = (Units = "cm"))
	float RadiusCm = 0.0f;

	// Болт попал прямо в тварь.
	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Noise")
	bool bDirectHit = false;

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Noise")
	double TimeSeconds = 0.0;

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Noise")
	TWeakObjectPtr<AActor> Instigator;

	// Глубина слышимости: (радиус * преграды) - расстояние. Больше нуля: шум слышен.
	// Порядок обязателен: сначала луч от источника к слушателю собирает INoiseBarrier,
	// затем считается глубина. Поэтому у BarrierMultiplier нет значения по умолчанию.
	float ComputeDepthCm(const FVector& ListenerLocation, float BarrierMultiplier) const
	{
		const float DistanceCm = static_cast<float>(FVector::Dist(Location, ListenerLocation));
		return RadiusCm * BarrierMultiplier - DistanceCm;
	}
};

// ---------------------------------------------------------------------------
// Свет
// ---------------------------------------------------------------------------

USTRUCT(BlueprintType)
struct ZEROASH_API FBeamSample
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Light")
	FVector Origin = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Light")
	FVector Direction = FVector::ForwardVector;

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Light", meta = (Units = "deg"))
	float HalfAngleDegrees = 20.0f;

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Light", meta = (Units = "cm"))
	float RangeCm = 1500.0f;

	// 0..1, учитывает заряд и мерцание.
	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Light")
	float Intensity = 1.0f;

	// Угол между осью луча и направлением на точку.
	float GetAngleToPointDegrees(const FVector& Point) const
	{
		const FVector ToPoint = (Point - Origin).GetSafeNormal();
		const double CosAngle = FVector::DotProduct(Direction.GetSafeNormal(), ToPoint);
		return static_cast<float>(FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(CosAngle, -1.0, 1.0))));
	}
};

USTRUCT(BlueprintType)
struct ZEROASH_API FFlashlightState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Light")
	bool bIsOn = false;

	// 0..1. Пролог начинается с 40%.
	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Light")
	float Charge = 0.4f;

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Light")
	bool bIsCrankingDynamo = false;

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Light")
	bool bIsFlickering = false;
};

// ---------------------------------------------------------------------------
// Твари
// ---------------------------------------------------------------------------

USTRUCT(BlueprintType)
struct ZEROASH_API FCreatureStimulus
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|AI")
	ECreatureStimulusType Type = ECreatureStimulusType::Noise;

	// Что произошло, уже по порогам UCreatureProfile.
	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|AI")
	ECreatureTrigger Trigger = ECreatureTrigger::None;

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|AI")
	FVector Location = FVector::ZeroVector;

	// Noise: глубина в см. LightBeam: яркость 0..1. Gaze: секунды взгляда.
	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|AI")
	float Strength = 0.0f;

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|AI")
	double TimeSeconds = 0.0;
};

// Строка таблицы переходов. Переходов из состояния в него же быть не должно.
USTRUCT(BlueprintType)
struct ZEROASH_API FStateTransitionRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|AI")
	ECreatureState FromState = ECreatureState::Patrol;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|AI")
	ECreatureState ToState = ECreatureState::Investigate;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|AI")
	ECreatureTrigger Trigger = ECreatureTrigger::NoiseHeard;

	// Минимальная FCreatureStimulus::Strength. 0: не проверять.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|AI", meta = (ClampMin = "0.0"))
	float Threshold = 0.0f;

	// Больше значит важнее: луч в упор 30, шум для охоты 20, обычный шум 10.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|AI")
	int32 Priority = 0;
};

// Два РАЗНЫХ таймера поиска. Не объединять: на 8 с построены окна перехода О2-О3 в З2.
USTRUCT(BlueprintType)
struct ZEROASH_API FInvestigateTimings
{
	GENERATED_BODY()

	// Обычный поиск, в том числе после броска болта.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|AI", meta = (ClampMin = "0.1", Units = "s"))
	float InvestigateDurationDefault = 8.0f;

	// Тварь проверяет занятое игроком укрытие: запаса дыхания 12 с должно хватить с учётом подхода.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|AI", meta = (ClampMin = "0.1", Units = "s"))
	float InvestigateDurationShelter = 6.0f;

	float GetDuration(bool bCheckingShelter) const
	{
		return bCheckingShelter ? InvestigateDurationShelter : InvestigateDurationDefault;
	}
};

// ---------------------------------------------------------------------------
// Радиация и состояние игрока
// ---------------------------------------------------------------------------

// Два раздельных канала: дозу даёт только излучение, стрелка реагирует ещё и на тварь.
USTRUCT(BlueprintType)
struct ZEROASH_API FRadiationSample
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Radiation")
	float DoseRateSvPerSecond = 0.0f;

	// 0..1. Только для стрелки и треска, в дозу не идёт.
	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Radiation")
	float CreatureNeedleContribution = 0.0f;

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Radiation")
	bool bInContaminatedAir = false;
};

USTRUCT(BlueprintType)
struct ZEROASH_API FPlayerConditionState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Player")
	float DoseSv = 0.0f;

	// Скрытый запас, полоски на экране нет.
	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Player")
	float Health = 100.0f;

	// 0..100.
	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Player")
	float PsiPercent = 0.0f;

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Player")
	bool bIsBleeding = false;

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Player", meta = (Units = "s"))
	float FilterSecondsRemaining = 180.0f;
};

// ---------------------------------------------------------------------------
// Сохранение
// ---------------------------------------------------------------------------

// Содержимое по ТЗ-61 и П-18. В Vertical Slice снимок живёт только в памяти: запись на диск отключена.
// Запись в JSON с шифрованием: Alpha.
USTRUCT(BlueprintType)
struct ZEROASH_API FSaveSnapshot
{
	GENERATED_BODY()

	// Увеличивать при изменении состава полей после того, как в Alpha появится запись на диск.
	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Save")
	int32 SaveVersion = 1;

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Save")
	FName LevelName = NAME_None;

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Save")
	FTransform PlayerTransform = FTransform::Identity;

	// Предмет -> количество.
	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Save")
	TMap<FName, int32> Inventory;

	// Дверь -> открыта.
	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Save")
	TMap<FName, bool> DoorStates;

	// Предмет -> заряд 0..1.
	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Save")
	TMap<FName, float> ItemCharges;

	// --- Состояние игрока (П-18): без него загрузка лечила бы игрока ---

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Save")
	float DoseSv = 0.0f;

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Save")
	float HealthHp = 100.0f;

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Save")
	float PsiPercent = 0.0f;

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Save", meta = (Units = "s"))
	float FilterSecondsRemaining = 180.0f;

	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|Save")
	bool bIsBleeding = false;
};
