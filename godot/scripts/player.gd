class_name Player
extends CharacterBody3D

signal noise_made(event: NoiseEvent)

# Крадучись, шаг, бег (ТЗ-15), м/с
const DRY_SPEEDS: Array[float] = [0.9, 1.8, 3.6]
const WATER_SPEEDS: Array[float] = [0.6, 1.2, 2.2]
const ACTIONS: Array[StringName] = [&"crouch", &"walk", &"run"]
const STRIDE := 0.75
const EYE_HEIGHT := 1.6
const CROUCH_EYE := 0.95
const INTERACT_DISTANCE := 2.0
const INTERACT_ANGLE := 32.0
const LOOK_DEGREES_PER_UNIT := 0.15
const HAND := Vector3(0.22, -0.2, -0.15)
const LIGHT_RANGE := 15.0

var move_axis := Vector2.ZERO # x — вправо, y — вперёд
var flashlight := FlashlightModel.new()
var breath := Breath.new()
var is_crouching := false
var wants_run := false
var shelter: Shelter = null
var nearby: Shelter = null # на что смотрит игрок
var level: Level
var camera := Camera3D.new()
var light_spot := Vector4.ZERO # куда светит фонарик; w — яркость

var _lamp := Node3D.new()
var _spot := SpotLight3D.new()
var _bounce := OmniLight3D.new()
var _beam := MeshInstance3D.new()
var _dust := GPUParticles3D.new()
var _adaptation := 1.0
var _yaw := 0.0
var _pitch := 0.0
var _shape := CollisionShape3D.new()
var _eye := EYE_HEIGHT
var _ease := Vector3.ZERO # остаток плавного перехода камеры
var _before_shelter := Vector3.ZERO
var _since_step := 0.0
var _dynamo_in := 0.0
var _breath_sound: AudioStreamPlayer
var _heart_sound: AudioStreamPlayer
var _gasp_sound: AudioStreamPlayer
var _dynamo_sound: AudioStreamPlayer
var _step_sound: AudioStreamPlayer


func _ready() -> void:
	var capsule := CapsuleShape3D.new()
	capsule.radius = 0.34
	capsule.height = 1.76
	_shape.shape = capsule
	_shape.position.y = 0.88
	add_child(_shape)
	collision_mask = 1 | 2
	floor_snap_length = 0.25

	camera.position.y = EYE_HEIGHT
	camera.fov = 68.0
	camera.near = 0.05
	camera.far = 60.0
	add_child(camera)

	# Фонарик живёт в мировых координатах и чуть отстаёт от взгляда.
	_lamp.top_level = true
	_lamp.physics_interpolation_mode = Node.PHYSICS_INTERPOLATION_MODE_OFF
	camera.add_child(_lamp)
	_spot.light_color = Color(1.0, 0.92, 0.78)
	_spot.spot_range = LIGHT_RANGE
	_spot.spot_angle = 26.0
	_spot.spot_angle_attenuation = 0.4
	_spot.spot_attenuation = 1.1
	_spot.shadow_enabled = true
	_spot.shadow_bias = 0.07
	_spot.shadow_blur = 1.4
	_spot.light_projector = _make_cookie()
	_lamp.add_child(_spot)
	_build_beam()
	_build_dust()

	# Свет, отражённый от освещённого места. Дешёвая замена глобальному освещению.
	_bounce.top_level = true
	_bounce.physics_interpolation_mode = Node.PHYSICS_INTERPOLATION_MODE_OFF
	_bounce.light_color = Color(0.95, 0.85, 0.7)
	_bounce.omni_range = 7.0
	_bounce.light_specular = 0.0
	add_child(_bounce)
	_snap_lamp()

	_breath_sound = Sounds.flat(self, "breath_loop", -12.0)
	_heart_sound = Sounds.flat(self, "heartbeat_loop", -4.0)
	_gasp_sound = Sounds.flat(self, "gasp", -3.0)
	_dynamo_sound = Sounds.flat(self, "dynamo_loop", -9.0)
	_step_sound = Sounds.flat(self, "step_dry_0", -9.0)
	_breath_sound.play()
	breath.forced_inhale.connect(_gasp_sound.play)


