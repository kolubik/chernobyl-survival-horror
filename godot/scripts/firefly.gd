class_name Firefly
extends Node3D
# «Светляк» (ТЗ-21, 22, 23). Автомат повторяет Source/ZeroAsh/AI.

signal caught_player

const State := FireflyRules.State
const Trigger := FireflyRules.Trigger
const NAMES: Array[String] = ["патруль", "поиск", "охота", "ослеплён", "отход"]
const PATROL: Array[Vector3] = [
	Vector3(0, 0, -24.4), Vector3(-3.2, 0, -19.5), Vector3(0, 0, -14.0), Vector3(0.2, 0, -3.5),
	Vector3(3.4, 0, -10.15), Vector3(9.8, 0, -11.2), Vector3(9.6, 0, -19.6), Vector3(3.4, 0, -19.6),
]
const CHEST := Vector3(0, 1.45, 0)
const LEG := 1.06

var player: Player
var level: Level
var nav: NavGrid
var state := State.PATROL
var is_rushing := false

var _signals: Array[Dictionary] = []
var _target := Vector3.ZERO
var _point := 0
var _timer := 0.0
var _held := 0.0
var _cooldown := 0.0
var _has_caught := false
var _path := PackedVector3Array()
var _speed := 0.0
var _rush_left := 0.0
var _recovery := 0.0
var _rush_dir := Vector3.ZERO
var _pending: Array = []
var _moved := 0.0

var _skeleton: Skeleton3D
var _bones := {}
var _material := ShaderMaterial.new()
var _pose := {"lean": 0.0, "arms": 0.0, "swing": 0.0, "scan": 0.0, "guard": 0.0}
var _phase := 0.0
var _time := 0.0
var _heat := 0.0
var _ground := 0.0
var _scrape_in := 5.0
var _crackle: AudioStreamPlayer3D
var _hiss: AudioStreamPlayer3D
var _voice: AudioStreamPlayer3D
var _feet: AudioStreamPlayer3D


func _ready() -> void:
	physics_interpolation_mode = Node.PHYSICS_INTERPOLATION_MODE_OFF
	var model: Node3D = (load("res://assets/creature/firefly.glb") as PackedScene).instantiate()
	add_child(model)
	_skeleton = model.find_children("*", "Skeleton3D", true, false)[0]
	for i in _skeleton.get_bone_count():
		_bones[_skeleton.get_bone_name(i)] = i
	_material.shader = load("res://shaders/firefly.gdshader")
	_material.set_shader_parameter("char_tex", load("res://assets/creature/char.png"))
	for mesh: MeshInstance3D in model.find_children("*", "MeshInstance3D", true, false):
		mesh.material_override = _material
		mesh.layers = Level.DYNAMIC_LAYER
		mesh.custom_aabb = AABB(Vector3(-1.5, -0.3, -1.6), Vector3(3, 3, 3.2))

	# Тусклый фосфорный отсвет вокруг
	var glow := OmniLight3D.new()
	glow.light_color = Color(0.42, 1.0, 0.5)
	glow.light_energy = 0.55
	glow.light_specular = 0.3
	glow.omni_range = 3.0
	glow.position = Vector3(0, 1.45, -0.35)
	add_child(glow)

	var body := AnimatableBody3D.new()
	body.collision_layer = 2
	body.collision_mask = 0
	body.sync_to_physics = false
	var shape := CollisionShape3D.new()
	var capsule := CapsuleShape3D.new()
	capsule.radius = 0.32
	capsule.height = 2.0
	shape.shape = capsule
	shape.position.y = 1.0
	body.add_child(shape)
	add_child(body)

	_crackle = Sounds.spatial(self, "crackle_loop", 0.0, 16.0)
	_hiss = Sounds.spatial(self, "hiss_loop", -8.0, 14.0)
	_voice = Sounds.spatial(self, "hiss_burst", 4.0, 30.0)
	_feet = Sounds.spatial(self, "step_dry_0", -4.0, 18.0)
	for sound: AudioStreamPlayer3D in [_crackle, _hiss, _voice, _feet]:
		sound.position = CHEST


func start(at_point: int) -> void:
	_point = at_point
	position = PATROL[at_point]
	_crackle.play()
	_hiss.play(1.0)
	_enter(State.PATROL, State.PATROL)


func _physics_process(delta: float) -> void:
	if player != null and nav != null:
		step(delta)


