#include "TestWorld.h"
#include "Gameplay/BreathComponent.h"
#include "Gameplay/DosimeterComponent.h"
#include "Gameplay/FlashlightComponent.h"
#include "Gameplay/GyroInputAdapter.h"
#include "Gameplay/InteractableActors.h"
#include "Gameplay/PlayerConditionComponent.h"
#include "Gameplay/RadiationActors.h"
#include "Gameplay/ShelterComponent.h"
#include "Gameplay/SurfaceProbeComponent.h"
#include "Gameplay/ZeroGameplayRules.h"
#include "Components/BoxComponent.h"
#include "Components/SpotLightComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CoreDelegates.h"
#include "InputMappingContext.h"

static const ELevelTick TT = LEVELTICK_All;

struct FCreatureStub : public AActor, public IDosimeterTarget
{
	FVector GetDosimeterTargetLocation() const override { return L; }
	float GetNeedleReactionRadiusCm() const override { return 1200; }
};

static void TestRadiation()
{
	using namespace ZeroGameplayRules;
	CHECK(Near(ComputeDoseRate(100, .04f, 50, 800), .04)); CHECK(Near(ComputeDoseRate(200, .04f, 50, 800), .01));
	CHECK(Near(ComputeDoseRate(50, .04f, 50, 800), .16)); CHECK(Near(ComputeDoseRate(10, .04f, 50, 800), .16)); CHECK(Near(ComputeDoseRate(0, .04f, 50, 800), .16));
	CHECK(ComputeDoseRate(800, .04f, 50, 800) > 0); CHECK(ComputeDoseRate(801, .04f, 50, 800) == 0);

	FTestWorld T; auto* P = T.SpawnPlayer(); auto* C = P->FindComponentByClass<UPlayerConditionComponent>(); auto* D = P->FindComponentByClass<UDosimeterComponent>();
	ARadiationSource Source; Source.WorldStub = &T.World; Source.L = FVector(100, 0, 0); Source.StartStub();
	int DoseEvents = 0, NeedleEvents = 0; float Needle = 0, Dose = 0; bool bOperational = true;
	T.Radiation->OnDoseRateChanged.AddTest([&](float R) { ++DoseEvents; Dose = R; });
	T.Radiation->OnNeedleReadingChanged.AddTest([&](float N, bool B) { ++NeedleEvents; Needle = N; bOperational = B; });
	for (int I = 0; I < 100; ++I) { T.Advance(.1f); }
	CHECK(Near(C->GetState().DoseSv, .4, .02 * .4)); CHECK(Near(Dose, .04)); CHECK(DoseEvents == 1);
	CHECK(Near(Needle, .5));

	// Тварь: меняется только стрелка
	FCreatureStub Creature; Creature.L = FVector(0, 1200, 0); T.Hub->RegisterDosimeterTarget(&Creature);
	T.Advance(.1f); CHECK(Near(Needle, .5)); Creature.L = FVector(0, 900, 0); T.Advance(.1f); CHECK(Near(Needle, .75)); CHECK(DoseEvents == 1);

	// Вопль глушит прибор на 12 с, доза идёт дальше
	const float DoseBefore = C->GetState().DoseSv; T.Hub->OnDosimeterDisableRequested.Broadcast(12.f);
	T.Advance(.1f); CHECK(!bOperational && Needle == 0.f && !D->IsOperational()); CHECK(C->GetState().DoseSv > DoseBefore);
	for (int I = 0; I < 118; ++I) { T.Advance(.1f); } CHECK(!D->IsOperational()); for (int I = 0; I < 3; ++I) { T.Advance(.1f); } CHECK(bOperational && Near(Needle, .75));

	// Заражённый воздух
	FTestWorld W; auto* Q = W.SpawnPlayer(); auto* QC = Q->FindComponentByClass<UPlayerConditionComponent>();
	AContaminatedAirVolume Air; Air.WorldStub = &W.World; Air.StartStub();
	CHECK(Air.ContainsPoint(FVector(199, -199, 149))); CHECK(!Air.ContainsPoint(FVector(201, 0, 0)));
	for (int I = 0; I < 1790; ++I) { W.Advance(.1f); } CHECK(QC->GetState().DoseSv == 0.f); CHECK(QC->HasFilter());
	for (int I = 0; I < 110; ++I) { W.Advance(.1f); } CHECK(!QC->HasFilter()); CHECK(Near(QC->GetState().DoseSv, .2, .01));
}

