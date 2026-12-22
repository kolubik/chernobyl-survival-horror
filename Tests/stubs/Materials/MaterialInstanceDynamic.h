#pragma once
#include "UObject/Object.h"
class UMaterialInstanceDynamic : public UObject { public: std::map<std::string, float> Sc; void SetScalarParameterValue(FName N, float V) { Sc[N.S] = V; } };
