class_name Level
extends Node3D
# Участки С1 (коридор 16 x 3 м) и С3 (комната 10 x 10 м) из docs/vs_architecture.md.

const H := 2.8
const CORRIDOR := AABB(Vector3(-1.5, 0, -16), Vector3(3, H, 16))
const ROOM := AABB(Vector3(-5, 0, -26.2), Vector3(10, H, 10))
const DOOR_HALF := 0.75
const DOOR_H := 2.2
const EMERGENCY := Color("d9822b")

static var _noise: Texture2D

var _body := StaticBody3D.new()
var _tools := {}
var _lamps: Array[OmniLight3D] = []
var _time := 0.0
var _floor: ShaderMaterial
var _mirror_lamps := PackedVector4Array()


static func noise() -> Texture2D:
	if _noise == null:
		var source := FastNoiseLite.new()
		source.seed = 26
		source.frequency = 0.02
		source.fractal_octaves = 4
		var image := source.get_seamless_image(256, 256)
		image.generate_mipmaps()
		_noise = ImageTexture.create_from_image(image)
	return _noise


func _ready() -> void:
	add_child(_body)
	_build_environment()
	_build_shell()
	_build_pipes()
	_build_props()
	_commit()


func _process(delta: float) -> void:
	_time += delta
	for i in _lamps.size():
		# Аварийное питание слегка просаживается.
		var dip := 1.0 - 0.25 * maxf(0.0, sin(_time * (7.0 + i * 3.1)) * sin(_time * (1.3 + i * 0.4)))
		_lamps[i].light_energy = 2.2 * dip
		_mirror_lamps[i] = Vector4(_lamps[i].position.x, _lamps[i].position.y, _lamps[i].position.z, dip)
	_floor.set_shader_parameter("lamps", _mirror_lamps)


# Освещённое фонариком место: лужи отражают и его. w — яркость.
func set_flashlight_spot(spot: Vector4) -> void:
	_floor.set_shader_parameter("spot", spot)


func _build_environment() -> void:
	var env := Environment.new()
	env.background_mode = Environment.BG_COLOR
	env.background_color = Color.BLACK
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color(0.36, 0.42, 0.45)
	env.ambient_light_energy = 0.9
	env.tonemap_mode = Environment.TONE_MAPPER_ACES
	env.tonemap_exposure = 1.5
	env.fog_enabled = true
	env.fog_light_color = Color(0.05, 0.045, 0.04)
	env.fog_density = 0.035
	env.glow_enabled = true
	env.glow_intensity = 0.5
	env.glow_bloom = 0.03
	env.glow_hdr_threshold = 1.0
	env.adjustment_enabled = true
	env.adjustment_contrast = 1.06
	env.adjustment_saturation = 0.88
	var world := WorldEnvironment.new()
	world.environment = env
	add_child(world)


