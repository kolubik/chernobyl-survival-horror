class_name Level
extends Node3D
# Участки С1 (коридор 16 x 3 м), С2 (вода 12 x 6 м) и С3 (комната 10 x 10 м) из docs/vs_architecture.md.
# Они соединены по кругу: коридор — комната — вода — проход — коридор.

const H := 2.8
const CORRIDOR := AABB(Vector3(-1.5, 0, -16), Vector3(3, H, 16))
const ROOM := AABB(Vector3(-5, 0, -26.2), Vector3(10, H, 10))
const WATER := AABB(Vector3(5.2, -0.45, -21.2), Vector3(6, H + 0.45, 12))
const PASSAGE := AABB(Vector3(1.5, 0, -10.9), Vector3(3.7, 2.2, 1.5))
const EAST_DOOR := AABB(Vector3(5, 0, -20.4), Vector3(0.2, 2.2, 1.5))
const WATER_LEVEL := -0.03
const ISLANDS: Array[Vector2] = [Vector2(7.7, -12.7), Vector2(9.5, -15.4), Vector2(7.9, -18.0)]
const DYNAMIC_LAYER := 1 << 10
const DOOR_HALF := 0.75
const DOOR_H := 2.2
const EMERGENCY := Color("d9822b")

static var _noise: Texture2D

var walkable: Array[Rect2] = [] # x и z
var solids: Array[Rect2] = []
var shelters: Array[Shelter] = []

var _body := StaticBody3D.new()
var _tools := {}
var _lamps: Array[OmniLight3D] = []
var _time := 0.0
var _mirrors: Array[ShaderMaterial] = []
var _water: ShaderMaterial
var _rings := PackedVector4Array()
var _next_ring := 0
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
	_build_water()
	_build_shelters()
	_commit()


func _process(delta: float) -> void:
	_time += delta
	for i in _lamps.size():
		# Аварийное питание слегка просаживается.
		var dip := 1.0 - 0.25 * maxf(0.0, sin(_time * (7.0 + i * 3.1)) * sin(_time * (1.3 + i * 0.4)))
		_lamps[i].light_energy = 2.2 * dip
		_mirror_lamps[i] = Vector4(_lamps[i].position.x, _lamps[i].position.y, _lamps[i].position.z, dip)
	for material in _mirrors:
		material.set_shader_parameter("lamps", _mirror_lamps)
	for i in _rings.size():
		_rings[i].z += delta
	_water.set_shader_parameter("rings", _rings)


# Освещённое фонариком место: лужи отражают и его. w — яркость.
func set_flashlight_spot(spot: Vector4) -> void:
	for material in _mirrors:
		material.set_shader_parameter("spot", spot)


static func is_water(at: Vector3) -> bool:
	return at.y < -0.08 and at.x > WATER.position.x


