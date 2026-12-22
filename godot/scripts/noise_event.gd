class_name NoiseEvent
extends RefCounted
# Радиусы из docs/data/DT_NoiseProfiles.csv, в метрах: [сухой бетон, глубокая вода].

const RADII := {
	&"crouch": [1.5, 5.0],
	&"walk": [5.0, 11.0],
	&"run": [11.0, 20.0],
	&"dynamo": [18.0, 18.0],
}
const DYNAMO_INTERVAL := 0.5

var action: StringName
var position := Vector3.ZERO
var radius := 0.0


static func create(at_action: StringName, in_water: bool, at: Vector3) -> NoiseEvent:
	var event := NoiseEvent.new()
	event.action = at_action
	event.position = at
	event.radius = RADII[at_action][1 if in_water else 0]
	return event


# Глубина: на сколько метров слушатель внутри радиуса.
func depth(listener: Vector3) -> float:
	return radius - position.distance_to(listener)
