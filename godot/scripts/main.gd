extends Node3D

const MIN_SCALE := 0.5
const MAX_SCALE := 0.9

@onready var _player: Player = $Player
@onready var _level: Level = $Level
@onready var _hud: Hud = $Ui/Hud

var _scale := MAX_SCALE
var _elapsed := 0.0
var _frames := 0
var _worst := 0.0


func _ready() -> void:
	_player.position = Vector3(0.0, 0.05, -1.0)
	_player.reset_physics_interpolation()
	_hud.player = _player
	get_viewport().scaling_3d_scale = _scale


func _process(delta: float) -> void:
	_level.set_flashlight_spot(_player.light_spot)
	_elapsed += delta
	_frames += 1
	_worst = maxf(_worst, delta)
	if _elapsed < 1.0:
		return
	var fps := _frames / _elapsed
	# Модель телефона заранее неизвестна: держим от 30 FPS, уменьшая разрешение сцены.
	if fps < 32.0 and _scale > MIN_SCALE and Time.get_ticks_msec() > 4000:
		_scale = maxf(MIN_SCALE, _scale - 0.08)
		get_viewport().scaling_3d_scale = _scale
	_hud.debug_text = "%d FPS   худший кадр %.0f мс   3D %d%%   DC %d   заряд %d%%" % [
		roundi(fps), _worst * 1000.0, roundi(_scale * 100.0),
		RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME),
		roundi(_player.flashlight.charge * 100.0)]
	_elapsed = 0.0
	_frames = 0
	_worst = 0.0