# Круги на воде от шага
func splash(at: Vector3, strength: float) -> void:
	_rings[_next_ring] = Vector4(at.x, at.z, 0.0, strength)
	_next_ring = (_next_ring + 1) % _rings.size()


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
	_side_wall("wall", 1.5, -16.0, 0.0, 0.0, -1.0, [PASSAGE], c)
	_quad("wall", Vector3(1.5, 0, 0), Vector3(-3, 0, 0), Vector3(0, H, 0), c)
	_door_wall("wall", -16.0, -1.5, 1.5, 1.0, c)
	# Комната
	_quad("floor", Vector3(-5, 0, r.end.z), Vector3(10, 0, 0), Vector3(0, 0, -10), r)
	_quad("ceiling", Vector3(5, H, r.end.z), Vector3(-10, 0, 0), Vector3(0, 0, -10), r)
	_quad("plaster", Vector3(-5, 0, r.end.z), Vector3(0, 0, -10), Vector3(0, H, 0), r)
	_side_wall("plaster", 5.0, r.position.z, r.end.z, 0.0, -1.0, [EAST_DOOR], r)
	_quad("plaster", Vector3(-5, 0, r.position.z), Vector3(10, 0, 0), Vector3(0, H, 0), r)
	_door_wall("plaster", r.end.z, -5.0, 5.0, -1.0, r)
	# Проём между ними
	var jamb := AABB(Vector3(-DOOR_HALF, 0, -16.2), Vector3(DOOR_HALF * 2, DOOR_H, 0.2))
	_quad("floor", Vector3(-DOOR_HALF, 0, -16), Vector3(DOOR_HALF * 2, 0, 0), Vector3(0, 0, -0.2), jamb)
	_quad("trim", Vector3(DOOR_HALF, DOOR_H, -16), Vector3(-DOOR_HALF * 2, 0, 0), Vector3(0, 0, -0.2), jamb)
	_quad("trim", Vector3(-DOOR_HALF, 0, -16), Vector3(0, 0, -0.2), Vector3(0, DOOR_H, 0), jamb)
	_quad("trim", Vector3(DOOR_HALF, 0, -16.2), Vector3(0, 0, 0.2), Vector3(0, DOOR_H, 0), jamb)

	# Проход к воде и второй проём
	for tunnel: AABB in [PASSAGE, EAST_DOOR]:
		var a := tunnel.position
		var s := tunnel.size
		var mat := "wall" if tunnel == PASSAGE else "trim"
		_quad("floor", Vector3(a.x, 0, a.z + s.z), Vector3(s.x, 0, 0), Vector3(0, 0, -s.z), tunnel)
		_quad("trim", Vector3(a.x + s.x, s.y, a.z + s.z), Vector3(-s.x, 0, 0), Vector3(0, 0, -s.z), tunnel)
		_quad(mat, Vector3(a.x, 0, a.z), Vector3(s.x, 0, 0), Vector3(0, s.y, 0), tunnel)
		_quad(mat, Vector3(a.x + s.x, 0, a.z + s.z), Vector3(-s.x, 0, 0), Vector3(0, s.y, 0), tunnel)
	for box: AABB in [c, r, WATER, PASSAGE, EAST_DOOR, jamb]:
		walkable.append(Rect2(box.position.x, box.position.z, box.size.x, box.size.z))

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
	_collide(AABB(Vector3(-6, -0.5, -27), Vector3(11.2, 0.5, 28)))
	_collide(AABB(Vector3(-6, H, -27), Vector3(18, 0.5, 28)))
	_collide(AABB(Vector3(-2, 0, -16), Vector3(0.5, H, 16)))
	_collide(AABB(Vector3(1.5, 0, -16.2), Vector3(3.5, H, 5.3)))
	_collide(AABB(Vector3(1.5, 0, -9.4), Vector3(3.7, H, 9.9)))
	_collide(AABB(Vector3(1.5, 2.2, -10.9), Vector3(3.7, H - 2.2, 1.5)))
	_collide(AABB(Vector3(-2, 0, 0), Vector3(4, H, 0.5)))
	_collide(AABB(Vector3(-5.5, 0, -16.2), Vector3(5.5 - DOOR_HALF, H, 0.2)))
	_collide(AABB(Vector3(DOOR_HALF, 0, -16.2), Vector3(5.5 - DOOR_HALF, H, 0.2)))
	_collide(AABB(Vector3(-DOOR_HALF, DOOR_H, -16.2), Vector3(DOOR_HALF * 2, H - DOOR_H, 0.2)))
	_collide(AABB(Vector3(-5.5, 0, -26.7), Vector3(0.5, H, 11)))
	_collide(AABB(Vector3(5, -0.5, -26.7), Vector3(0.2, H + 0.5, 6.3)))
	_collide(AABB(Vector3(5, -0.5, -18.9), Vector3(0.2, H + 0.5, 8.0)))
	_collide(AABB(Vector3(5, 2.2, -20.4), Vector3(0.2, H - 2.2, 1.5)))
	# Вода
	_collide(AABB(Vector3(5.2, -1, -21.2), Vector3(6, 0.55, 12)))
	_collide(AABB(Vector3(5.2, -0.5, -21.7), Vector3(6, H + 0.5, 0.5)))
	_collide(AABB(Vector3(5.2, -0.5, -9.2), Vector3(6, H + 0.5, 0.5)))
	_collide(AABB(Vector3(11.2, -0.5, -21.7), Vector3(0.5, H + 0.5, 13)))
	_collide(AABB(Vector3(-5.5, 0, -26.7), Vector3(11, H, 0.5)))


