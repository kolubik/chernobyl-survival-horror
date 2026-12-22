class_name Intro
extends Control
# Экран про наушники, три акта хронологии и Главное меню (ТЗ-45, ТЗ-08, ТЗ-73).
# Раскадровка: docs/intro_chronology_spec.md. Меню — продолжение Акта III, а не отдельный экран.

enum Stage { HEADPHONES, ACTS, LEAVING }

const LENGTH: Array[float] = [0.0, 7.0, 9.0, INF]
const MENU_AT := 2.5 # от начала Акта III
const LOUDNESS := 0.6 # запас, чтобы взрыв, диктор и счётчик вместе не перегружали звук
const SKIP_HALF := 0.2 # «Пропустить»: затемнение и проявление, вместе 0,4 с
const LAYERS := {
	1: { "sky": "act1_sky", "far": "act1_city", "mid": "act1_windows", "near": "act1_near" },
	2: { "sky": "act2_sky", "far": "act2_plant", "mid": "act2_sarcophagus", "near": "act2_dome" },
	3: { "sky": "act3_sky", "far": "act3_city", "mid": "act3_branches", "near": "act3_frame" },
}
# акт, от, до, ключ, это дата
const TEXTS := [
	[1, 1.0, 4.0, "Intro.Act1.Date", true], [1, 1.0, 4.0, "Intro.Act1.Place", false], [1, 4.0, 6.5, "Intro.Act1.Line", false],
	[2, 0.0, 3.6, "Intro.Act2.Date1986", true], [2, 1.0, 3.6, "Intro.Act2.Explosion", false],
	[2, 3.6, 6.5, "Intro.Act2.Date2012", true], [2, 4.2, 6.5, "Intro.Act2.Second", false],
	[2, 6.5, 8.5, "Intro.Act2.Announcer", false],
	[3, 0.0, 3.5, "Intro.Act3.Date", true], [3, 1.5, 4.0, "Intro.Act3.Line", false],
]
# акт, время, звук, громкость
const SHOTS := [
	[1, 1.0, "clock_tick", 0.35], [1, 2.0, "clock_tick", 0.35], [1, 3.0, "clock_tick", 0.4], [1, 4.0, "clock_tick", 0.6],
	[1, 5.0, "clock_tick", 0.75], [1, 6.0, "clock_tick", 0.9],
	[2, 0.05, "blast_far", 0.7], [2, 4.2, "blast_second", 0.7], [2, 6.5, "announcer", 0.65], [3, 2.2, "drip", 0.5],
]
# Громкость петель по акту: точки (время, громкость), после последней держится её значение
const LOOPS := {
	"evening_loop": { 1: [Vector2(0, 0), Vector2(1, 0.6), Vector2(4, 0.6), Vector2(6.4, 0.2), Vector2(6.5, 0)] },
	"hum_loop": {
		2: [Vector2(1, 0), Vector2(2.4, 0.5), Vector2(3.55, 0.6), Vector2(3.6, 0), Vector2(4.6, 0), Vector2(6, 0.5), Vector2(8.45, 0.5), Vector2(8.5, 0)],
		3: [Vector2(1.5, 0), Vector2(3, 0.22)] },
	"geiger_loop": { 2: [Vector2(4.8, 0), Vector2(5.3, 0.12), Vector2(6.8, 0.42), Vector2(8.45, 0.5), Vector2(8.5, 0)] },
	"wind_loop": { 3: [Vector2(0, 0), Vector2(1.5, 0.55)] },
	"breath_loop": { 3: [Vector2(0.3, 0), Vector2(1.5, 0.3)] },
}
const GREEN := Vector3(0.294, 1.0, 0.506)
const AMBER := Vector3(0.851, 0.51, 0.169)
const PULSES := [[5.3, GREEN], [6.4, AMBER], [7.5, GREEN]]
const BROWN := Color(0.16, 0.10, 0.062)
const INK := Color(0.88, 0.85, 0.78)
# Высота холста 720 соответствует 360–411 dp, поэтому 48 dp — это до 96 единиц.
const ROW := 96.0
const MENU := { &"play": "Menu.Play", &"continue": "Menu.Continue", &"settings": "Menu.Settings", &"story": "Menu.Story" }
# «Продолжить»: сохранений в пробе нет. «Настройки»: состав экрана не задан (В-6).
const DISABLED: Array[StringName] = [&"continue", &"settings"]

