#pragma once
#include "Components/Widget.h"
class UProgressBar : public UWidget { public: float Pct = 0; void SetPercent(float P) { Pct = P; } };
