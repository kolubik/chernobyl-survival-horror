class_name FlashlightModel
extends RefCounted
# Правила из Source/ZeroAsh/Gameplay/FlashlightComponent.h (ТЗ-14, ТЗ-52).

const FULL_CHARGE_SECONDS := 240.0
const DYNAMO_CHARGE_PER_SECOND := 0.05
const FLICKER_BELOW := 0.25
const DIM_BELOW := 0.10
const DIM_BRIGHTNESS := 0.4

var charge := 0.4 # З1: заряд при включении 40%
var is_on := true
var is_cranking := false
var _time := 0.0


func advance(delta: float) -> void:
	_time += delta
	if is_on:
		charge -= delta / FULL_CHARGE_SECONDS
	if is_cranking:
		charge += delta * DYNAMO_CHARGE_PER_SECOND
	charge = clampf(charge, 0.0, 1.0)


func brightness() -> float:
	if not is_on or charge <= 0.0:
		return 0.0
	var value := DIM_BRIGHTNESS if charge < DIM_BELOW else 1.0
	if charge < FLICKER_BELOW and sin(_time * 23.0) + sin(_time * 37.7) > 1.2:
		value *= 0.35
	return value
