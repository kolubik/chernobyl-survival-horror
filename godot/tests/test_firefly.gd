extends "res://tests/checks.gd"
# «Светляк»: godot --headless --fixed-fps 60 --path . -s tests/test_firefly.gd

var _caught := 0


func _run() -> void:
	begin()
	firefly.caught_player.disconnect(main._on_caught)
	firefly.caught_player.connect(func() -> void: _caught += 1)
	_rules()
	await _noise()
	await _beam()
	await _rush()
	await _hunt()
	await _shelters()


func _rules() -> void:
	var R := FireflyRules
	check(R.classify_noise(S.PATROL, 0.0, 5.0) == T.NONE, "на границе радиуса не слышит")
	check(R.classify_noise(S.PATROL, 7.9, 5.0) == T.NOISE_HEARD, "обычный шум — поиск")
	check(R.classify_noise(S.PATROL, 8.0, 5.0) == T.NOISE_HUNT, "глубина 8 м — охота")
	check(R.classify_noise(S.PATROL, 0.1, 1.4) == T.NOISE_HUNT, "вплотную — охота")
	check(R.classify_noise(S.INVESTIGATE, 1.0, 5.0) == T.SEARCH_REFRESH, "в поиске обновляет цель")
	check(R.classify_noise(S.HUNT, 9.0, 1.0) == T.HUNT_REFRESH, "в охоте только обновляет")
	check(R.classify_noise(S.STUNNED, 9.0, 1.0) == T.NONE, "ослеплённый глух")
	check(R.classify_beam(S.PATROL, 15.1, 0.0, 9.0, false) == T.NONE, "дальше 15 м луч не виден")
	check(R.classify_beam(S.PATROL, 5.0, 10.1, 9.0, false) == T.NONE, "мимо конуса")
	check(R.classify_beam(S.PATROL, 6.1, 5.0, 9.0, false) == T.BEAM_FAR, "луч издали")
	check(R.classify_beam(S.PATROL, 6.0, 5.0, 0.29, false) == T.NONE, "меньше 0,3 с не слепит")
	check(R.classify_beam(S.PATROL, 6.0, 5.0, 0.3, false) == T.BEAM_POINT_BLANK, "0,3 с слепит")
	check(R.classify_beam(S.PATROL, 6.0, 5.0, 0.3, true) == T.BEAM_DURING_COOLDOWN, "во время отката не слепит")
	check(R.classify_beam(S.HUNT, 2.0, 0.0, 9.0, false) == T.HUNT_REFRESH, "в охоте луч не слепит")


func _noise() -> void:
	var here := Vector3(0, 0, -14.0)
	for row: Array in [
		[&"crouch", 1.5], [&"walk", 5.0], [&"run", 11.0], [&"dynamo", 18.0],
	]:
		for side: float in [-0.2, 0.2]:
			await arrange(S.PATROL, here, Vector3(0, 0, -1))
			var source := here + Vector3(0, 0, row[1] + side)
			firefly.receive_noise(NoiseEvent.create(row[0], false, source))
			firefly.step(DT)
			check((firefly.state != S.PATROL) == (side < 0.0), "%s на %.1f м" % [row[0], row[1] + side])
	await arrange(S.PATROL, here, Vector3(0, 0, -1))
	firefly.receive_noise(NoiseEvent.create(&"walk", false, here + Vector3(0, 0, 4)))
	run_firefly(4.0)
	check(firefly.state == S.INVESTIGATE and firefly.position.distance_to(here + Vector3(0, 0, 4)) < 0.3, "дошёл до источника шума")
	var time := run_firefly(12.0, S.PATROL)
	check(absf(time - 6.2) < 0.4, "ищет 8 с и возвращается: %.1f" % (time + 1.8))


func _beam() -> void:
	await arrange(S.PATROL, Vector3(0, 0, -10), Vector3(0, 0, -6))
	aim_at_firefly()
	await physics_frame
	var time := run_firefly(1.0, S.STUNNED)
	check(firefly.state == S.STUNNED and absf(time - 0.3) < 0.05, "луч слепит за 0,3 с: %.2f" % time)
	await arrange(S.PATROL, Vector3(-3, 0, -19.5), Vector3(0, 0, -13))
	aim_at_firefly()
	await physics_frame
	firefly.step(DT)
	check(firefly.state == S.PATROL and firefly._held == 0.0, "сквозь стену луч не действует")
	await arrange(S.PATROL, Vector3(0, 0, -13), Vector3(0, 0, -2))
	aim_at_firefly()
	await physics_frame
	firefly.step(DT)
	check(firefly.state == S.INVESTIGATE, "дальний луч зовёт на поиск")


