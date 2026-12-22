extends "res://tests/checks.gd"
# Проверка касаний и фонарика: godot --headless --fixed-fps 60 --path . -s tests/test_input.gd


func _touch(index: int, at: Vector2, pressed: bool) -> void:
	var event := InputEventScreenTouch.new()
	event.index = index
	event.position = at
	event.pressed = pressed
	hud._input(event)


func _drag(index: int, at: Vector2, relative: Vector2) -> void:
	var event := InputEventScreenDrag.new()
	event.index = index
	event.position = at
	event.relative = relative
	hud._input(event)


func _run() -> void:
	check(hud._title.text == "Наденьте наушники для выживания", "экран про наушники")
	check(hud.player == null and not firefly.is_physics_processing(), "до касания игра ждёт")
	_touch(0, Vector2(600, 300), true)
	_touch(0, Vector2(600, 300), false)
	check(hud.player == player and firefly.is_physics_processing(), "касание начинает игру")
	firefly.set_physics_process(false)
	firefly.position = Vector3(0, 40, 0)
	check(root.tr("Action.Dynamo") == "Крутить динамо", "строка из таблицы")

	# Три пальца сразу
	var start := Vector2(250, 450)
	_touch(3, start, true)
	_touch(0, Vector2(900, 200), true)
	_touch(1, hud.center_of(&"dynamo"), true)
	_drag(3, start + Vector2(0, -300), Vector2.ZERO)
	check(player.move_axis.is_equal_approx(Vector2(0, 1)), "джойстик вперёд")
	check(player.flashlight.is_cranking, "динамо удерживается")
	var yaw := player._yaw
	_drag(0, Vector2(1000, 200), Vector2(100, 0))
	check(is_equal_approx(player._yaw, yaw - deg_to_rad(15)), "свайп 100 единиц = 15 градусов")
	_drag(3, start + Vector2(5, 5), Vector2.ZERO)
	check(player.move_axis == Vector2.ZERO, "мёртвая зона")
	_drag(3, start + Vector2(0, -300), Vector2.ZERO)
	_touch(0, Vector2.ZERO, false)
	check(player.move_axis.y == 1.0 and player.flashlight.is_cranking, "отпускание обзора не трогает остальное")
	player.set_view(0, 0)

	var z := player.position.z
	for i in 60:
		await physics_frame
	check(absf(z - player.position.z - 1.75) < 0.2, "за секунду около 1,75 м: %.2f" % (z - player.position.z))
	hud._notification(Node.NOTIFICATION_APPLICATION_FOCUS_OUT)
	check(player.move_axis == Vector2.ZERO and not player.flashlight.is_cranking, "сворачивание отпускает всё")

	# Пройти коридор и комнату насквозь: стены держат, проём проходим
	player.move_axis = Vector2(0, 1)
	for i in 900:
		await physics_frame
	check(player.position.z < -20.0 and player.position.z > -26.2, "прошёл в комнату: %.1f" % player.position.z)
	check(absf(player.position.y) < 0.1, "стоит на полу")

	_touch(5, hud.center_of(&"flashlight"), true)
	_touch(5, hud.center_of(&"flashlight"), false)
	check(not player.flashlight.is_on, "кнопка фонарика")

	# Бег держится, приседание переключается, палец на беге поворачивает камеру
	_touch(6, hud.center_of(&"run"), true)
	yaw = player._yaw
	_drag(6, hud.center_of(&"run"), Vector2(100, 0))
	check(player.wants_run and not is_equal_approx(player._yaw, yaw), "бег и поворот одним пальцем")
	_touch(6, Vector2.ZERO, false)
	check(not player.wants_run, "отпустил — шаг")
	for expected: bool in [true, false]:
		_touch(7, hud.center_of(&"crouch"), true)
		_touch(7, hud.center_of(&"crouch"), false)
		check(player.is_crouching == expected, "приседание: %s" % expected)
	for id: StringName in Hud.KEYS:
		for other: StringName in Hud.KEYS:
			var both := id != other and [id, other] != [&"run", &"breath"] and [id, other] != [&"breath", &"run"]
			if both:
				check(hud.center_of(id).distance_to(hud.center_of(other)) >= Hud.BUTTON * 2.4, "кнопки не пересекаются: %s, %s" % [id, other])

	var light := FlashlightModel.new()
	light.advance(120.0)
	check(is_zero_approx(light.charge), "0,4 заряда кончаются до 120 с")
	check(light.brightness() == 0.0, "пустой не светит")
	light.is_on = false
	light.is_cranking = true
	light.advance(2.0)
	check(is_equal_approx(light.charge, 0.1), "динамо даёт 5% в секунду")
	light.is_on = true
	light.charge = 0.05
	light._time = 0.0
	check(is_equal_approx(light.brightness(), 0.4), "ниже 10% тускнеет")
