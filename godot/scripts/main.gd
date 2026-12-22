extends Node3D

const MIN_SCALE := 0.5
const MAX_SCALE := 0.9

@onready var _player: Player = $Player
@onready var _level: Level = $Level
@onready var _firefly: Firefly = $Firefly
@onready var _hud: Hud = $Ui/Hud

static var _title_shown := false

var _scale := MAX_SCALE
var _drip_in := 3.0
var _drip: AudioStreamPlayer3D
var _elapsed := 0.0
var _frames := 0
var _worst := 0.0


func _ready() -> void:
	Sounds.setup_bus()
	_player.position = Vector3(0.0, 0.05, -1.0)
	_player.reset_physics_interpolation()
	_player.level = _level
	Sounds.flat(self, "hum_loop", -26.0).play()
	_drip = Sounds.spatial(self, "drip", 0.0, 25.0)

	_firefly.player = _player
	_firefly.level = _level
	_firefly.nav = NavGrid.new(_level.walkable, _level.solids)
	_player.noise_made.connect(_firefly.receive_noise)
	_player.breath.forced_inhale.connect(_firefly.receive_forced_inhale)
	_firefly.caught_player.connect(_on_caught)
	_firefly.start(0)
	if _title_shown:
		_hud.player = _player
	else:
		_firefly.set_physics_process(false)
		_hud.show_title(_begin)
	get_viewport().scaling_3d_scale = _scale


func _begin() -> void:
	_title_shown = true
	_hud.player = _player
	_firefly.set_physics_process(true)


# Гибель: тварь перед лицом, темнота, сцена сначала.
func _on_caught() -> void:
	_hud.release_all()
	_hud.player = null
	_player.set_physics_process(false)
	_player.look_at_point(_firefly.position + Vector3(0, 1.75, 0), 0.22)
	await get_tree().create_timer(0.22).timeout
	_firefly.loom_over(_player.camera.global_position, -_player.camera.global_basis.z)
	_player.look_at_point(_firefly.position + Vector3(0, 1.8, 0), 0.12)
	_hud.fade_out(0.55, 0.7)
	await get_tree().create_timer(1.9).timeout
	get_tree().reload_current_scene()


func _process(delta: float) -> void:
	_drip_in -= delta
	if _drip_in <= 0.0:
		_drip_in = randf_range(2.0, 7.0)
		_drip.position = Vector3(randf_range(5.5, 11), 0, randf_range(-21, -9.5)) if randf() < 0.6 else Vector3(randf_range(-4, 4), 0, randf_range(-26, -1))
		_drip.pitch_scale = randf_range(0.8, 1.2)
		_drip.play()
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
	_hud.debug_text = "%d FPS   худший кадр %.0f мс   3D %d%%   DC %d   заряд %d%%   Светляк: %s, %d м" % [
		roundi(fps), _worst * 1000.0, roundi(_scale * 100.0),
		RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME),
		roundi(_player.flashlight.charge * 100.0),
		Firefly.NAMES[_firefly.state], roundi(_firefly.position.distance_to(_player.position))]
	_elapsed = 0.0
	_frames = 0
	_worst = 0.0
