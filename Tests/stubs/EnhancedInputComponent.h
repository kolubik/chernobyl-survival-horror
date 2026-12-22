#pragma once
#include "Components/InputComponent.h"
#include "InputAction.h"
class UEnhancedInputComponent : public UInputComponent { public: struct B { const UInputAction* A; ETriggerEvent E; std::function<void(const FInputActionInstance&)> F; }; std::vector<B> L;
	template<class T, class... V> void BindAction(const UInputAction* A, ETriggerEvent E, T* O, void (T::*F)(const FInputActionInstance&, V...), V... Args) { L.push_back({ A, E, [O, F, Args...](const FInputActionInstance& I) { (O->*F)(I, Args...); } }); }
	void FireStub(const UInputAction* A, ETriggerEvent E, FInputActionValue Val) { FInputActionInstance I; I.V = Val; I.E = E; for (auto& X : L) if (X.A == A && X.E == E) X.F(I); } };
