extends SceneTree
# Проверка интро и меню: godot --headless --fixed-fps 60 --path . -s tests/test_intro.gd

const STEP := 1.0 / 60.0

var intro: Intro
var played := 0
var _failed := 0
var _passed := 0


func _initialize() -> void:
	_start.call_deferred()


func _start() -> void:
	Intro.flags_path = "user://test_intro.cfg"
	_forget()
	_test_first_launch()
	_test_second_launch()
	_test_skip()
	_test_story()
	_test_frame_rates()
	_test_layout()
	_test_flashes()
	_test_texts()
	_forget()
	print("passed %d, failed %d" % [_passed, _failed])
	quit(1 if _failed or not _passed else 0)


func check(ok: bool, what: String) -> void:
	if ok:
		_passed += 1
	else:
		_failed += 1
		printerr("FAIL ", what)


func _forget() -> void:
	DirAccess.remove_absolute(ProjectSettings.globalize_path(Intro.flags_path))


func _open() -> void:
	if intro != null:
		intro.free()
	intro = (load("res://frontend.tscn") as PackedScene).instantiate()
	root.add_child(intro)
	intro.set_process(false)
	intro.play_action = func() -> void: played += 1


func _wait(seconds: float) -> void:
	for i in roundi(seconds / STEP):
		intro.advance(STEP)


func _touch(at: Vector2, pressed: bool, index := 0, canceled := false) -> void:
	var event := InputEventScreenTouch.new()
	event.index = index
	event.position = at
	event.pressed = pressed
	event.canceled = canceled
	intro._input(event)


func _tap(at: Vector2) -> void:
	_touch(at, true)
	_touch(at, false)


func _tap_button(id: StringName) -> void:
	_tap(intro.area_of(id).get_center())


func _shade() -> float:
	return (intro._material.get_shader_parameter("shade") as Color).a


func _test_first_launch() -> void:
	_open()
	check(intro.stage == Intro.Stage.HEADPHONES and intro._headphones.text == "Наденьте наушники для выживания", "сначала экран про наушники")
	_wait(30.0)
	check(intro.act == 0, "экран ждёт касания")
	check(intro.is_active(&"skip") and intro._buttons[&"skip"].visible, "«Пропустить» есть на экране наушников")
	_tap(Vector2(600, 300))
	check(intro.act == 1, "касание начинает Акт I")
	var total := 0.0
	var acts := {}
	var always := true
	while not intro.is_menu_open() and total < 60.0:
		intro.advance(STEP)
		total += STEP
		acts[intro.act] = acts.get(intro.act, 0.0) + STEP
		always = always and (intro.is_active(&"skip") or intro.is_menu_open())
	check(absf(acts[1] - 7.0) < 0.1 and absf(acts[2] - 9.0) < 0.1, "длительность актов %s" % [acts])
	check(absf(total - 18.5) < 0.1, "меню открыто на 18,5 с, вышло %.2f" % total)
	check(always, "«Пропустить» доступно всё интро")
	check(Intro.is_seen(), "флаг просмотра записан")
	_tap(Vector2(900, 300))
	check(intro.is_menu_open(), "касание мимо кнопок ничего не делает")
	_wait(3.0)
	var dark := _shade()
	check(is_zero_approx(dark), "меню поверх живого Акта III без затемнения")
	for id: StringName in [&"continue", &"settings"]:
		_tap_button(id)
		check(intro.is_menu_open(), "%s не нажимается" % id)
	_tap_button(&"play")
	check(intro.stage == Intro.Stage.LEAVING and played == 0, "«Играть» сначала затемняет")
	_wait(1.0)
	check(played == 1 and is_equal_approx(_shade(), 1.0), "«Играть» запускает игру один раз")


func _test_second_launch() -> void:
	_open()
	_tap(Vector2(600, 300))
	check(intro.act == 3 and intro.stage == Intro.Stage.ACTS, "второй запуск: сразу Акт III")
	_wait(2.6)
	check(intro.is_menu_open(), "и меню")


func _test_skip() -> void:
	for at: float in [-1.0, 0.0, 0.5, 3.0, 6.9, 7.1, 11.2, 14.0, 15.95, 17.0]:
		_forget()
		_open()
		if at >= 0.0:
			_tap(Vector2(600, 300))
			_wait(at)
		_tap_button(&"skip")
		_wait(0.45)
		check(intro.is_menu_open() and is_zero_approx(_shade()), "«Пропустить» на %.1f с открывает меню за 0,45 с" % at)
		check(intro._buttons[&"play"].modulate.a == 1.0, "кнопки видны полностью")
	check(Intro.is_seen(), "«Пропустить» записывает флаг")
	_forget()
	_open()
	var skip := intro.area_of(&"skip").get_center()
	_touch(skip, true)
	check(intro._skip < 0.0, "срабатывает по отпусканию")
	_touch(Vector2(300, 600), false)
	check(intro._skip < 0.0 and intro.act == 0, "палец увели с кнопки: ничего не происходит")
	_touch(skip, true)
	_touch(skip, false, 0, true)
	check(intro._skip < 0.0, "отменённое касание не нажимает")
	intro.notification(Node.NOTIFICATION_WM_GO_BACK_REQUEST)
	check(intro._skip >= 0.0, "системная «Назад» пропускает интро")


