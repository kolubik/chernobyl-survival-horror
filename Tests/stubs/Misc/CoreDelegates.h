#pragma once
#include "CoreMinimal.h"
struct FSimpleMulticastStub { std::vector<std::pair<const void*, std::function<void()>>> L; template<class T> void AddUObject(T* O, void (T::*F)()) { L.push_back({ O, [O, F] { (O->*F)(); } }); } void RemoveAll(const void* O) { L.erase(std::remove_if(L.begin(), L.end(), [&](auto& X) { return X.first == O; }), L.end()); } void Broadcast() { for (auto& X : L) X.second(); } };
struct FCoreDelegates { static inline FSimpleMulticastStub ApplicationWillDeactivateDelegate; };