static var flags_path := "user://settings.cfg"

var stage := Stage.HEADPHONES
var act := 0
var clock := 0.0
var play_action := func() -> void: get_tree().change_scene_to_file("res://main.tscn")

var _scene_time := 0.0
var _skip := -1.0 # время с нажатия «Пропустить»
var _leave := 0.0
var _has_left := false
var _is_replay := false # «История» показывает акты и тем, кто их видел
var _finger := -1
var _pressed := &""
var _drip_in := 5.0
var _material := ShaderMaterial.new()
var _device := TextureRect.new()
var _needle := Control.new()
var _headphones := Label.new()
var _date := Label.new()
var _line := Label.new()
var _buttons := {} # имя -> Label
var _loops := {} # звук -> AudioStreamPlayer
var _shots: Array[AudioStreamPlayer] = []


func _ready() -> void:
	get_tree().quit_on_go_back = false
	set_anchors_preset(PRESET_FULL_RECT)
	_material.shader = load("res://shaders/intro.gdshader")
	var frame := ColorRect.new()
	frame.material = _material
	frame.set_anchors_preset(PRESET_FULL_RECT)
	add_child(frame)
	_material.set_shader_parameter("ash", load("res://assets/intro/ash.webp"))

	_device.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	_device.visible = false
	add_child(_device)
	_needle.draw.connect(_draw_needle)
	_device.add_child(_needle)

	for id: StringName in MENU:
		_add_button(id, MENU[id], 32)
	_add_button(&"skip", "Intro.Skip", 22)
	for label: Label in [_headphones, _date, _line]:
		label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		label.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
		_style(label, 34 if label == _headphones else 26)
		add_child(label)
	_date.add_theme_font_size_override("font_size", 20)
	_date.add_theme_color_override("font_color", Color(0.80, 0.62, 0.42))
	_headphones.text = tr("Headphones.Title")

	for id: String in LOOPS:
		_loops[id] = _sound(id)
	for node: Node in find_children("*", "Control", true, false):
		(node as Control).mouse_filter = MOUSE_FILTER_IGNORE
	resized.connect(_layout)
	_layout()
	_request(3)
	if not is_seen():
		_request(1)
	_update()


static func is_seen() -> bool:
	var file := ConfigFile.new()
	return file.load(flags_path) == OK and file.get_value("intro", "seen", false)


static func _mark_seen() -> void:
	if is_seen():
		return
	var file := ConfigFile.new()
	file.load(flags_path)
	file.set_value("intro", "seen", true)
	file.save(flags_path)


func is_menu_open() -> bool:
	return stage == Stage.ACTS and act == 3 and clock >= MENU_AT and _skip < 0.0


# --- Ход времени ---

func _process(delta: float) -> void:
	# После сворачивания приходит один огромный кадр: время не должно убежать
	advance(minf(delta, 0.1))


func advance(delta: float) -> void:
	_scene_time += delta
	if _skip >= 0.0:
		var before := _skip
		_skip += delta
		if before < SKIP_HALF and _skip >= SKIP_HALF:
			_enter(3, MENU_AT + 1.5)
		if _skip >= SKIP_HALF * 2.0:
			_skip = -1.0
	elif stage == Stage.LEAVING:
		_leave += delta
		if _leave >= 0.5 and not _has_left:
			_has_left = true
			get_tree().quit_on_go_back = true
			play_action.call()
	if stage == Stage.ACTS:
		_run_act(delta)
	_update()


func _run_act(delta: float) -> void:
	var before := clock
	clock += delta
	for shot: Array in SHOTS:
		if shot[0] == act and before < shot[1] and clock >= shot[1] and _skip < 0.0:
			_play_shot(shot[2], shot[3])
	if clock >= LENGTH[act]:
		_enter(act + 1, clock - LENGTH[act])
	if act == 3 and clock >= MENU_AT:
		_mark_seen()
		_drip_in -= delta
		if _drip_in <= 0.0:
			_drip_in = randf_range(3.0, 8.0)
			_play_shot("drip", randf_range(0.25, 0.5))


