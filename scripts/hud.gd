class_name Hud
extends Control

var objective_box: VBoxContainer
var prompt: Label
var light_bar: ColorRect
var noise_bar: ColorRect
var sus_bar: ColorRect
var sus_label: Label
var ammo_label: Label
var health_bar: ColorRect
var alert_label: Label
var code_label: Label
var chapter: Label
var hint: Label
var toast: Label
var _toast_left = 0.0

const OBJ = [
	["infiltrate", "Infiltrer les quais"],
	["manifest", "Photographier le manifeste"],
	["tracker", "Poser le traceur sur MR-14"],
	["hostage", "Libérer l'inspecteur Morel"],
	["exfil", "Exfiltrer par le canot"],
]

func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	set_anchors_preset(Control.PRESET_FULL_RECT)
	var font = load("res://assets/fonts/Inter-Regular.ttf")
	add_theme_font_override("font", font)
	var plate = ColorRect.new()
	plate.color = Color(0.012, 0.014, 0.018, 0.55)
	plate.position = Vector2(12, 8)
	plate.size = Vector2(460, 200)
	plate.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(plate)
	chapter = _label(18, Color(0.93, 0.74, 0.4))
	chapter.text = "CHAPITRE 1  —  VIEUX-PORT"
	chapter.position = Vector2(28, 22)
	add_child(chapter)
	objective_box = VBoxContainer.new()
	objective_box.position = Vector2(28, 50)
	objective_box.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(objective_box)
	alert_label = _label(16, Color(0.95, 0.35, 0.28))
	alert_label.anchor_left = 0.5
	alert_label.anchor_right = 0.5
	alert_label.offset_left = -120
	alert_label.offset_right = 120
	alert_label.offset_top = 22
	alert_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	alert_label.visible = false
	add_child(alert_label)
	prompt = _label(20, Color(0.95, 0.92, 0.86))
	prompt.anchor_left = 0.5
	prompt.anchor_right = 0.5
	prompt.anchor_top = 1
	prompt.anchor_bottom = 1
	prompt.offset_left = -420
	prompt.offset_right = 420
	prompt.offset_top = -78
	prompt.offset_bottom = -48
	prompt.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	add_child(prompt)
	_caption("LUMIÈRE", 132)
	light_bar = _meter_bottom(114, Color(0.95, 0.72, 0.35))
	_caption("BRUIT", 104)
	noise_bar = _meter_bottom(86, Color(0.85, 0.3, 0.25))
	sus_label = _label(12, Color(0.95, 0.6, 0.3))
	sus_label.text = "SOUPÇON"
	sus_label.anchor_top = 1
	sus_label.anchor_bottom = 1
	sus_label.offset_left = 28
	sus_label.offset_top = -76
	sus_label.offset_bottom = -60
	sus_label.visible = false
	add_child(sus_label)
	sus_bar = _meter_bottom(58, Color(0.95, 0.55, 0.2))
	sus_bar.visible = false
	ammo_label = _label(22, Color(0.92, 0.9, 0.86))
	ammo_label.anchor_left = 1
	ammo_label.anchor_right = 1
	ammo_label.anchor_top = 1
	ammo_label.anchor_bottom = 1
	ammo_label.offset_left = -180
	ammo_label.offset_right = -28
	ammo_label.offset_top = -70
	ammo_label.offset_bottom = -36
	ammo_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
	add_child(ammo_label)
	var health_bg = ColorRect.new()
	health_bg.color = Color(1, 1, 1, 0.08)
	health_bg.anchor_left = 1.0
	health_bg.anchor_right = 1.0
	health_bg.anchor_top = 1.0
	health_bg.anchor_bottom = 1.0
	health_bg.offset_left = -188
	health_bg.offset_right = -28
	health_bg.offset_top = -28
	health_bg.offset_bottom = -22
	health_bg.mouse_filter = Control.MOUSE_FILTER_IGNORE
	health_bg.visible = false
	add_child(health_bg)
	health_bar = ColorRect.new()
	health_bar.color = Color(0.75, 0.18, 0.16)
	health_bar.size = Vector2(8, 6)
	health_bar.mouse_filter = Control.MOUSE_FILTER_IGNORE
	health_bg.add_child(health_bar)
	health_bar.set_meta("bg", health_bg)
	code_label = _label(14, Color(0.78, 0.86, 0.78))
	code_label.position = Vector2(28, 210)
	code_label.visible = false
	add_child(code_label)
	hint = _label(22, Color(0.95, 0.78, 0.4))
	hint.mouse_filter = Control.MOUSE_FILTER_IGNORE
	hint.visible = false
	hint.text = "▸"
	add_child(hint)
	toast = _label(16, Color(0.95, 0.86, 0.65))
	toast.anchor_left = 0.5
	toast.anchor_right = 0.5
	toast.offset_left = -200
	toast.offset_right = 200
	toast.offset_top = 78
	toast.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	toast.visible = false
	add_child(toast)
	Game.objectives_changed.connect(refresh_objectives)
	Glyphs.device_changed.connect(func() -> void: prompt.text = _prompt())
	refresh_objectives()