# Стена с проёмом в плоскости z. facing: +1 смотрит в коридор, -1 в комнату.
func _door_wall(mat: String, z: float, x0: float, x1: float, facing: float, room: AABB) -> void:
	for part: Array in [[x0, -DOOR_HALF, 0.0, H], [DOOR_HALF, x1, 0.0, H], [-DOOR_HALF, DOOR_HALF, DOOR_H, H]]:
		var width: float = part[1] - part[0]
		var start: float = part[0] if facing > 0.0 else part[1]
		_quad(mat, Vector3(start, part[2], z), Vector3(width * facing, 0, 0), Vector3(0, part[3] - part[2], 0), room)


# Стена в плоскости x с проёмами. facing: +1 смотрит на +x, -1 на -x.
func _side_wall(mat: String, x: float, z0: float, z1: float, y0: float, facing: float, gaps: Array, room: AABB) -> void:
	var z := z0
	var parts: Array[Vector4] = [] # z0, z1, y0, y1
	for gap: AABB in gaps:
		parts.append(Vector4(z, gap.position.z, y0, H))
		parts.append(Vector4(gap.position.z, gap.end.z, gap.end.y, H))
		if y0 < 0.0:
			parts.append(Vector4(gap.position.z, gap.end.z, y0, 0.0))
		z = gap.end.z
	parts.append(Vector4(z, z1, y0, H))
	for part in parts:
		var start := part.y if facing > 0.0 else part.x
		_quad(mat, Vector3(x, part.z, start), Vector3(0, 0, (part.x - part.y) * facing), Vector3(0, part.w - part.z, 0), room)


func _build_water() -> void:
	var w := WATER
	var bottom := w.position.y
	_quad("ceiling", Vector3(w.end.x, H, w.end.z), Vector3(-6, 0, 0), Vector3(0, 0, -12), w)
	_side_wall("wall", w.position.x, w.position.z, w.end.z, bottom, 1.0, [EAST_DOOR, PASSAGE], w)
	_quad("wall", Vector3(w.end.x, bottom, w.position.z), Vector3(0, 0, 12), Vector3(0, w.size.y, 0), w)
	_quad("wall", Vector3(w.position.x, bottom, w.position.z), Vector3(6, 0, 0), Vector3(0, w.size.y, 0), w)
	_quad("wall", Vector3(w.end.x, bottom, w.end.z), Vector3(-6, 0, 0), Vector3(0, w.size.y, 0), w)
	for z: float in [-13.9, -16.9]:
		_box("trim", AABB(Vector3(w.position.x, H - 0.25, z - 0.2), Vector3(6, 0.25, 0.4)), w, false)

	# Пандусы у проёмов: дно на 0,45 м ниже пола.
	for gap: AABB in [EAST_DOOR, PASSAGE]:
		var a := gap.position.z
		var b := gap.end.z
		_quad("trim", Vector3(5.2, 0, b), Vector3(1.6, bottom, 0), Vector3(0, 0, a - b), w)
		_convex([Vector3(5.2, 0, a), Vector3(5.2, 0, b), Vector3(6.8, bottom, a), Vector3(6.8, bottom, b), Vector3(5.2, bottom - 0.1, a), Vector3(5.2, bottom - 0.1, b)])
	# Островки 1,5 x 1,5 м с пологими краями
	for island in ISLANDS:
		var top := 0.13
		var points: Array[Vector3] = []
		for corner: Vector2 in [Vector2(-1, 1), Vector2(1, 1), Vector2(1, -1), Vector2(-1, -1)]:
			points.append(Vector3(island.x + corner.x * 0.75, top, island.y + corner.y * 0.75))
			points.append(Vector3(island.x + corner.x * 1.5, bottom - 0.05, island.y + corner.y * 1.5))
		_convex(points)
		_quad("trim", points[0], points[2] - points[0], points[6] - points[0], w)
		for i in 4:
			var j := (i + 1) % 4
			_slope("trim", points[i * 2 + 1], points[j * 2 + 1], points[j * 2], points[i * 2], w)

	for i in 6:
		_rings.append(Vector4(0, 0, 100, 0))
	var wave := noise().get_image()
	wave.decompress()
	wave.clear_mipmaps()
	wave.convert(Image.FORMAT_RGBA8)
	wave.bump_map_to_normal_map(9.0)
	wave.generate_mipmaps()
	_water = ShaderMaterial.new()
	_water.shader = load("res://shaders/water.gdshader")
	_water.set_shader_parameter("noise_tex", noise())
	_water.set_shader_parameter("wave_tex", ImageTexture.create_from_image(wave))
	_mirrors.append(_water)
	var plane := PlaneMesh.new()
	plane.size = Vector2(6, 12)
	var surface := MeshInstance3D.new()
	surface.mesh = plane
	surface.material_override = _water
	surface.position = Vector3(8.2, WATER_LEVEL, -15.2)
	surface.layers = 1 << _zone(w)
	surface.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(surface)


