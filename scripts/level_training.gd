class_name TrainingLevel
extends Node3D
## Carrière de Saint-Maximin : les gestes, un par un.

var player: Operative
var step = 0
var finished = false
var lamp: Lamp
var dummy: GuardActor
var pell: Node3D
var prompt: Label
var marks: Array[Vector3] = []
var mark_melee = 0
var mark_block = 0.0
var env_node: WorldEnvironment

func _ready() -> void:
	add_to_group("level")
	Game.begin_training()
	_build()
	_spawn()
	Subtitles.line("PHARE", "Carrière de Saint-Maximin. Ici, on apprend avant d'aller sur le port.", 4.2)
	_show_step()
	Glyphs.device_changed.connect(_show_step)


func _physics_process(_delta: float) -> void:
	if finished or player == null:
		return
	var p = player.global_position
	match step:
		0:
			if _near(p, 0):
				_advance()
		1:
			if player.crouching and _near(p, 1):
				_advance()
		2:
			if player.sprinting and _near(p, 2):
				_advance()
		3:
			if player.in_cover:
				_advance()
		4:
			if p.y > 0.85 and _near(p, 4, 1.8):
				_advance()
		5:
			if player.nv_on and _near(p, 5, 3.0):
				_advance()
		6:
			if player.thermal_on and _near(p, 6, 3.0):
				_advance()
		7:
			if lamp and not lamp.is_lit:
				_advance()
		8:
			if player.melee_count >= mark_melee + 3 and player.block_time >= mark_block + 0.45:
				_advance()
		9:
			if dummy and dummy.down:
				_advance()
		10:
			if _near(p, 10):
				_finish()


func _near(p: Vector3, idx: int, rad = 1.55) -> bool:
	var m: Vector3 = marks[idx]
	return Vector2(p.x - m.x, p.z - m.z).length() < rad


func _build() -> void:
	env_node = Stage.make_environment()
	env_node.environment.volumetric_fog_density = 0.006
	env_node.environment.fog_light_color = Color(0.35, 0.4, 0.5)
	env_node.environment.ambient_light_color = Color(0.08, 0.09, 0.12)
	add_child(env_node)
	var moon = Stage.moon(self)
	moon.light_energy = 0.28
	var rock = Stage.tex("concrete", 0.18, Color(0.26, 0.25, 0.24), 0.86, 0.0)
	Stage.box(self, Vector3(16, 1, 110), rock, Vector3(0, -0.5, -46))
	Stage.box(self, Vector3(1.2, 6, 100), rock, Vector3(-6.2, 3, -46))
	Stage.box(self, Vector3(1.2, 6, 100), rock, Vector3(6.2, 3, -46))
	Stage.box(self, Vector3(14, 6, 1.2), rock, Vector3(0, 3, 6))
	Settings.register_world(env_node.environment, [])
	marks = [
		Vector3(0, 0, -6),
		Vector3(0, 0, -16),
		Vector3(0, 0, -26),
		Vector3(0, 0, -34),
		Vector3(0, 1.15, -42),
		Vector3(0, 0, -50),
		Vector3(0, 0, -58),
		Vector3(0, 0, -66),
		Vector3(0, 0, -74),
		Vector3(0, 0, -82),
		Vector3(0, 0, -92),
	]
	# Dalle basse : il faut s'accroupir.
	Stage.box(self, Vector3(5.2, 0.55, 4.2), rock, Vector3(0, 1.62, -13))
	# Mur de couverture.
	Stage.box(self, Vector3(0.4, 2.0, 3.2), rock, Vector3(1.7, 1.0, -34))
	# Caisse à escalader. Le repère est sur le dessus.
	var wood = Stage.tex("wood", 0.6, Color(0.4, 0.28, 0.16), 0.7, 0.0)
	Stage.box(self, Vector3(1.3, 1.15, 1.3), wood, Vector3(0, 0.575, -40.6))
	# Marquages.
	for i in marks.size():
		var m: Vector3 = marks[i]
		var pad = MeshInstance3D.new()
		var mesh = BoxMesh.new()
		mesh.size = Vector3(0.8, 0.04, 0.8)
		pad.mesh = mesh
		var mat = StandardMaterial3D.new()
		mat.albedo_color = Color(0.85, 0.62, 0.28)
		mat.emission_enabled = true
		mat.emission = Color(0.7, 0.4, 0.1)
		mat.emission_energy_multiplier = 0.6
		pad.material_override = mat
		pad.position = Vector3(m.x, 0.04 if i != 4 else 1.2, m.z)
		add_child(pad)
	lamp = Lamp.new()
	lamp.position = Vector3(0, 0, -66)
	add_child(lamp)
	lamp.build("train", true, 6.0, 3.6)
	Settings.register_world(env_node.environment, [lamp])
	pell = preload("res://scripts/pell.gd").new()
	pell.position = Vector3(0, 0, -74)
	add_child(pell)
	var post = MeshInstance3D.new()
	var pm = CylinderMesh.new()
	pm.top_radius = 0.18
	pm.bottom_radius = 0.2
	pm.height = 1.5
	post.mesh = pm
	post.material_override = wood
	post.position = Vector3(0, 0.75, 0)
	pell.add_child(post)
	dummy = GuardActor.new()
	dummy.training_dummy = true
	dummy.position = Vector3(0, 0.05, -84)
	add_child(dummy)
	dummy.configure("dummy", "Mannequin", [])
	dummy.rotation.y = 0.0 # regarde vers -Z, dos tourné vers le stagiaire
	var ui = CanvasLayer.new()
	ui.layer = 18
	add_child(ui)
	prompt = Label.new()
	prompt.anchor_left = 0.5
	prompt.anchor_right = 0.5
	prompt.offset_left = -460
	prompt.offset_right = 460
	prompt.offset_top = 28
	prompt.offset_bottom = 120
	prompt.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	prompt.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	prompt.add_theme_font_size_override("font_size", 22)
	prompt.add_theme_color_override("font_color", Color(0.95, 0.9, 0.8))
	prompt.mouse_filter = Control.MOUSE_FILTER_IGNORE
	ui.add_child(prompt)


