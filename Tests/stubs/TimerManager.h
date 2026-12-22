#pragma once
#include "Engine/EngineTypes.h"
class FTimerManager {
public:
	struct T { int Id; std::function<void()> F; float Rate; bool Loop; double Next; }; std::vector<T> L; int NextId = 1; double Now = 0;
	template<class O, class M> void SetTimer(FTimerHandle& H, O* Obj, M Fn, float Rate, bool bLoop, float First = -1.f) { ClearTimer(H); H.Id = NextId++; L.push_back({ H.Id, [Obj, Fn] { (Obj->*Fn)(); }, Rate, bLoop, Now + (First >= 0 ? First : Rate) }); }
	void ClearTimer(FTimerHandle& H) { L.erase(std::remove_if(L.begin(), L.end(), [&](const T& X) { return X.Id == H.Id; }), L.end()); H.Id = 0; }
	void AdvanceStub(double Dt) { Now += Dt; auto Copy = L; for (auto& C : Copy) for (size_t i = 0; i < L.size(); ++i) if (L[i].Id == C.Id) { while (i < L.size() && L[i].Id == C.Id && L[i].Next <= Now + 1e-9) { auto F = L[i].F; if (L[i].Loop) L[i].Next += L[i].Rate; else { L.erase(L.begin() + (long)i); F(); break; } F(); } break; } }
};
