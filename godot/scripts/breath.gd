class_name Breath
extends RefCounted
# Правила из Source/ZeroAsh/Gameplay/BreathComponent.h.

const MAX_RESERVE := 12.0
const RECOVERY_DELAY := 1.0
const RECOVERY_RATE := 1.5
const MIN_TO_HOLD := 4.0

signal forced_inhale

var reserve := MAX_RESERVE
var is_holding := false
var _delay := 0.0


func start() -> bool:
	if not is_holding and reserve >= MIN_TO_HOLD:
		is_holding = true
	return is_holding


func stop() -> void:
	if is_holding:
		is_holding = false
		_delay = RECOVERY_DELAY


func advance(delta: float) -> void:
	if is_holding:
		reserve = maxf(reserve - delta, 0.0)
		if reserve <= 0.0:
			stop()
			forced_inhale.emit()
		return
	var recovery := maxf(delta - _delay, 0.0)
	_delay = maxf(_delay - delta, 0.0)
	reserve = minf(reserve + RECOVERY_RATE * recovery, MAX_RESERVE)
