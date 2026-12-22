class_name Hud
extends Control
# Один палец закреплён за одной ролью от касания до отпускания, как в UZeroTouchWidget.
# Палец на удерживаемой кнопке заодно поворачивает камеру: иначе нельзя бежать и смотреть.

const RADIUS := 90.0
const DEAD_ZONE := 0.12
const BUTTON := 54.0
const INK := Color(0.93, 0.9, 0.84, 0.85)
const KEYS := {
	&"flashlight": "Action.Flashlight", &"dynamo": "Action.Dynamo", &"run": "Action.Run",
	&"crouch": "Action.Crouch", &"breath": "Action.HoldBreath", &"interact": "Interact.Shelter.Enter",
}

var player: Player
var debug_text := ""

var _move_finger := -1
var _look_finger := -1
var _held := {} # палец -> удерживаемая кнопка
var _center := Vector2.ZERO
var _knob := Vector2.ZERO
var _debug := Label.new()
var _curtain := ColorRect.new()
var _title := Label.new()
var _on_title_closed := Callable()


func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	var overlay := ColorRect.new()
	overlay.set_anchors_preset(Control.PRESET_FULL_RECT)
	overlay.mouse_filter = Control.MOUSE_FILTER_IGNORE
	overlay.show_behind_parent = true
	var shader := ShaderMaterial.new()
	shader.shader = load("res://shaders/overlay.gdshader")
	overlay.material = shader
	add_child(overlay)
	_debug.position = Vector2(48, 12)
	_debug.add_theme_font_size_override("font_size", 16)
	_debug.modulate = Color(1, 1, 1, 0.6)
	add_child(_debug)

	_curtain.color = Color(0, 0, 0, 0)
	_title.add_theme_font_size_override("font_size", 34)
	_title.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_title.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	_title.modulate = Color(0.85, 0.82, 0.76, 0)
	for node: Control in [_curtain, _title]:
		node.set_anchors_preset(Control.PRESET_FULL_RECT)
		node.mouse_filter = Control.MOUSE_FILTER_IGNORE
		add_child(node)


# Экран перед началом (ТЗ-45). Закрывается касанием.
func show_title(on_closed: Callable) -> void:
	_on_title_closed = on_closed
	_curtain.color.a = 1.0
	_title.text = tr("Headphones.Title")
	create_tween().tween_property(_title, "modulate:a", 1.0, 1.0)


func fade_out(delay: float, seconds: float) -> void:
	create_tween().tween_property(_curtain, "color:a", 1.0, seconds).set_delay(delay)


func center_of(id: StringName) -> Vector2:
	match id:
		&"flashlight": return size - Vector2(115, 330)
		&"dynamo": return size - Vector2(115, 145)
		&"crouch": return size - Vector2(290, 290)
		&"run", &"breath": return size - Vector2(290, 120)
	return size - Vector2(480, 250) # действие с предметом


func is_shown(id: StringName) -> bool:
	match id:
		&"run", &"crouch": return player.shelter == null
		&"breath": return player.shelter != null
		&"interact": return player.shelter != null or player.nearby != null
	return true


func _process(_delta: float) -> void:
	_debug.text = debug_text
	queue_redraw()


func _notification(what: int) -> void:
	# Свернули приложение: отпускания пальцев не будет.
	if what == NOTIFICATION_APPLICATION_FOCUS_OUT or what == NOTIFICATION_APPLICATION_PAUSED:
		release_all()


func release_all() -> void:
	if player == null:
		return
	for finger: int in [_move_finger, _look_finger] + _held.keys():
		_release(finger)


func _input(event: InputEvent) -> void:
	if _on_title_closed.is_valid():
		if event is InputEventScreenTouch and event.pressed:
			_on_title_closed.call()
			_on_title_closed = Callable()
			_title.visible = false
			create_tween().tween_property(_curtain, "color:a", 0.0, 1.2)
		return
	if player == null:
		return
	if event is InputEventScreenTouch:
		if event.pressed and not event.canceled:
			_press(event.index, event.position)
		else:
			_release(event.index)
	elif event is InputEventScreenDrag:
		if event.index == _move_finger:
			var offset: Vector2 = (event.position - _center).limit_length(RADIUS)
			_knob = _center + offset
			var axis := Vector2(offset.x, -offset.y) / RADIUS
			player.move_axis = Vector2.ZERO if axis.length() < DEAD_ZONE else axis
		elif event.index == _look_finger or _held.has(event.index):
			player.look(event.relative)


func _press(finger: int, at: Vector2) -> void:
	for id: StringName in KEYS:
		if is_shown(id) and at.distance_to(center_of(id)) < BUTTON * 1.2:
			_press_button(finger, id)
			return
	if at.x < size.x * 0.5:
		if _move_finger == -1:
			_move_finger = finger
			_center = at
			_knob = at
	elif _look_finger == -1:
		_look_finger = finger