func _rush() -> void:
	await arrange(S.PATROL, Vector3(0, 0, -11), Vector3(0, 0, -5.5))
	aim_at_firefly()
	await physics_frame
	run_firefly(1.0, S.STUNNED)
	var at := firefly.position
	run_firefly(1.4)
	check(firefly.position.distance_to(at) < 0.01 and firefly.state == S.STUNNED, "ослеплённый стоит 1,5 с")
	player.position = Vector3(1.0, 0, -5.5)
	player.flashlight.is_on = false
	run_firefly(0.3, S.HUNT)
	check(firefly.is_rushing, "после ослепления рывок")
	player.position = Vector3(-4, 0, -25) # ушёл: рывок бьёт в старое место
	var rushes := 0
	var was := false
	var farthest := 0.0
	for i in 60:
		firefly.step(DT)
		farthest = maxf(farthest, firefly.position.distance_to(at))
	check(not firefly.is_rushing and farthest > 5.0 and farthest <= 8.01, "рывок по прямой до 8 м: %.1f" % farthest)
	at = firefly.position
	run_firefly(1.0)
	check(firefly.position.distance_to(at) < 0.01, "после рывка пауза 2 с")
	check(firefly._cooldown > 0.0, "откат ослепления идёт")
	# Луч в охоте не даёт второго рывка
	await arrange(S.HUNT, Vector3(0, 0, -11), Vector3(0, 0, -6))
	firefly._go(player.position, FireflyRules.HUNT_SPEED)
	aim_at_firefly()
	for i in 60:
		firefly.step(DT)
		if firefly.is_rushing and not was:
			rushes += 1
		was = firefly.is_rushing
	check(rushes == 0 and firefly.state == S.HUNT, "в охоте луч не вызывает рывок")


func _hunt() -> void:
	await arrange(S.HUNT, Vector3(0, 0, -11), Vector3(0, 0, -5))
	_caught = 0
	firefly._go(player.position, FireflyRules.HUNT_SPEED)
	var time := 0.0
	while _caught == 0 and time < 4.0:
		firefly.step(DT)
		time += DT
	check(_caught == 1 and absf(time - 5.0 / 3.2) < 0.15, "догоняет на 3,2 м/с: %.2f с" % time)
	await arrange(S.HUNT, Vector3(-1.1, 0, -16.4), Vector3(-1.1, 0, -15.6))
	_caught = 0
	check(firefly.position.distance_to(player.position) < FireflyRules.CATCH_DISTANCE, "между ними только стена")
	firefly._try_catch()
	check(_caught == 0, "через стену не ловит")
	await arrange(S.HUNT, Vector3(0, 0, -20), Vector3(0, 0, -1))
	time = run_firefly(9.0, S.RETREAT)
	check(absf(time - 8.0) < 0.1, "теряет след через 8 с: %.1f" % time)
	run_firefly(20.0, S.PATROL)
	check(firefly.state == S.PATROL, "отходит и снова патрулирует")
	# Полный круг патруля, включая воду
	await arrange(S.PATROL, Firefly.PATROL[0], Vector3(0, 0, -1))
	player.position = Vector3(0, 50, 0)
	firefly._enter(S.PATROL, S.PATROL)
	var seen := {}
	var lowest := 0.0
	time = 0.0
	while seen.size() < Firefly.PATROL.size() and time < 180.0:
		firefly.step(DT)
		time += DT
		lowest = minf(lowest, firefly.position.y)
		for i in Firefly.PATROL.size():
			if Vector2(firefly.position.x - Firefly.PATROL[i].x, firefly.position.z - Firefly.PATROL[i].z).length() < 0.3:
				seen[i] = true
	check(seen.size() == Firefly.PATROL.size(), "обходит все точки: %d за %.0f с" % [seen.size(), time])
	check(lowest < -0.4, "идёт по дну: %.2f" % lowest)


func _shelters() -> void:
	for i in level.shelters.size():
		var shelter := level.shelters[i]
		var path := firefly.nav.find_path(Vector3(0, 0, -22), shelter.hide_point)
		check(not path.is_empty() and path[-1].distance_to(shelter.hide_point) < FireflyRules.CATCH_DISTANCE, "до укрытия %d можно дотянуться" % i)
		var near := path[-1]
		for holding: bool in [true, false]:
			await arrange(S.PATROL, near + (near - shelter.hide_point).normalized(), near)
			player.nearby = shelter
			player.interact()
			player.hold_breath(holding)
			_caught = 0
			firefly._target = near
			firefly._change(S.INVESTIGATE)
			run_firefly(5.0)
			if holding:
				check(_caught == 0 and firefly.state == S.INVESTIGATE, "с задержкой дыхания не находит, укрытие %d" % i)
				check(run_firefly(3.0, S.PATROL) < 2.0, "у укрытия ищет 6 с")
			else:
				check(_caught == 1, "дышащего находит, укрытие %d" % i)
	# Вынужденный вдох
	for distance: float in [2.8, 3.4]:
		await arrange(S.PATROL, Vector3(-4.62 + distance, 0, -18.0), Vector3(-3.4, 0, -18))
		player.nearby = level.shelters[0]
		player.interact()
		firefly.position = player.position + Vector3(distance, 0, 0)
		player.breath.start()
		player.breath.advance(12.1)
		firefly.step(DT)
		check((firefly.state == S.HUNT) == (distance < 3.0), "вынужденный вдох на %.1f м" % distance)
	var started := Time.get_ticks_usec()
	for i in 50:
		firefly.nav.find_path(Vector3(-4, 0, -25), Vector3(9.8, 0, -11))
	print("поиск длинного пути, мкс: ", (Time.get_ticks_usec() - started) / 50)
