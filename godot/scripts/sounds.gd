class_name Sounds
extends RefCounted

const BUS := &"World"


# Общая гулкость помещения
static func setup_bus() -> void:
	if AudioServer.get_bus_index(BUS) >= 0:
		return
	var index := AudioServer.bus_count
	AudioServer.add_bus(index)
	AudioServer.set_bus_name(index, BUS)
	var reverb := AudioEffectReverb.new()
	reverb.room_size = 0.55
	reverb.damping = 0.55
	reverb.wet = 0.22
	reverb.hipass = 0.1
	AudioServer.add_bus_effect(index, reverb)


static func stream(id: String) -> AudioStream:
	var source: AudioStreamWAV = load("res://assets/sound/%s.wav" % id)
	if id.ends_with("_loop") and source.loop_mode == AudioStreamWAV.LOOP_DISABLED:
		source.loop_mode = AudioStreamWAV.LOOP_FORWARD
		source.loop_end = roundi(source.get_length() * source.mix_rate)
	return source


static func flat(parent: Node, id: String, volume_db: float, bus := BUS) -> AudioStreamPlayer:
	var player := AudioStreamPlayer.new()
	player.stream = stream(id)
	player.volume_db = volume_db
	player.bus = bus
	parent.add_child(player)
	return player


static func spatial(parent: Node3D, id: String, volume_db: float, reach: float) -> AudioStreamPlayer3D:
	var player := AudioStreamPlayer3D.new()
	player.stream = stream(id)
	player.volume_db = volume_db
	player.unit_size = 3.0
	player.max_distance = reach
	player.panning_strength = 1.6
	player.attenuation_filter_cutoff_hz = 6000.0
	player.bus = BUS
	parent.add_child(player)
	return player


static func steps(in_water: bool) -> AudioStream:
	return stream("step_%s_%d" % ["water" if in_water else "dry", randi() % 3])
