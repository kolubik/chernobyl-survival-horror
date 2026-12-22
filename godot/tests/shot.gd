extends SceneTree
# Снимки сцены: godot --path . -s tests/shot.gd -- <папка>

const VIEWS := [
	["corridor", Vector3(0, 0.05, -1), 0.0, -4.0, true],
	["lamp", Vector3(-0.6, 0.05, -10.5), -10.0, -12.0, true],
	["room", Vector3(0, 0.05, -16.8), 14.0, -6.0, true],
	["dark", Vector3(-0.5, 0.05, -9.5), -4.0, -14.0, false],
]


func _initialize() -> void:
	_run.call_deferred()


func _run() -> void:
	var folder: String = OS.get_cmdline_user_args()[0]
	var main: Node3D = (load("res://main.tscn") as PackedScene).instantiate()
	root.add_child(main)
	main._scale = 0.5 # на программном рендере автоподбор разрешения не нужен
	var player: Player = main.get_node("Player")
	for view: Array in VIEWS:
		player.position = view[1]
		player.reset_physics_interpolation()
		player.flashlight.charge = 0.8
		player.flashlight.is_on = view[4]
		player.set_view(view[2], view[3])
		for i in 12:
			await process_frame
		player.set_view(view[2], view[3])
		await process_frame
		root.scaling_3d_scale = 0.9
		await RenderingServer.frame_post_draw
		root.get_texture().get_image().save_png("%s/%s.png" % [folder, view[0]])
		print(view[0], " draw calls ", RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME))
	quit()
