#include "TestWorld.h"
#include "AIController.h"
#include "AI/AIListenerComponent.h"
#include "AI/AIStateMachineComponent.h"
#include "AI/BeamSensorComponent.h"
#include "AI/FireflyCharacter.h"
#include "AI/FireflyTransitions.h"
#include "AI/NavMeshLocomotionComponent.h"
#include "Gameplay/BreathComponent.h"
#include "Gameplay/FlashlightComponent.h"
#include "Gameplay/InteractableActors.h"
#include "Gameplay/ShelterComponent.h"
#include <fstream>
#include <sstream>

using St = ECreatureState; using Tr = ECreatureTrigger; using Ac = ENoiseAction;

struct FScene : FTestWorld
{
	AZeroPlayerCharacter* P; AFireflyCharacter* F; AAIController AI; UAIStateMachineComponent* M; UBeamSensorComponent* B; UNavMeshLocomotionComponent* Lo; UFlashlightComponent* Torch;
	struct FLog { St From, To; Tr Why; double At; }; std::vector<FLog> Log; int Rushes = 0, Caught = 0; ERushPhase Prev = ERushPhase::None; double BeamAcc = 0;
	bool bWall = false;

	explicit FScene(double CreatureX, std::vector<double> Route = {})
	{
		P = SpawnPlayer(); Torch = P->FindComponentByClass<UFlashlightComponent>(); Torch->InsertBattery(); P->L = FVector(0, 0, 0);
		F = new AFireflyCharacter(); F->WorldStub = &World; F->L = FVector(CreatureX, 0, 0); AI.P = F; F->Ctrl = &AI;
		for (double X : Route) { auto* A = new AActor(); A->L = FVector(X, 0, 0); F->PatrolPoints.Add(A); }
		F->StartStub(); M = F->FindComponentByClass<UAIStateMachineComponent>(); B = F->FindComponentByClass<UBeamSensorComponent>(); Lo = F->FindComponentByClass<UNavMeshLocomotionComponent>();
		M->OnStateChanged.AddTest([this](St A, St C, Tr W) { Log.push_back({ A, C, W, World.Time }); }); Hub->OnPlayerLost.AddTest([this](EPlayerLossReason) { ++Caught; });
		Visibility = [this](FHitResult&, const FCollisionQueryParams&) { return bWall; };
	}
	void Run(double Seconds, const std::function<void()>& Each = nullptr)
	{
		const double Dt = 1 / 60.; const int N = int(std::lround(Seconds / Dt));
		for (int I = 0; I < N; ++I)
		{
			World.Time += Dt; BeamAcc += Dt; if (BeamAcc >= .05) { B->TickComponent(float(BeamAcc), LEVELTICK_All, nullptr); BeamAcc = 0; }
			if (Each) { Each(); }
			M->TickComponent(float(Dt), LEVELTICK_All, nullptr); Lo->TickComponent(float(Dt), LEVELTICK_All, nullptr); AI.StepStub(float(Dt));
			if (Lo->GetRushPhase() == ERushPhase::Rushing && Prev != ERushPhase::Rushing) { ++Rushes; } Prev = Lo->GetRushPhase();
		}
	}
	St S() const { return M->GetCurrentState(); }
	void Emit(Ac A, double X, AActor* Hit = nullptr) { Noise->EmitNoise(A, ENoiseSurface::ConcreteDry, FVector(X, 0, 0), P, FGameplayTag(), Hit); }
	double TimeTo(St To) const { for (auto& L : Log) { if (L.To == To) { return L.At; } } return -1; }
};

static void TestHearing()
{
	// ±0,5 м от границы радиуса, 10 из 10
	int In = 0, Out = 0; for (int I = 0; I < 10; ++I) { FScene A(450); A.Emit(Ac::StepWalk, 0); A.Run(.05); In += A.S() == St::Investigate; FScene C(550); C.Emit(Ac::StepWalk, 0); C.Run(.05); Out += C.S() == St::Patrol; } CHECK(In == 10); CHECK(Out == 10);
	{ FScene A(950); A.Emit(Ac::Dynamo, 0); A.Run(.05); CHECK(A.S() == St::Hunt && A.Rushes == 0); }
	{ FScene A(1050); A.Emit(Ac::Dynamo, 0); A.Run(.05); CHECK(A.S() == St::Investigate); }
	{ FScene A(1750); A.Emit(Ac::Dynamo, 0); A.Run(.05); CHECK(A.S() == St::Investigate); }
	{ FScene A(1850); A.Emit(Ac::Dynamo, 0); A.Run(.05); CHECK(A.S() == St::Patrol); }
	{ FScene A(100); A.Emit(Ac::StepCrouch, 0); A.Run(.05); CHECK(A.S() == St::Hunt); }
	{ // Закрытая дверь: динамо с 8 м уже не вызывает Hunt
		FScene A(800); ANoiseDoor D; D.WorldStub = &A.World; A.World.ObjTrace = [&](TArray<FHitResult>& H, const FVector&, const FVector&) { FHitResult X; X.A = &D; H.Add(X); return true; }; A.Emit(Ac::Dynamo, 0); A.Run(.05); CHECK(A.S() == St::Investigate); }
}

