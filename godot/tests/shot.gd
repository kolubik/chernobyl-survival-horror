extends SceneTree
# Снимки сцены: godot --path . -s tests/shot.gd -- <папка> [имена через запятую]

const S := FireflyRules.State
# имя, игрок, поворот, наклон, фонарик, где тварь, её поворот, состояние
const VIEWS := [
	["corridor", Vector3(0, 0.05, -1), 0.0, -4.0, true, Vector3(0, 0, -7.5), 180.0, S.PATROL],
	["stun", Vector3(-3, 0.05, -19.5), -60.0, 0.0, true, Vector3(-0.3, 0, -21.1), 120.0, S.STUNNED],
	["close", Vector3(-0.5, 0.05, -19.5), 0.0, 4.0, true, Vector3(-0.35, 0, -21.4), 165.0, S.PATROL],
	["side", Vector3(-1.6, 0.05, -20.6), -72.0, -6.0, true, Vector3(0.6, 0, -21.3), 190.0, S.PATROL],
	["dark", Vector3(-0.5, 0.05, -18.0), 0.0, 0.0, false, Vector3(0.6, 0, -22.0), 150.0, S.HUNT],
	["water", Vector3(6.6, 0.05, -10.1), -28.0, -10.0, true, Vector3(9.8, -0.45, -16.8), 160.0, S.HUNT],
	["water2", Vector3(8.4, 0.05, -20.6), 172.0, -8.0, true, Vector3(0, 0, -5), 0.0, S.PATROL],
	["locker", Vector3(-2.7, 0.05, -18.4), 80.0, -6.0, true, Vector3(0, 0, -5), 0.0, S.PATROL],
	["locker2", Vector3(-2.2, 0.05, -18.0), 90.0, -4.0, true, Vector3(0, 0, -5), 0.0, S.PATROL],
	["in_locker", Vector3(-3.4, 0.05, -18.0), 90.0, 0.0, false, Vector3(-2.3, 0, -18.3), 90.0, S.INVESTIGATE],
	["in_table", Vector3(0, 0.05, -24.5), 0.0, -20.0, false, Vector3(0.6, 0, -23.2), 0.0, S.INVESTIGATE],
]


func _initialize() -> void:
	_run.call_deferred()


func _run() -> void:
	var args := OS.get_cmdline_user_args()
	var main: Node3D = (load("res://main.tscn") as PackedScene).instantiate()
	root.add_child(main)
	main._scale = 0.5 # на программном рендере автоподбор разрешения не нужен
	var hud: Hud = main.get_node("Ui/Hud")
	hud._on_title_closed = Callable()
	hud._title.visible = false
	hud._curtain.visible = false
	main._begin()
	var player: Player = main.get_node("Player")
	var firefly: Firefly = main.get_node("Firefly")
	firefly.set_physics_process(false)
	for view: Array in VIEWS:
		if args.size() > 1 and not args[1].split(",").has(view[0]):
			continue
		if player.shelter != null:
			player.interact()
		player.position = view[1]
		player.reset_physics_interpolation()
		player.flashlight.charge = 0.8
		player.flashlight.is_on = view[4]
		player.set_view(view[2], view[3])
		firefly.position = view[5]
		firefly.rotation_degrees.y = view[6]
		firefly.state = view[7]
		firefly._path = PackedVector3Array()
		firefly._phase = 0.9
		for i in 3:
			await physics_frame
		if view[0].begins_with("in_"):
			player.interact()
			player.hold_breath(true)
			player._ease = Vector3.ZERO
		for i in 40:
			firefly._moved = 0.03 if view[7] in [S.PATROL, S.HUNT] else 0.0
			firefly._animate(1.0 / 60.0)
		for i in 9:
			await process_frame
		if player.shelter == null:
			player.set_view(view[2], view[3])
		for i in 60:
			player._update_light()
		await process_frame
		root.scaling_3d_scale = 0.9
		await RenderingServer.frame_post_draw
		root.get_texture().get_image().save_png("%s/%s.png" % [args[0], view[0]])
		print(view[0], " draw calls ", RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME))
	quit()