func _enter(next: int, at: float) -> void:
	stage = Stage.ACTS
	act = next
	clock = at
	var layers: Dictionary = LAYERS[act]
	for slot: String in layers:
		_material.set_shader_parameter(slot, _take(layers[slot]))
	for other: int in LAYERS: # пропущенные акты не держим в памяти
		if other != act and act == 3:
			for id: String in LAYERS[other].values():
				if ResourceLoader.load_threaded_get_status(_path(id)) == ResourceLoader.THREAD_LOAD_LOADED:
					ResourceLoader.load_threaded_get(_path(id))
	_material.set_shader_parameter("act", act)
	if act == 2:
		_device.texture = _take("act2_dosimeter")
	else:
		_device.texture = null
	if act == 1:
		_request(2)


func _path(id: String) -> String:
	return "res://assets/intro/%s.webp" % id


func _take(id: String) -> Texture2D:
	if ResourceLoader.load_threaded_get_status(_path(id)) in [ResourceLoader.THREAD_LOAD_IN_PROGRESS, ResourceLoader.THREAD_LOAD_LOADED]:
		return ResourceLoader.load_threaded_get(_path(id))
	return load(_path(id))


# Слои следующего акта читаются заранее в отдельном потоке
func _request(next: int) -> void:
	for id: String in LAYERS[next].values() + (["act2_dosimeter"] if next == 2 else []):
		ResourceLoader.load_threaded_request(_path(id))


# --- Картинка и звук как функция времени ---

func _update() -> void:
	var dark := 1.0
	var tint := Color.BLACK
	var pan := Vector2.ZERO
	var zoom := 1.05
	match act:
		1:
			dark = 1.0 - smoothstep(0.0, 1.0, clock)
			pan.x = lerpf(-0.9, 0.9, smoothstep(0.5, 6.5, clock))
			zoom = lerpf(1.05, 1.12, smoothstep(4.0, 6.5, clock))
			_material.set_shader_parameter("windows", 1.0 - smoothstep(6.5, 6.8, clock))
			dark = maxf(dark, 0.45 * smoothstep(6.5, 7.0, clock))
		2:
			var first := _flash(clock, 0.0, 0.7)
			var second := _flash(clock, 4.2, 0.9)
			var stopped := clampf(clock, 0.0, 3.6) + maxf(0.0, clock - 4.2) # на «2012 год» кадр замирает
			pan.x = sin(stopped * 0.35) * 0.5
			zoom = 1.06 + stopped * 0.008
			var pulse := Vector3.ZERO
			for p: Array in PULSES:
				pulse += p[1] * _flash(clock, p[0], 0.8) * 0.75
			_material.set_shader_parameter("flash", first * 0.8 + second)
			_material.set_shader_parameter("grey", smoothstep(1.0, 2.8, clock))
			_material.set_shader_parameter("dome", ease(clampf((clock - 4.25) / 3.6, 0.0, 1.0), 0.45))
			_material.set_shader_parameter("pulse", pulse)
			_material.set_shader_parameter("glitch", smoothstep(6.5, 6.7, clock) * (1.0 - smoothstep(7.8, 8.0, clock)))
			dark = smoothstep(8.5, 9.0, clock)
			tint = BROWN
		3:
			dark = 1.0 - smoothstep(0.0, 1.5, clock)
			tint = BROWN
			pan = Vector2(sin(_scene_time * 0.21) * 0.8, sin(_scene_time * 0.33) * 0.3)
			_material.set_shader_parameter("lamp", _lamp_light(_scene_time))
	var hush := 1.0
	if _skip >= 0.0:
		var cover := 1.0 - absf(_skip - SKIP_HALF) / SKIP_HALF
		tint = tint.lerp(Color.BLACK, cover)
		dark = maxf(dark, cover)
		hush = 1.0 - cover
	if stage == Stage.LEAVING:
		tint = Color.BLACK
		dark = clampf(_leave / 0.45, 0.0, 1.0)
		hush = 1.0 - dark
	_material.set_shader_parameter("shade", Color(tint, dark))
	_material.set_shader_parameter("t", fmod(_scene_time, 3600.0))
	_material.set_shader_parameter("pan", pan)
	_material.set_shader_parameter("zoom", zoom)

	_update_texts(hush)
	_device.visible = act == 2 and clock >= 5.0 and clock < 9.0 and _skip < SKIP_HALF
	_device.modulate = Color(1, 1, 1, smoothstep(5.0, 5.4, clock) * (1.0 - smoothstep(8.4, 8.9, clock)) * hush)
	_needle.queue_redraw()
	for id: String in _loops:
		_set_loop(_loops[id], _curve(LOOPS[id].get(act, []), clock) * hush)
	if hush < 0.05:
		for shot in _shots:
			shot.stop()