static void TestBolt()
{
	{ FScene A(100); A.Emit(Ac::BoltImpact, 0); A.Run(.05); CHECK(A.S() == St::Investigate); }
	{ FScene A(500); A.Emit(Ac::BoltImpact, 500, A.F); A.Run(.05); CHECK(A.S() == St::Hunt && A.Rushes == 0); }
	{ // Болт в Hunt не сбивает погоню и не продлевает её
		FScene A(900); A.P->L = FVector(-3000, 0, 0); A.Emit(Ac::Dynamo, 0); A.Run(.05); CHECK(A.S() == St::Hunt); const double T0 = A.World.Time;
		int N = 0; A.Run(9, [&] { if (++N % 30 == 0) { A.Emit(Ac::BoltImpact, 1500); } });
		CHECK(A.M->GetTargetLocation().X != 1500 || A.S() != St::Hunt); bool bLost = false; for (auto& L : A.Log) { if (L.To == St::Retreat) { bLost = true; CHECK(Near(L.At - T0, 8, .1)); } } CHECK(bLost);
		FScene C(900); C.P->L = FVector(-3000, 0, 0); C.Emit(Ac::Dynamo, 0); C.Run(1); C.Emit(Ac::BoltImpact, 1500); C.Run(.1); CHECK(C.S() == St::Hunt && C.M->GetTargetLocation().X == 0); C.Emit(Ac::BoltImpact, 1500, C.F); C.Run(.05); CHECK(C.M->GetTargetLocation().X == 1500); }
	{ // Retreat: болт отвлекает
		FScene A(900, { 3000 }); A.P->L = FVector(-3000, 0, 0); A.Emit(Ac::Dynamo, 0); A.Run(8.2); CHECK(A.S() == St::Retreat); A.Emit(Ac::BoltImpact, 600); A.Run(.05); CHECK(A.S() == St::Investigate); }
}

static void TestBeamAndRush()
{
	{ // В упор: Stunned 1,5 с, рывок к точке игрока на момент старта, пауза 2 с, погоня 3,2 м/с
		FScene A(550); A.Torch->ToggleSwitch(); A.Run(.2); CHECK(A.S() == St::Patrol); A.Run(.25); CHECK(A.S() == St::Stunned); const double Stun = A.TimeTo(St::Stunned);
		while (A.S() == St::Stunned) { A.Run(1 / 60.); } CHECK(Near(A.TimeTo(St::Hunt) - Stun, 1.5, .04)); CHECK(A.Rushes == 1 && A.F->CM->MaxWalkSpeed == 700.f);
		A.P->L = FVector(0, 3000, 0); A.Run(.85); CHECK(Near(A.F->L.X, 0, 1) && Near(A.F->L.Y, 0, 1)); CHECK(A.Lo->GetRushPhase() == ERushPhase::Recovering);
		A.P->L = FVector(-600, 0, 0); A.Run(1.7); CHECK(Near(A.F->L.X, 0, 1)); A.Run(.8); CHECK(A.F->CM->MaxWalkSpeed == 320.f && A.F->L.X < -20); CHECK(A.Rushes == 1);
		// Луч держится весь Hunt дольше отката: новых рывков и ослеплений нет
		A.P->L = FVector(-20000, 0, 0); int Stuns = 0; A.Run(20, [&] { A.P->L = FVector(A.F->L.X - 400, 0, 0); }); for (auto& L : A.Log) { Stuns += L.To == St::Stunned; } CHECK(Stuns == 1 && A.Rushes == 1 && A.S() == St::Hunt && !A.M->IsStunOnCooldown()); }
	{ // Рывок не длиннее 8 м
		FScene A(550); A.Torch->ToggleSwitch(); A.Run(.45); CHECK(A.S() == St::Stunned); A.P->L = FVector(-2000, 0, 0); A.Run(3.2); CHECK(Near(A.F->L.X, -250, 1)); }
	{ // Откат: из Patrol луч ведёт в Hunt без рывка
		FScene A(550); A.Torch->ToggleSwitch(); A.Run(.45); A.Torch->ToggleSwitch(); A.P->L = FVector(-3000, 0, 0); A.Run(1.6); A.Emit(Ac::StepWalk, -9000); CHECK(A.S() == St::Hunt && A.M->IsStunOnCooldown()); A.Run(6.4); CHECK(A.S() == St::Hunt); A.Run(1.6);
		CHECK(!A.M->IsStunOnCooldown()); CHECK(A.S() == St::Patrol || A.S() == St::Retreat); A.P->L = FVector(A.F->L.X - 400, 0, 0); A.Torch->ToggleSwitch(); A.Run(.45); CHECK(A.S() == St::Stunned); A.Run(1.6); CHECK(A.Rushes == 2); }
	{ FScene A(550); A.M->StartStunCooldown(); A.Torch->ToggleSwitch(); A.Run(.5); CHECK(A.S() == St::Hunt && A.Log[0].Why == Tr::BeamDuringCooldown && A.Rushes == 0); }
	{ // Стена и угол
		int Hits = 0; for (int I = 0; I < 10; ++I) { FScene A(300 + I * 50); A.bWall = true; A.Torch->ToggleSwitch(); A.Run(1); Hits += A.S() != St::Patrol; } CHECK(Hits == 0);
		int Ok = 0; for (int I = 0; I < 10; ++I) { FScene A(150 + I * 45); A.Torch->ToggleSwitch(); A.Run(2.1); Ok += A.TimeTo(St::Stunned) > 0 && A.Rushes == 1; } CHECK(Ok == 10);
		FScene C(400); C.F->L = FVector(400, 80, 0); C.Torch->ToggleSwitch(); C.Run(1); CHECK(C.S() == St::Patrol); }
	{ FScene A(1000); A.Torch->ToggleSwitch(); A.Run(.2); CHECK(A.S() == St::Investigate && A.Log[0].Why == Tr::BeamFar); FScene C(1600); C.Torch->ToggleSwitch(); C.Run(1); CHECK(C.S() == St::Patrol); }
	{ // Мигание луча короче 0,3 с не копится
		FScene A(550); int N = 0; A.Run(3, [&] { if (++N % 12 == 0) { A.Torch->ToggleSwitch(); } }); CHECK(A.S() == St::Patrol); }
	{ // Одновременно: луч важнее глубокого шума
		FScene A(550); A.Torch->ToggleSwitch(); A.Run(.3); bool bDone = false; A.Run(.2, [&] { if (!bDone && A.B->GetHeldSeconds() >= .3f) { A.Emit(Ac::Dynamo, 0); bDone = true; } }); CHECK(A.S() == St::Stunned); }
}

