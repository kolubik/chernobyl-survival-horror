#include "AI/FireflyTransitions.h"

TArray<FStateTransitionRow> ZeroFirefly::MakeTransitions()
{
	using EState = ECreatureState;
	using ETrigger = ECreatureTrigger;

	TArray<FStateTransitionRow> Rows;
	const auto Add = [&Rows](std::initializer_list<EState> FromStates, ETrigger Trigger, EState ToState, int32 Priority)
	{
		for (const EState FromState : FromStates)
		{
			FStateTransitionRow Row;
			Row.FromState = FromState;
			Row.ToState = ToState;
			Row.Trigger = Trigger;
			Row.Priority = Priority;
			Rows.Add(Row);
		}
	};

	// Луч в упор важнее глубокого шума, глубокий важнее обычного.
	Add({ EState::Patrol, EState::Investigate, EState::Retreat }, ETrigger::BeamPointBlank, EState::Stunned, 30);
	Add({ EState::Patrol, EState::Investigate, EState::Retreat }, ETrigger::BeamDuringCooldown, EState::Hunt, 30);
	Add({ EState::Patrol, EState::Investigate, EState::Retreat }, ETrigger::ForcedInhale, EState::Hunt, 20);
	Add({ EState::Patrol, EState::Investigate, EState::Retreat }, ETrigger::NoiseHunt, EState::Hunt, 20);
	Add({ EState::Patrol, EState::Retreat }, ETrigger::NoiseHeard, EState::Investigate, 10);
	Add({ EState::Patrol, EState::Retreat }, ETrigger::BeamFar, EState::Investigate, 10);

	Add({ EState::Stunned }, ETrigger::StunFinished, EState::Hunt, 0);
	Add({ EState::Investigate }, ETrigger::SearchFinished, EState::Patrol, 0);
	Add({ EState::Hunt }, ETrigger::HuntLost, EState::Retreat, 0);
	Add({ EState::Retreat }, ETrigger::RetreatFinished, EState::Patrol, 0);
	return Rows;
}
