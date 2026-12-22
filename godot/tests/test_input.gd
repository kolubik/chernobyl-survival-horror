extends SceneTree
# Проверка касаний и фонарика: godot --headless --path . -s tests/test_input.gd

var _failed := 0
var _passed := 0
var _hud: Hud


func _initialize() -> void:
	_run.call_deferred()


func _check(ok: bool, what: String) -> void:
	if ok:
		_passed += 1
	else:
		_failed += 1
		printerr("FAIL ", what)


func _touch(index: int, at: Vector2, pressed: bool) -> void:
	var event := InputEventScreenTouch.new()
	event.index = index
	event.position = at
	event.pressed = pressed
	_hud._input(event)


func _drag(index: int, at: Vector2, relative: Vector2) -> void:
	var event := InputEventScreenDrag.new()
	event.index = index
	event.position = at
	event.relative = relative
	_hud._input(event)


func _run() -> void:
	var main: Node3D = (load("res://main.tscn") as PackedScene).instantiate()
	root.add_child(main)
	await process_frame
	var player: Player = main.get_node("Player")
	_hud = main.get_node("Ui/Hud")
	_check(root.tr("Action.Dynamo") == "Крутить динамо", "строка из таблицы")

	# Три пальца сразу
	var start := Vector2(250, 450)
	_touch(3, start, true)
	_touch(0, Vector2(900, 200), true)
	_touch(1, _hud.dynamo_center(), true)
	_drag(3, start + Vector2(0, -300), Vector2.ZERO)
	_check(player.move_axis.is_equal_approx(Vector2(0, 1)), "джойстик вперёд")
	_check(player.flashlight.is_cranking, "динамо удерживается")
	var yaw := player._yaw
	_drag(0, Vector2(1000, 200), Vector2(100, 0))
	_check(is_equal_approx(player._yaw, yaw - deg_to_rad(15)), "свайп 100 единиц = 15 градусов")
	_drag(3, start + Vector2(5, 5), Vector2.ZERO)
	_check(player.move_axis == Vector2.ZERO, "мёртвая зона")
	_drag(3, start + Vector2(0, -300), Vector2.ZERO)
	_touch(0, Vector2.ZERO, false)
	_check(player.move_axis.y == 1.0 and player.flashlight.is_cranking, "отпускание обзора не трогает остальное")
	player.set_view(0, 0)

	var z := player.position.z
	for i in 60:
		await physics_frame
	_check(absf(z - player.position.z - 1.75) < 0.2, "за секунду около 1,75 м: %.2f" % (z - player.position.z))
	_hud._notification(Node.NOTIFICATION_APPLICATION_FOCUS_OUT)
	_check(player.move_axis == Vector2.ZERO and not player.flashlight.is_cranking, "сворачивание отпускает всё")

	# Пройти коридор и комнату насквозь: стены держат, проём проходим
	player.move_axis = Vector2(0, 1)
	Engine.time_scale = 4.0
	for i in 300:
		await physics_frame
	_check(player.position.z < -20.0 and player.position.z > -26.2, "прошёл в комнату: %.1f" % player.position.z)
	_check(absf(player.position.y) < 0.1, "стоит на полу")
	Engine.time_scale = 1.0

	_touch(5, _hud.flashlight_center(), true)
	_touch(5, _hud.flashlight_center(), false)
	_check(not player.flashlight.is_on, "кнопка фонарика")

	var light := FlashlightModel.new()
	light.advance(120.0)
	_check(is_zero_approx(light.charge), "0,4 заряда кончаются до 120 с")
	_check(light.brightness() == 0.0, "пустой не светит")
	light.is_on = false
	light.is_cranking = true
	light.advance(2.0)
	_check(is_equal_approx(light.charge, 0.1), "динамо даёт 5% в секунду")
	light.is_on = true
	light.charge = 0.05
	light._time = 0.0
	_check(is_equal_approx(light.brightness(), 0.4), "ниже 10% тускнеет")
	print("passed %d, failed %d" % [_passed, _failed])
	quit(1 if _failed else 0)
