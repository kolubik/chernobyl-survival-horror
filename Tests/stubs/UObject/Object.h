#pragma once
#include "CoreMinimal.h"
class UWorld;
class UClass { public: std::string N; std::function<UObject*(UObject*)> Make; };
class UObject {
public:
	virtual ~UObject() = default; UObject* OuterStub = nullptr;
	virtual UWorld* GetWorld() const { return OuterStub ? OuterStub->GetWorld() : nullptr; }
	bool IsTemplate() const { return false; } virtual void PostInitProperties() {} FName GetFName() const { return NameStub; } FName NameStub;
	template<class T> T* CreateDefaultSubobject(FName N);
};
template<class T> struct TSubclassOf { UClass* C = nullptr; TSubclassOf() = default; TSubclassOf(UClass* X) : C(X) {} };
template<class T> T* NewObject(UObject* Outer) { T* O = new T(); O->OuterStub = Outer; return O; }
template<class T> bool IsValid(const T* X) { return X != nullptr; }
template<class T> bool IsValid(const TObjectPtr<T>& X) { return X.P != nullptr; }
