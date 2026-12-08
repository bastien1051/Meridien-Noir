class_name Menus
extends Node

signal new_game(diff: String)
signal continue_game
signal training
signal quit_game
signal resume_game
signal abandon_game
signal save_game
signal load_game
signal replay

var root: Control
var stack: Control
var mode = ""
var back_target = "main"
var listening = ""
var _scrim: ColorRect

func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS


func build(parent: Node) -> void:
	root = Control.new()
	root.set_anchors_preset(Control.PRESET_FULL_RECT)
	root.mouse_filter = Control.MOUSE_FILTER_IGNORE
	parent.add_child(root)
	_apply_theme(root)
	_scrim = ColorRect.new()
	_scrim.set_anchors_preset(Control.PRESET_FULL_RECT)
	_scrim.mouse_filter = Control.MOUSE_FILTER_IGNORE
	var mat = ShaderMaterial.new()
	mat.shader = load("res://shaders/ui_scrim.gdshader")
	_scrim.material = mat
	root.add_child(_scrim)
	stack = Control.new()
	stack.set_anchors_preset(Control.PRESET_FULL_RECT)
	stack.mouse_filter = Control.MOUSE_FILTER_IGNORE
	root.add_child(stack)


func hide() -> void:
	mode = ""
	root.visible = false
	_clear()


func show_title() -> void:
	mode = "title"
	root.visible = true
	_scrim.visible = true
	_clear()
	var box = _left_column()
	var kicker = _title_label("CELLULE ARGUS", 18, Color(0.86, 0.68, 0.38))
	box.add_child(kicker)
	box.add_child(_title_label("MÉRIDIEN NOIR", 64, Color(0.95, 0.92, 0.86)))
	var rule = ColorRect.new()
	rule.color = Color(0.86, 0.62, 0.32, 0.9)
	rule.custom_minimum_size = Vector2(220, 2)
	box.add_child(rule)
	var sub = _body("Chapitre I — Marseille, Vieux-Port", 20)
	box.add_child(sub)
	box.add_child(_spacer(28))
	box.add_child(_body("Appuyez sur une touche", 18))
	var pub = _body(Settings.PUBLISHER, 16)
	pub.add_theme_color_override("font_color", Color(0.78, 0.74, 0.66))
	pub.anchor_top = 1
	pub.anchor_bottom = 1
	pub.offset_left = 72
	pub.offset_top = -64
	pub.offset_bottom = -36
	stack.add_child(pub)


func show_main() -> void:
	mode = "main"
	root.visible = true
	_scrim.visible = true
	_clear()
	var box = _left_column()
	box.add_child(_title_label("MÉRIDIEN NOIR", 42, Color(0.95, 0.92, 0.86)))
	box.add_child(_body("Le Chai vous écoute.", 16))
	box.add_child(_spacer(18))
	box.add_child(_button("Nouvelle partie", _ask_difficulty))
	if Game.has_mission_save():
		box.add_child(_button("Continuer", func() -> void: continue_game.emit()))
	box.add_child(_button("Entraînement", func() -> void: training.emit()))
	box.add_child(_button("Options", func() -> void: show_options("main")))
	box.add_child(_button("Crédits", show_credits))
	box.add_child(_button("Quitter", func() -> void: quit_game.emit()))
	var pub = _body(Settings.PUBLISHER, 15)
	pub.anchor_top = 1
	pub.anchor_bottom = 1
	pub.offset_left = 72
	pub.offset_top = -56
	pub.offset_bottom = -28
	stack.add_child(pub)
	_focus_first()


func _emit_new_game(id: String) -> void:
	new_game.emit(id)


func _ask_difficulty() -> void:
	mode = "diff"
	_clear()
	var box = _left_column()
	box.add_child(_title_label("Difficulté", 36, Color(0.95, 0.92, 0.86)))
	box.add_child(_body("Elle reste modifiable dans les options.", 15))
	box.add_child(_spacer(12))
	for id in Game.DIFFICULTIES:
		var chosen = str(id)
		var label: String = Game.DIFF_LABELS[chosen]
		var blurb: String = Game.DIFF_BLURBS[chosen]
		box.add_child(_button(label, _emit_new_game.bind(chosen)))
		box.add_child(_body(blurb, 14))
	box.add_child(_spacer(8))
	box.add_child(_button("Retour", show_main))
	_focus_first()


