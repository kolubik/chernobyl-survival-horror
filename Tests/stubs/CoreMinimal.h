#pragma once
// Упрощённые заглушки Unreal Engine для тестов. НЕ настоящий движок: UHT, UBT и NDK они не заменяют.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <initializer_list>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <type_traits>
#include <vector>

using int32 = std::int32_t; using uint32 = std::uint32_t; using uint8 = std::uint8_t; using TCHAR = char;
enum { INDEX_NONE = -1 };
#define TEXT(x) x
#define ZEROASH_API __attribute__((visibility("default")))
#define UENUM(...)
#define UMETA(...)
#define USTRUCT(...)
#define UCLASS(...)
#define UINTERFACE(...)
#define UPROPERTY(...)
#define UFUNCTION(...)
// Раскрывается в макрос из *.generated.h по номеру строки, как в настоящем UHT.
#define ZGB_JOIN2(A, B, C) A##_##B##_##C
#define ZGB_JOIN(A, B, C) ZGB_JOIN2(A, B, C)
#define GENERATED_BODY() ZGB_JOIN(CURRENT_FILE_ID, __LINE__, GENERATED_BODY)
#define FORCEINLINE inline
#define check(x) do { if (!(x)) { std::printf("check failed: %s\n", #x); std::abort(); } } while (0)
#define ensure(x) (!!(x))
#define KINDA_SMALL_NUMBER (1.e-4f)
#define UE_KINDA_SMALL_NUMBER (1.e-4f)
#define UE_PI (3.1415926535897932f)

struct FLogCategoryStub { };
#define DECLARE_LOG_CATEGORY_EXTERN(Name, Default, Compile) extern FLogCategoryStub Name
#define DEFINE_LOG_CATEGORY(Name) FLogCategoryStub Name
#define UE_LOG(Cat, Verbosity, Format, ...) do { (void)Cat; } while (0)

