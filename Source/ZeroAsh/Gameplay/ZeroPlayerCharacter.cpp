#include "Gameplay/ZeroPlayerCharacter.h"

#include "Camera/CameraComponent.h"
#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/HitResult.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Core/ZeroCoreDataAssets.h"
#include "Core/ZeroCoreHub.h"
#include "Gameplay/BreathComponent.h"
#include "Gameplay/DosimeterComponent.h"
#include "Gameplay/FlashlightComponent.h"
#include "Gameplay/InputManagerSubsystem.h"
#include "Gameplay/NoiseEmissionSubsystem.h"
#include "Gameplay/PlayerConditionComponent.h"
#include "Gameplay/SaveLoadSubsystem.h"
#include "Gameplay/ShelterComponent.h"
#include "Gameplay/SurfaceProbeComponent.h"

namespace
{
	constexpr float RefreshIntervalSeconds = 0.1f;
	constexpr float BoltRangeCm = 1200.0f;
	constexpr float MaxLookPitchDegrees = 80.0f;

	UInputManagerSubsystem* GetInputManager(const APawn* Pawn)
	{
		const APlayerController* PlayerController = Cast<APlayerController>(Pawn->GetController());
		const ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
		return LocalPlayer ? LocalPlayer->GetSubsystem<UInputManagerSubsystem>() : nullptr;
	}
}

AZeroPlayerCharacter::AZeroPlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	WaterSpeeds.Crouch = 60.0f;
	WaterSpeeds.Walk = 120.0f;
	WaterSpeeds.Run = 220.0f;

	GetCapsuleComponent()->SetCollisionResponseToChannel(ZeroCollision::SurfaceProbe, ECR_Ignore);
	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.0, 0.0, 64.0));
	Camera->bUsePawnControlRotation = true;

	// Единственный динамический источник света с тенью в кадре.
	FlashlightBeam = CreateDefaultSubobject<USpotLightComponent>(TEXT("FlashlightBeam"));
	FlashlightBeam->SetupAttachment(Camera);
	FlashlightBeam->SetMobility(EComponentMobility::Movable);
	FlashlightBeam->SetInnerConeAngle(10.0f);
	FlashlightBeam->SetOuterConeAngle(22.0f);
	FlashlightBeam->SetAttenuationRadius(1500.0f);

	Flashlight = CreateDefaultSubobject<UFlashlightComponent>(TEXT("Flashlight"));
	Dosimeter = CreateDefaultSubobject<UDosimeterComponent>(TEXT("Dosimeter"));
	SurfaceProbe = CreateDefaultSubobject<USurfaceProbeComponent>(TEXT("SurfaceProbe"));
	Breath = CreateDefaultSubobject<UBreathComponent>(TEXT("Breath"));
	Shelter = CreateDefaultSubobject<UShelterComponent>(TEXT("Shelter"));
	Condition = CreateDefaultSubobject<UPlayerConditionComponent>(TEXT("Condition"));
}

void AZeroPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	Shelter->OnShelterChanged.AddDynamic(this, &AZeroPlayerCharacter::HandleShelterChanged);
	USaveLoadSubsystem::RegisterSaveable(this);
	if (UNoiseEmissionSubsystem* Noise = GetWorld()->GetSubsystem<UNoiseEmissionSubsystem>())
	{
		Noise->SetProfileSet(NoiseProfiles);
	}
}

void AZeroPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (UInputManagerSubsystem* InputManager = GetInputManager(this))
	{
		InputManager->SetupInput(InputConfig, Cast<UEnhancedInputComponent>(PlayerInputComponent));
		InputManager->OnInputActionChanged.AddUniqueDynamic(this, &AZeroPlayerCharacter::HandleInputAction);
	}
}

