#pragma once
#include "UObject/Object.h"
class UGameplayStatics { public: static inline std::vector<std::string> Opened; static void OpenLevel(const UObject*, FName N, bool = true, FString = FString()) { Opened.push_back(N.S); } static FString GetCurrentLevelName(const UObject*, bool = true) { return FString("L_VS_Greybox"); } };
