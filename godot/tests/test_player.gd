extends "res://tests/checks.gd"
# Движение, вода, шум, укрытия, дыхание: godot --headless --fixed-fps 60 --path . -s tests/test_player.gd

var _events: Array[NoiseEvent] = []


func _run() -> void:
	begin()
	player.noise_made.connect(func(event: NoiseEvent) -> void: _events.append(event))
	await _speeds()
	await _dynamo()
	await _loop()
	await _shelter()
	_breath()


func _measure(at: Vector3, yaw: float, crouch: bool, run: bool) -> float:
	await arrange(S.PATROL, Firefly.PATROL[0], at)
	if player.is_crouching != crouch:
		player.toggle_crouch()
	player.wants_run = run
	player.set_view(yaw, 0)
	player.move_axis = Vector2(0, 1)
	for i in 30:
		await physics_frame
	_events.clear()
	var from := player.position
	for i in 60:
		await physics_frame
	var distance := Vector2(player.position.x - from.x, player.position.z - from.z).length()
	player.move_axis = Vector2.ZERO
	return distance


func _speeds() -> void:
	for row: Array in [
		[false, true, false, 0.9, 1.5], [false, false, false, 1.8, 5.0], [false, false, true, 3.6, 11.0],
		[true, true, false, 0.6, 5.0], [true, false, false, 1.2, 11.0], [true, false, true, 2.2, 20.0],
	]:
		var at := Vector3(5.9, -0.4, -12.5) if row[0] else Vector3(0, 0, -1)
		var speed: float = await _measure(at, 0.0, row[1], row[2])
		check(absf(speed - row[3]) < 0.06, "скорость %.1f, вышло %.2f" % [row[3], speed])
		for i in 90:
			player.move_axis = Vector2(0, 1)
			await physics_frame
		check(not _events.is_empty() and is_equal_approx(_events[0].radius, row[4]), "шум шага %.1f м, событий %d" % [row[4], _events.size()])
	player.wants_run = false
	await arrange(S.PATROL, Firefly.PATROL[0], Vector3(0, 0, -1))
	for i in 20:
		await physics_frame
	_events.clear()
	for i in 60:
		await physics_frame
	check(_events.is_empty(), "стоящий не шумит")


func _dynamo() -> void:
	player.flashlight.is_cranking = true
	_events.clear()
	for i in 72:
		await physics_frame
	player.flashlight.is_cranking = false
	check(_events.size() == 3 and _events[0].radius == 18.0, "динамо сразу и каждые 0,5 с: %d" % _events.size())


# Обойти круг ногами: проходы, пандусы и островок проходимы
func _loop() -> void:
	await arrange(S.PATROL, Vector3(0, 0, -1), Vector3(0, 0, -8))
	firefly.position = Vector3(0, 40, 0)
	player.wants_run = true
	var highest := -1.0
	var was_wet := false
	for goal: Vector3 in [Vector3(0, 0, -10.15), Vector3(4, 0, -10.15), Vector3(7.7, 0, -10.15), Vector3(7.7, 0, -12.7), Vector3(8.7, 0, -15.4), Vector3(8.7, 0, -19.6), Vector3(3.4, 0, -19.6), Vector3(0, 0, -19.6), Vector3(0, 0, -14)]:
		var frames := 0
		while Vector2(goal.x - player.position.x, goal.z - player.position.z).length() > 0.3 and frames < 400:
			player.set_view(rad_to_deg(atan2(player.position.x - goal.x, player.position.z - goal.z)), 0)
			player.move_axis = Vector2(0, 1)
			await physics_frame
			frames += 1
			was_wet = was_wet or Level.is_water(player.position)
			if goal.is_equal_approx(Vector3(7.7, 0, -12.7)):
				highest = maxf(highest, player.position.y)
		check(frames < 400, "дошёл до %s, стоит в %s" % [goal, player.position])
	player.move_axis = Vector2.ZERO
	player.wants_run = false
	check(was_wet, "был в воде")
	check(highest > 0.05 and not Level.is_water(Vector3(7.7, 0.13, -12.7)), "на островке сухо: %.2f" % highest)


func _shelter() -> void:
	for i in level.shelters.size():
		var shelter := level.shelters[i]
		var front := shelter.hide_point + Basis(Vector3.UP, deg_to_rad(shelter.yaw_degrees)) * Vector3(0, 0, -1.3)
		await arrange(S.PATROL, Vector3(0, 0, -1), front)
		player.set_view(shelter.yaw_degrees, 0)
		await physics_frame
		await physics_frame
		check(player.nearby == null, "спиной к укрытию подсказки нет")
		var to := shelter.center - front - Vector3(0, Player.EYE_HEIGHT, 0)
		player.set_view(shelter.yaw_degrees + 180.0, rad_to_deg(atan2(to.y, Vector2(to.x, to.z).length())))
		await physics_frame
		await physics_frame
		check(player.nearby == shelter and hud.is_shown(&"interact"), "подсказка у укрытия %d" % i)
		check(not player.breath.is_holding and not hud.is_shown(&"breath"), "задержки вне укрытия нет")
		player.interact()
		check(player.shelter == shelter and not player.is_hidden(), "спрятался")
		player.move_axis = Vector2(0, 1)
		for k in 30:
			await physics_frame
		check(player.position.is_equal_approx(shelter.hide_point), "в укрытии не ходит")
		check(hud.is_shown(&"breath") and not hud.is_shown(&"run"), "кнопки в укрытии")
		player.move_axis = Vector2.ZERO
		player.hold_breath(true)
		check(player.is_hidden(), "затаился")
		player.interact()
		check(player.shelter == null and not player.breath.is_holding, "вышел и дышит")
		check(player.position.distance_to(front) < 0.1, "вышел туда, откуда вошёл")


func _breath() -> void:
	var breath := Breath.new()
	var inhales := [0]
	breath.forced_inhale.connect(func() -> void: inhales[0] += 1)
	breath.start()
	breath.advance(11.9)
	check(breath.is_holding and inhales[0] == 0, "держит 12 с")
	breath.advance(0.2)
	check(not breath.is_holding and inhales[0] == 1, "вынужденный вдох один раз")
	check(not breath.start(), "без запаса не задержать")
	breath.advance(1.0)
	check(is_zero_approx(breath.reserve), "секунду не восстанавливается")
	breath.advance(2.7)
	check(breath.reserve > 4.0 and breath.start(), "с 4 с можно снова")
