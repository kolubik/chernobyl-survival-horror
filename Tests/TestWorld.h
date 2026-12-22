#pragma once
// Общая сцена для тестов: мир, игровой экземпляр, подсистемы и таблица шума.
#include "Core/ZeroCoreDataAssets.h"
#include "Core/ZeroCoreHub.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "Gameplay/InputManagerSubsystem.h"
#include "Gameplay/NoiseEmissionSubsystem.h"
#include "Gameplay/RadiationZoneSubsystem.h"
#include "Gameplay/SaveLoadSubsystem.h"
#include "Gameplay/ZeroPlayerCharacter.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "TestKit.h"
#include <cmath>

inline bool Near(double A, double B, double Tol = 1e-3) { return std::fabs(A - B) <= Tol; }

inline FNoiseProfileRow NoiseRow(ENoiseAction A, ENoiseSurface S, float R, ENoiseLoudness L)
{
	FNoiseProfileRow Row; Row.Action = A; Row.Surface = S; Row.RadiusCm = R; Row.Loudness = L; return Row;
}

struct FListenerStub : public UObject, public INoiseListener
{
	FVector Location; std::vector<FNoiseEvent> Events; std::vector<float> Barriers; std::vector<float> Depths;
	FVector GetNoiseListenerLocation() const override { return Location; }
	void ReceiveNoise(const FNoiseEvent& E, float B) override { Events.push_back(E); Barriers.push_back(B); Depths.push_back(E.ComputeDepthCm(Location, B)); }
};

struct FTestWorld
{
	UGameInstance GI; UWorld World; ULocalPlayer LP; APlayerController PC; UZeroCoreHub* Hub; USaveLoadSubsystem* Save;
	UNoiseEmissionSubsystem* Noise; URadiationZoneSubsystem* Radiation; UEnhancedInputLocalPlayerSubsystem* Enhanced; UInputManagerSubsystem* Input;
	UNoiseProfileSet Profiles; UDataTable NoiseTable; UPhysicalMaterial Water; bool bWater = false;
	UZeroInputConfig Config; UInputAction Actions[8]; UEnhancedInputComponent InputComponent;

	FTestWorld()
	{
		GI.W = &World; World.GI = &GI; World.PC = &PC; LP.GI = &GI; LP.PC = &PC; LP.W = &World; PC.LP = &LP; PC.WorldStub = &World;
		Hub = GI.AddStub<UZeroCoreHub>(); Save = GI.AddStub<USaveLoadSubsystem>();
		Noise = World.AddStub<UNoiseEmissionSubsystem>(); Radiation = World.AddStub<URadiationZoneSubsystem>();
		Enhanced = LP.AddStub<UEnhancedInputLocalPlayerSubsystem>(); Input = LP.AddStub<UInputManagerSubsystem>();
		using A = ENoiseAction; using S = ENoiseSurface; using L = ENoiseLoudness;
		for (auto& R : { NoiseRow(A::StepCrouch, S::ConcreteDry, 150, L::Quiet), NoiseRow(A::StepCrouch, S::WaterDeep, 500, L::Quiet), NoiseRow(A::StepWalk, S::ConcreteDry, 500, L::Normal),
			NoiseRow(A::StepWalk, S::WaterDeep, 1100, L::Normal), NoiseRow(A::StepRun, S::ConcreteDry, 1100, L::Loud), NoiseRow(A::StepRun, S::WaterDeep, 2000, L::Loud),
			NoiseRow(A::BoltImpact, S::ConcreteDry, 1600, L::Normal), NoiseRow(A::BoltImpact, S::WaterDeep, 1400, L::Normal), NoiseRow(A::Dynamo, S::ConcreteDry, 1800, L::Loud), NoiseRow(A::Dynamo, S::WaterDeep, 1800, L::Loud) }) { NoiseTable.AddStub(R); }
		Profiles.NoiseProfileTable = &NoiseTable; Noise->SetProfileSet(&Profiles);
		Water.S = SurfaceType1;
		World.Trace = [this](FHitResult& H, const FVector& Start, const FVector&, ECollisionChannel C, const FCollisionQueryParams& P)
		{
			if (C != ZeroCollision::SurfaceProbe) { return Visibility && Visibility(H, P); }
			if (bWater && P.bReturnPhysicalMaterial) { H.PhysMaterial = &Water; }
			H.ImpactPoint = FVector(Start.X, Start.Y, 0); return true;
		};
		for (int I = 0; I < 8; ++I) { Config.Actions.Add(static_cast<EZeroInputAction>(I), &Actions[I]); }
	}
	std::function<bool(FHitResult&, const FCollisionQueryParams&)> Visibility;

	void Advance(float Dt) { World.Time += Dt; World.TM.AdvanceStub(Dt); }

	AZeroPlayerCharacter* SpawnPlayer()
	{
		auto* P = new AZeroPlayerCharacter(); P->WorldStub = &World; P->InputConfig = &Config; P->NoiseProfiles = &Profiles;
		P->Ctrl = &PC; PC.P = P; P->StartStub(); P->SetupPlayerInputComponent(&InputComponent); return P;
	}

	// Мост: то, что впрыснуто в Enhanced Input, приходит в привязанные обработчики, как в движке.
	std::set<const UInputAction*> Active;
	void PumpInput(float Dt)
	{
		Enhanced->Inj.clear(); Input->Tick(Dt); std::set<const UInputAction*> Now;
		for (auto& I : Enhanced->Inj) { Now.insert(I.first); if (!Active.count(I.first)) { InputComponent.FireStub(I.first, ETriggerEvent::Started, I.second); } InputComponent.FireStub(I.first, ETriggerEvent::Triggered, I.second); }
		for (auto* A : Active) { if (!Now.count(A)) { InputComponent.FireStub(A, ETriggerEvent::Completed, FInputActionValue()); } }
		Active = Now;
	}
};