func step(delta: float) -> void:
	_cooldown = maxf(_cooldown - delta, 0.0)
	_moved = 0.0
	if not _has_caught:
		_sense_beam(delta)
		_process_signals()
		_tick_state(delta)
		_move(delta)
	_animate(delta)


# --- Сенсоры ---

func receive_noise(event: NoiseEvent) -> void:
	var depth := event.depth(position)
	_add_signal(FireflyRules.classify_noise(state, depth, event.position.distance_to(position)), event.position)


func receive_forced_inhale() -> void:
	if state != State.HUNT and state != State.STUNNED and position.distance_to(player.position) <= FireflyRules.SHELTER_RADIUS:
		_add_signal(Trigger.FORCED_INHALE, player.position)


func _sense_beam(delta: float) -> void:
	var origin := player.beam_origin()
	var to := position + CHEST - origin
	var distance := to.length()
	var angle := rad_to_deg(player.beam_direction().angle_to(to))
	if player.flashlight.brightness() <= 0.0 or distance > FireflyRules.BEAM_FAR or angle > FireflyRules.BEAM_ANGLE \
			or not _is_clear(origin, position + CHEST):
		_held = 0.0
		return
	_held = _held + delta if distance <= FireflyRules.BEAM_CLOSE else 0.0
	_add_signal(FireflyRules.classify_beam(state, distance, angle, _held, _cooldown > 0.0), player.position)


func _is_clear(from: Vector3, to: Vector3) -> bool:
	var query := PhysicsRayQueryParameters3D.create(from, to, 1, [player.get_rid()])
	return get_world_3d().direct_space_state.intersect_ray(query).is_empty()


func _add_signal(trigger: Trigger, at: Vector3) -> void:
	if trigger != Trigger.NONE:
		_signals.append({"trigger": trigger, "at": at})


func _process_signals() -> void:
	var best := {}
	var refresh := {}
	for item in _signals:
		if item.trigger == Trigger.HUNT_REFRESH or item.trigger == Trigger.SEARCH_REFRESH:
			refresh = item
		elif best.is_empty() or FireflyRules.priority(item.trigger) >= FireflyRules.priority(best.trigger):
			best = item
	_signals.clear()
	if not best.is_empty():
		_target = best.at
		_change(FireflyRules.target_state(best.trigger))
	elif not refresh.is_empty():
		_target = refresh.at
		_timer = 0.0
		_go(_target, FireflyRules.HUNT_SPEED if state == State.HUNT else FireflyRules.INVESTIGATE_SPEED)


# --- Состояния ---

func _change(next: State) -> void:
	var previous := state
	if previous == State.STUNNED:
		_cooldown = FireflyRules.STUN_COOLDOWN
	state = next
	_enter(next, previous)


func _enter(next: State, previous: State) -> void:
	_timer = 0.0
	match next:
		State.PATROL:
			_point = _nearest_point()
			_go(PATROL[_point], FireflyRules.PATROL_SPEED)
		State.INVESTIGATE:
			_go(_target, FireflyRules.INVESTIGATE_SPEED)
		State.HUNT:
			_voice.stream = Sounds.stream("hiss_burst")
			_voice.play()
			if previous == State.STUNNED:
				_target = player.position
				_start_rush(_target)
			_go(_target, FireflyRules.HUNT_SPEED)
		State.STUNNED:
			_stop()
			_hiss.play(1.9)
		State.RETREAT:
			_go(PATROL[_nearest_point()], FireflyRules.PATROL_SPEED)


func _tick_state(delta: float) -> void:
	match state:
		State.PATROL:
			if _has_arrived():
				_point = (_point + 1) % PATROL.size()
				_go(PATROL[_point], FireflyRules.PATROL_SPEED)
		State.INVESTIGATE:
			var near := player.shelter != null and position.distance_to(player.position) <= FireflyRules.SHELTER_RADIUS
			if near and not player.is_hidden():
				_target = player.position
				_change(State.HUNT)
				return
			if _has_arrived():
				_timer += delta
				if _timer >= (FireflyRules.SEARCH_SECONDS_SHELTER if near else FireflyRules.SEARCH_SECONDS):
					_change(State.PATROL)
		State.HUNT:
			if _try_catch():
				return
			_timer += delta
			if _timer >= FireflyRules.HUNT_LOST_SECONDS:
				_change(State.RETREAT)
		State.STUNNED:
			_timer += delta
			if _timer >= FireflyRules.STUN_SECONDS:
				_change(State.HUNT)
		State.RETREAT:
			if _has_arrived():
				_change(State.PATROL)