func _update_texts(hush: float) -> void:
	_headphones.visible = stage == Stage.HEADPHONES
	_headphones.modulate.a = smoothstep(0.0, 1.0, _scene_time) * hush
	for label: Label in [_date, _line]:
		label.modulate.a = 0.0
	if stage == Stage.ACTS:
		for text: Array in TEXTS:
			if text[0] == act and clock >= text[1] and clock < text[2]:
				var label := _date if text[4] else _line
				label.text = tr(text[3])
				label.modulate.a = minf(smoothstep(text[1], text[1] + 0.35, clock), 1.0 - smoothstep(text[2] - 0.3, text[2], clock)) * hush
	var shown := smoothstep(MENU_AT, MENU_AT + 0.8, clock) if act == 3 else 0.0
	for id: StringName in _buttons:
		var label: Label = _buttons[id]
		if id == &"skip":
			label.visible = is_active(&"skip")
			label.modulate.a = 0.75
		else:
			label.modulate.a = shown * (0.3 if id in DISABLED else 1.0) * (1.0 if stage == Stage.LEAVING else hush)
			label.visible = label.modulate.a > 0.0 and _leave < 0.45
		label.add_theme_color_override("font_color", Color(0.95, 0.62, 0.26) if id == _pressed else INK)


static func _flash(now: float, at: float, fall: float) -> float:
	return smoothstep(at - 0.001, at + 0.06, now) * pow(clampf(1.0 - (now - at - 0.06) / fall, 0.0, 1.0), 1.6) if now >= at else 0.0


# Мерцание плавное и неглубокое: резких вспышек чаще раза в секунду быть не должно
static func _lamp_light(now: float) -> float:
	var slow := sin(now * 1.7) * 0.5 + sin(now * 2.9 + 1.0) * 0.3 + sin(now * 0.63) * 0.4
	return 0.86 + 0.14 * clampf(slow, -1.0, 1.0)


static func _curve(points: Array, now: float) -> float:
	if points.is_empty() or now <= points[0].x:
		return 0.0 if points.is_empty() else points[0].y
	for i in range(1, points.size()):
		if now < points[i].x:
			return remap(now, points[i - 1].x, points[i].x, points[i - 1].y, points[i].y)
	return points[-1].y


func _draw_needle() -> void:
	# Ось и радиус шкалы — как в tools/make_intro_layers.py: картинка 2,3 × 2,3
	var unit := _device.size.x / 2.3
	var pivot := _device.size * 0.5 - Vector2(0.0, 0.12) * unit
	var slam := smoothstep(5.2, 5.6, clock)
	var shake := (sin(clock * 43.0) + sin(clock * 71.0 + 1.0)) * 0.035
	var angle := deg_to_rad(lerpf(-50.0, 53.0, slam)) - absf(shake) * slam
	var tip := pivot + Vector2(sin(angle), -cos(angle)) * 0.57 * unit
	_needle.draw_line(pivot + Vector2(2, 3), tip + Vector2(2, 3), Color(0, 0, 0, 0.3), 0.016 * unit, true)
	_needle.draw_line(pivot, tip, Color(0.12, 0.04, 0.03), 0.014 * unit, true)
	_needle.draw_circle(pivot, 0.045 * unit, Color(0.08, 0.08, 0.08))


# --- Звук ---

func _sound(id: String) -> AudioStreamPlayer:
	return Sounds.flat(self, id, 0.0, &"Master")


func _set_loop(player: AudioStreamPlayer, gain: float) -> void:
	if gain <= 0.001:
		player.stop()
		return
	player.volume_linear = gain * LOUDNESS
	if not player.playing:
		player.play()


func _play_shot(id: String, gain: float) -> void:
	var player: AudioStreamPlayer = null
	for free in _shots:
		if not free.playing:
			player = free
	if player == null:
		player = _sound(id)
		_shots.append(player)
	player.stream = Sounds.stream(id)
	player.volume_linear = gain * LOUDNESS
	player.play()


