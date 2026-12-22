#pragma once
#include "UObject/Object.h"
enum EPhysicalSurface { SurfaceType_Default, SurfaceType1, SurfaceType2 };
class UPhysicalMaterial : public UObject { public: EPhysicalSurface S = SurfaceType_Default; static EPhysicalSurface DetermineSurfaceType(const UPhysicalMaterial* M) { return M ? M->S : SurfaceType_Default; } };