func _build_shelters() -> void:
	# Шкаф у левой стены комнаты: дверца с прорезями, смотрит на +x.
	var room := ROOM
	var z0 := -18.45
	_box("locker", AABB(Vector3(-5, 0, z0), Vector3(0.03, 1.95, 0.9)), room, false)
	_box("locker", AABB(Vector3(-5, 0, z0), Vector3(0.7, 1.95, 0.03)), room, false)
	_box("locker", AABB(Vector3(-5, 0, z0 + 0.87), Vector3(0.7, 1.95, 0.03)), room, false)
	_box("locker", AABB(Vector3(-5, 1.92, z0), Vector3(0.72, 0.03, 0.9)), room, false)
	_quad("locker", Vector3(-4.3, 1.92, z0 + 0.87), Vector3(-0.7, 0, 0), Vector3(0, 0, -0.84), room)
	var x := -4.325
	_box("locker", AABB(Vector3(x, 0.05, z0 + 0.03), Vector3(0.025, 1.36, 0.84)), room, false)
	_box("locker", AABB(Vector3(x, 1.76, z0 + 0.03), Vector3(0.025, 0.16, 0.84)), room, false)
	for side: float in [z0 + 0.03, z0 + 0.77]:
		_box("locker", AABB(Vector3(x, 1.41, side), Vector3(0.025, 0.35, 0.10)), room, false)
	for i in 4:
		_box("locker", AABB(Vector3(x, 1.455 + i * 0.08, z0 + 0.13), Vector3(0.025, 0.028, 0.64)), room, false)
	_box("locker", AABB(Vector3(x + 0.02, 0.95, z0 + 0.10), Vector3(0.035, 0.16, 0.025)), room, false)
	_add_shelter(AABB(Vector3(-5, 0, z0), Vector3(0.7, 1.95, 0.9)), Vector3(-4.62, 0, z0 + 0.45), -90.0, 1.585)

	# Стол у дальней стены: под ним можно лечь, смотреть на +z.
	_box("locker", AABB(Vector3(-0.9, 0.76, -26.15), Vector3(1.8, 0.05, 0.85)), room, false)
	_quad("locker", Vector3(-0.9, 0.76, -26.15), Vector3(1.8, 0, 0), Vector3(0, 0, 0.85), room)
	for leg: Vector2 in [Vector2(-0.87, -26.1), Vector2(0.82, -26.1), Vector2(-0.87, -25.37), Vector2(0.82, -25.37)]:
		_box("locker", AABB(Vector3(leg.x, 0, leg.y), Vector3(0.05, 0.76, 0.05)), room, false)
	_box("locker", AABB(Vector3(-0.88, 0.60, -25.345), Vector3(1.76, 0.16, 0.02)), room, false)
	_box("locker", AABB(Vector3(-0.86, 0.18, -26.1), Vector3(0.02, 0.58, 0.75)), room, false)
	_add_shelter(AABB(Vector3(-0.9, 0, -26.15), Vector3(1.8, 0.81, 0.85)), Vector3(0, 0, -25.68), 180.0, 0.42)


