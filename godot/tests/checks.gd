extends SceneTree
# Общая часть проверок: сцена без заставки, тварь стоит, шаги считает сама проверка.

const DT := 1.0 / 60.0
const S := FireflyRules.State
const T := FireflyRules.Trigger

var player: Player
var firefly: Firefly
var level: Level
var hud: Hud
var main: Node3D
var _failed := 0
var _passed := 0


func _initialize() -> void:
	_start.call_deferred()


func _start() -> void:
	main = (load("res://main.tscn") as PackedScene).instantiate()
	root.add_child(main)
	player = main.get_node("Player")
	firefly = main.get_node("Firefly")
	level = main.get_node("Level")
	hud = main.get_node("Ui/Hud")
	await physics_frame
	await _run()
	print("passed %d, failed %d" % [_passed, _failed])
	quit(1 if _failed or not _passed else 0)


func _run() -> void:
	pass


# Убрать заставку и оставить тварь под управлением проверки
func begin() -> void:
	hud._on_title_closed = Callable()
	main._begin()
	firefly.set_physics_process(false)


func check(ok: bool, what: String) -> void:
	if ok:
		_passed += 1
	else:
		_failed += 1
		printerr("FAIL ", what)


# Чистое начало: состояние, места, выключенный свет
func arrange(state: FireflyRules.State, creature: Vector3, at: Vector3) -> void:
	if player.shelter != null:
		player.interact()
	player.breath.is_holding = false
	player.breath.reserve = Breath.MAX_RESERVE
	player.flashlight.is_on = false
	player.flashlight.charge = 1.0
	player.position = at
	player.velocity = Vector3.ZERO
	player.move_axis = Vector2.ZERO
	player.reset_physics_interpolation()
	firefly._stop()
	firefly._signals.clear()
	firefly._held = 0.0
	firefly._cooldown = 0.0
	firefly._has_caught = false
	firefly.position = creature
	firefly._target = at
	firefly.state = state
	firefly._timer = 0.0
	await physics_frame
	await physics_frame


func aim_at_firefly() -> void:
	player._pitch = 0.0
	var to := firefly.position + Firefly.CHEST - player.position - Vector3(0, Player.EYE_HEIGHT, 0)
	player.set_view(rad_to_deg(atan2(-to.x, -to.z)), rad_to_deg(atan2(to.y, Vector2(to.x, to.z).length())))
	player.flashlight.is_on = true


func run_firefly(seconds: float, until := -1) -> float:
	var time := 0.0
	while time < seconds and firefly.state != until:
		firefly.step(DT)
		time += DT
	return time