func _spawn() -> void:
	player = Operative.new()
	player.position = Vector3(0, 0.08, 1.5)
	player.yaw = 0.0
	add_child(player)


func _show_step() -> void:
	if prompt == null:
		return
	var lines = [
		"Avancez jusqu'au marquage lumineux.",
		"Accroupissez-vous (%s) et passez sous la dalle. Le témoin de lumière baisse quand vous vous dissimulez." % Glyphs.btn("crouch"),
		"Sprintez (%s) jusqu'au marquage. Le bruitomètre, en bas à gauche, s'affole." % Glyphs.btn("sprint"),
		"Plaquez-vous au mur : couverture (%s, ou tape brève sur L1)." % Glyphs.btn("cover"),
		"Escalez la caisse (%s)." % Glyphs.btn("climb"),
		"Activez la vision nocturne (%s)." % Glyphs.btn("night_vision"),
		"Basculez en vision thermique (%s). Les corps chauds se détachent." % Glyphs.btn("thermal"),
		"Visez (%s) et tirez (%s) sur le projecteur." % [Glyphs.btn("aim"), Glyphs.btn("fire")],
		"Corps à corps : trois frappes (%s) sur le poteau, puis maintenez la parade (%s)." % [Glyphs.btn("melee"), Glyphs.btn("block")],
		"Passez dans le dos du mannequin. Assommez (%s) ou neutralisez (%s)." % [Glyphs.btn("takedown_ko"), Glyphs.btn("takedown_kill")],
		"Rejoignez la sortie de la carrière.",
	]
	if step >= 0 and step < lines.size():
		prompt.text = lines[step]


func _advance() -> void:
	step += 1
	mark_melee = player.melee_count
	mark_block = player.block_time
	if player.nv_on:
		player._toggle_nv()
	if player.thermal_on:
		player._toggle_thermal()
	AudioFX.play("ui", -8.0)
	_show_step()


func _finish() -> void:
	if finished:
		return
	finished = true
	prompt.text = "Entraînement terminé. Le Chai vous rend à l'équipe."
	Subtitles.line("PHARE", "Le Chai confirme. Tu es prêt pour Marseille.", 4.0)
	Game.mark_training_done()


func is_modal() -> bool:
	return false


func set_thermal_world(on: bool) -> void:
	if lamp:
		lamp.set_thermal_dim(on)
	for h in get_tree().get_nodes_in_group("humanoids"):
		if h.has_method("set_thermal"):
			h.set_thermal(on)


func snapshot() -> Dictionary:
	return {
		"player": player.snapshot() if player else {},
		"step": step,
	}