static double SearchTime(FScene& A)
{
	A.Run(30); double Start = 0, End = 0; for (auto& L : A.Log) { if (L.To == St::Investigate) { Start = L.At; } if (L.Why == Tr::SearchFinished) { End = L.At; } } return End - Start;
}

static void TestTimersAndShelter()
{
	{ FScene A(400); A.P->L = FVector(-5000, 0, 0); A.Emit(Ac::BoltImpact, 400); CHECK(Near(SearchTime(A), 8, .1)); }
	{ // Путь к точке в поиск не входит
		FScene A(400); A.P->L = FVector(-5000, 0, 0); A.Emit(Ac::BoltImpact, 1300); CHECK(Near(SearchTime(A), 5 + 8, .15)); }
	{ // Занятое укрытие, дыхание задержано: 6 с, тварь уходит
		FScene A(200); auto* Sh = A.P->FindComponentByClass<UShelterComponent>(); auto* Br = A.P->FindComponentByClass<UBreathComponent>(); Sh->EnterShelter(FVector(0, 0, 0)); CHECK(Br->StartHolding()); A.Emit(Ac::BoltImpact, 200); CHECK(Near(SearchTime(A), 6, .1)); CHECK(A.Caught == 0); }
	{ // Дышит рядом с ищущей тварью: Hunt и поимка
		FScene A(200); A.P->FindComponentByClass<UShelterComponent>()->EnterShelter(FVector(0, 0, 0)); A.Emit(Ac::BoltImpact, 200); A.Run(.1); CHECK(A.S() == St::Hunt); A.Run(2); CHECK(A.Caught == 1); A.Run(2); CHECK(A.Caught == 1); }
	for (double X : { 290., 310. }) { // Принудительный вдох: граница 3 м
		FScene A(X); auto* Sh = A.P->FindComponentByClass<UShelterComponent>(); auto* Br = A.P->FindComponentByClass<UBreathComponent>(); Sh->EnterShelter(FVector(0, 0, 0)); Br->StartHolding(); A.Run(12.5, [&] { Br->TickComponent(1 / 60.f, LEVELTICK_All, nullptr); }); CHECK((A.TimeTo(St::Hunt) > 0) == (X < 300)); }
	{ // Спрятан и не дышит: в Hunt вплотную не ловит
		FScene A(90); auto* Sh = A.P->FindComponentByClass<UShelterComponent>(); auto* Br = A.P->FindComponentByClass<UBreathComponent>(); Sh->EnterShelter(FVector(0, 0, 0)); Br->StartHolding(); A.Emit(Ac::Dynamo, 90); A.Run(3); CHECK(A.S() == St::Hunt && A.Caught == 0); }
	{ // Поимка: 1 м, не через стену, только в Hunt
		FScene A(95); A.Run(1); CHECK(A.Caught == 0); A.bWall = true; A.Emit(Ac::StepRun, 95); A.Run(.2); CHECK(A.S() == St::Hunt && A.Caught == 0); A.bWall = false; A.Run(.05); CHECK(A.Caught == 1); }
}