func beam_origin() -> Vector3:
	return _lamp.global_position


func beam_direction() -> Vector3:
	return -_lamp.global_basis.z


func is_hidden() -> bool:
	return shelter != null and breath.is_holding


func hold_breath(is_pressed: bool) -> void:
	if is_pressed and shelter != null:
		breath.start()
	elif breath.is_holding:
		breath.stop()
		_gasp_sound.play()


func toggle_crouch() -> void:
	if shelter != null or (is_crouching and test_move(global_transform.translated(Vector3(0, 0.05, 0)), Vector3(0, 0.7, 0))):
		return
	is_crouching = not is_crouching
	var capsule := _shape.shape as CapsuleShape3D
	capsule.height = 1.1 if is_crouching else 1.76
	_shape.position.y = capsule.height * 0.5


# Спрятаться или выйти
func interact() -> void:
	var eye_before := camera.global_position
	if shelter != null:
		hold_breath(false)
		shelter = null
		position = _before_shelter
	elif nearby != null:
		if is_crouching:
			toggle_crouch()
		shelter = nearby
		nearby = null
		_before_shelter = position
		position = shelter.hide_point
		velocity = Vector3.ZERO
		move_axis = Vector2.ZERO
		var yaw := _yaw + angle_difference(_yaw, deg_to_rad(shelter.yaw_degrees))
		var turn := create_tween().set_parallel()
		turn.tween_property(self, "_yaw", yaw, 0.45).set_trans(Tween.TRANS_SINE)
		turn.tween_property(self, "_pitch", 0.0, 0.45).set_trans(Tween.TRANS_SINE)
	else:
		return
	_shape.disabled = shelter != null
	_eye = _eye_goal()
	reset_physics_interpolation()
	_ease = eye_before - position - Vector3(0, _eye, 0)


func look_at_point(at: Vector3, seconds: float) -> void:
	var to := at - camera.global_position
	var yaw := _yaw + angle_difference(_yaw, atan2(-to.x, -to.z))
	var turn := create_tween().set_parallel()
	turn.tween_property(self, "_yaw", yaw, seconds)
	turn.tween_property(self, "_pitch", atan2(to.y, Vector2(to.x, to.z).length()), seconds)


func _eye_goal() -> float:
	return shelter.eye_height if shelter != null else (CROUCH_EYE if is_crouching else EYE_HEIGHT)


func look(delta_units: Vector2) -> void:
	_yaw -= deg_to_rad(delta_units.x * LOOK_DEGREES_PER_UNIT)
	_pitch = clampf(_pitch - deg_to_rad(delta_units.y * LOOK_DEGREES_PER_UNIT), deg_to_rad(-80), deg_to_rad(80))


func set_view(yaw_degrees: float, pitch_degrees: float) -> void:
	_yaw = deg_to_rad(yaw_degrees)
	_pitch = deg_to_rad(pitch_degrees)
	camera.rotation = Vector3(_pitch, _yaw, 0.0)
	_snap_lamp()


func _physics_process(delta: float) -> void:
	breath.advance(delta)
	_make_dynamo_noise(delta)
	if shelter != null:
		return
	_find_shelter()
	var in_water := Level.is_water(position)
	var mode := 0 if is_crouching else (2 if wants_run else 1)
	var speed: float = (WATER_SPEEDS if in_water else DRY_SPEEDS)[mode]
	var wish := Basis(Vector3.UP, _yaw) * Vector3(move_axis.x, 0.0, -move_axis.y) * speed
	var before := position
	velocity = velocity.move_toward(Vector3(wish.x, velocity.y, wish.z), 16.0 * delta)
	velocity.y = 0.0 if is_on_floor() else velocity.y - 9.8 * delta
	move_and_slide()
	_since_step += Vector2(position.x - before.x, position.z - before.z).length()
	if _since_step >= STRIDE:
		_since_step = 0.0
		_footstep(ACTIONS[mode], in_water)