func _notification(what: int) -> void:
	match what:
		NOTIFICATION_APPLICATION_PAUSED, NOTIFICATION_APPLICATION_RESUMED:
			set_process(what == NOTIFICATION_APPLICATION_RESUMED)
			for player: AudioStreamPlayer in _loops.values() + _shots:
				player.stream_paused = what == NOTIFICATION_APPLICATION_PAUSED
		NOTIFICATION_WM_GO_BACK_REQUEST:
			if is_active(&"skip"):
				press(&"skip")
			elif is_menu_open():
				get_tree().quit()


# --- Кнопки ---

func is_active(id: StringName) -> bool:
	if id == &"skip":
		return stage == Stage.HEADPHONES and _skip < 0.0 or stage == Stage.ACTS and _skip < 0.0 and not is_menu_open()
	return is_menu_open() and id not in DISABLED


func press(id: StringName) -> void:
	if not is_active(id):
		return
	match id:
		&"skip":
			_mark_seen()
			_skip = 0.0
		&"play":
			stage = Stage.LEAVING
			_leave = 0.0
		&"story":
			_is_replay = true
			stage = Stage.HEADPHONES
			act = 0
			clock = 0.0
			_scene_time = 0.0
			_request(1)
			_request(3)


func area_of(id: StringName) -> Rect2:
	var label: Label = _buttons[id]
	return Rect2(label.position, label.size)


func _input(event: InputEvent) -> void:
	if not event is InputEventScreenTouch:
		return
	if event.pressed and not event.canceled:
		if _finger != -1:
			return
		_finger = event.index
		_pressed = &""
		for id: StringName in _buttons:
			if is_active(id) and area_of(id).has_point(event.position):
				_pressed = id
	elif event.index == _finger:
		_finger = -1
		var id := _pressed
		_pressed = &""
		if event.canceled:
			return
		if id != &"":
			if area_of(id).has_point(event.position):
				press(id)
		elif stage == Stage.HEADPHONES and _skip < 0.0:
			_enter(3 if is_seen() and not _is_replay else 1, 0.0)
			_is_replay = false


# --- Вёрстка ---

func _add_button(id: StringName, key: String, font_size: int) -> void:
	var label := Label.new()
	label.text = tr(key)
	label.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	label.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT if id == &"skip" else HORIZONTAL_ALIGNMENT_LEFT
	_style(label, font_size)
	add_child(label)
	_buttons[id] = label


func _style(label: Label, font_size: int) -> void:
	label.add_theme_font_size_override("font_size", font_size)
	label.add_theme_color_override("font_color", INK)
	label.add_theme_color_override("font_outline_color", Color(0, 0, 0, 0.55))
	label.add_theme_constant_override("outline_size", 8)


func _layout() -> void:
	_material.set_shader_parameter("aspect", size.x / maxf(size.y, 1.0))
	var safe := _safe_rect()
	var column := safe.position + Vector2(56, (safe.size.y - ROW * MENU.size()) * 0.62)
	for id: StringName in MENU:
		_place(_buttons[id], Rect2(column, Vector2(340, ROW)))
		column.y += ROW
	_place(_buttons[&"skip"], Rect2(safe.end.x - 230, safe.position.y, 210, ROW))
	_place(_headphones, Rect2(Vector2.ZERO, size))
	_place(_line, Rect2(0, safe.end.y - 104, size.x, 48))
	_place(_date, Rect2(0, safe.end.y - 146, size.x, 40))
	var side := size.y * 0.46
	_place(_device, Rect2(safe.end.x - side - 60, size.y * 0.5 - side * 0.42, side, side))
	_needle.size = _device.size


func _place(node: Control, rect: Rect2) -> void:
	node.position = rect.position
	node.size = rect.size


# Вырезы и скругления экрана
func _safe_rect() -> Rect2:
	var whole := Rect2(Vector2.ZERO, size)
	var window := Vector2(DisplayServer.window_get_size())
	var safe := Rect2(DisplayServer.get_display_safe_area())
	if not OS.has_feature("mobile") or window.x <= 0.0 or not safe.has_area():
		return whole
	var k := size / window
	return Rect2(safe.position * k, safe.size * k).intersection(whole)