void AZeroPlayerCharacter::HandleInputAction(EZeroInputAction Action, EZeroInputPhase Phase, const FVector2D& Value)
{
	const bool bStarted = Phase == EZeroInputPhase::Started;
	const bool bEnded = Phase == EZeroInputPhase::Ended;
	switch (Action)
	{
	case EZeroInputAction::Move:
		// Started приходит в одном кадре с Ongoing, поэтому движение читаем только из Ongoing.
		if (Phase == EZeroInputPhase::Ongoing && !Shelter->IsInShelter())
		{
			AddMovementInput(GetActorForwardVector(), static_cast<float>(Value.Y));
			AddMovementInput(GetActorRightVector(), static_cast<float>(Value.X));
		}
		break;
	case EZeroInputAction::Look:
		if (Phase == EZeroInputPhase::Ongoing)
		{
			ApplyLook(Value);
		}
		break;
	case EZeroInputAction::Crouch:
		if (bStarted && !Shelter->IsInShelter())
		{
			if (bIsCrouched)
			{
				UnCrouch();
			}
			else
			{
				Crouch();
			}
		}
		break;
	case EZeroInputAction::Run:
		bWantsToRun = !bEnded;
		break;
	case EZeroInputAction::HoldBreath:
		if (bStarted)
		{
			Breath->StartHolding();
		}
		else if (bEnded)
		{
			Breath->StopHolding();
		}
		break;
	case EZeroInputAction::Flashlight:
		if (bStarted)
		{
			Flashlight->ToggleSwitch();
		}
		break;
	case EZeroInputAction::Dynamo:
		if (bStarted)
		{
			Flashlight->StartDynamo();
		}
		else if (bEnded)
		{
			Flashlight->StopDynamo();
		}
		break;
	case EZeroInputAction::Interact:
		if (bStarted)
		{
			Interact();
		}
		break;
	}
}

void AZeroPlayerCharacter::ApplyLook(const FVector2D& Degrees)
{
	// Напрямую, а не через AddControllerYawInput: тот умножает ввод на настройки проекта.
	if (AController* OwningController = GetController())
	{
		FRotator Rotation = OwningController->GetControlRotation();
		Rotation.Yaw += Degrees.X;
		Rotation.Pitch = FMath::Clamp(
			static_cast<float>(FRotator::NormalizeAxis(Rotation.Pitch) + Degrees.Y),
			-MaxLookPitchDegrees, MaxLookPitchDegrees);
		OwningController->SetControlRotation(Rotation);
	}
}

void AZeroPlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	RefreshCountdown -= DeltaTime;
	if (RefreshCountdown <= 0.0f)
	{
		RefreshCountdown = RefreshIntervalSeconds;
		RefreshSurroundings();
	}

	if (bStepsByDistance && GetCharacterMovement()->IsMovingOnGround())
	{
		DistanceSinceStep += static_cast<float>(GetVelocity().Size2D()) * DeltaTime;
		if (DistanceSinceStep >= StrideCm)
		{
			DistanceSinceStep = 0.0f;
			EmitFootstep();
		}
	}
}

void AZeroPlayerCharacter::RefreshSurroundings()
{
	const FZeroMoveSpeeds& Speeds = SurfaceProbe->ProbeSurface() == ENoiseSurface::WaterDeep ? WaterSpeeds : DrySpeeds;
	GetCharacterMovement()->MaxWalkSpeed = bWantsToRun ? Speeds.Run : Speeds.Walk;
	GetCharacterMovement()->MaxWalkSpeedCrouched = Speeds.Crouch;

	if (UInputManagerSubsystem* InputManager = GetInputManager(this))
	{
		FInteractPrompt Prompt;
		if (Shelter->IsInShelter())
		{
			Prompt.Icon = EInteractIcon::Hand;
			Prompt.TextKey = TEXT("Interact.Shelter.Exit");
		}
		else if (const IInteractable* Interactable = ZeroCore::FindInterface<IInteractable>(FindInteractable()))
		{
			Prompt = Interactable->GetInteractPrompt();
		}
		InputManager->SetInteractPrompt(Prompt);
	}
}