func show_options(back: String = "main") -> void:
	mode = "options"
	back_target = back
	root.visible = true
	_scrim.visible = true
	_clear()
	var scroll = ScrollContainer.new()
	scroll.set_anchors_preset(Control.PRESET_FULL_RECT)
	scroll.offset_left = 56
	scroll.offset_top = 36
	scroll.offset_right = -80
	scroll.offset_bottom = -28
	stack.add_child(scroll)
	var box = VBoxContainer.new()
	box.custom_minimum_size = Vector2(640, 0)
	box.add_theme_constant_override("separation", 8)
	scroll.add_child(box)
	box.add_child(_title_label("Options", 36, Color(0.95, 0.92, 0.86)))
	box.add_child(_section("Graphismes"))
	var quality = OptionButton.new()
	for pair in [["basse", "Basse"], ["moyenne", "Moyenne"], ["elevee", "Élevée"], ["ultra", "Ultra"]]:
		quality.add_item(pair[1])
		quality.set_item_metadata(quality.item_count - 1, pair[0])
		if pair[0] == Settings.graphics:
			quality.select(quality.item_count - 1)
	quality.item_selected.connect(func(i: int) -> void:
		Settings.set_value("graphics", str(quality.get_item_metadata(i)))
	)
	box.add_child(quality)
	box.add_child(_check("Plein écran", Settings.fullscreen, func(v: bool) -> void: Settings.set_value("fullscreen", v)))
	box.add_child(_check("Synchronisation verticale", Settings.vsync, func(v: bool) -> void: Settings.set_value("vsync", v)))
	box.add_child(_body("Élevée : brouillard volumétrique, reflets, ombres. Ultra ajoute le SDFGI.", 14))
	box.add_child(_section("Audio"))
	box.add_child(_slider("Volume général", Settings.volume_master, func(v: float) -> void: Settings.set_value("volume_master", v)))
	box.add_child(_slider("Musique", Settings.volume_music, func(v: float) -> void: Settings.set_value("volume_music", v)))
	box.add_child(_slider("Effets", Settings.volume_sfx, func(v: float) -> void: Settings.set_value("volume_sfx", v)))
	box.add_child(_section("Jeu"))
	var diff = OptionButton.new()
	for id in Game.DIFFICULTIES:
		diff.add_item(Game.DIFF_LABELS[id])
		diff.set_item_metadata(diff.item_count - 1, id)
		if id == Settings.difficulty:
			diff.select(diff.item_count - 1)
	diff.item_selected.connect(func(i: int) -> void:
		var id = str(diff.get_item_metadata(i))
		Settings.set_value("difficulty", id)
		Game.difficulty = id
	)
	box.add_child(diff)
	box.add_child(_slider("Sensibilité souris", (Settings.mouse_sensitivity - 0.0006) / 0.005, func(v: float) -> void:
		Settings.set_value("mouse_sensitivity", 0.0006 + v * 0.005)
	))
	box.add_child(_slider("Sensibilité manette", Settings.stick_sensitivity / 5.0, func(v: float) -> void:
		Settings.set_value("stick_sensitivity", max(0.4, v * 5.0))
	))
	box.add_child(_check("Inverser l'axe Y", Settings.invert_y, func(v: bool) -> void: Settings.set_value("invert_y", v)))
	var pad = Glyphs.pad_name()
	var pad_line = "Aucune manette détectée. Branchez la DualSense avant de lancer."
	if pad != "":
		pad_line = "Manette : %s. Les glyphes affichés sont ceux de la PlayStation (Croix, Rond, Carré, Triangle, L1, R1, L2, R2)." % pad
	box.add_child(_body(pad_line, 14))
	box.add_child(_section("Commandes"))
	box.add_child(_body("Le regard (souris et stick droit) n'est pas rebindable. Cliquez une action, puis la nouvelle touche.", 14))
	for action in Settings.ACTION_LABELS.keys():
		var row = HBoxContainer.new()
		var name = Label.new()
		name.text = Settings.ACTION_LABELS[action]
		name.custom_minimum_size = Vector2(220, 0)
		var bind = Button.new()
		bind.text = Glyphs.summary(action)
		bind.custom_minimum_size = Vector2(280, 36)
		bind.set_meta("action", action)
		bind.pressed.connect(_listen.bind(action, bind))
		row.add_child(name)
		row.add_child(bind)
		box.add_child(row)
	box.add_child(_button("Rétablir les commandes", func() -> void:
		Settings.reset_bindings()
		show_options(back_target)
	))
	box.add_child(_button("Retour", func() -> void: _go_back()))
	_focus_first()


func _listen(action: String, button: Button) -> void:
	listening = action
	button.text = "Appuyez sur une touche…"


func show_credits() -> void:
	mode = "credits"
	_clear()
	var box = _left_column()
	box.offset_right = 720
	box.add_child(_title_label("Crédits", 36, Color(0.95, 0.92, 0.86)))
	box.add_child(_body("MÉRIDIEN NOIR\nUne production %s\n\nHéros : Mathis Varenne, Cellule Argus.\nLe Chai, Bordeaux. Carrière de Saint-Maximin.\n\nMoteur : Godot Engine, licence MIT.\nPolices : Cinzel et Inter, SIL Open Font License.\nTextures : ambientCG (Concrete034, Metal048A, Asphalt012, Wood048), CC0.\nSon : créations originales %s.\n\nFiction. Marseille, Bordeaux et Saint-Maximin servent de cadre.\nAucune ressemblance n'est recherchée avec des personnes réelles,\nni avec une autre œuvre d'infiltration." % [Settings.PUBLISHER, Settings.PUBLISHER], 16))
	box.add_child(_button("Retour", show_main))
	_focus_first()


