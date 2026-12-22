#include "Core/ZeroCoreDataAssets.h"
#include "Core/ZeroCoreInterfaces.h"
#include "TestKit.h"
#include <cmath>

using S = ECreatureState; using T = ECreatureTrigger; using A = ENoiseAction; using L = ENoiseLoudness;

static T Noise(const UCreatureProfile& P, S State, A Action, L Loud, float Radius, float Dist, float Barrier = 1.f, bool bHit = false)
{
	FNoiseEvent E; E.Action = Action; E.Loudness = Loud; E.RadiusCm = Radius; E.bDirectHit = bHit;
	return P.ClassifyNoise(State, E, E.ComputeDepthCm(FVector(Dist, 0, 0), Barrier), Dist);
}

int main()
{
	UCreatureProfile Firefly; UCreatureProfile Echo; Echo.RepeatNoiseHuntDistanceCm = 600; Echo.bReactsToLightBeam = false;

	CHECK(Firefly.InvestigateTimings.GetDuration(false) == 8.f);
	CHECK(Firefly.InvestigateTimings.GetDuration(true) == 6.f);

	// Динамо: 10 м граница Hunt, дверь вдвое сокращает радиус
	CHECK(Noise(Firefly, S::Patrol, A::Dynamo, L::Loud, 1800, 1000) == T::NoiseHunt);
	CHECK(Noise(Firefly, S::Patrol, A::Dynamo, L::Loud, 1800, 1010) == T::NoiseHeard);
	CHECK(Noise(Firefly, S::Patrol, A::Dynamo, L::Loud, 1800, 1800) == T::None);
	CHECK(Noise(Firefly, S::Patrol, A::Dynamo, L::Loud, 1800, 890, .5f) == T::NoiseHeard);
	CHECK(Noise(Firefly, S::Patrol, A::Dynamo, L::Loud, 1800, 910, .5f) == T::None);

	// Болт: отвлекает везде, кроме Hunt
	CHECK(Noise(Firefly, S::Patrol, A::BoltImpact, L::Normal, 1600, 100) == T::NoiseHeard);
	CHECK(Noise(Firefly, S::Retreat, A::BoltImpact, L::Normal, 1600, 100) == T::NoiseHeard);
	CHECK(Noise(Echo, S::Stalk, A::BoltImpact, L::Normal, 1600, 100) == T::NoiseHeard);
	CHECK(Noise(Echo, S::Investigate, A::BoltImpact, L::Normal, 1600, 100) == T::SearchRefresh);
	CHECK(Noise(Firefly, S::Hunt, A::BoltImpact, L::Normal, 1600, 100) == T::None);
	CHECK(Noise(Firefly, S::Hunt, A::BoltImpact, L::Normal, 1600, 900) == T::None);
	CHECK(Noise(Firefly, S::Patrol, A::BoltImpact, L::Normal, 1600, 10, 1, true) == T::NoiseHunt);
	CHECK(Noise(Firefly, S::Hunt, A::BoltImpact, L::Normal, 1600, 10, 1, true) == T::HuntRefresh);
	CHECK(Noise(Firefly, S::Hunt, A::StepWalk, L::Normal, 500, 100) == T::HuntRefresh);

	// Тихий и повторный шум
	CHECK(Noise(Echo, S::Investigate, A::StepCrouch, L::Quiet, 500, 400) == T::SearchRefresh);
	CHECK(Noise(Echo, S::Investigate, A::StepCrouch, L::Quiet, 500, 140) == T::NoiseHunt);
	CHECK(Noise(Echo, S::Investigate, A::StepWalk, L::Normal, 1100, 590) == T::NoiseHunt);
	CHECK(Noise(Firefly, S::Investigate, A::StepWalk, L::Normal, 1100, 590) == T::SearchRefresh);

	// Луч
	CHECK(Firefly.ClassifyBeam(S::Patrol, 600, 10, .3f, false) == T::BeamPointBlank);
	CHECK(Firefly.ClassifyBeam(S::Patrol, 600, 10, .2f, false) == T::None);
	CHECK(Firefly.ClassifyBeam(S::Patrol, 600, 11, 1, false) == T::None);
	CHECK(Firefly.ClassifyBeam(S::Patrol, 900, 5, 1, false) == T::BeamFar);
	for (S State : { S::Patrol, S::Investigate, S::Retreat }) { CHECK(Firefly.ClassifyBeam(State, 300, 0, 1, true) == T::BeamDuringCooldown); }
	CHECK(Firefly.ClassifyBeam(S::Hunt, 300, 0, 1, true) == T::HuntRefresh);
	CHECK(Firefly.ClassifyBeam(S::Hunt, 300, 0, 1, false) == T::HuntRefresh);
	CHECK(Echo.ClassifyBeam(S::Patrol, 300, 0, 1, false) == T::None);

	// Рывок
	CHECK(!Firefly.IsTransitionAllowed(S::Hunt, S::Hunt));
	CHECK(!Firefly.IsTransitionAllowed(S::Patrol, S::Stalk));
	CHECK(Firefly.ShouldStartRush(S::Stunned, S::Hunt));
	for (S State : { S::Patrol, S::Investigate, S::Retreat, S::Hunt }) { CHECK(!Firefly.ShouldStartRush(State, S::Hunt)); }

	// Мультитач
	FTouchPointerMap M;
	CHECK(M.TryBind(0, ETouchRole::Move, {})); CHECK(M.TryBind(1, ETouchRole::Look, {})); CHECK(M.TryBind(2, ETouchRole::Action, {})); CHECK(M.TryBind(3, ETouchRole::Action, {}));
	CHECK(!M.TryBind(0, ETouchRole::Action, {})); CHECK(!M.TryBind(4, ETouchRole::Move, {}));
	CHECK(M.Release(0)); CHECK(!M.Release(0)); CHECK(M.FindRole(1) == ETouchRole::Look); CHECK(M.FindRole(2) == ETouchRole::Action); CHECK(M.FindRole(0) == ETouchRole::None);
	M.ReleaseAll(); CHECK(M.Bindings.Num() == 0);

	// Снимок (П-18)
	const FSaveSnapshot Snap;
	CHECK(Snap.SaveVersion == 1 && Snap.DoseSv == 0.f && Snap.HealthHp == 100.f && Snap.PsiPercent == 0.f && Snap.FilterSecondsRemaining == 180.f && !Snap.bIsBleeding);

	const FBeamSample Beam; CHECK(std::fabs(Beam.GetAngleToPointDegrees(FVector(100, 100, 0)) - 45) < .01);
	CHECK(ZeroCollision::SurfaceProbe == ECC_GameTraceChannel1);
	return TEST_REPORT("core");
}
