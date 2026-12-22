class_name FireflyRules
extends RefCounted
# Числа и правила «Светляка» из UCreatureProfile и FireflyTransitions.cpp, в метрах.

enum State { PATROL, INVESTIGATE, HUNT, STUNNED, RETREAT }
enum Trigger { NONE, NOISE_HEARD, NOISE_HUNT, BEAM_FAR, BEAM_POINT_BLANK, BEAM_DURING_COOLDOWN, FORCED_INHALE, SEARCH_REFRESH, HUNT_REFRESH }

const PATROL_SPEED := 0.9
const INVESTIGATE_SPEED := 1.8
const HUNT_SPEED := 3.2
const CATCH_DISTANCE := 1.0
const HUNT_LOST_SECONDS := 8.0
const SEARCH_SECONDS := 8.0
const SEARCH_SECONDS_SHELTER := 6.0
const SHELTER_RADIUS := 3.0
const HUNT_NOISE_DEPTH := 8.0
const HUNT_NOISE_DISTANCE := 1.5
const BEAM_CLOSE := 6.0
const BEAM_FAR := 15.0
const BEAM_ANGLE := 10.0
const BEAM_HOLD_SECONDS := 0.3
const STUN_SECONDS := 1.5
const STUN_COOLDOWN := 8.0
const RUSH_SPEED := 7.0
const RUSH_DISTANCE := 8.0
const RUSH_RECOVERY := 2.0


static func classify_noise(state: State, depth: float, distance: float) -> Trigger:
	if state == State.STUNNED or depth <= 0.0:
		return Trigger.NONE
	if state == State.HUNT:
		return Trigger.HUNT_REFRESH
	if depth >= HUNT_NOISE_DEPTH or distance < HUNT_NOISE_DISTANCE:
		return Trigger.NOISE_HUNT
	return Trigger.SEARCH_REFRESH if state == State.INVESTIGATE else Trigger.NOISE_HEARD


# Преграды проверены раньше. В HUNT луч никогда не даёт нового рывка.
static func classify_beam(state: State, distance: float, angle: float, held: float, on_cooldown: bool) -> Trigger:
	if state == State.STUNNED or distance > BEAM_FAR or angle > BEAM_ANGLE:
		return Trigger.NONE
	if state == State.HUNT:
		return Trigger.HUNT_REFRESH
	if distance > BEAM_CLOSE:
		return Trigger.SEARCH_REFRESH if state == State.INVESTIGATE else Trigger.BEAM_FAR
	if held < BEAM_HOLD_SECONDS:
		return Trigger.NONE
	return Trigger.BEAM_DURING_COOLDOWN if on_cooldown else Trigger.BEAM_POINT_BLANK


# Луч в упор важнее глубокого шума, глубокий важнее обычного.
static func priority(trigger: Trigger) -> int:
	match trigger:
		Trigger.BEAM_POINT_BLANK, Trigger.BEAM_DURING_COOLDOWN: return 30
		Trigger.FORCED_INHALE, Trigger.NOISE_HUNT: return 20
		Trigger.NOISE_HEARD, Trigger.BEAM_FAR: return 10
	return 0


static func target_state(trigger: Trigger) -> State:
	match trigger:
		Trigger.BEAM_POINT_BLANK: return State.STUNNED
		Trigger.NOISE_HEARD, Trigger.BEAM_FAR: return State.INVESTIGATE
	return State.HUNT