func _try_catch() -> bool:
	if player.is_hidden() or position.distance_to(player.position) >= FireflyRules.CATCH_DISTANCE:
		return false
	# Через стену не ловит. Стенки укрытия не защищают.
	if player.shelter == null and not _is_clear(position + Vector3.UP, player.position + Vector3.UP):
		return false
	_has_caught = true
	_stop()
	_voice.stream = Sounds.stream("hiss_burst")
	_voice.volume_db = 9.0
	_voice.play()
	caught_player.emit()
	return true


# Встать перед лицом игрока на время гибели
func loom_over(eye: Vector3, forward: Vector3) -> void:
	var flat := Vector3(forward.x, 0, forward.z).normalized()
	position = Vector3(eye.x, position.y, eye.z) + flat * 0.85
	rotation.y = atan2(flat.x, flat.z)


func _nearest_point() -> int:
	var best := 0
	for i in PATROL.size():
		if PATROL[i].distance_squared_to(position) < PATROL[best].distance_squared_to(position):
			best = i
	return best


# --- Передвижение ---

func _go(to: Vector3, speed: float) -> void:
	if is_rushing or _recovery > 0.0:
		_pending = [to, speed]
		return
	_path = nav.find_path(position, to)
	_speed = speed


func _stop() -> void:
	_path = PackedVector3Array()
	_pending = []
	is_rushing = false
	_recovery = 0.0


func _has_arrived() -> bool:
	return _path.is_empty() and not is_rushing and _recovery <= 0.0


func _start_rush(to: Vector3) -> void:
	var offset := (to - position) * Vector3(1, 0, 1)
	_rush_left = minf(offset.length(), FireflyRules.RUSH_DISTANCE)
	_rush_dir = offset.normalized()
	is_rushing = true
	_path = PackedVector3Array()


func _move(delta: float) -> void:
	var before := position
	if is_rushing:
		var length := minf(FireflyRules.RUSH_SPEED * delta, _rush_left)
		var next := position + _rush_dir * length
		if nav.is_free(next) or not nav.is_free(position):
			position = next
			_rush_left -= length
		else:
			_rush_left = 0.0
		_face(_rush_dir, delta, 14.0)
		if _rush_left <= 0.001:
			is_rushing = false
			_recovery = FireflyRules.RUSH_RECOVERY
	elif _recovery > 0.0:
		_recovery -= delta
		if _recovery <= 0.0 and not _pending.is_empty():
			var request := _pending
			_pending = []
			_go(request[0], request[1])
	elif not _path.is_empty():
		var left := _speed * delta
		while left > 0.0 and not _path.is_empty():
			var to := (_path[0] - position) * Vector3(1, 0, 1)
			if to.length() <= left:
				position += to
				left -= to.length()
				_path.remove_at(0)
			else:
				position += to.normalized() * left
				_face(to, delta, 6.0)
				left = 0.0
	if state == State.STUNNED:
		_face(player.position - position, delta, 5.0)
	_moved = Vector2(position.x - before.x, position.z - before.z).length()

	var query := PhysicsRayQueryParameters3D.create(position * Vector3(1, 0, 1) + Vector3(0, 0.5, 0), position * Vector3(1, 0, 1) - Vector3(0, 1, 0), 1)
	var hit := get_world_3d().direct_space_state.intersect_ray(query)
	if not hit.is_empty():
		_ground = hit.position.y
	position.y = lerpf(position.y, _ground, 1.0 - exp(-12.0 * delta))


func _face(direction: Vector3, delta: float, rate: float) -> void:
	if direction.length_squared() > 0.0001:
		rotation.y = lerp_angle(rotation.y, atan2(-direction.x, -direction.z), 1.0 - exp(-rate * delta))


# --- Вид и звук ---