func _build_shell() -> void:
	var c := CORRIDOR
	var r := ROOM
	# Коридор
	_quad("floor", Vector3(-1.5, 0, 0), Vector3(3, 0, 0), Vector3(0, 0, -16), c)
	_quad("ceiling", Vector3(1.5, H, 0), Vector3(-3, 0, 0), Vector3(0, 0, -16), c)
	_quad("wall", Vector3(-1.5, 0, 0), Vector3(0, 0, -16), Vector3(0, H, 0), c)
	_quad("wall", Vector3(1.5, 0, -16), Vector3(0, 0, 16), Vector3(0, H, 0), c)
	_quad("wall", Vector3(1.5, 0, 0), Vector3(-3, 0, 0), Vector3(0, H, 0), c)
	_door_wall("wall", -16.0, -1.5, 1.5, 1.0, c)
	# Комната
	_quad("floor", Vector3(-5, 0, r.end.z), Vector3(10, 0, 0), Vector3(0, 0, -10), r)
	_quad("ceiling", Vector3(5, H, r.end.z), Vector3(-10, 0, 0), Vector3(0, 0, -10), r)
	_quad("plaster", Vector3(-5, 0, r.end.z), Vector3(0, 0, -10), Vector3(0, H, 0), r)
	_quad("plaster", Vector3(5, 0, r.position.z), Vector3(0, 0, 10), Vector3(0, H, 0), r)
	_quad("plaster", Vector3(-5, 0, r.position.z), Vector3(10, 0, 0), Vector3(0, H, 0), r)
	_door_wall("plaster", r.end.z, -5.0, 5.0, -1.0, r)
	# Проём между ними
	var jamb := AABB(Vector3(-DOOR_HALF, 0, -16.2), Vector3(DOOR_HALF * 2, DOOR_H, 0.2))
	_quad("floor", Vector3(-DOOR_HALF, 0, -16), Vector3(DOOR_HALF * 2, 0, 0), Vector3(0, 0, -0.2), jamb)
	_quad("trim", Vector3(DOOR_HALF, DOOR_H, -16), Vector3(-DOOR_HALF * 2, 0, 0), Vector3(0, 0, -0.2), jamb)
	_quad("trim", Vector3(-DOOR_HALF, 0, -16), Vector3(0, 0, -0.2), Vector3(0, DOOR_H, 0), jamb)
	_quad("trim", Vector3(DOOR_HALF, 0, -16.2), Vector3(0, 0, 0.2), Vector3(0, DOOR_H, 0), jamb)

	# Пилястры и балки дают ритм и тени от фонарика.
	for z: float in [-4.0, -8.0, -12.0]:
		for side: float in [-1.0, 1.0]:
			var x := side * 1.4
			_box("trim", AABB(Vector3(x - 0.1, 0, z - 0.2), Vector3(0.2, H, 0.4)), c, true)
		_box("trim", AABB(Vector3(-1.5, H - 0.25, z - 0.2), Vector3(3, 0.25, 0.4)), c, false)
	for x: float in [-2.2, 2.2]:
		_box("trim", AABB(Vector3(x - 0.25, 0, -22.7), Vector3(0.5, H, 0.5)), r, true)
	_box("trim", AABB(Vector3(-5, H - 0.3, -22.65), Vector3(10, 0.3, 0.4)), r, false)

	# Столкновения
	_collide(AABB(Vector3(-6, -0.5, -27), Vector3(12, 0.5, 28)))
	_collide(AABB(Vector3(-6, H, -27), Vector3(12, 0.5, 28)))
	_collide(AABB(Vector3(-2, 0, -16), Vector3(0.5, H, 16)))
	_collide(AABB(Vector3(1.5, 0, -16), Vector3(0.5, H, 16)))
	_collide(AABB(Vector3(-2, 0, 0), Vector3(4, H, 0.5)))
	_collide(AABB(Vector3(-5.5, 0, -16.2), Vector3(5.5 - DOOR_HALF, H, 0.2)))
	_collide(AABB(Vector3(DOOR_HALF, 0, -16.2), Vector3(5.5 - DOOR_HALF, H, 0.2)))
	_collide(AABB(Vector3(-DOOR_HALF, DOOR_H, -16.2), Vector3(DOOR_HALF * 2, H - DOOR_H, 0.2)))
	_collide(AABB(Vector3(-5.5, 0, -26.7), Vector3(0.5, H, 11)))
	_collide(AABB(Vector3(5, 0, -26.7), Vector3(0.5, H, 11)))
	_collide(AABB(Vector3(-5.5, 0, -26.7), Vector3(11, H, 0.5)))


# Стена с проёмом в плоскости z. facing: +1 смотрит в коридор, -1 в комнату.
func _door_wall(mat: String, z: float, x0: float, x1: float, facing: float, room: AABB) -> void:
	for part: Array in [[x0, -DOOR_HALF, 0.0, H], [DOOR_HALF, x1, 0.0, H], [-DOOR_HALF, DOOR_HALF, DOOR_H, H]]:
		var width: float = part[1] - part[0]
		var start: float = part[0] if facing > 0.0 else part[1]
		_quad(mat, Vector3(start, part[2], z), Vector3(width * facing, 0, 0), Vector3(0, part[3] - part[2], 0), room)


