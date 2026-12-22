#include "AI/FireflyCharacter.h"

#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AI/AIListenerComponent.h"
#include "AI/AIStateMachineComponent.h"
#include "AI/BeamSensorComponent.h"
#include "AI/NavMeshLocomotionComponent.h"
#include "Core/ZeroCoreDataAssets.h"
#include "Core/ZeroCoreHub.h"

AFireflyCharacter::AFireflyCharacter()
{
	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;

	// Рывку 7 м/с нужен быстрый разгон, иначе на 8 м он не успеет начаться.
	GetCharacterMovement()->MaxAcceleration = 6000.0f;

	GetCapsuleComponent()->SetCollisionResponseToChannel(ZeroCollision::SurfaceProbe, ECR_Ignore);
	// Профиль Pawn пропускает Visibility, а прямое попадание болтом должно находить тварь.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	StateMachine = CreateDefaultSubobject<UAIStateMachineComponent>(TEXT("StateMachine"));
	Listener = CreateDefaultSubobject<UAIListenerComponent>(TEXT("Listener"));
	BeamSensor = CreateDefaultSubobject<UBeamSensorComponent>(TEXT("BeamSensor"));
	Locomotion = CreateDefaultSubobject<UNavMeshLocomotionComponent>(TEXT("Locomotion"));
}

void AFireflyCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	TArray<FVector> Points;
	for (const TObjectPtr<AActor>& Point : PatrolPoints)
	{
		if (Point)
		{
			Points.Add(Point->GetActorLocation());
		}
	}
	StateMachine->SetPatrolPoints(Points);
}

void AFireflyCharacter::BeginPlay()
{
	Super::BeginPlay();
	Locomotion->RushRecoverySeconds = StateMachine->GetProfile().RushRecoverySeconds;
	if (UZeroCoreHub* Hub = UZeroCoreHub::Get(this))
	{
		Hub->RegisterDosimeterTarget(this);
	}
}

void AFireflyCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UZeroCoreHub* Hub = UZeroCoreHub::Get(this))
	{
		Hub->UnregisterDosimeterTarget(this);
	}
	Super::EndPlay(EndPlayReason);
}

FVector AFireflyCharacter::GetDosimeterTargetLocation() const
{
	return GetActorLocation();
}

float AFireflyCharacter::GetNeedleReactionRadiusCm() const
{
	return StateMachine->GetProfile().NeedleReactionRadiusCm;
}