struct FString {
	std::string S; FString() = default; FString(const TCHAR* C) : S(C) {} FString(const std::string& C) : S(C) {}
	const TCHAR* operator*() const { return S.c_str(); } bool IsEmpty() const { return S.empty(); }
	bool operator==(const FString& O) const { return S == O.S; }
};
struct FName {
	std::string S; FName(const TCHAR* C = "") : S(C) {} bool IsNone() const { return S.empty(); }
	bool operator<(const FName& O) const { return S < O.S; } bool operator==(const FName& O) const { return S == O.S; } bool operator!=(const FName& O) const { return S != O.S; }
};
#define NAME_None FName()
struct FText {
	FName Table; FString Key;
	static FText FromStringTable(const FName InTable, const FString& InKey) { FText T; T.Table = InTable; T.Key = InKey; return T; }
	static FText GetEmpty() { return FText(); } bool IsEmpty() const { return Key.IsEmpty(); }
};
template<class T> struct TArray {
	std::vector<T> V; TArray() = default; TArray(std::initializer_list<T> L) : V(L) {} TArray& operator=(std::initializer_list<T> L) { V = L; return *this; }
	int32 Add(const T& X) { V.push_back(X); return (int32)V.size() - 1; } int32 AddUnique(const T& X) { for (size_t i = 0; i < V.size(); ++i) if (V[i] == X) return (int32)i; return Add(X); }
	void Reset() { V.clear(); } void Empty() { V.clear(); } int32 Num() const { return (int32)V.size(); } bool IsEmpty() const { return V.empty(); }
	bool Contains(const T& X) const { return std::find(V.begin(), V.end(), X) != V.end(); } bool IsValidIndex(int32 I) const { return I >= 0 && I < Num(); }
	template<class P> int32 RemoveAll(const P& Pred) { auto N = V.size(); V.erase(std::remove_if(V.begin(), V.end(), Pred), V.end()); return int32(N - V.size()); }
	int32 Remove(const T& X) { return RemoveAll([&](const T& Y) { return Y == X; }); }
	template<class P> void Sort(const P& Pred) { std::sort(V.begin(), V.end(), Pred); }
	void Append(const TArray& O) { V.insert(V.end(), O.V.begin(), O.V.end()); }
	T& operator[](int32 I) { return V.at((size_t)I); } const T& operator[](int32 I) const { return V.at((size_t)I); }
	auto begin() const { return V.begin(); } auto end() const { return V.end(); } auto begin() { return V.begin(); } auto end() { return V.end(); }
};
template<class T> struct TSet {
	std::vector<T> V; void Add(const T& X) { if (!Contains(X)) V.push_back(X); } bool Contains(const T& X) const { return std::find(V.begin(), V.end(), X) != V.end(); }
	int32 Num() const { return (int32)V.size(); } auto begin() const { return V.begin(); } auto end() const { return V.end(); }
};
template<class K, class Val> struct TMap {
	std::map<K, Val> M; Val& Add(const K& Key, const Val& X) { return M[Key] = X; } Val* Find(const K& Key) { auto I = M.find(Key); return I == M.end() ? nullptr : &I->second; }
	const Val* Find(const K& Key) const { auto I = M.find(Key); return I == M.end() ? nullptr : &I->second; } bool Contains(const K& Key) const { return M.count(Key) > 0; } Val& operator[](const K& Key) { return M.at(Key); } const Val& operator[](const K& Key) const { return M.at(Key); }
	int32 Remove(const K& Key) { return (int32)M.erase(Key); } void Reset() { M.clear(); } int32 Num() const { return (int32)M.size(); } bool IsEmpty() const { return M.empty(); }
	struct TPair { const K& Key; Val& Value; }; struct It { typename std::map<K, Val>::iterator I; TPair operator*() { return { I->first, I->second }; } It& operator++() { ++I; return *this; } bool operator!=(const It& O) const { return I != O.I; } };
	It begin() { return { M.begin() }; } It end() { return { M.end() }; }
	struct TCPair { const K& Key; const Val& Value; }; struct CIt { typename std::map<K, Val>::const_iterator I; TCPair operator*() const { return { I->first, I->second }; } CIt& operator++() { ++I; return *this; } bool operator!=(const CIt& O) const { return I != O.I; } };
	CIt begin() const { return { M.begin() }; } CIt end() const { return { M.end() }; }
};
struct FVector2D {
	double X = 0, Y = 0; FVector2D() = default; FVector2D(double A, double B) : X(A), Y(B) {} static const FVector2D ZeroVector;
	FVector2D operator-(const FVector2D& O) const { return { X - O.X, Y - O.Y }; } FVector2D operator+(const FVector2D& O) const { return { X + O.X, Y + O.Y }; }
	FVector2D operator*(double K) const { return { X * K, Y * K }; } FVector2D operator/(double K) const { return { X / K, Y / K }; } FVector2D& operator+=(const FVector2D& O) { X += O.X; Y += O.Y; return *this; }
	double Size() const { return std::sqrt(X * X + Y * Y); } bool IsNearlyZero(double T = 1e-4) const { return std::fabs(X) <= T && std::fabs(Y) <= T; }
	FVector2D GetClampedToMaxSize(double M) const { double L = Size(); return L > M && L > 0 ? *this * (M / L) : *this; }
};
inline const FVector2D FVector2D::ZeroVector{};
struct FRotator;
struct FVector {
	double X, Y, Z; FVector(double A = 0, double B = 0, double C = 0) : X(A), Y(B), Z(C) {} static const FVector ZeroVector, ForwardVector, UpVector;
	static double Dist(const FVector& A, const FVector& B) { return (A - B).Size(); } static double DistSquared(const FVector& A, const FVector& B) { double D = Dist(A, B); return D * D; }
	static double DotProduct(const FVector& A, const FVector& B) { return A.X * B.X + A.Y * B.Y + A.Z * B.Z; }
	FVector operator-(const FVector& O) const { return { X - O.X, Y - O.Y, Z - O.Z }; } FVector operator+(const FVector& O) const { return { X + O.X, Y + O.Y, Z + O.Z }; } FVector operator*(double K) const { return { X * K, Y * K, Z * K }; }
	double Size() const { return std::sqrt(X * X + Y * Y + Z * Z); } double Size2D() const { return std::sqrt(X * X + Y * Y); }
	FVector GetSafeNormal() const { double L = Size(); return L > 1e-8 ? *this * (1 / L) : FVector(); } FVector GetSafeNormal2D() const { return FVector(X, Y, 0).GetSafeNormal(); }
	FVector GetClampedToMaxSize(double M) const { double L = Size(); return L > M && L > 0 ? *this * (M / L) : *this; } bool operator==(const FVector& O) const { return X == O.X && Y == O.Y && Z == O.Z; }
};
inline const FVector FVector::ZeroVector{}; inline const FVector FVector::ForwardVector{ 1, 0, 0 }; inline const FVector FVector::UpVector{ 0, 0, 1 };
struct FRotator {
	double Pitch, Yaw, Roll; FRotator(double P = 0, double Y = 0, double R = 0) : Pitch(P), Yaw(Y), Roll(R) {} static const FRotator ZeroRotator; static double NormalizeAxis(double A) { A = std::fmod(A, 360.0); return A > 180 ? A - 360 : A < -180 ? A + 360 : A; }
	FVector Vector() const { double P = Pitch * M_PI / 180, Y = Yaw * M_PI / 180; return { std::cos(P) * std::cos(Y), std::cos(P) * std::sin(Y), std::sin(P) }; }
};
inline const FRotator FRotator::ZeroRotator{};
struct FTransform { FVector L; FTransform() = default; explicit FTransform(const FVector& I) : L(I) {} static const FTransform Identity; FVector InverseTransformPosition(const FVector& P) const { return P - L; } FVector GetLocation() const { return L; } void SetLocation(const FVector& P) { L = P; } };
inline const FTransform FTransform::Identity{};
struct FMath {
	static double Acos(double X) { return std::acos(X); } static double RadiansToDegrees(double R) { return R * 180 / M_PI; }
	template<class T> static T Clamp(T V, T A, T B) { return V < A ? A : V > B ? B : V; } template<class T> static T Max(T A, T B) { return A > B ? A : B; } template<class T> static T Min(T A, T B) { return A < B ? A : B; }
	template<class T> static T Square(T A) { return A * A; } static float Sqrt(float A) { return std::sqrt(A); } static float Sin(float A) { return std::sin(A); } static float Lerp(float A, float B, float K) { return A + (B - A) * K; } static float Abs(float A) { return std::fabs(A); }
	static bool IsNearlyEqual(float A, float B, float T = 1e-4f) { return std::fabs(A - B) <= T; } static bool IsNearlyZero(float A, float T = 1e-4f) { return std::fabs(A) <= T; }
	static float GetMappedRangeValueClamped(const FVector2D& In, const FVector2D& Out, float V) { double K = Clamp((V - In.X) / (In.Y - In.X), 0.0, 1.0); return float(Out.X + (Out.Y - Out.X) * K); }
};
class UObject;
template<class T> struct TObjectPtr { T* P; TObjectPtr(T* X = nullptr) : P(X) {} T* Get() const { return P; } T* operator->() const { return P; } T& operator*() const { return *P; } operator T*() const { return P; } };
template<class T> struct TWeakObjectPtr { T* P = nullptr; TWeakObjectPtr() = default; TWeakObjectPtr(T* X) : P(X) {} template<class U> TWeakObjectPtr(const TObjectPtr<U>& X) : P(X.P) {} T* Get() const { return P; } bool IsValid() const { return P != nullptr; } bool operator==(const TWeakObjectPtr& O) const { return P == O.P; } T* operator->() const { return P; } void Reset() { P = nullptr; } };
template<class T> struct TSharedRef { std::shared_ptr<T> P; T* operator->() const { return P.get(); } };
template<class T> T* ToRawPtr(const TObjectPtr<T>& X) { return X.P; }
template<class To, class From> To* Cast(From* X) { return X ? dynamic_cast<To*>(X) : nullptr; }
template<class To, class From> To* Cast(const TObjectPtr<From>& X) { return Cast<To>(X.P); }
struct FFormatStub { };
template<class... A> struct TMulticastStub {
	struct E { const void* O; std::function<void(A...)> F; }; std::vector<E> L;
	template<class T, class M> void AddDynamic(T* O, M F) { static_assert(std::is_base_of<UObject, T>::value, "AddDynamic: нужен UObject"); L.push_back({ O, [O, F](A... Args) { (O->*F)(Args...); } }); }
	template<class T, class M> void AddUniqueDynamic(T* O, M F) { RemoveAll(O); AddDynamic(O, F); }
	template<class T, class M> void RemoveDynamic(T* O, M) { RemoveAll(O); } void RemoveAll(const void* O) { L.erase(std::remove_if(L.begin(), L.end(), [&](const E& X) { return X.O == O; }), L.end()); }
	void Broadcast(A... Args) { auto Copy = L; for (auto& X : Copy) X.F(Args...); }
	void AddTest(std::function<void(A...)> F) { L.push_back({ nullptr, F }); }
};
#define DECLARE_DYNAMIC_MULTICAST_DELEGATE(N) using N = TMulticastStub<>
#define DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(N, T1, P1) using N = TMulticastStub<T1>
#define DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(N, T1, P1, T2, P2) using N = TMulticastStub<T1, T2>
#define DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(N, T1, P1, T2, P2, T3, P3) using N = TMulticastStub<T1, T2, T3>