func _build_pipes() -> void:
	# Вдоль левой стены коридора и дальше по комнате.
	for pipe: Array in [[-1.27, 2.38, 0.1], [-1.33, 2.12, 0.055], [-1.33, 1.96, 0.04]]:
		_pipe(Vector3(pipe[0], pipe[1], 0), Vector3(pipe[0], pipe[1], -16), pipe[2], CORRIDOR)
	for pipe: Array in [[2.35, 0.13], [2.02, 0.07]]:
		_pipe(Vector3(-5, pipe[0], -25.9), Vector3(5, pipe[0], -25.9), pipe[1], ROOM)
	_pipe(Vector3(4.75, 0, -19), Vector3(4.75, H, -19), 0.11, ROOM)
	_pipe(Vector3(4.75, 0, -19.4), Vector3(4.75, H, -19.4), 0.06, ROOM)
	_steam(Vector3(-1.3, 2.05, -10.4))


func _pipe(from: Vector3, to: Vector3, radius: float, room: AABB) -> void:
	_tube(from, to, radius, room)
	var length := from.distance_to(to)
	var dir := (to - from) / length
	var at := 1.0
	while at < length:
		_tube(from + dir * (at - 0.025), from + dir * (at + 0.025), radius * 1.45, room)
		at += 2.0


func _build_props() -> void:
	_lamp(Vector3(1.49, 2.0, -6.0), -90.0)
	_lamp(Vector3(1.49, 2.0, -14.0), -90.0)
	_lamp(Vector3(-4.99, 2.0, -21.0), 90.0)
	_prop("Barrel_01", Vector3(-3.9, 0.007, -25.1), 20.0, Vector3(0.56, 0.88, 0.56))
	_prop("Barrel_01", Vector3(-3.25, 0.007, -25.35), 110.0, Vector3(0.56, 0.88, 0.56))
	_prop("Barrel_01", Vector3(4.3, 0.007, -17.0), 200.0, Vector3(0.56, 0.88, 0.56))
	_prop("Barrel_01", Vector3(1.1, 0.007, -9.4), 75.0, Vector3(0.56, 0.88, 0.56))
	_prop("old_military_crate", Vector3(2.9, 0, -25.0), 8.0, Vector3(1.8, 0.3, 0.6))


func _lamp(at: Vector3, yaw: float) -> void:
	var lamp: Node3D = (load("res://assets/models/industrial_wall_lamp/industrial_wall_lamp.gltf") as PackedScene).instantiate()
	lamp.position = at
	lamp.rotation_degrees.y = yaw
	add_child(lamp)
	for mesh: MeshInstance3D in lamp.find_children("*", "MeshInstance3D", true, false):
		mesh.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		for i in mesh.get_surface_override_material_count():
			var material := mesh.mesh.surface_get_material(i).duplicate() as BaseMaterial3D
			if material.emission_enabled:
				material.emission = EMERGENCY
				material.emission_energy_multiplier = 9.0
			else:
				material.albedo_color = Color(EMERGENCY, 0.25)
			mesh.set_surface_override_material(i, material)
	var light := OmniLight3D.new()
	light.light_color = EMERGENCY
	light.light_specular = 0.6
	light.omni_range = 7.0
	light.omni_attenuation = 1.2
	light.position = at + Vector3(0, 0, 0.28).rotated(Vector3.UP, deg_to_rad(yaw))
	add_child(light)
	_lamps.append(light)
	_mirror_lamps.append(Vector4.ZERO)


func _prop(id: String, at: Vector3, yaw: float, size: Vector3) -> void:
	var prop: Node3D = (load("res://assets/models/%s/%s.gltf" % [id, id]) as PackedScene).instantiate()
	prop.position = at
	prop.rotation_degrees.y = yaw
	add_child(prop)
	for mesh: MeshInstance3D in prop.find_children("*", "MeshInstance3D", true, false):
		for i in mesh.get_surface_override_material_count():
			var material := mesh.mesh.surface_get_material(i).duplicate() as BaseMaterial3D
			material.albedo_color = Color(0.4, 0.5, 0.5)
			mesh.set_surface_override_material(i, material)
	var shape := CollisionShape3D.new()
	var box := BoxShape3D.new()
	box.size = size
	shape.shape = box
	shape.position = at + Vector3(0, size.y * 0.5, 0)
	shape.rotation_degrees.y = yaw
	_body.add_child(shape)