func _add_shelter(box: AABB, hide_point: Vector3, yaw: float, eye: float) -> void:
	_collide(box)
	var shelter := Shelter.new()
	shelter.center = box.get_center()
	shelter.hide_point = hide_point
	shelter.yaw_degrees = yaw
	shelter.eye_height = eye
	shelters.append(shelter)


func _build_pipes() -> void:
	# Вдоль левой стены коридора и дальше по комнате.
	for pipe: Array in [[-1.27, 2.38, 0.1], [-1.33, 2.12, 0.055], [-1.33, 1.96, 0.04]]:
		_pipe(Vector3(pipe[0], pipe[1], 0), Vector3(pipe[0], pipe[1], -16), pipe[2], CORRIDOR)
	for pipe: Array in [[2.35, 0.13], [2.02, 0.07]]:
		_pipe(Vector3(-5, pipe[0], -25.9), Vector3(5, pipe[0], -25.9), pipe[1], ROOM)
	_pipe(Vector3(4.75, 0, -24), Vector3(4.75, H, -24), 0.11, ROOM)
	_pipe(Vector3(4.75, 0, -24.4), Vector3(4.75, H, -24.4), 0.06, ROOM)
	for pipe: Array in [[10.95, 2.42, 0.12], [11.02, 2.12, 0.05]]:
		_pipe(Vector3(pipe[0], pipe[1], -9.2), Vector3(pipe[0], pipe[1], -21.2), pipe[2], WATER)
	_steam(Vector3(-1.3, 2.05, -7.0), 1.0)
	_steam(Vector3(10.9, 2.3, -15.4), -1.0)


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
	_lamp(Vector3(11.19, 1.85, -12.4), -90.0)
	_lamp(Vector3(11.19, 1.85, -19.0), -90.0)
	_prop("Barrel_01", Vector3(-3.9, 0.007, -25.1), 20.0, Vector3(0.56, 0.88, 0.56))
	_prop("Barrel_01", Vector3(-3.25, 0.007, -25.35), 110.0, Vector3(0.56, 0.88, 0.56))
	_prop("Barrel_01", Vector3(4.3, 0.007, -17.0), 200.0, Vector3(0.56, 0.88, 0.56))
	_prop("Barrel_01", Vector3(1.1, 0.007, -4.6), 75.0, Vector3(0.56, 0.88, 0.56))
	_prop("old_military_crate", Vector3(2.9, 0, -25.0), 8.0, Vector3(1.8, 0.3, 0.6))


func _lamp(at: Vector3, yaw: float) -> void:
	var lamp: Node3D = (load("res://assets/models/industrial_wall_lamp/industrial_wall_lamp.gltf") as PackedScene).instantiate()
	lamp.position = at
	lamp.rotation_degrees.y = yaw
	add_child(lamp)
	for mesh: MeshInstance3D in lamp.find_children("*", "MeshInstance3D", true, false):
		mesh.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		mesh.layers = 1 << _zone_at(at)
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
	# Лампы без теней не должны светить сквозь стены в соседний участок.
	light.light_cull_mask = (1 << _zone_at(at)) | DYNAMIC_LAYER | (1 << 3 if _zone_at(at) == 0 else 0)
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
	for mesh: MeshInstance3D in prop.find_children("*", "MeshInstance3D", true, false):
		mesh.layers = 1 << _zone_at(at)
	var reach := maxf(size.x, size.z) * 0.5
	solids.append(Rect2(at.x - reach, at.z - minf(reach, 0.45), reach * 2.0, minf(reach, 0.45) * 2.0))
	var shape := CollisionShape3D.new()
	var box := BoxShape3D.new()
	box.size = size
	shape.shape = box
	shape.position = at + Vector3(0, size.y * 0.5, 0)
	shape.rotation_degrees.y = yaw
	_body.add_child(shape)


