#include "TestWorld.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Core/ZeroOverlayRules.h"
#include "Engine/Texture2D.h"
#include "Gameplay/BreathComponent.h"
#include "Gameplay/FlashlightComponent.h"
#include "Gameplay/PlayerConditionComponent.h"
#include "Gameplay/ShelterComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UI/ContextInteractWidget.h"
#include "UI/DiegeticOverlayWidget.h"
#include "UI/FloatingJoystickWidget.h"
#include "UI/LookSwipeWidget.h"

// Открывает protected-методы так же, как их вызывает Slate
template <class T> struct TOpen : public T
{
	explicit TOpen(FTestWorld& W) { this->WS = &W.World; this->LPS = &W.LP; }
	void Show() { this->NativeOnInitialized(); this->NativeConstruct(); }
	FReply Down(uint32 I, FVector2D P) { return this->NativeOnTouchStarted(FGeometry(), Ev(I, P)); }
	FReply Move(uint32 I, FVector2D P) { return this->NativeOnTouchMoved(FGeometry(), Ev(I, P)); }
	FReply Up(uint32 I) { return this->NativeOnTouchEnded(FGeometry(), Ev(I, {})); }
	void Lost(int32 I) { FCaptureLostEvent E; E.PointerIndex = I; this->NativeOnMouseCaptureLost(E); }
	void Close() { this->NativeDestruct(); }
	static FPointerEvent Ev(uint32 I, FVector2D P) { FPointerEvent E; E.I = I; E.P = P; return E; }
};
struct FStick : TOpen<UFloatingJoystickWidget> { using TOpen::TOpen; UImage Base, Knob; void Bind() { JoystickBase = &Base; JoystickKnob = &Knob; } };
struct FButton : TOpen<UContextInteractWidget> { using TOpen::TOpen; UImage Icon; UTextBlock Label; void Bind() { IconImage = &Icon; LabelText = &Label; } };
struct FOverlay : TOpen<UDiegeticOverlayWidget> { using TOpen::TOpen; UImage Img; UMaterialInstanceDynamic Mat; UProgressBar Bar; void Bind() { Img.M = &Mat; OverlayImage = &Img; BreathBar = &Bar; } };

static void TestTouch()
{
	FTestWorld T; auto* P = T.SpawnPlayer(); auto* F = P->FindComponentByClass<UFlashlightComponent>();
	FStick Stick(T); Stick.Bind(); Stick.Show(); TOpen<ULookSwipeWidget> Look(T); Look.Show(); FButton Dynamo(T); Dynamo.Bind(); Dynamo.Mode = EActionButtonMode::AlwaysVisible; Dynamo.Action = EZeroInputAction::Dynamo; Dynamo.StaticTextKey = "Action.Dynamo"; Dynamo.Show();
	CHECK(Stick.Vis == ESlateVisibility::Visible); CHECK(Stick.Base.Vis == ESlateVisibility::Hidden); CHECK(Dynamo.Label.T.Key == FString("Action.Dynamo") && Dynamo.Label.T.Table == FName("/Game/Localization/ST_UI.ST_UI"));

	// Три пальца одновременно, индексы не по порядку
	const FReply R = Stick.Down(4, { 200, 500 }); CHECK(R.H && R.Cap); CHECK(Look.Down(0, { 700, 300 }).H); CHECK(Dynamo.Down(2, { 900, 900 }).H);
	CHECK(Stick.Base.Vis == ESlateVisibility::HitTestInvisible && Stick.Base.Tr.X == 200); CHECK(!Stick.Down(6, { 100, 100 }).H); CHECK(!Stick.Move(0, { 0, 0 }).H);
	Stick.Move(4, { 200, 300 }); CHECK(Near(Stick.Knob.Tr.Y, 410)); Look.Move(0, { 720, 300 }); Look.Move(0, { 740, 310 }); T.PumpInput(.016f);
	CHECK(Near(T.PC.CR.Yaw, 6) && Near(T.PC.CR.Pitch, -1.5)); CHECK(F->GetState().bIsCrankingDynamo);
	FVector2D Move; T.Input->OnInputActionChanged.AddTest([&](EZeroInputAction A, EZeroInputPhase Ph, const FVector2D& V) { if (A == EZeroInputAction::Move && Ph == EZeroInputPhase::Ongoing) { Move = V; } });
	T.PumpInput(.016f); CHECK(Near(Move.Y, 1) && Near(Move.X, 0));

	// Отпустили обзор: остальные пальцы продолжают
	CHECK(Look.Up(0).Rel); T.PumpInput(.016f); CHECK(Near(Move.Y, 1) && F->GetState().bIsCrankingDynamo); CHECK(Look.Down(9, { 0, 0 }).H); CHECK(!Look.Up(0).H);
	Stick.Move(4, { 205, 503 }); Move = {}; T.PumpInput(.016f); CHECK(Move.IsNearlyZero()); // мёртвая зона
	// Система забрала палец
	Dynamo.Lost(4); T.PumpInput(.016f); CHECK(F->GetState().bIsCrankingDynamo); Dynamo.Lost(2); T.PumpInput(.016f); CHECK(!F->GetState().bIsCrankingDynamo); CHECK(Dynamo.Down(2, {}).H); Dynamo.Close(); T.PumpInput(.016f); T.PumpInput(.016f); CHECK(!F->GetState().bIsCrankingDynamo);
	Stick.Up(4); CHECK(Stick.Base.Vis == ESlateVisibility::Hidden); FTestWorld Empty; FStick NoRouter(Empty); NoRouter.Show(); CHECK(!NoRouter.Down(0, {}).H);
}