func _steam(at: Vector3) -> void:
	var process := ParticleProcessMaterial.new()
	process.direction = Vector3(1, -0.5, 0)
	process.spread = 8.0
	process.initial_velocity_min = 0.35
	process.initial_velocity_max = 0.5
	process.gravity = Vector3(0, 0.25, 0)
	process.scale_min = 0.6
	process.scale_max = 1.0
	var growth := Curve.new()
	growth.add_point(Vector2(0, 0.25))
	growth.add_point(Vector2(1, 1.0))
	var growth_texture := CurveTexture.new()
	growth_texture.curve = growth
	process.scale_curve = growth_texture
	var fade := Gradient.new()
	fade.set_color(0, Color(1, 1, 1, 0.0))
	fade.add_point(0.15, Color(1, 1, 1, 0.55))
	fade.set_color(fade.get_point_count() - 1, Color(1, 1, 1, 0.0))
	var fade_texture := GradientTexture1D.new()
	fade_texture.gradient = fade
	process.color_ramp = fade_texture
	var quad := QuadMesh.new()
	quad.size = Vector2(0.9, 0.9)
	var material := ShaderMaterial.new()
	material.shader = load("res://shaders/steam.gdshader")
	material.set_shader_parameter("noise_tex", noise())
	material.set_shader_parameter("color", Color(0.2, 0.15, 0.11))
	quad.material = material
	var steam := GPUParticles3D.new()
	steam.process_material = process
	steam.draw_pass_1 = quad
	steam.amount = 6 # бюджет ТЗ: до 6 спрайтов на струю
	steam.lifetime = 2.4
	steam.preprocess = 2.4
	steam.position = at
	add_child(steam)


# --- Геометрия: всё с одним материалом сливается в один меш ---

func _tool(mat: String) -> SurfaceTool:
	if not _tools.has(mat):
		var tool := SurfaceTool.new()
		tool.begin(Mesh.PRIMITIVE_TRIANGLES)
		_tools[mat] = {"tool": tool, "count": 0}
	return _tools[mat].tool


# Затемнение у стыков стен, пола и потолка.
static func _occlusion(p: Vector3, normal: Vector3, room: AABB) -> float:
	var value := 1.0
	for axis in 3:
		if absf(normal[axis]) < 0.5:
			var d := minf(p[axis] - room.position[axis], room.end[axis] - p[axis])
			value *= lerpf(0.35, 1.0, smoothstep(0.0, 0.7, maxf(d, 0.0)))
	return value


# Лицевая сторона смотрит вдоль u x v.
func _quad(mat: String, origin: Vector3, u: Vector3, v: Vector3, room: AABB) -> void:
	var tool := _tool(mat)
	var normal := u.cross(v).normalized()
	var nu := maxi(1, ceili(u.length() / 0.4))
	var nv := maxi(1, ceili(v.length() / 0.4))
	var base: int = _tools[mat].count
	for j in nv + 1:
		for i in nu + 1:
			var p := origin + u * (float(i) / nu) + v * (float(j) / nv)
			var shade := _occlusion(p, normal, room)
			tool.set_color(Color(shade, shade, shade))
			tool.set_normal(normal)
			tool.set_uv(Vector2(u.length() * i / nu + origin.dot(u.normalized()), -(v.length() * j / nv + origin.dot(v.normalized()))))
			tool.add_vertex(p)
	for j in nv:
		for i in nu:
			var a := base + j * (nu + 1) + i
			var b := a + nu + 1
			for index: int in [a, b, a + 1, a + 1, b, b + 1]:
				tool.add_index(index)
	_tools[mat].count += (nu + 1) * (nv + 1)


func _box(mat: String, box: AABB, room: AABB, solid: bool) -> void:
	var a := box.position
	var b := box.end
	var s := box.size
	_quad(mat, Vector3(a.x, a.y, b.z), Vector3(s.x, 0, 0), Vector3(0, s.y, 0), room)
	_quad(mat, Vector3(b.x, a.y, a.z), Vector3(-s.x, 0, 0), Vector3(0, s.y, 0), room)
	_quad(mat, Vector3(b.x, a.y, b.z), Vector3(0, 0, -s.z), Vector3(0, s.y, 0), room)
	_quad(mat, Vector3(a.x, a.y, a.z), Vector3(0, 0, s.z), Vector3(0, s.y, 0), room)
	_quad(mat, Vector3(b.x, a.y, a.z), Vector3(0, 0, s.z), Vector3(-s.x, 0, 0), room)
	if solid:
		_collide(box)