func show_pause() -> void:
	mode = "pause"
	root.visible = true
	_scrim.visible = true
	_clear()
	var box = _left_column()
	box.add_child(_title_label("Pause", 40, Color(0.95, 0.92, 0.86)))
	box.add_child(_button("Reprendre", func() -> void: resume_game.emit()))
	box.add_child(_button("Options", func() -> void: show_options("pause")))
	box.add_child(_button("Sauvegarder", func() -> void: save_game.emit()))
	var load_b = _button("Charger", func() -> void: load_game.emit())
	load_b.disabled = not Game.has_mission_save()
	box.add_child(load_b)
	box.add_child(_button("Abandonner la mission", func() -> void: abandon_game.emit()))
	_focus_first()


func hide_pause() -> void:
	if mode == "pause" or mode == "options":
		hide()


func show_rating(result: Dictionary) -> void:
	mode = "rating"
	root.visible = true
	_scrim.visible = false
	_clear()
	var dim = ColorRect.new()
	dim.set_anchors_preset(Control.PRESET_FULL_RECT)
	dim.color = Color(0.01, 0.012, 0.016, 0.72)
	dim.mouse_filter = Control.MOUSE_FILTER_STOP
	stack.add_child(dim)
	var box = _left_column()
	box.add_child(_body("FIN DE MISSION", 14))
	box.add_child(_title_label(str(result.get("rank", "")), 68, Color(0.95, 0.84, 0.55)))
	box.add_child(_body(str(result.get("line", "")), 18))
	var stats: Dictionary = result.get("stats", {})
	var diff: String = Game.DIFF_LABELS.get(str(result.get("difficulty", "agent")), "")
	box.add_child(_body("\nDifficulté : %s\nTemps : %s\nDétections : %s\nNeutralisations : %s\nAssommages : %s\nCorps découverts : %s" % [
		diff,
		Game.format_time(float(result.get("elapsed", 0))),
		str(stats.get("detections", 0)),
		str(stats.get("kills", 0)),
		str(stats.get("knockouts", 0)),
		str(stats.get("bodies_found", 0)),
	], 18))
	box.add_child(_spacer(10))
	box.add_child(_button("Rejouer le chapitre", func() -> void: replay.emit()))
	box.add_child(_button("Menu principal", func() -> void: abandon_game.emit()))
	var pub = _body(Settings.PUBLISHER, 15)
	pub.anchor_top = 1
	pub.anchor_bottom = 1
	pub.offset_left = 72
	pub.offset_top = -56
	pub.offset_bottom = -28
	stack.add_child(pub)
	_focus_first()


func show_training_end() -> void:
	mode = "training_end"
	root.visible = true
	_scrim.visible = true
	_clear()
	var box = _left_column()
	box.add_child(_title_label("Entraînement terminé", 36, Color(0.95, 0.92, 0.86)))
	box.add_child(_body("La carrière de Saint-Maximin vous renvoie au Chai.\nMarseille peut commencer.", 18))
	box.add_child(_button("Menu principal", func() -> void: abandon_game.emit()))
	_focus_first()


func _go_back() -> void:
	if back_target == "pause":
		show_pause()
	else:
		show_main()


func _input(event: InputEvent) -> void:
	if listening != "":
		if event is InputEventMouseMotion:
			return
		if not event.pressed:
			return
		if event is InputEventKey and (event as InputEventKey).keycode == KEY_ESCAPE:
			listening = ""
			show_options(back_target)
			get_viewport().set_input_as_handled()
			return
		if event is InputEventJoypadMotion and abs((event as InputEventJoypadMotion).axis_value) < 0.55:
			return
		if event is InputEventKey or event is InputEventMouseButton or event is InputEventJoypadButton or event is InputEventJoypadMotion:
			Settings.rebind(listening, event)
			listening = ""
			AudioFX.play("ui", -10.0)
			show_options(back_target)
			get_viewport().set_input_as_handled()
		return
	if mode != "title":
		return
	if event is InputEventMouseMotion:
		return
	if not event.pressed:
		return
	if event is InputEventJoypadMotion and abs((event as InputEventJoypadMotion).axis_value) < 0.55:
		return
	call_deferred("show_main")
	get_viewport().set_input_as_handled()


func _clear() -> void:
	if stack == null:
		return
	for c in stack.get_children():
		stack.remove_child(c)
		c.queue_free()