func _footstep(action: StringName, in_water: bool) -> void:
	_step_sound.stream = Sounds.steps(in_water)
	_step_sound.pitch_scale = randf_range(0.92, 1.08)
	_step_sound.volume_db = {&"crouch": -22.0, &"walk": -12.0, &"run": -5.0}[action]
	_step_sound.play()
	if in_water:
		level.splash(position, {&"crouch": 0.4, &"walk": 0.8, &"run": 1.3}[action])
	noise_made.emit(NoiseEvent.create(action, in_water, position))


func _make_dynamo_noise(delta: float) -> void:
	if flashlight.is_cranking != _dynamo_sound.playing:
		_dynamo_sound.playing = flashlight.is_cranking
	if not flashlight.is_cranking:
		_dynamo_in = 0.0
		return
	_dynamo_in -= delta
	if _dynamo_in <= 0.0:
		_dynamo_in += NoiseEvent.DYNAMO_INTERVAL
		noise_made.emit(NoiseEvent.create(&"dynamo", Level.is_water(position), position))


func _find_shelter() -> void:
	nearby = null
	for item in level.shelters:
		var to := item.center - camera.global_position
		if Vector2(to.x, to.z).length() <= INTERACT_DISTANCE and rad_to_deg((-camera.global_basis.z).angle_to(to)) < INTERACT_ANGLE:
			nearby = item


func _process(delta: float) -> void:
	flashlight.advance(delta)
	# Поворот — каждый кадр у камеры, а не у тела: обзор не ждёт физику.
	camera.rotation = Vector3(_pitch, _yaw, 0.0)
	_eye = lerpf(_eye, _eye_goal(), 1.0 - exp(-10.0 * delta))
	_ease *= exp(-9.0 * delta)
	camera.position = Vector3(0, _eye, 0) + _ease
	_breath_sound.volume_db = -80.0 if breath.is_holding else (-7.0 if wants_run and velocity.length() > 2.0 else -12.0)
	if breath.is_holding != _heart_sound.playing:
		_heart_sound.playing = breath.is_holding
	_heart_sound.pitch_scale = lerpf(1.45, 0.95, breath.reserve / Breath.MAX_RESERVE)

	var eye := camera.get_global_transform_interpolated()
	_lamp.global_position = eye * HAND
	_lamp.global_basis = _lamp.global_basis.orthonormalized().slerp(eye.basis.orthonormalized(), 1.0 - exp(-14.0 * delta))
	_update_light()


func _snap_lamp() -> void:
	_lamp.global_transform = Transform3D(camera.global_basis, camera.global_transform * HAND)


func _update_light() -> void:
	var power := flashlight.brightness()
	_spot.visible = power > 0.0
	_beam.visible = power > 0.0
	(_beam.material_override as ShaderMaterial).set_shader_parameter("strength", 0.16 * power)
	_dust.visible = power > 0.0

	var from := _lamp.global_position
	var forward := -_lamp.global_basis.z
	var query := PhysicsRayQueryParameters3D.create(from, from + forward * LIGHT_RANGE, 1 | 2, [get_rid()])
	var hit := get_world_3d().direct_space_state.intersect_ray(query)
	_bounce.visible = power > 0.0 and not hit.is_empty()
	# Глаз привыкает: вблизи пятно не должно выгорать в белое.
	var reach := LIGHT_RANGE if hit.is_empty() else from.distance_to(hit.position)
	_adaptation = lerpf(_adaptation, clampf(reach / 8.0, 0.06, 1.0), 0.12)
	_spot.light_energy = 42.0 * power * _adaptation
	light_spot = Vector4.ZERO
	if _bounce.visible:
		var distance := from.distance_to(hit.position)
		_bounce.global_position = (hit.position as Vector3) - forward * minf(0.7, distance * 0.5)
		light_spot = Vector4(hit.position.x, hit.position.y, hit.position.z, power * (1.0 - distance / LIGHT_RANGE))
		_bounce.light_energy = 3.0 * power * (1.0 - distance / LIGHT_RANGE)