static void TestPrompt()
{
	FTestWorld T; T.SpawnPlayer(); UTexture2D Hand, Gear; FInteractPrompt Pr; Pr.Icon = EInteractIcon::Hand; Pr.TextKey = "Interact.Door.Open"; T.Input->SetInteractPrompt(Pr);
	FButton B(T); B.Bind(); B.Icons.Add(EInteractIcon::Hand, &Hand); B.Icons.Add(EInteractIcon::Gear, &Gear); B.Show(); // HUD создан позже подсказки
	CHECK(B.Vis == ESlateVisibility::Visible && B.Icon.T == &Hand && B.Label.T.Key == FString("Interact.Door.Open")); Pr.Icon = EInteractIcon::Gear; Pr.TextKey = "Interact.Use"; T.Input->SetInteractPrompt(Pr); CHECK(B.Icon.T == &Gear && B.Label.T.Key == FString("Interact.Use"));
	CHECK(B.Down(3, {}).H); T.Input->SetInteractPrompt(FInteractPrompt()); CHECK(B.Vis == ESlateVisibility::Collapsed); CHECK(T.Input->TryClaimPointer(3, ETouchRole::Action, {})); T.Input->ReleasePointer(3);
	T.Input->SetInteractPrompt(Pr); T.SpawnPlayer(); CHECK(B.Vis == ESlateVisibility::Collapsed); B.Close(); T.Input->SetInteractPrompt(Pr); CHECK(B.Vis == ESlateVisibility::Collapsed);
}

static void TestOverlay()
{
	FPlayerConditionState C; auto V = ZeroOverlayRules::FromCondition(C); CHECK(V.WhiteDots == 0 && V.Redness == 0 && V.GlassDrops == 0); const float G0 = V.FilmGrain;
	C.DoseSv = .49f; CHECK(ZeroOverlayRules::FromCondition(C).WhiteDots == 0); C.DoseSv = .5f; CHECK(ZeroOverlayRules::FromCondition(C).WhiteDots > 0); CHECK(ZeroOverlayRules::FromCondition(C).FilmGrain > G0);
	C.Health = 60; CHECK(ZeroOverlayRules::FromCondition(C).Redness == 0); C.Health = 59; V = ZeroOverlayRules::FromCondition(C); CHECK(V.Redness > 0 && V.GlassDrops == 0); C.Health = 29; CHECK(ZeroOverlayRules::FromCondition(C).GlassDrops > 0); C.Health = 0; C.DoseSv = 9; V = ZeroOverlayRules::FromCondition(C); CHECK(V.FilmGrain == 1 && V.Vignette == 1 && V.WhiteDots == 1 && V.Redness == 1 && V.GlassDrops == 1);

	FTestWorld T; auto* P = T.SpawnPlayer(); auto* Cond = P->FindComponentByClass<UPlayerConditionComponent>(); FRadiationSample S; S.DoseRateSvPerSecond = 1; Cond->AdvanceCondition(S, 1);
	FOverlay O(T); O.Bind(); O.Show(); CHECK(O.Vis == ESlateVisibility::HitTestInvisible); CHECK(O.Mat.Sc["WhiteDots"] > 0); const float D = O.Mat.Sc["WhiteDots"]; Cond->AdvanceCondition(S, 1); CHECK(O.Mat.Sc["WhiteDots"] > D);

	// К-05: полоска только при задержке дыхания, кнопка только в укрытии
	FButton Hold(T); Hold.Bind(); Hold.Mode = EActionButtonMode::OnlyInShelter; Hold.Action = EZeroInputAction::HoldBreath; Hold.StaticTextKey = "Action.HoldBreath"; Hold.Show(); CHECK(Hold.Vis == ESlateVisibility::Collapsed && O.Bar.Vis == ESlateVisibility::Collapsed);
	auto* Sh = P->FindComponentByClass<UShelterComponent>(); auto* Br = P->FindComponentByClass<UBreathComponent>(); Sh->EnterShelter({}); CHECK(Hold.Vis == ESlateVisibility::Visible && O.Bar.Vis == ESlateVisibility::Collapsed);
	CHECK(Hold.Down(1, {}).H); T.PumpInput(.016f); CHECK(Br->IsHolding() && O.Bar.Vis == ESlateVisibility::HitTestInvisible); Br->TickComponent(6, LEVELTICK_All, nullptr); CHECK(Near(O.Bar.Pct, .5)); Hold.Up(1); T.PumpInput(.016f); CHECK(!Br->IsHolding() && O.Bar.Vis == ESlateVisibility::Collapsed); Sh->ExitShelter(); CHECK(Hold.Vis == ESlateVisibility::Collapsed);
	O.Close(); const float W = O.Mat.Sc["WhiteDots"]; Cond->AdvanceCondition(S, .5f); CHECK(O.Mat.Sc["WhiteDots"] == W);
}

int main() { TestTouch(); TestPrompt(); TestOverlay(); return TEST_REPORT("ui"); }