static void TestCondition()
{
	using namespace ZeroGameplayRules;
	CHECK(GetSymptom(.49f) == EDoseSymptom::None); CHECK(GetSymptom(.5f) == EDoseSymptom::WhiteDots); CHECK(GetSymptom(1) == EDoseSymptom::Cough); CHECK(GetSymptom(2) == EDoseSymptom::Bleeding); CHECK(GetSymptom(4) == EDoseSymptom::Death);
	CHECK(NextBleedThreshold(0) == 2.f); CHECK(NextBleedThreshold(2) == 2.5f); CHECK(NextBleedThreshold(3.1f) == 3.5f);

	FTestWorld T; auto* C = T.SpawnPlayer()->FindComponentByClass<UPlayerConditionComponent>();
	std::vector<EPlayerLossReason> Lost; T.Hub->OnPlayerLost.AddTest([&](EPlayerLossReason R) { Lost.push_back(R); });
	std::vector<EDoseSymptom> Symptoms; C->OnDoseSymptomReached.AddTest([&](EDoseSymptom S) { Symptoms.push_back(S); });
	auto Add = [&](float Dose) { FRadiationSample S; S.DoseRateSvPerSecond = Dose; C->AdvanceCondition(S, 1); }; const FRadiationSample Clean;
	Add(.5f); Add(.5f); CHECK(!C->GetState().bIsBleeding); Add(1.f); CHECK(C->GetState().bIsBleeding); CHECK(Symptoms.size() == 3);
	CHECK(Near(C->GetState().Health, 99.5)); C->AdvanceCondition(Clean, 40); CHECK(Near(C->GetState().Health, 79.5));
	C->UseBandage(); CHECK(!C->GetState().bIsBleeding); CHECK(Near(C->GetState().Health, 100));
	C->AdvanceCondition(Clean, 10); CHECK(Near(C->GetState().Health, 100));
	Add(.4f); CHECK(!C->GetState().bIsBleeding); Add(.1001f); CHECK(C->GetState().bIsBleeding);
	C->UseAntirad(); CHECK(Near(C->GetState().DoseSv, 1.5, .001)); CHECK(C->GetState().bIsBleeding);
	C->UseBandage(); Add(.4f); CHECK(!C->GetState().bIsBleeding); Add(.1f); CHECK(C->GetState().bIsBleeding);

	// Снимок (П-18)
	T.Save->CaptureSnapshot(); const float SavedHealth = C->GetState().Health; CHECK(T.Save->GetSnapshot().bIsBleeding && Near(T.Save->GetSnapshot().DoseSv, 2, .001));
	C->UseBandage(); C->UseAntirad(); CHECK(T.Save->ApplySnapshot()); CHECK(C->GetState().bIsBleeding && Near(C->GetState().DoseSv, 2, .001) && Near(C->GetState().Health, SavedHealth));

	UGameplayStatics::Opened.clear(); Add(2.f); CHECK(Lost.size() == 1 && Lost[0] == EPlayerLossReason::RadiationDose); Add(1.f); CHECK(Lost.size() == 1);
	T.Hub->OnPlayerLost.Broadcast(EPlayerLossReason::CaughtByCreature); CHECK(UGameplayStatics::Opened.size() == 1 && UGameplayStatics::Opened[0] == "L_VS_Greybox");

	FTestWorld B; auto* BC = B.SpawnPlayer()->FindComponentByClass<UPlayerConditionComponent>(); std::vector<EPlayerLossReason> L2; B.Hub->OnPlayerLost.AddTest([&](EPlayerLossReason R) { L2.push_back(R); });
	FRadiationSample S; S.DoseRateSvPerSecond = 2; BC->AdvanceCondition(S, 1); for (int I = 0; I < 198; ++I) { BC->AdvanceCondition(Clean, 1); } CHECK(L2.empty()); BC->AdvanceCondition(Clean, 1); CHECK(L2.size() == 1 && L2[0] == EPlayerLossReason::BloodLoss);
}

