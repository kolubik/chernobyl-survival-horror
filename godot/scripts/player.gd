class_name Player
extends CharacterBody3D

const WALK_SPEED := 1.8
const EYE_HEIGHT := 1.6
const LOOK_DEGREES_PER_UNIT := 0.15
const HAND := Vector3(0.22, -0.2, -0.15)
const LIGHT_RANGE := 15.0

var move_axis := Vector2.ZERO # x — вправо, y — вперёд
var flashlight := FlashlightModel.new()
var camera := Camera3D.new()
var light_spot := Vector4.ZERO # куда светит фонарик; w — яркость

var _lamp := Node3D.new()
var _spot := SpotLight3D.new()
var _bounce := OmniLight3D.new()
var _beam := MeshInstance3D.new()
var _dust := GPUParticles3D.new()
var _yaw := 0.0
var _pitch := 0.0


func _ready() -> void:
	var shape := CollisionShape3D.new()
	var capsule := CapsuleShape3D.new()
	capsule.radius = 0.34
	capsule.height = 1.76
	shape.shape = capsule
	shape.position.y = 0.88
	add_child(shape)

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


func look(delta_units: Vector2) -> void:
	_yaw -= deg_to_rad(delta_units.x * LOOK_DEGREES_PER_UNIT)
	_pitch = clampf(_pitch - deg_to_rad(delta_units.y * LOOK_DEGREES_PER_UNIT), deg_to_rad(-80), deg_to_rad(80))


func set_view(yaw_degrees: float, pitch_degrees: float) -> void:
	_yaw = deg_to_rad(yaw_degrees)
	_pitch = deg_to_rad(pitch_degrees)
	camera.rotation = Vector3(_pitch, _yaw, 0.0)
	_snap_lamp()


func _physics_process(delta: float) -> void:
	var wish := Basis(Vector3.UP, _yaw) * Vector3(move_axis.x, 0.0, -move_axis.y) * WALK_SPEED
	velocity = velocity.move_toward(Vector3(wish.x, velocity.y, wish.z), 12.0 * delta)
	velocity.y = 0.0 if is_on_floor() else velocity.y - 9.8 * delta
	move_and_slide()


func _process(delta: float) -> void:
	flashlight.advance(delta)
	# Поворот — каждый кадр у камеры, а не у тела: обзор не ждёт физику.
	camera.rotation = Vector3(_pitch, _yaw, 0.0)

	var eye := camera.get_global_transform_interpolated()
	_lamp.global_position = eye * HAND
	_lamp.global_basis = _lamp.global_basis.orthonormalized().slerp(eye.basis.orthonormalized(), 1.0 - exp(-14.0 * delta))
	_update_light()


func _snap_lamp() -> void:
	_lamp.global_transform = Transform3D(camera.global_basis, camera.global_transform * HAND)


func _update_light() -> void:
	var power := flashlight.brightness()
	_spot.visible = power > 0.0
	_spot.light_energy = 42.0 * power
	_beam.visible = power > 0.0
	(_beam.material_override as ShaderMaterial).set_shader_parameter("strength", 0.16 * power)
	_dust.visible = power > 0.0

	var from := _lamp.global_position
	var forward := -_lamp.global_basis.z
	var query := PhysicsRayQueryParameters3D.create(from, from + forward * LIGHT_RANGE, 1, [get_rid()])
	var hit := get_world_3d().direct_space_state.intersect_ray(query)
	_bounce.visible = power > 0.0 and not hit.is_empty()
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
