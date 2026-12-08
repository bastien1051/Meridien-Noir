extends Node

var world: Node3D
var ui: CanvasLayer
var menus: Menus
var hud: Hud
var fade: ColorRect
var level: Node
var state = "boot"
var autotest = false

func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	DisplayServer.window_set_title("Méridien Noir")
	world = Node3D.new()
	world.name = "Monde"
	add_child(world)
	ui = CanvasLayer.new()
	ui.layer = 30
	ui.process_mode = Node.PROCESS_MODE_ALWAYS
	add_child(ui)
	menus = Menus.new()
	menus.process_mode = Node.PROCESS_MODE_ALWAYS
	add_child(menus)
	menus.build(ui)
	hud = Hud.new()
	hud.visible = false
	var hud_layer = CanvasLayer.new()
	hud_layer.layer = 16
	hud_layer.process_mode = Node.PROCESS_MODE_ALWAYS
	add_child(hud_layer)
	hud_layer.add_child(hud)
	fade = ColorRect.new()
	fade.color = Color(0.01, 0.012, 0.016, 1)
	fade.set_anchors_preset(Control.PRESET_FULL_RECT)
	fade.mouse_filter = Control.MOUSE_FILTER_IGNORE
	fade.modulate.a = 0.0
	var fade_layer = CanvasLayer.new()
	fade_layer.layer = 60
	fade_layer.process_mode = Node.PROCESS_MODE_ALWAYS
	add_child(fade_layer)
	fade_layer.add_child(fade)
	menus.new_game.connect(_on_new_game)
	menus.continue_game.connect(_on_continue)
	menus.training.connect(_on_training)
	menus.quit_game.connect(func() -> void: get_tree().quit())
	menus.resume_game.connect(_resume)
	menus.abandon_game.connect(_on_abandon)
	menus.save_game.connect(_on_save)
	menus.load_game.connect(_on_continue)
	menus.replay.connect(_on_replay)
	Game.mission_completed.connect(_on_mission_completed)
	Game.checkpoint_saved.connect(_on_checkpoint)
	Game.reload_requested.connect(_on_reload)
	Game.training_finished.connect(_on_training_finished)
	AudioFX.start_ambience()
	var args = OS.get_cmdline_user_args()
	autotest = "--playtest" in args or "--shots" in args
	if "--playtest" in args:
		add_child(preload("res://scripts/playtest.gd").new())
		return
	if "--shots" in args:
		add_child(preload("res://scripts/shots.gd").new())
		return
	_enter_title()


func _unhandled_input(event: InputEvent) -> void:
	if event is InputEventKey and event.pressed and not event.echo and (event as InputEventKey).keycode == KEY_F11:
		Settings.toggle_fullscreen()
		return
	if level and level.has_method("is_modal") and level.is_modal():
		return
	if state == "play" and event.is_action_pressed("pause"):
		_toggle_pause()
		get_viewport().set_input_as_handled()


func _enter_title() -> void:
	state = "title"
	get_tree().paused = false
	hud.visible = false
	Input.mouse_mode = Input.MOUSE_MODE_VISIBLE
	await _swap_level(_vista())
	menus.show_title()
	_fade_in()


func _vista() -> Node:
	var level_node = MarseilleLevel.new()
	level_node.vista_mode = true
	level_node.name = "Niveau"
	return level_node


func _on_new_game(diff: String) -> void:
	Game.new_mission(diff)
	await _begin("marseille")


func _on_continue() -> void:
	if not Game.load_mission():
		return
	_resume()
	await _begin(Game.level_id if Game.level_id != "" else "marseille")


func _on_training() -> void:
	Game.begin_training()
	await _begin("training")


func _on_replay() -> void:
	var diff = Game.difficulty
	Game.new_mission(diff)
	get_tree().paused = false
	await _begin("marseille")


func _on_abandon() -> void:
	get_tree().paused = false
	Subtitles.clear_all()
	AudioFX.set_rain(false)
	await _enter_title()


func _begin(id: String) -> void:
	state = "play"
	get_tree().paused = false
	menus.hide()
	hud.visible = id == "marseille"
	Subtitles.clear_all()
	var node: Node = MarseilleLevel.new() if id == "marseille" else TrainingLevel.new()
	node.name = "Niveau"
	await _swap_level(node)
	Input.mouse_mode = Input.MOUSE_MODE_CAPTURED
	_fade_in()


func _swap_level(node: Node) -> void:
	if level and is_instance_valid(level):
		level.queue_free()
		level = null
		await get_tree().process_frame
	world.add_child(node)
	level = node


func _toggle_pause() -> void:
	if state != "play":
		return
	var paused = not get_tree().paused
	get_tree().paused = paused
	if paused:
		Input.mouse_mode = Input.MOUSE_MODE_VISIBLE
		menus.show_pause()
	else:
		Input.mouse_mode = Input.MOUSE_MODE_CAPTURED
		menus.hide_pause()


func _resume() -> void:
	get_tree().paused = false
	if state == "play":
		Input.mouse_mode = Input.MOUSE_MODE_CAPTURED
		menus.hide_pause()


func _on_save() -> void:
	var lvl = _current_level()
	if lvl and lvl.has_method("snapshot"):
		Game.store_checkpoint(lvl.snapshot())
	Game.write_save()
	hud.show_toast("Partie sauvegardée")
	AudioFX.play("ui", -8.0)


func _on_checkpoint(quiet: bool) -> void:
	if autotest and quiet:
		return
	var lvl = _current_level()
	if lvl and lvl.has_method("snapshot") and not (lvl.get("vista_mode") == true):
		Game.store_checkpoint(lvl.snapshot())
		Game.write_save()
		if not quiet and hud.visible:
			hud.show_toast("Point de contrôle")


func _on_reload() -> void:
	if autotest:
		return
	Game.apply_on_load = true
	var id = Game.level_id if Game.level_id != "" else "marseille"
	get_tree().paused = false
	await _begin(id)


func _on_mission_completed(result: Dictionary) -> void:
	if autotest:
		return
	state = "rating"
	get_tree().paused = true
	Input.mouse_mode = Input.MOUSE_MODE_VISIBLE
	hud.visible = false
	menus.show_rating(result)


func _on_training_finished() -> void:
	if autotest:
		return
	state = "training_end"
	Input.mouse_mode = Input.MOUSE_MODE_VISIBLE
	menus.show_training_end()


func _current_level() -> Node:
	if level and is_instance_valid(level):
		return level
	return get_tree().get_first_node_in_group("level")


func _fade_in() -> void:
	fade.modulate.a = 1.0
	var tw = create_tween()
	tw.tween_property(fade, "modulate:a", 0.0, 0.45)