static void TestFlashlight()
{
	FTestWorld T; auto* P = T.SpawnPlayer(); auto* F = P->FindComponentByClass<UFlashlightComponent>(); auto* Light = P->FindComponentByClass<USpotLightComponent>();
	FListenerStub Ear; Ear.Location = FVector(1000, 0, 0); T.Hub->RegisterNoiseListener(&Ear);
	auto Tick = [&](float S) { const int N = int(std::lround(S * 60)); for (int I = 0; I < N; ++I) { F->TickComponent(1 / 60.f, TT, nullptr); } };
	FBeamSample Beam; CHECK(!F->GetBeamSample(Beam)); CHECK(!Light->Vis); CHECK(Near(F->GetState().Charge, .4));
	F->InsertBattery(); CHECK(F->GetState().Charge == 1.f); CHECK(Ear.Events.empty()); F->ToggleSwitch(); CHECK(F->GetBeamSample(Beam)); CHECK(Light->Vis);
	Tick(120); CHECK(Near(F->GetState().Charge, .5, .002)); CHECK(!F->GetState().bIsFlickering);
	Tick(58); CHECK(!F->GetState().bIsFlickering); Tick(4); CHECK(F->GetState().bIsFlickering);
	Tick(36); CHECK(F->GetState().Charge < .1f); CHECK(F->GetBeamSample(Beam) && Near(Beam.Intensity, .4));
	Tick(24); CHECK(F->GetState().Charge == 0.f); CHECK(!F->GetBeamSample(Beam)); CHECK(!Light->Vis);

	F->ToggleSwitch(); F->StartDynamo(); Tick(1.9f); CHECK(Near(F->GetState().Charge, .095, .002)); CHECK(Ear.Events.size() == 4);
	CHECK(Ear.Events[0].RadiusCm == 1800.f); CHECK(Near(Ear.Depths[0], 800));
	const UCreatureProfile Firefly; CHECK(Firefly.ClassifyNoise(ECreatureState::Patrol, Ear.Events[0], Ear.Depths[0], 1000) == ECreatureTrigger::NoiseHunt);
	F->StopDynamo(); const size_t N = Ear.Events.size(); Tick(2); CHECK(Ear.Events.size() == N);

	CHECK(ZeroGameplayRules::FlashlightBrightness(.1f, .1f, .4f) == 1.f); CHECK(ZeroGameplayRules::FlashlightBrightness(.09f, .1f, .4f) == .4f); CHECK(ZeroGameplayRules::FlashlightBrightness(0, .1f, .4f) == 0.f);
}