func _left_column() -> VBoxContainer:
	var box = VBoxContainer.new()
	box.anchor_left = 0
	box.anchor_top = 0
	box.anchor_bottom = 1
	box.offset_left = 72
	box.offset_top = 72
	box.offset_right = 560
	box.offset_bottom = -80
	box.add_theme_constant_override("separation", 8)
	stack.add_child(box)
	return box


func _button(text: String, cb: Callable) -> Button:
	var b = Button.new()
	b.text = text
	b.alignment = HORIZONTAL_ALIGNMENT_LEFT
	b.custom_minimum_size = Vector2(360, 46)
	b.pressed.connect(func() -> void:
		AudioFX.play("ui", -12.0)
		cb.call()
	)
	return b


func _title_label(text: String, size: int, color: Color) -> Label:
	var l = Label.new()
	l.text = text
	var font = _title_font()
	l.add_theme_font_override("font", font)
	l.add_theme_font_size_override("font_size", size)
	l.add_theme_color_override("font_color", color)
	return l


func _body(text: String, size: int) -> Label:
	var l = Label.new()
	l.text = text
	l.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	l.custom_minimum_size = Vector2(460, 0)
	l.add_theme_font_size_override("font_size", size)
	l.add_theme_color_override("font_color", Color(0.86, 0.84, 0.8))
	return l


func _section(text: String) -> Label:
	var l = _body(text, 15)
	l.add_theme_color_override("font_color", Color(0.9, 0.7, 0.38))
	return l


func _spacer(h: float) -> Control:
	var c = Control.new()
	c.custom_minimum_size = Vector2(0, h)
	return c


func _check(text: String, value: bool, cb: Callable) -> CheckBox:
	var c = CheckBox.new()
	c.text = text
	c.button_pressed = value
	c.toggled.connect(cb)
	return c


func _slider(text: String, value: float, cb: Callable) -> VBoxContainer:
	var box = VBoxContainer.new()
	var l = _body(text, 15)
	var s = HSlider.new()
	s.min_value = 0
	s.max_value = 1
	s.step = 0.01
	s.value = clampf(value, 0, 1)
	s.custom_minimum_size = Vector2(360, 24)
	s.value_changed.connect(cb)
	box.add_child(l)
	box.add_child(s)
	return box


func _focus_first() -> void:
	for b in _find_buttons(stack):
		b.grab_focus()
		return


func _find_buttons(n: Node) -> Array:
	var out: Array = []
	for c in n.get_children():
		if c is Button and not (c as Button).disabled:
			out.append(c)
		out.append_array(_find_buttons(c))
	return out


func _title_font() -> Font:
	var base: Font = load("res://assets/fonts/Cinzel-Variable.ttf")
	if base == null:
		return load("res://assets/fonts/Inter-Bold.ttf")
	var fv = FontVariation.new()
	fv.base_font = base
	fv.variation_opentype = {"wght": 640}
	return fv


func _apply_theme(node: Control) -> void:
	var theme = Theme.new()
	var regular: Font = load("res://assets/fonts/Inter-Regular.ttf")
	var semi: Font = load("res://assets/fonts/Inter-SemiBold.ttf")
	theme.default_font = regular
	theme.default_font_size = 18
	var normal = _flat(Color(0.06, 0.065, 0.08, 0.2), Color(0.85, 0.65, 0.35, 0.0))
	var hover = _flat(Color(0.12, 0.1, 0.08, 0.55), Color(0.9, 0.68, 0.35, 0.85))
	var focus = _flat(Color(0.14, 0.11, 0.07, 0.72), Color(0.95, 0.75, 0.4, 1.0))
	theme.set_stylebox("normal", "Button", normal)
	theme.set_stylebox("hover", "Button", hover)
	theme.set_stylebox("focus", "Button", focus)
	theme.set_stylebox("pressed", "Button", focus)
	theme.set_color("font_color", "Button", Color(0.92, 0.9, 0.86))
	theme.set_color("font_hover_color", "Button", Color(0.98, 0.86, 0.55))
	theme.set_color("font_focus_color", "Button", Color(0.98, 0.88, 0.6))
	theme.set_font("font", "Button", semi)
	theme.set_color("font_color", "CheckBox", Color(0.9, 0.88, 0.84))
	theme.set_color("font_color", "Label", Color(0.9, 0.88, 0.84))
	node.theme = theme


func _flat(bg: Color, border: Color) -> StyleBoxFlat:
	var s = StyleBoxFlat.new()
	s.bg_color = bg
	s.border_color = border
	s.set_border_width_all(1)
	s.set_content_margin_all(10)
	s.content_margin_left = 16
	s.corner_radius_top_left = 2
	s.corner_radius_top_right = 2
	s.corner_radius_bottom_left = 2
	s.corner_radius_bottom_right = 2
	return s
