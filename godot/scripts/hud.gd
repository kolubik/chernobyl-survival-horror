class_name Hud
extends Control
# Один палец закреплён за одной ролью от касания до отпускания, как в UZeroTouchWidget.

const RADIUS := 90.0
const DEAD_ZONE := 0.12
const BUTTON_RADIUS := 62.0

var player: Player
var debug_text := ""

var _move_finger := -1
var _look_finger := -1
var _dynamo_finger := -1
var _center := Vector2.ZERO
var _knob := Vector2.ZERO
var _debug := Label.new()


func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	var overlay := ColorRect.new()
	overlay.set_anchors_preset(Control.PRESET_FULL_RECT)
	overlay.mouse_filter = Control.MOUSE_FILTER_IGNORE
	overlay.show_behind_parent = true
	var material_ := ShaderMaterial.new()
	material_.shader = load("res://shaders/overlay.gdshader")
	overlay.material = material_
	add_child(overlay)
	_debug.position = Vector2(48, 12)
	_debug.add_theme_font_size_override("font_size", 16)
	_debug.modulate = Color(1, 1, 1, 0.6)
	add_child(_debug)


func flashlight_center() -> Vector2:
	return size - Vector2(120, 310)


func dynamo_center() -> Vector2:
	return size - Vector2(190, 130)


func _process(_delta: float) -> void:
	_debug.text = debug_text


func _notification(what: int) -> void:
	# Свернули приложение: отпускания пальцев не будет.
	if what == NOTIFICATION_APPLICATION_FOCUS_OUT or what == NOTIFICATION_APPLICATION_PAUSED:
		for finger: int in [_move_finger, _look_finger, _dynamo_finger]:
			_release(finger)


func _input(event: InputEvent) -> void:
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
			queue_redraw()
		elif event.index == _look_finger:
			player.look(event.relative)


func _press(finger: int, at: Vector2) -> void:
	if at.distance_to(flashlight_center()) < BUTTON_RADIUS * 1.15:
		player.flashlight.is_on = not player.flashlight.is_on
	elif at.distance_to(dynamo_center()) < BUTTON_RADIUS * 1.15:
		if _dynamo_finger == -1:
			_dynamo_finger = finger
			player.flashlight.is_cranking = true
	elif at.x < size.x * 0.5:
		if _move_finger == -1:
			_move_finger = finger
			_center = at
			_knob = at
	elif _look_finger == -1:
		_look_finger = finger
	queue_redraw()


func _release(finger: int) -> void:
	if finger == -1:
		return
	if finger == _move_finger:
		_move_finger = -1
		player.move_axis = Vector2.ZERO
	elif finger == _look_finger:
		_look_finger = -1
	elif finger == _dynamo_finger:
		_dynamo_finger = -1
		player.flashlight.is_cranking = false
	queue_redraw()


func _draw() -> void:
	if player == null:
		return
	if _move_finger != -1:
		draw_circle(_center, RADIUS, Color(0, 0, 0, 0.22))
		draw_arc(_center, RADIUS, 0, TAU, 64, Color(1, 1, 1, 0.22), 2.0, true)
		draw_circle(_knob, 34, Color(1, 1, 1, 0.22))
	var on := player.flashlight.is_on
	_draw_button(flashlight_center(), "Action.Flashlight", on)
	_draw_button(dynamo_center(), "Action.Dynamo", _dynamo_finger != -1)

	var ink := Color(0.93, 0.9, 0.84, 0.85)
	var c := flashlight_center()
	draw_colored_polygon(PackedVector2Array([c + Vector2(-26, -6), c + Vector2(2, -6), c + Vector2(12, -13), c + Vector2(12, 13), c + Vector2(2, 6), c + Vector2(-26, 6)]), ink)
	if on:
		for y: float in [-12.0, 0.0, 12.0]:
			draw_line(c + Vector2(18, y * 0.8), c + Vector2(30, y * 1.3), ink, 3.0, true)
	c = dynamo_center() + Vector2(-6, 4)
	draw_arc(c, 15, 0, TAU, 32, ink, 4.0, true)
	draw_line(c, c + Vector2(22, -12), ink, 5.0, true)
	draw_circle(c + Vector2(22, -12), 6, ink)


func _draw_button(center: Vector2, key: String, active: bool) -> void:
	draw_circle(center, BUTTON_RADIUS, Color(0.85, 0.51, 0.17, 0.3) if active else Color(0, 0, 0, 0.35))
	draw_arc(center, BUTTON_RADIUS, 0, TAU, 64, Color(1, 1, 1, 0.3), 2.0, true)
	draw_string(get_theme_default_font(), center + Vector2(-100, BUTTON_RADIUS + 20), tr(key), HORIZONTAL_ALIGNMENT_CENTER, 200, 16, Color(1, 1, 1, 0.8))