func _press_button(finger: int, id: StringName) -> void:
	match id:
		&"flashlight":
			player.flashlight.is_on = not player.flashlight.is_on
		&"crouch":
			player.toggle_crouch()
		&"interact":
			player.interact()
		_:
			if _held.values().has(id):
				return
			_held[finger] = id
			_set_held(id, true)


func _set_held(id: StringName, is_pressed: bool) -> void:
	match id:
		&"dynamo": player.flashlight.is_cranking = is_pressed
		&"run": player.wants_run = is_pressed
		&"breath": player.hold_breath(is_pressed)


func _release(finger: int) -> void:
	if finger == -1:
		return
	if finger == _move_finger:
		_move_finger = -1
		player.move_axis = Vector2.ZERO
	elif finger == _look_finger:
		_look_finger = -1
	elif _held.has(finger):
		var id: StringName = _held[finger]
		_held.erase(finger)
		_set_held(id, false)


func _draw() -> void:
	if player == null:
		return
	if _move_finger != -1 and player.shelter == null:
		draw_circle(_center, RADIUS, Color(0, 0, 0, 0.22))
		draw_arc(_center, RADIUS, 0, TAU, 64, Color(1, 1, 1, 0.22), 2.0, true)
		draw_circle(_knob, 34, Color(1, 1, 1, 0.22))
	for id: StringName in KEYS:
		if is_shown(id):
			_draw_button(id)
	# К-05: единственная полоска, только при задержке дыхания
	if player.breath.is_holding:
		var width := 280.0
		var corner := Vector2((size.x - width) * 0.5, size.y - 64)
		var share := player.breath.reserve / Breath.MAX_RESERVE
		draw_rect(Rect2(corner, Vector2(width, 8)), Color(0, 0, 0, 0.5))
		draw_rect(Rect2(corner, Vector2(width * share, 8)), Color(0.85, 0.85, 0.8, 0.85) if share > 0.25 else Color(0.8, 0.25, 0.15, 0.9))


func _draw_button(id: StringName) -> void:
	var c := center_of(id)
	var active := _held.values().has(id) or (id == &"flashlight" and player.flashlight.is_on) or (id == &"crouch" and player.is_crouching)
	draw_circle(c, BUTTON, Color(0.85, 0.51, 0.17, 0.3) if active else Color(0, 0, 0, 0.35))
	draw_arc(c, BUTTON, 0, TAU, 64, Color(1, 1, 1, 0.3), 2.0, true)
	var key: String = "Interact.Shelter.Exit" if id == &"interact" and player.shelter != null else KEYS[id]
	draw_string(get_theme_default_font(), c + Vector2(-100, BUTTON + 20), tr(key), HORIZONTAL_ALIGNMENT_CENTER, 200, 16, Color(1, 1, 1, 0.8))
	match id:
		&"flashlight":
			draw_colored_polygon(PackedVector2Array([c + Vector2(-26, -6), c + Vector2(2, -6), c + Vector2(12, -13), c + Vector2(12, 13), c + Vector2(2, 6), c + Vector2(-26, 6)]), INK)
			if active:
				for y: float in [-12.0, 0.0, 12.0]:
					draw_line(c + Vector2(18, y * 0.8), c + Vector2(30, y * 1.3), INK, 3.0, true)
		&"dynamo":
			c += Vector2(-6, 4)
			draw_arc(c, 15, 0, TAU, 32, INK, 4.0, true)
			draw_line(c, c + Vector2(22, -12), INK, 5.0, true)
			draw_circle(c + Vector2(22, -12), 6, INK)
		&"run":
			for x: float in [-14.0, 6.0]:
				draw_polyline(PackedVector2Array([c + Vector2(x - 4, -16), c + Vector2(x + 12, 0), c + Vector2(x - 4, 16)]), INK, 5.0, true)
		&"crouch":
			draw_polyline(PackedVector2Array([c + Vector2(-16, -14), c + Vector2(0, 2), c + Vector2(16, -14)]), INK, 5.0, true)
			draw_line(c + Vector2(-18, 16), c + Vector2(18, 16), INK, 5.0, true)
		&"breath":
			for y: float in [-12.0, 0.0, 12.0]:
				var wave := PackedVector2Array()
				for i in 13:
					wave.append(c + Vector2(-24 + i * 4, y + 4 * sin(i * TAU / 6.0)))
				draw_polyline(wave, INK, 3.0, true)
			draw_line(c + Vector2(-22, 22), c + Vector2(22, -22), INK, 4.0, true)
		&"interact": # рука
			for i in 4:
				draw_line(c + Vector2(-9 + i * 7, 4), c + Vector2(-10 + i * 7.6, -20 + absf(i - 1.4) * 4), INK, 5.5, true)
			draw_line(c + Vector2(-8, 12), c + Vector2(-20, 0), INK, 5.5, true)
			draw_colored_polygon(PackedVector2Array([c + Vector2(-12, 0), c + Vector2(15, 0), c + Vector2(13, 16), c + Vector2(6, 23), c + Vector2(-5, 23), c + Vector2(-12, 14)]), INK)