func _animate(delta: float) -> void:
	_time += delta
	var speed := _moved / maxf(delta, 0.0001)
	var searching := state == State.INVESTIGATE and _path.is_empty()
	var goal := {
		"lean": 0.55 if is_rushing else (0.22 if state == State.HUNT else (-0.22 if state == State.STUNNED else 0.0)),
		"arms": 1.0 if is_rushing or _has_caught else (0.35 if state == State.HUNT else 0.0),
		"swing": clampf(0.24 + speed * 0.14, 0.0, 0.85) if speed > 0.05 else 0.0,
		"scan": 1.0 if searching else 0.25,
		"guard": 1.0 if state == State.STUNNED else 0.0,
	}
	for key: String in goal:
		_pose[key] = lerpf(_pose[key], goal[key], 1.0 - exp(-9.0 * delta))

	var swing: float = _pose.swing
	var previous := _phase
	_phase += _moved * TAU / maxf(4.0 * LEG * sin(maxf(swing, 0.24)), 0.5)
	if floorf(previous / PI) != floorf(_phase / PI):
		_footstep(speed)

	var hunch := 0.16
	var tremor: float = _pose.guard * 0.05 * sin(_time * 71.0)
	var breathing := 0.02 * sin(_time * 1.7)
	_rotate("spine", Vector3(-hunch - _pose.lean * 0.5 + breathing, 0.10 * swing * sin(_phase), 0))
	_rotate("chest", Vector3(-hunch * 1.7 - _pose.lean * 0.5, -0.22 * swing * sin(_phase), tremor))
	_rotate("neck", Vector3(hunch + _pose.lean * 0.5, 0, 0))
	var twitch := 0.14 if fmod(_time, 3.7) < 0.16 else 0.0
	_rotate("head", Vector3(hunch * 1.6 + _pose.lean * 0.45 - _pose.guard * 0.2, _pose.scan * 0.8 * sin(_time * 1.1) * (1.0 - _pose.arms), twitch + 0.12 * sin(_time * 0.6) + tremor * 2.0))
	for side: float in [1.0, -1.0]:
		var suffix := "r" if side > 0.0 else "l"
		var phase := _phase + (0.0 if side > 0.0 else PI)
		var leg: float = 0.20 + swing * sin(phase) + _pose.lean * 0.25
		var knee: float = -0.42 - swing * 1.0 * maxf(cos(phase), 0.0) - swing * 0.15
		_rotate("leg_" + suffix, Vector3(leg, 0, 0))
		_rotate("shin_" + suffix, Vector3(knee, 0, 0))
		_rotate("foot_" + suffix, Vector3(-(leg + knee) * 0.75, 0, 0))
		var arm: float = 0.30 - swing * 0.6 * sin(phase) + _pose.arms * 1.25 + _pose.guard * 0.95
		_rotate("arm_" + suffix, Vector3(arm, 0, -side * (0.36 - _pose.arms * 0.1 + _pose.guard * 0.25)))
		_rotate("fore_" + suffix, Vector3(0.45 + _pose.guard * 1.45 + _pose.arms * 0.1 + tremor, side * _pose.guard * 0.9, 0))
		_rotate("hand_" + suffix, Vector3(0.2 + _pose.arms * 0.5 + 0.1 * sin(_time * 1.3 + side), 0, 0))
	var hips: int = _bones["hips"]
	var rest := _skeleton.get_bone_rest(hips).origin
	_skeleton.set_bone_pose_position(hips, rest + Vector3(0.03 * swing * sin(_phase), -0.05 - 0.10 * swing * absf(sin(_phase)), 0))

	_heat = lerpf(_heat, 1.0 if state == State.HUNT or state == State.STUNNED else 0.0, 1.0 - exp(-4.0 * delta))
	_material.set_shader_parameter("heat", _heat)
	_hiss.volume_db = lerpf(-8.0, 2.0, _heat)
	_scrape_in -= delta
	if _scrape_in <= 0.0:
		_scrape_in = randf_range(6.0, 11.0)
		if state == State.PATROL and not _voice.playing:
			_voice.stream = Sounds.stream("scrape")
			_voice.play()


func _rotate(bone: String, angles: Vector3) -> void:
	_skeleton.set_bone_pose_rotation(_bones[bone], Quaternion.from_euler(angles))


func _footstep(speed: float) -> void:
	var in_water := Level.is_water(position)
	_feet.stream = Sounds.steps(in_water)
	_feet.pitch_scale = randf_range(0.68, 0.8)
	_feet.volume_db = lerpf(-6.0, 3.0, clampf(speed / 4.0, 0.0, 1.0))
	_feet.play()
	if in_water:
		level.splash(position, clampf(0.5 + speed * 0.2, 0.0, 1.5))
