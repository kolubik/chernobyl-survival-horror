extends SceneTree
# Снимки интро: godot --path . -s tests/shot_intro.gd -- <папка>

# акт, время
const MOMENTS := [[1, 2.5], [1, 5.8], [2, 0.12], [2, 3.0], [2, 4.4], [2, 5.5], [2, 7.0], [2, 8.2], [3, 1.6], [3, 6.0]]


func _initialize() -> void:
	_run.call_deferred()


func _run() -> void:
	Intro.flags_path = "user://test_intro.cfg"
	var intro: Intro = (load("res://frontend.tscn") as PackedScene).instantiate()
	root.add_child(intro)
	intro.set_process(false)
	for moment: Array in MOMENTS:
		intro._enter(moment[0], moment[1])
		intro._scene_time = moment[1] + moment[0] * 9.0
		intro._update()
		for i in 2:
			await process_frame
		await RenderingServer.frame_post_draw
		root.get_texture().get_image().save_png("%s/act%d_%04.1f.png" % [OS.get_cmdline_user_args()[0], moment[0], moment[1]])
	print("draw calls ", RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME))
	quit()
