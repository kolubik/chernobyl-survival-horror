#pragma once
#include "CoreMinimal.h"
enum ECollisionChannel { ECC_WorldStatic, ECC_WorldDynamic, ECC_Pawn, ECC_Visibility, ECC_GameTraceChannel1 = 14 };
enum ECollisionResponse { ECR_Ignore, ECR_Overlap, ECR_Block };
namespace ECollisionEnabled { enum Type { NoCollision, QueryOnly, QueryAndPhysics }; }
namespace EEndPlayReason { enum Type { Destroyed, LevelTransition }; }
struct FTimerHandle { int Id = 0; bool IsValid() const { return Id != 0; } };
enum ELevelTick { LEVELTICK_All };
namespace EComponentMobility { enum Type { Static, Stationary, Movable }; }
