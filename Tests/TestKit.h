#pragma once
#include <cstdio>
inline int GPassed = 0; inline int GFailed = 0;
#define CHECK(Condition) do { if (Condition) { ++GPassed; } else { ++GFailed; std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #Condition); } } while (0)
#define TEST_REPORT(Name) (std::printf("%-10s passed %d, failed %d\n", Name, GPassed, GFailed), GFailed ? 1 : 0)