func _build_beam() -> void:
	var cone := CylinderMesh.new()
	cone.top_radius = 0.03
	cone.bottom_radius = 2.6
	cone.height = 7.0
	cone.radial_segments = 32
	cone.rings = 1
	cone.cap_top = false
	cone.cap_bottom = false
	_beam.mesh = cone
	_beam.rotation_degrees.x = 90.0
	_beam.position.z = -3.5
	_beam.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	var material := ShaderMaterial.new()
	material.shader = load("res://shaders/beam.gdshader")
	material.set_shader_parameter("noise_tex", Level.noise())
	_beam.material_override = material
	_lamp.add_child(_beam)


func _build_dust() -> void:
	var process := ParticleProcessMaterial.new()
	process.emission_shape = ParticleProcessMaterial.EMISSION_SHAPE_BOX
	process.emission_box_extents = Vector3(0.45, 0.4, 1.2)
	process.gravity = Vector3(0.0, -0.01, 0.0)
	process.initial_velocity_min = 0.01
	process.initial_velocity_max = 0.05
	process.spread = 180.0
	process.scale_min = 0.4
	process.scale_max = 1.3
	var quad := QuadMesh.new()
	quad.size = Vector2(0.005, 0.005)
	var material := StandardMaterial3D.new()
	material.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	material.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	material.blend_mode = BaseMaterial3D.BLEND_MODE_ADD
	material.billboard_mode = BaseMaterial3D.BILLBOARD_PARTICLES
	material.albedo_color = Color(1.0, 0.92, 0.8, 0.16)
	material.albedo_texture = _make_dot()
	quad.material = material
	_dust.process_material = process
	_dust.draw_pass_1 = quad
	_dust.amount = 45
	_dust.lifetime = 6.0
	_dust.preprocess = 6.0
	_dust.position.z = -2.0
	_dust.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	_lamp.add_child(_dust)


static func _make_dot() -> Texture2D:
	var gradient := Gradient.new()
	gradient.set_color(0, Color.WHITE)
	gradient.set_color(1, Color(1, 1, 1, 0))
	var texture := GradientTexture2D.new()
	texture.gradient = gradient
	texture.fill = GradientTexture2D.FILL_RADIAL
	texture.fill_from = Vector2(0.5, 0.5)
	texture.fill_to = Vector2(0.5, 0.0)
	texture.width = 32
	texture.height = 32
	return texture


# Рисунок рефлектора: яркий центр, тусклое кольцо, неровный край.
static func _make_cookie() -> Texture2D:
	var size := 256
	var image := Image.create(size, size, false, Image.FORMAT_RGB8)
	for y in size:
		for x in size:
			var p := (Vector2(x, y) + Vector2(0.5, 0.5)) / size * 2.0 - Vector2.ONE
			var r := p.length()
			var angle := p.angle()
			var v := 0.35 * exp(-r * r * 7.0) + 0.66 * (1.0 - smoothstep(0.5, 0.97, r))
			v += 0.10 * exp(-pow((r - 0.62) / 0.05, 2.0)) - 0.05 * exp(-pow((r - 0.42) / 0.06, 2.0))
			v *= 1.0 + 0.05 * sin(angle * 5.0 + r * 9.0) + 0.03 * sin(angle * 11.0)
			v *= 1.0 - smoothstep(0.9, 0.98, r)
			v = clampf(v, 0.0, 1.0)
			image.set_pixel(x, y, Color(v, v * lerpf(1.0, 0.93, r), v * lerpf(1.0, 0.82, r)))
	image.generate_mipmaps()
	return ImageTexture.create_from_image(image)