func _label(size: int, color: Color) -> Label:
	var l = Label.new()
	l.add_theme_font_size_override("font_size", size)
	l.add_theme_color_override("font_color", color)
	l.mouse_filter = Control.MOUSE_FILTER_IGNORE
	return l


func _caption(text: String, from_bottom: float) -> void:
	var l = _label(12, Color(0.7, 0.68, 0.62))
	l.text = text
	l.anchor_top = 1.0
	l.anchor_bottom = 1.0
	l.offset_left = 28
	l.offset_top = -from_bottom
	l.offset_bottom = -from_bottom + 16
	add_child(l)


func _meter_bottom(from_bottom: float, color: Color) -> ColorRect:
	var bg = ColorRect.new()
	bg.color = Color(1, 1, 1, 0.08)
	bg.anchor_left = 0.0
	bg.anchor_right = 0.0
	bg.anchor_top = 1.0
	bg.anchor_bottom = 1.0
	bg.offset_left = 28
	bg.offset_right = 178
	bg.offset_top = -from_bottom
	bg.offset_bottom = -from_bottom + 6
	bg.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(bg)
	var fill = ColorRect.new()
	fill.color = color
	fill.size = Vector2(8, 6)
	fill.mouse_filter = Control.MOUSE_FILTER_IGNORE
	bg.add_child(fill)
	return fill


func _meter(pos: Vector2, color: Color) -> ColorRect:
	return _meter_bottom(80, color)


func refresh_objectives() -> void:
	if objective_box == null:
		return
	for c in objective_box.get_children():
		c.queue_free()
	for item in OBJ:
		var l = _label(16, Color(0.55, 0.54, 0.5) if Game.done(item[0]) else Color(0.93, 0.91, 0.86))
		var mark = "●" if Game.done(item[0]) else "○"
		l.text = "%s   %s" % [mark, item[1]]
		objective_box.add_child(l)
	code_label.visible = Game.known_code
	code_label.text = "Code du bureau : 7421" if Game.known_code else ""


func show_toast(text: String) -> void:
	toast.text = text
	toast.visible = true
	_toast_left = 2.4


func _prompt() -> String:
	var p = get_tree().get_first_node_in_group("player")
	if p and p.has_method("prompt_text"):
		return p.prompt_text()
	return ""


func _process(delta: float) -> void:
	if not visible:
		return
	var p = get_tree().get_first_node_in_group("player")
	if p == null:
		return
	prompt.text = _prompt()
	light_bar.size.x = clampf(p.visibility, 0.02, 1.0) * 150.0
	light_bar.color = Color(0.45, 0.7, 0.95).lerp(Color(1.0, 0.78, 0.35), clampf(p.visibility * 1.4, 0, 1))
	noise_bar.size.x = clampf(p.noise_level, 0.02, 1.0) * 150.0
	sus_label.visible = p.disguised
	sus_bar.visible = p.disguised
	sus_bar.size.x = clampf(p.suspicion, 0.02, 1.0) * 150.0
	var show_ammo: bool = p.aiming or p.weapon_linger > 0.0 or p.reloading or p.mag < 12
	ammo_label.visible = show_ammo
	ammo_label.text = "Rechargement" if p.reloading else "%d  |  %d" % [p.mag, p.reserve]
	var health_bg = health_bar.get_meta("bg") as CanvasItem
	health_bg.visible = p.health < 99.5
	health_bar.size.x = clampf(p.health / 100.0, 0, 1) * 160.0
	var worst = 0.0
	var word = ""
	for g in get_tree().get_nodes_in_group("guards"):
		if g.down:
			continue
		if g.detect > worst:
			worst = g.detect
			word = g.state_label()
	alert_label.visible = worst > 0.2
	alert_label.text = word
	if Game.show_hints() and Game.mission_active:
		var cam = get_viewport().get_camera_3d()
		if cam and not cam.is_position_behind(Game.hint_position):
			var pt = cam.unproject_position(Game.hint_position)
			hint.visible = true
			hint.position = pt - Vector2(8, 8)
		else:
			hint.visible = false
	else:
		hint.visible = false
	if _toast_left > 0.0:
		_toast_left -= delta
		if _toast_left <= 0.0:
			toast.visible = false