AActor* AZeroPlayerCharacter::FindInteractable() const
{
	FVector ViewLocation;
	FRotator ViewRotation;
	GetActorEyesViewPoint(ViewLocation, ViewRotation);
	const FCollisionQueryParams Params(TEXT("ZeroInteract"), false, this);
	FHitResult Hit;
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, ViewLocation, ViewLocation + ViewRotation.Vector() * InteractDistanceCm, ECC_Visibility, Params);
	return bHit ? Hit.GetActor() : nullptr;
}

void AZeroPlayerCharacter::Interact()
{
	if (Shelter->IsInShelter())
	{
		Shelter->ExitShelter();
	}
	else if (IInteractable* Interactable = ZeroCore::FindInterface<IInteractable>(FindInteractable()))
	{
		Interactable->Interact(this);
	}
}

void AZeroPlayerCharacter::HandleShelterChanged(bool bIsInShelter)
{
	if (bIsInShelter)
	{
		LocationBeforeShelter = GetActorLocation();
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->DisableMovement();
		SetActorLocation(Shelter->GetShelterLocation());
	}
	else
	{
		SetActorLocation(LocationBeforeShelter);
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
}

void AZeroPlayerCharacter::EmitFootstep()
{
	UNoiseEmissionSubsystem* Noise = GetWorld()->GetSubsystem<UNoiseEmissionSubsystem>();
	if (!Noise || Shelter->IsInShelter())
	{
		return;
	}
	const ENoiseAction Action = bIsCrouched ? ENoiseAction::StepCrouch : (bWantsToRun ? ENoiseAction::StepRun : ENoiseAction::StepWalk);
	Noise->EmitNoise(Action, SurfaceProbe->ProbeSurface(), GetActorLocation(), this, FGameplayTag());
}

void AZeroPlayerCharacter::ZeroBolt()
{
	UNoiseEmissionSubsystem* Noise = GetWorld()->GetSubsystem<UNoiseEmissionSubsystem>();
	if (!Noise)
	{
		return;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	GetActorEyesViewPoint(ViewLocation, ViewRotation);
	const FVector Direction = ViewRotation.Vector();
	FVector Impact = ViewLocation + Direction * BoltRangeCm;
	const FCollisionQueryParams Params(TEXT("ZeroBolt"), false, this);
	FHitResult Hit;
	AActor* HitActor = nullptr;
	if (GetWorld()->LineTraceSingleByChannel(Hit, ViewLocation, Impact, ECC_Visibility, Params))
	{
		// Отступаем от стены, чтобы луч вниз не начался внутри неё.
		Impact = Hit.ImpactPoint - Direction * 10.0;
		HitActor = Cast<APawn>(Hit.GetActor());
	}

	FVector Landing = Impact;
	const ENoiseSurface Surface = USurfaceProbeComponent::ProbeDown(GetWorld(), Impact, 1000.0f, this, Landing);
	Noise->EmitNoise(ENoiseAction::BoltImpact, Surface, HitActor ? Impact : Landing, this, FGameplayTag(), HitActor);
}

FName AZeroPlayerCharacter::GetSaveId() const
{
	return FName(TEXT("Player"));
}

void AZeroPlayerCharacter::CaptureState(FSaveSnapshot& OutSnapshot) const
{
	// Из укрытия сохраняем точку перед ним, иначе загрузка оставит игрока внутри шкафа.
	OutSnapshot.PlayerTransform = GetActorTransform();
	if (Shelter->IsInShelter())
	{
		OutSnapshot.PlayerTransform.SetLocation(LocationBeforeShelter);
	}
}

void AZeroPlayerCharacter::ApplyState(const FSaveSnapshot& Snapshot)
{
	Shelter->ExitShelter();
	SetActorTransform(Snapshot.PlayerTransform);
}