static void TestPatrolAndMisc()
{
	{ FScene A(0, { 0, 300, 600 }); A.P->L = FVector(-9000, 0, 0); double Max = 0; A.Run(8, [&] { Max = std::max(Max, A.F->L.X); }); CHECK(Near(Max, 600, 2)); CHECK(A.F->CM->MaxWalkSpeed == 90.f); }
	{ // Недостижимая точка: поиск на месте, а не вечное ожидание
		FScene A(400); A.P->L = FVector(-9000, 0, 0); A.AI.Fail = true; A.Emit(Ac::BoltImpact, 900); A.Run(8.2); CHECK(A.S() == St::Patrol); }
	{ // Новый болт во время поиска переносит точку и начинает отсчёт заново
		FScene A(400); A.P->L = FVector(-9000, 0, 0); A.Emit(Ac::BoltImpact, 400); A.Run(5); A.Emit(Ac::BoltImpact, 400); A.Run(5); CHECK(A.S() == St::Investigate); A.Run(3.3); CHECK(A.S() == St::Patrol); }
	{ // Стрелка ДП-5В видит тварь через Core
		FScene A(600); CHECK(Near(A.Radiation->SampleAt(FVector(), true).CreatureNeedleContribution, .5)); CHECK(A.Radiation->SampleAt(FVector(), true).DoseRateSvPerSecond == 0.f); A.F->FindComponentByClass<UAIListenerComponent>()->EndPlay(EEndPlayReason::Destroyed); A.Emit(Ac::Dynamo, 500); A.Run(.1); CHECK(A.S() == St::Patrol); }
	CHECK(FScene(100).F->Cap->Resp[ZeroCollision::SurfaceProbe] == ECR_Ignore);

	// Таблица: самопереходов нет, рывок возможен только из Stunned, все состояния выходят куда-то
	const UCreatureProfile Pr; std::set<int> From; for (const FStateTransitionRow& R : ZeroFirefly::MakeTransitions()) { CHECK(Pr.IsTransitionAllowed(R.FromState, R.ToState)); From.insert(int(R.FromState)); if (R.FromState == St::Stunned) { CHECK(R.Trigger == Tr::StunFinished); } } CHECK(From.size() == 5);
}

// CSV против значений, на которых проверялись правила
static void TestCsv()
{
	FTestWorld T; std::ifstream In(std::string(ZERO_DATA_DIR) + "DT_NoiseProfiles.csv"); std::string Line; std::getline(In, Line); CHECK(Line == "---,Action,Surface,RadiusCm,Loudness"); int N = 0;
	const std::map<std::string, Ac> Acts{ { "StepCrouch", Ac::StepCrouch }, { "StepWalk", Ac::StepWalk }, { "StepRun", Ac::StepRun }, { "BoltImpact", Ac::BoltImpact }, { "Dynamo", Ac::Dynamo } }; const std::map<std::string, ENoiseLoudness> Louds{ { "Quiet", ENoiseLoudness::Quiet }, { "Normal", ENoiseLoudness::Normal }, { "Loud", ENoiseLoudness::Loud } };
	TArray<FNoiseProfileRow*> Rows; T.NoiseTable.GetAllRows<FNoiseProfileRow>("", Rows);
	while (std::getline(In, Line)) { std::stringstream SS(Line); std::string Name, A, S, R, L; std::getline(SS, Name, ','); std::getline(SS, A, ','); std::getline(SS, S, ','); std::getline(SS, R, ','); std::getline(SS, L, ','); const ENoiseSurface Surf = S == "WaterDeep" ? ENoiseSurface::WaterDeep : ENoiseSurface::ConcreteDry; bool bFound = false;
		for (auto* Row : Rows) { if (Row->Action == Acts.at(A) && Row->Surface == Surf) { bFound = Row->RadiusCm == std::stof(R) && Row->Loudness == Louds.at(L); } } CHECK(bFound); ++N; } CHECK(N == 10);
}

int main() { TestHearing(); TestBolt(); TestBeamAndRush(); TestTimersAndShelter(); TestPatrolAndMisc(); TestCsv(); return TEST_REPORT("ai"); }
