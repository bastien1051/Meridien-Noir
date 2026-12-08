extends Node
## Captures d'écran du jeu, dans /screenshots.

var dir = ""

func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	dir = ProjectSettings.globalize_path("res://screenshots")
	DirAccess.make_dir_recursive_absolute(dir)
	call_deferred("_run")


func _run() -> void:
	DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_WINDOWED)
	DisplayServer.window_set_size(Vector2i(1280, 720))
	Settings.graphics = "moyenne"
	var shell = get_parent()
	var vista = MarseilleLevel.new()
	vista.vista_mode = true
	vista.name = "Niveau"
	shell.world.add_child(vista)
	shell.menus.show_title()
	await _settle(12)
	await _capture("01_titre.png")
	shell.menus.hide()
	_pose_camera(vista, Vector3(15.5, 6.4, 1.2), Vector3(-1.0, 1.6, -28.0))
	await _settle(10)
	await _capture("02_quais_nuit.png")
	vista.queue_free()
	await get_tree().process_frame
	Game.new_mission("agent")
	var level = MarseilleLevel.new()
	level.name = "Niveau"
	shell.world.add_child(level)
	shell.level = level
	shell.hud.visible = true
	await get_tree().process_frame
	await _settle(6)
	Subtitles.clear_all()
	for g in level.guards.values():
		g.set_physics_process(false)
	var prom: GuardActor = level.guards["prom"]
	prom.global_position = Vector3(10.6, 0.05, -24.6)
	prom.rotation.y = 2.4
	var player: Operative = level.player
	player.global_position = Vector3(6.6, 0.05, -20.2)
	player.yaw = 0.35
	player.crouching = true
	player._fit_capsule()
	player.can_control = false
	await _settle(8)
	await _capture("03_ombre_garde.png")
	player._toggle_nv()
	player.global_position = Vector3(8.2, 0.05, -18.6)
	player.yaw = 0.55
	await _settle(6)
	await _capture("04_vision_nocturne.png")
	player._toggle_nv()
	var docker: GuardActor = level.guards["docker"]
	docker.global_position = Vector3(1.2, 0.05, -16.2)
	docker.rotation.y = 0.2
	player.global_position = docker.global_position + Vector3(-0.15, 0, 0.85)
	player.yaw = 0.15
	player.crouching = false
	player._fit_capsule()
	if player.human:
		player.human.play_strike()
		player.human.drive(0.016, "aim", 0.0)
		player.human.rotation.y = player.yaw
	_pose_camera(level, player.global_position + Vector3(-2.4, 1.45, 1.3), player.global_position + Vector3(0, 1.1, 0))
	await _settle(6)
	await _capture("05_neutralisation.png")
	# Retour à la caméra du joueur.
	for c in level.get_children():
		if c is Camera3D and c != player.camera:
			c.queue_free()
	player.camera.current = true
	player.disguised = true
	player.human.set_disguise(true)
	player.suspicion = 0.35
	player.global_position = Vector3(11.2, 0.05, -16.5)
	player.yaw = PI
	prom.global_position = Vector3(12.4, 0.05, -19.5)
	prom.rotation.y = 0.0
	var enf: GuardActor = level.guards["enforcer"]
	enf.global_position = Vector3(8.5, 0.05, -14.2)
	enf.rotation.y = 0.6
	shell.hud.visible = true
	await _settle(6)
	await _capture("06_deguisement.png")
	player.disguised = false
	player.human.set_disguise(false)
	player.global_position = Vector3(-17.2, 0.05, -29.6)
	player.yaw = 2.2
	player.crouching = false
	player._fit_capsule()
	if level.hostage:
		level.hostage.global_position = Vector3(-20.4, 0.05, -31.0)
		level.hostage.rotation.y = 0.4
	_pose_camera(level, Vector3(-14.6, 1.65, -27.8), Vector3(-19.6, 1.05, -30.8))
	await _settle(8)
	await _capture("07_otage.png")
	shell.hud.visible = false
	Subtitles.clear_all()
	shell.menus.show_rating({
		"rank": "Fantôme",
		"line": "Ils n'ont rien vu. Le port dort encore.",
		"stats": {"detections": 0, "kills": 0, "knockouts": 2, "bodies_found": 0},
		"elapsed": 754,
		"difficulty": "agent",
	})
	await _settle(4)
	await _capture("08_classement.png")
	print("SHOTS_OK")
	get_tree().quit(0)


func _pose_camera(parent: Node, from: Vector3, at: Vector3) -> void:
	var cam = Camera3D.new()
	cam.fov = 48.0
	cam.current = true
	cam.position = from
	parent.add_child(cam)
	cam.look_at(at, Vector3.UP)


func _settle(n: int) -> void:
	for i in n:
		await get_tree().process_frame


func _capture(file_name: String) -> void:
	await RenderingServer.frame_post_draw
	var img = get_viewport().get_texture().get_image()
	var path = dir.path_join(file_name)
	var err = img.save_png(path)
	print("SHOT ", file_name, " ", img.get_width(), "x", img.get_height(), " err", err)