static void TestBreath()
{
	FTestWorld T; auto* P = T.SpawnPlayer(); auto* B = P->FindComponentByClass<UBreathComponent>(); auto* S = P->FindComponentByClass<UShelterComponent>();
	FListenerStub Ear; T.Hub->RegisterNoiseListener(&Ear); int Inhales = 0; T.Hub->OnForcedInhale.AddTest([&](const FVector&) { ++Inhales; });
	auto Tick = [&](float Sec) { const int N = int(std::lround(Sec * 100)); for (int I = 0; I < N; ++I) { B->TickComponent(.01f, TT, nullptr); } };
	CHECK(!B->StartHolding()); S->EnterShelter(FVector(50, 0, 0)); CHECK(B->StartHolding()); CHECK(S->IsHoldingBreath());
	Tick(11.9f); CHECK(B->IsHolding() && Inhales == 0); Tick(.2f); CHECK(!B->IsHolding() && Inhales == 1); CHECK(Ear.Events.empty());
	CHECK(!B->StartHolding()); Tick(.85f); CHECK(Near(B->GetReserveSeconds(), 0, .01)); Tick(2.7f); CHECK(!B->StartHolding()); Tick(.1f); CHECK(B->StartHolding()); B->StopHolding();
	const float R = B->GetReserveSeconds(); Tick(1.f); CHECK(Near(B->GetReserveSeconds(), R, .02)); Tick(1); CHECK(Near(B->GetReserveSeconds(), R + 1.5f, .02)); Tick(10); CHECK(B->GetReserveSeconds() == 12.f);
	CHECK(B->StartHolding()); S->ExitShelter(); CHECK(!B->IsHolding()); CHECK(Inhales == 1);
}

static void TestNoise()
{
	FTestWorld T; AActor Source; Source.WorldStub = &T.World; FListenerStub Ear; T.Hub->RegisterNoiseListener(&Ear); const FGameplayTag Tag;
	auto Emit = [&](ENoiseAction A, float X, AActor* Hit = nullptr) { Ear.Events.clear(); Ear.Barriers.clear(); Ear.Depths.clear(); Ear.Location = FVector(X, 0, 0); return T.Noise->EmitNoise(A, ENoiseSurface::ConcreteDry, FVector(), &Source, Tag, Hit); };
	CHECK(Emit(ENoiseAction::StepWalk, 450)); CHECK(Ear.Depths.size() == 1 && Ear.Depths[0] > 0); Emit(ENoiseAction::StepWalk, 550); CHECK(Ear.Events.empty());

	// Стена, затем дверь: дверь учитывается ДО глубины и только один раз
	AActor Wall; ANoiseDoor Door; Door.WorldStub = &T.World; Door.StartStub();
	T.World.ObjTrace = [&](TArray<FHitResult>& H, const FVector&, const FVector&) { FHitResult A; A.A = &Wall; FHitResult B; B.A = &Door; H.Add(A); H.Add(B); H.Add(B); return true; };
	Emit(ENoiseAction::Dynamo, 890); CHECK(Ear.Barriers.size() == 1 && Ear.Barriers[0] == .5f && Near(Ear.Depths[0], 10)); Emit(ENoiseAction::Dynamo, 910); CHECK(Ear.Depths[0] <= 0);
	Door.Interact(&Source); CHECK(Door.IsOpen()); Emit(ENoiseAction::Dynamo, 910); CHECK(Ear.Barriers[0] == 1.f && Near(Ear.Depths[0], 890));
	CHECK(Door.GetInteractPrompt().TextKey == FString("Interact.Door.Close")); T.World.ObjTrace = nullptr;

	T.Hub->UnregisterNoiseListener(&Ear); Emit(ENoiseAction::Dynamo, 100); CHECK(Ear.Events.empty()); T.Hub->RegisterNoiseListener(&Ear);

	// Болт игрока: поверхность под точкой удара
	auto* P = T.SpawnPlayer(); P->L = FVector(0, 0, 90); T.bWater = true; Ear.Location = FVector(1200, 0, 0); Ear.Events.clear(); P->ZeroBolt();
	CHECK(Ear.Events.size() == 1 && Ear.Events[0].Action == ENoiseAction::BoltImpact && Ear.Events[0].RadiusCm == 1400.f && !Ear.Events[0].bDirectHit && Near(Ear.Events[0].Location.X, 1200) && Near(Ear.Events[0].Location.Z, 0));
	const UCreatureProfile Firefly; CHECK(Firefly.ClassifyNoise(ECreatureState::Hunt, Ear.Events[0], 1400, 0) == ECreatureTrigger::None);

	struct FEarPawn : public APawn, public INoiseListener { int Direct = 0; FVector GetNoiseListenerLocation() const override { return L; } void ReceiveNoise(const FNoiseEvent& E, float) override { Direct += E.bDirectHit; } } Pawn;
	T.Hub->RegisterNoiseListener(&Pawn); Ear.Events.clear(); T.Visibility = [&](FHitResult& H, const FCollisionQueryParams&) { H.A = &Pawn; H.ImpactPoint = FVector(500, 0, 90); return true; };
	P->ZeroBolt(); CHECK(Pawn.Direct == 1); CHECK(Ear.Events.size() == 1 && !Ear.Events[0].bDirectHit);

	// Нет материала: сухой бетон
	auto* Probe = P->FindComponentByClass<USurfaceProbeComponent>(); CHECK(Probe->ProbeSurface() == ENoiseSurface::WaterDeep); T.bWater = false; CHECK(Probe->ProbeSurface() == ENoiseSurface::ConcreteDry); T.World.Trace = nullptr; CHECK(Probe->ProbeSurface() == ENoiseSurface::ConcreteDry);
	CHECK(P->Cap->Resp[ZeroCollision::SurfaceProbe] == ECR_Ignore);
}