func _test_story() -> void:
	_open()
	_tap_button(&"skip")
	_wait(0.5)
	_tap_button(&"story")
	check(intro.stage == Intro.Stage.HEADPHONES, "«История» начинает с наушников")
	_tap(Vector2(600, 300))
	check(intro.act == 1, "«История» показывает акты тем, кто их видел")
	_wait(19.0)
	check(intro.is_menu_open(), "и возвращает в меню")
	_wait(2.0)
	var clock := intro.clock
	intro.notification(Node.NOTIFICATION_APPLICATION_PAUSED)
	check(not intro.is_processing(), "сворачивание останавливает время")
	intro.notification(Node.NOTIFICATION_APPLICATION_RESUMED)
	check(intro.is_processing(), "разворачивание продолжает")
	intro._process(40.0)
	check(intro.clock - clock < 0.11, "долгий кадр не перематывает сцену")
	intro.set_process(false)


# Переходы не должны зависеть от округления времени кадра
func _test_frame_rates() -> void:
	for fps: float in [10.0, 24.0, 30.0, 45.0, 60.0, 90.0, 120.0]:
		_open()
		_tap(Vector2(600, 300))
		for i in roundi(3.0 * fps):
			intro.advance(1.0 / fps)
		var before := played
		_tap_button(&"play")
		for i in roundi(1.5 * fps):
			intro.advance(1.0 / fps)
		check(played == before + 1, "«Играть» срабатывает при %d FPS" % fps)


func _test_layout() -> void:
	for screen: Vector2 in [Vector2(1280, 960), Vector2(1280, 720), Vector2(1600, 720)]:
		_open()
		intro.set_anchors_preset(Control.PRESET_TOP_LEFT)
		intro.size = screen
		intro._layout()
		var screen_rect := Rect2(Vector2.ZERO, screen)
		var ids: Array = intro._buttons.keys()
		for i in ids.size():
			var area := intro.area_of(ids[i])
			check(screen_rect.encloses(area) and area.size.y >= 96.0 and area.size.x >= 96.0, "%s: %s на экране и не меньше 48 dp" % [screen, ids[i]])
			for j in i:
				check(not area.intersects(intro.area_of(ids[j])), "%s и %s не перекрываются" % [ids[i], ids[j]])
		check(not Rect2(intro._device.position, intro._device.size).intersects(intro.area_of(&"skip")), "ДП-5В не закрывает «Пропустить»")


# Не чаще одной вспышки или импульса в секунду
func _test_flashes() -> void:
	_forget()
	_open()
	_tap(Vector2(600, 300))
	var rises: Array[float] = []
	var last := 0.0
	var climbing := false
	for i in roundi(18.0 / STEP):
		intro.advance(STEP)
		var flash: Variant = intro._material.get_shader_parameter("flash")
		var pulse: Variant = intro._material.get_shader_parameter("pulse")
		var light := (float(flash) + (pulse as Vector3).length()) if intro.act == 2 and flash != null else 0.0
		if light > last + 0.02 and not climbing:
			rises.append(i * STEP)
			climbing = true
		elif light <= last:
			climbing = false
		last = light
	check(rises.size() == 5, "пять вспышек: %s" % [rises])
	for i in range(1, rises.size()):
		check(rises[i] - rises[i - 1] >= 1.0, "между вспышками не меньше секунды")


func _test_texts() -> void:
	for text: Array in Intro.TEXTS:
		check(root.tr(text[3]) != text[3], "нет перевода %s" % text[3])
	for key: String in Intro.MENU.values() + ["Intro.Skip"]:
		check(root.tr(key) != key, "нет перевода %s" % key)
	_open()
	_tap(Vector2(600, 300))
	intro._enter(1, 0.0)
	_wait(2.0)
	check(intro._date.text == "25 апреля 1986 года" and intro._line.text == "Припять" and intro._line.modulate.a > 0.9, "тексты Акта I на месте")
	check(intro._loops["evening_loop"].volume_linear > 0.5 * Intro.LOUDNESS, "вечерний фон звучит")
	_wait(4.8)
	check(intro._line.modulate.a == 0.0 and not intro._loops["evening_loop"].playing, "к концу Акта I тишина")