func _tube(from: Vector3, to: Vector3, radius: float, room: AABB) -> void:
	var tool := _tool("pipe")
	var dir := (to - from).normalized()
	var side := dir.cross(Vector3.UP if absf(dir.y) < 0.9 else Vector3.RIGHT).normalized()
	var up := side.cross(dir)
	var sides := 14
	var base: int = _tools["pipe"].count
	for ring: Vector3 in [from, to]:
		for i in sides + 1:
			var angle := TAU * i / sides
			var normal := side * cos(angle) + up * sin(angle)
			var shade := lerpf(0.5, 1.0, normal.dot(room.get_center().direction_to(ring) * -1.0) * 0.5 + 0.5)
			tool.set_color(Color(shade, shade, shade))
			tool.set_normal(normal)
			tool.set_uv(Vector2(float(i) / sides * maxf(1.0, roundf(radius * 10.0)) * 0.5, ring.dot(dir)))
			tool.add_vertex(ring + normal * radius)
	for i in sides:
		var a := base + i
		var b := a + sides + 1
		for index: int in [a, a + 1, b, a + 1, b + 1, b]:
			tool.add_index(index)
	_tools["pipe"].count += (sides + 1) * 2
	# Торцы нужны только фланцам: у труб они упираются в стены.
	if from.distance_to(to) < 0.1:
		for cap: Array in [[from, -1.0], [to, 1.0]]:
			base = _tools["pipe"].count
			for i in sides:
				var angle: float = TAU * i / sides
				tool.set_color(Color(0.7, 0.7, 0.7))
				tool.set_normal(dir * cap[1])
				tool.set_uv(Vector2(cos(angle), sin(angle)) * radius)
				tool.add_vertex(cap[0] + (side * cos(angle) + up * sin(angle)) * radius)
			for i in range(1, sides - 1):
				var order: Array = [base, base + i + 1, base + i] if cap[1] > 0.0 else [base, base + i, base + i + 1]
				for index: int in order:
					tool.add_index(index)
			_tools["pipe"].count += sides


func _collide(box: AABB) -> void:
	var shape := CollisionShape3D.new()
	var box_shape := BoxShape3D.new()
	box_shape.size = box.size
	shape.shape = box_shape
	shape.position = box.get_center()
	_body.add_child(shape)


func _commit() -> void:
	# имя: [текстура, оттенок, плиток на метр, рельеф, лужи, сырость]
	var looks := {
		"wall": ["dirty_concrete", Color("8d9391"), 0.45, 1.3, 0.0, 0.9],
		"plaster": ["cracked_concrete_wall", Color("858a86"), 0.4, 1.3, 0.0, 0.7],
		"trim": ["concrete_wall_006", Color("a5a8a5"), 0.5, 1.0, 0.0, 0.5],
		"ceiling": ["concrete_wall_006", Color("8a8c8a"), 0.4, 1.0, 0.0, 0.3],
		"floor": ["damaged_concrete_floor", Color("b4b2ac"), 0.5, 1.2, 0.42, 0.0],
		"pipe": ["rusty_metal_04", Color("b98a6c"), 1.0, 1.0, 0.0, 0.3],
	}
	for mat: String in _tools:
		var look: Array = looks[mat]
		var material := ShaderMaterial.new()
		material.shader = load("res://shaders/surface.gdshader")
		for map: Array in [["albedo_tex", "diff"], ["normal_tex", "nor"], ["arm_tex", "arm"]]:
			material.set_shader_parameter(map[0], load("res://assets/tex/%s_%s.jpg" % [look[0], map[1]]))
		material.set_shader_parameter("noise_tex", noise())
		material.set_shader_parameter("tint", look[1])
		material.set_shader_parameter("uv_scale", Vector2(look[2], look[2]))
		material.set_shader_parameter("normal_depth", look[3])
		material.set_shader_parameter("puddles", look[4])
		material.set_shader_parameter("damp", look[5])
		if mat == "floor":
			_floor = material
		var tool: SurfaceTool = _tools[mat].tool
		tool.generate_tangents()
		var mesh := MeshInstance3D.new()
		mesh.name = mat.capitalize()
		mesh.mesh = tool.commit()
		mesh.material_override = material
		add_child(mesh)
	_tools.clear()