static void TestInputAndPlayer()
{
	FTestWorld T; auto* P = T.SpawnPlayer(); IInputRouter* R = T.Hub->GetInputRouter(); CHECK(R != nullptr); auto* F = P->FindComponentByClass<UFlashlightComponent>();
	// Три пальца: движение, обзор и динамо одновременно
	CHECK(R->TryClaimPointer(0, ETouchRole::Move, {})); CHECK(R->TryClaimPointer(3, ETouchRole::Look, {})); CHECK(R->TryClaimPointer(1, ETouchRole::Action, {})); CHECK(!R->TryClaimPointer(5, ETouchRole::Move, {}));
	R->SetMoveAxis(0, { 0, 5 }); R->SetMoveAxis(3, { 9, 9 }); R->AddLookDelta(3, { 100, 20 }); R->AddLookDelta(0, { 500, 500 }); R->PressAction(1, EZeroInputAction::Dynamo); R->PressAction(0, EZeroInputAction::Flashlight);
	T.PumpInput(.016f); CHECK(Near(T.PC.CR.Yaw, 15) && Near(T.PC.CR.Pitch, -3)); CHECK(F->GetState().bIsCrankingDynamo); CHECK(!F->GetState().bIsOn);
	T.PumpInput(.016f); CHECK(Near(T.PC.CR.Yaw, 15)); CHECK(P->LastMove.Size() < 1.001);
	R->ReleasePointer(1); T.PumpInput(.016f); CHECK(!F->GetState().bIsCrankingDynamo); CHECK(R->TryClaimPointer(1, ETouchRole::Action, {}));
	// Касание короче кадра
	R->PressAction(1, EZeroInputAction::Flashlight); R->ReleasePointer(1); T.PumpInput(.016f); CHECK(F->GetState().bIsOn); T.PumpInput(.016f); CHECK(F->GetState().bIsOn);
	// Сворачивание приложения
	CHECK(R->TryClaimPointer(2, ETouchRole::Action, {})); R->PressAction(2, EZeroInputAction::Dynamo); T.PumpInput(.016f); CHECK(F->GetState().bIsCrankingDynamo); FCoreDelegates::ApplicationWillDeactivateDelegate.Broadcast(); T.PumpInput(.016f); CHECK(!F->GetState().bIsCrankingDynamo); CHECK(R->TryClaimPointer(5, ETouchRole::Move, {}));

	// Гироскоп
	T.PC.Gyro = FVector(0, 1, 0); const double Yaw = T.PC.CR.Yaw; T.PumpInput(.1f); CHECK(Near(T.PC.CR.Yaw, Yaw)); T.Input->GetGyroAdapter()->bGyroEnabled = true; T.PumpInput(.1f); CHECK(Near(T.PC.CR.Yaw, Yaw + 4)); T.PC.Gyro = FVector(0, 0, 5); T.PumpInput(.1f); CHECK(Near(T.PC.CR.Yaw, Yaw + 4)); T.PC.CR.Yaw = 0; T.PC.R = {}; T.PumpInput(.1f);

	// Скорости и шаги
	int Steps = 0; ENoiseAction Last = ENoiseAction::Dynamo; ENoiseSurface Surf = ENoiseSurface::ConcreteDry; T.Noise->OnNoiseEmitted.AddTest([&](const FNoiseEvent& E) { ++Steps; Last = E.Action; Surf = E.Surface; });
	P->Tick(.2f); CHECK(P->CM->MaxWalkSpeed == 180.f && P->CM->MaxWalkSpeedCrouched == 90.f); T.bWater = true; P->Tick(.2f); CHECK(P->CM->MaxWalkSpeed == 120.f && P->CM->MaxWalkSpeedCrouched == 60.f);
	for (int I = 0; I < 100; ++I) { P->Tick(.02f); } CHECK(Steps == 0); P->CM->Velocity = FVector(120, 0, 0); for (int I = 0; I < 200; ++I) { P->Tick(.02f); } CHECK(Steps == 6 && Last == ENoiseAction::StepWalk && Surf == ENoiseSurface::WaterDeep);
	CHECK(R->TryClaimPointer(7, ETouchRole::Action, {})); R->PressAction(7, EZeroInputAction::Crouch); T.PumpInput(.016f); P->EmitFootstep(); CHECK(P->bIsCrouched && Last == ENoiseAction::StepCrouch); R->ReleasePointer(7); T.PumpInput(.016f);

	// Подсказка только при изменении, вход и выход из укрытия
	AShelterSpot Spot; Spot.WorldStub = &T.World; std::vector<FInteractPrompt> Prompts; T.Hub->OnInteractPromptChanged.AddTest([&](const FInteractPrompt& X) { Prompts.push_back(X); });
	T.Visibility = [&](FHitResult& H, const FCollisionQueryParams&) { H.A = &Spot; return true; }; P->L = FVector(300, 0, 90); P->Tick(.2f); P->Tick(.2f); CHECK(Prompts.size() == 1 && Prompts[0].TextKey == FString("Interact.Shelter.Enter") && Prompts[0].Icon == EInteractIcon::Hand);
	auto Tap = [&] { CHECK(R->TryClaimPointer(8, ETouchRole::Action, {})); R->PressAction(8, EZeroInputAction::Interact); R->ReleasePointer(8); T.PumpInput(.016f); T.PumpInput(.016f); };
	Tap(); auto* S = P->FindComponentByClass<UShelterComponent>(); CHECK(S->IsInShelter() && P->L.X == 0 && !P->CM->IsMovingOnGround()); T.Save->CaptureSnapshot(); CHECK(T.Save->GetSnapshot().PlayerTransform.GetLocation().X == 300);
	P->Tick(.2f); CHECK(Prompts.back().TextKey == FString("Interact.Shelter.Exit")); Tap(); CHECK(!S->IsInShelter() && P->L.X == 300 && P->CM->IsMovingOnGround());
	T.Visibility = nullptr; P->Tick(.2f); CHECK(Prompts.back().Icon == EInteractIcon::None);

	// Перезапуск уровня: старый контекст ввода снят, новый добавлен
	FTestWorld N; UInputMappingContext Context; N.Config.MappingContext = &Context; N.SpawnPlayer(); CHECK(N.Enhanced->Ctx == 1); N.SpawnPlayer(); CHECK(N.Enhanced->Ctx == 1);
}

int main() { TestRadiation(); TestCondition(); TestFlashlight(); TestBreath(); TestNoise(); TestInputAndPlayer(); return TEST_REPORT("gameplay"); }