func _steam(at: Vector3, side: float) -> void:
	var process := ParticleProcessMaterial.new()
	process.direction = Vector3(side, -0.5, 0)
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

# Участок по коробке комнаты: 0 коридор, 1 комната, 2 вода, 3 проход.
static func _zone(room: AABB) -> int:
	if room == WATER:
		return 2
	if room == PASSAGE:
		return 3
	return 1 if room == ROOM or room == EAST_DOOR else 0


static func _zone_at(at: Vector3) -> int:
	if at.x > 5.1:
		return 2
	return 1 if at.z < -16.1 else 0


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
func _quad(look: String, origin: Vector3, u: Vector3, v: Vector3, room: AABB) -> void:
	var mat := "%s:%d" % [look, _zone(room)]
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


# Четырёхугольник по углам: два нижних, два верхних.
func _slope(look: String, a: Vector3, b: Vector3, c: Vector3, d: Vector3, room: AABB) -> void:
	var mat := "%s:%d" % [look, _zone(room)]
	var tool := _tool(mat)
	var base: int = _tools[mat].count
	var normal := (b - a).cross(d - a).normalized()
	for p: Vector3 in [a, b, c, d]:
		tool.set_color(Color(0.8, 0.8, 0.8))
		tool.set_normal(normal)
		tool.set_uv(Vector2(p.dot((b - a).normalized()), -p.dot((d - a).normalized())))
		tool.add_vertex(p)
	for index: int in [base, base + 3, base + 1, base + 1, base + 3, base + 2]:
		tool.add_index(index)
	_tools[mat].count += 4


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
	var key := "pipe:%d" % _zone(room)
	var tool := _tool(key)
	var dir := (to - from).normalized()
	var side := dir.cross(Vector3.UP if absf(dir.y) < 0.9 else Vector3.RIGHT).normalized()
	var up := side.cross(dir)
	var sides := 14
	var base: int = _tools[key].count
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
	_tools[key].count += (sides + 1) * 2
	# Торцы нужны только фланцам: у труб они упираются в стены.
	if from.distance_to(to) < 0.1:
		for cap: Array in [[from, -1.0], [to, 1.0]]:
			base = _tools[key].count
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
			_tools[key].count += sides


func _convex(points: Array[Vector3]) -> void:
	var shape := CollisionShape3D.new()
	var convex := ConvexPolygonShape3D.new()
	convex.points = PackedVector3Array(points)
	shape.shape = convex
	_body.add_child(shape)


func _collide(box: AABB) -> void:
	if box.position.y < 1.0 and box.end.y > 0.3:
		solids.append(Rect2(box.position.x, box.position.z, box.size.x, box.size.z))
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
		"locker": ["rusty_metal_04", Color("d5ded2"), 0.9, 1.0, 0.0, 0.4],
		"pipe": ["rusty_metal_04", Color("b98a6c"), 1.0, 1.0, 0.0, 0.3],
	}
	var materials := {}
	for look_name: String in looks:
		var look: Array = looks[look_name]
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
		materials[look_name] = material
	_mirrors.append(materials["floor"])
	for mat: String in _tools:
		var tool: SurfaceTool = _tools[mat].tool
		tool.generate_tangents()
		var mesh := MeshInstance3D.new()
		mesh.name = mat.replace(":", "_")
		mesh.layers = 1 << int(mat.get_slice(":", 1))
		mesh.mesh = tool.commit()
		mesh.material_override = materials[mat.get_slice(":", 0)]
		add_child(mesh)
	_tools.clear()
