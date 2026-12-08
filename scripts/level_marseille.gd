class_name MarseilleLevel
extends Node3D
## Chapitre 1 — Marseille, Vieux-Port, de nuit.

var vista_mode = false
var player: Operative
var hostage: Hostage
var guards = {}
var lamps = {}
var door: StaticBody3D
var door_open = false
var exfil_node: Interact
var keypad_layer: CanvasLayer
var photo_layer: CanvasLayer
var code_buf = ""
var keypad_open = false
var rain: GPUParticles3D
var cine: Camera3D
var env_node: WorldEnvironment
var _fresh = true

func _ready() -> void:
	add_to_group("level")
	_build_world()
	_build_port()
	_build_office()
	_build_actors()
	_build_skyline()
	if vista_mode:
		_cinematic()
		return
	_spawn_player()
	if Game.apply_on_load and str(Game.checkpoint.get("level", "")) == "marseille":
		Game.restore_meta()
		apply_world(Game.checkpoint)
		Game.apply_on_load = false
		_fresh = false
	else:
		Game.level_id = "marseille"
		Game.mission_active = true
		Game.store_checkpoint(snapshot())
		Game.write_save()
		_fresh = true
	if _fresh:
		_briefing()


func _process(delta: float) -> void:
	var follow = Vector3.ZERO
	if player:
		follow = player.global_position
	elif cine:
		follow = cine.global_position
		cine.rotate_y(delta * 0.015)
	if rain:
		rain.global_position = follow + Vector3(0, 12, 0)
	if vista_mode or player == null:
		return
	if not Game.done("infiltrate") and player.global_position.z < -9.0:
		Game.complete("infiltrate")
		Subtitles.line("PHARE", "Tu es dans l'enceinte. Les projecteurs sont à eux. L'ombre est à toi.")
	Game.hint_position = current_hint()
	if exfil_node:
		exfil_node.prompt = _exfil_prompt()


func _build_world() -> void:
	env_node = Stage.make_environment()
	add_child(env_node)
	var moon = Stage.moon(self)
	var asphalt = Stage.tex("asphalt", 0.16, Color(0.34, 0.34, 0.36), 0.4, 0.05)
	Stage.box(self, Vector3(90, 1.0, 100), asphalt, Vector3(0, -0.5, -18))
	rain = Stage.rain(self)
	AudioFX.set_rain(true)
	AudioFX.start_ambience()
	# Murs invisibles.
	var barrier = Stage.flat(Color(0, 0, 0, 0), 1.0)
	# Les barrières restent solides mais discrètes : un muret bas.
	var concrete = Stage.tex("concrete", 0.22, Color(0.28, 0.28, 0.3), 0.78, 0.0)
	Stage.box(self, Vector3(1, 2.2, 60), concrete, Vector3(-26, 1.1, -16))
	Stage.box(self, Vector3(1, 2.2, 60), concrete, Vector3(20, 1.1, -16))
	Stage.box(self, Vector3(48, 2.2, 1), concrete, Vector3(-2, 1.1, 12))
	Stage.box(self, Vector3(48, 1.2, 0.6), concrete, Vector3(-2, 0.6, -43))
	Settings.register_world(env_node.environment, [])
	# registered again after lamps exist
	moon.shadow_enabled = Settings.graphics != "basse"


func _build_port() -> void:
	var concrete = Stage.tex("concrete", 0.25, Color(0.32, 0.32, 0.34), 0.74, 0.0)
	var metal_red = Stage.tex("metal", 0.45, Color(0.42, 0.13, 0.1), 0.42, 0.72)
	var metal_blue = Stage.tex("metal", 0.45, Color(0.12, 0.18, 0.28), 0.4, 0.7)
	var metal_green = Stage.tex("metal", 0.45, Color(0.12, 0.2, 0.14), 0.46, 0.68)
	var metal_grey = Stage.tex("metal", 0.4, Color(0.22, 0.22, 0.24), 0.38, 0.8)
	var wood = Stage.tex("wood", 0.55, Color(0.45, 0.32, 0.2), 0.72, 0.0)
	# Ruelle de départ.
	Stage.box(self, Vector3(0.45, 3.1, 9.0), concrete, Vector3(-2.0, 1.55, 6.2))
	Stage.box(self, Vector3(0.45, 3.1, 9.0), concrete, Vector3(2.0, 1.55, 6.2))
	Stage.box(self, Vector3(4.4, 3.1, 0.45), concrete, Vector3(0, 1.55, 10.5))
	Stage.box(self, Vector3(4.0, 0.2, 6.5), concrete, Vector3(0, 2.85, 7.2))
	# Clôture.
	Stage.box(self, Vector3(18.5, 2.3, 0.18), metal_grey, Vector3(-16.4, 1.15, -8))
	Stage.box(self, Vector3(7.2, 2.3, 0.18), metal_grey, Vector3(-0.9, 1.15, -8))
	Stage.box(self, Vector3(10.5, 2.3, 0.18), metal_grey, Vector3(10.6, 1.15, -8))
	# Conteneurs. La promenade est x > 9, la rue ouest x < -7.
	Stage.box(self, Vector3(6.2, 2.5, 2.4), metal_red, Vector3(-1.0, 1.25, -17.5))
	Stage.box(self, Vector3(6.2, 2.5, 2.4), metal_blue, Vector3(-1.0, 1.25, -23.2))
	Stage.box(self, Vector3(5.4, 2.5, 2.4), metal_green, Vector3(2.2, 1.25, -28.4))
	Stage.box(self, Vector3(5.0, 2.5, 2.4), metal_grey, Vector3(3.4, 3.7, -28.4))
	# MR-14
	Stage.box(self, Vector3(6.0, 2.5, 2.4), metal_red, Vector3(1.0, 1.25, -26.0))
	Stage.label(self, "MR-14", Vector3(4.05, 1.7, -26.0), PI / 2.0, Color(0.95, 0.78, 0.42))
	var tracker = Interact.new()
	tracker.kind = "tracker"
	tracker.prompt = "Poser le traceur sur MR-14"
	tracker.position = Vector3(4.15, 1.2, -26.0)
	add_child(tracker)
	# Conteneur ouvert, cachette.
	_open_container(Vector3(2.4, 0, -20.4))
	# Caisses et benne.
	Stage.box(self, Vector3(1.05, 1.05, 1.05), wood, Vector3(7.6, 0.52, -2.2))
	Stage.box(self, Vector3(1.05, 1.05, 1.05), wood, Vector3(7.6, 1.57, -2.2))
	Stage.box(self, Vector3(1.15, 1.0, 1.15), wood, Vector3(8.6, 0.5, -18.5))
	_dumpster(Vector3(-9.2, 0, -29.5))
	var shadow = Node3D.new()
	shadow.position = Vector3(2.2, 0.4, -20.6)
	shadow.add_to_group("hides")
	shadow.set_meta("kind", "shadow")
	add_child(shadow)
	# Flaques.
	Stage.puddle(self, Vector3(1.2, 0, -1.2), Vector2(2.4, 1.6))
	Stage.puddle(self, Vector3(12.2, 0, -22.5), Vector2(3.2, 2.1))
	Stage.puddle(self, Vector3(-8.5, 0, -20), Vector2(2.2, 1.4))
	Stage.puddle(self, Vector3(12, 0, -38), Vector2(2.8, 1.8))
	# Enseignes.
	Stage.label(self, "PORT DE MARSEILLE", Vector3(-4, 2.6, -7.7), 0, Color(0.9, 0.86, 0.78), 0.005)
	Stage.label(self, "ACCÈS RÉSERVÉ", Vector3(-8.6, 1.8, -7.7), 0, Color(0.95, 0.55, 0.3), 0.004)
	Stage.label(self, "QUAI 4", Vector3(14.5, 2.2, -12), PI / 2.0, Color(0.9, 0.8, 0.45))
	# Lampadaires.
	_lamp("apron", Vector3(1.3, 0, -1.0), true)
	_lamp("gate", Vector3(-6.2, 0, -5.6), true)
	_lamp("west", Vector3(-9.4, 0, -20.0), false)
	_lamp("yard", Vector3(2.0, 0, -24.2), true)
	_lamp("prom", Vector3(12.4, 0, -22.0), true)
	_lamp("dock", Vector3(13.2, 0, -37.5), false)
	# Canot.
	var hull = Stage.tex("wood", 0.4, Color(0.18, 0.14, 0.1), 0.55, 0.05)
	Stage.box(self, Vector3(3.4, 0.7, 1.3), hull, Vector3(12.2, 0.45, -40.2))
	Stage.box(self, Vector3(0.8, 0.9, 1.1), hull, Vector3(13.4, 0.9, -40.2))
	var boat_light = OmniLight3D.new()
	boat_light.light_color = Color(0.7, 0.85, 1.0)
	boat_light.light_energy = 0.8
	boat_light.omni_range = 5.0
	boat_light.position = Vector3(12.2, 1.4, -40.2)
	add_child(boat_light)
	exfil_node = Interact.new()
	exfil_node.kind = "exfil"
	exfil_node.prompt = "Embarquer"
	exfil_node.position = Vector3(12.2, 1.0, -39.2)
	add_child(exfil_node)
	Stage.water(self, Vector3(0, -0.35, -62), Vector2(120, 40))
	_refresh_light_registry()


func _open_container(pos: Vector3) -> void:
	var mat = Stage.tex("metal", 0.4, Color(0.16, 0.18, 0.2), 0.4, 0.75)
	Stage.box(self, Vector3(2.4, 0.12, 6.0), mat, pos + Vector3(0, 0.06, 0))
	Stage.box(self, Vector3(0.12, 2.4, 6.0), mat, pos + Vector3(-1.15, 1.25, 0))
	Stage.box(self, Vector3(0.12, 2.4, 6.0), mat, pos + Vector3(1.15, 1.25, 0))
	Stage.box(self, Vector3(2.4, 0.12, 6.0), mat, pos + Vector3(0, 2.45, 0))
	Stage.box(self, Vector3(2.4, 2.4, 0.12), mat, pos + Vector3(0, 1.25, -2.95))
	var hide = Node3D.new()
	hide.position = pos + Vector3(0, 0.4, 0.4)
	hide.add_to_group("hides")
	hide.set_meta("kind", "container")
	add_child(hide)
	Stage.label(self, "CACHE", pos + Vector3(1.3, 1.5, 2.2), PI / 2.0, Color(0.7, 0.7, 0.65), 0.003)


func _dumpster(pos: Vector3) -> void:
	var mat = Stage.flat(Color(0.1, 0.14, 0.12), 0.55, 0.3)
	Stage.box(self, Vector3(1.8, 0.12, 1.2), mat, pos + Vector3(0, 0.2, 0))
	Stage.box(self, Vector3(0.1, 1.1, 1.2), mat, pos + Vector3(-0.85, 0.75, 0))
	Stage.box(self, Vector3(0.1, 1.1, 1.2), mat, pos + Vector3(0.85, 0.75, 0))
	Stage.box(self, Vector3(1.8, 1.1, 0.1), mat, pos + Vector3(0, 0.75, -0.55))
	var hide = Node3D.new()
	hide.position = pos + Vector3(0, 0.6, 0)
	hide.add_to_group("hides")
	hide.set_meta("kind", "container")
	add_child(hide)


func _lamp(id: String, pos: Vector3, shadow: bool, energy = 7.2, pole = 4.6) -> void:
	var lamp = Lamp.new()
	lamp.position = pos
	add_child(lamp)
	lamp.build(id, shadow, energy, pole)
	lamps[id] = lamp


func _refresh_light_registry() -> void:
	var list: Array = []
	for id in lamps.keys():
		list.append(lamps[id])
	Settings.register_world(env_node.environment, list)


func _build_office() -> void:
	var concrete = Stage.tex("concrete", 0.2, Color(0.3, 0.3, 0.32), 0.8, 0.0)
	var wood = Stage.tex("wood", 0.5, Color(0.4, 0.28, 0.16), 0.65, 0.0)
	# Emprise x=-24..-12, z=-34..-16. Murs avec porte et vantail.
	Stage.box(self, Vector3(12.2, 3.2, 0.25), concrete, Vector3(-18, 1.6, -16))
	Stage.box(self, Vector3(12.2, 3.2, 0.25), concrete, Vector3(-18, 1.6, -34))
	Stage.box(self, Vector3(0.25, 3.2, 18.2), concrete, Vector3(-24, 1.6, -25))
	# Mur est, trois tronçons.
	Stage.box(self, Vector3(0.25, 3.2, 5.2), concrete, Vector3(-12, 1.6, -18.7))
	Stage.box(self, Vector3(0.25, 3.2, 6.2), concrete, Vector3(-12, 1.6, -25.6))
	Stage.box(self, Vector3(0.25, 3.2, 2.6), concrete, Vector3(-12, 1.6, -32.7))
	# Toit.
	Stage.box(self, Vector3(12.4, 0.2, 18.4), concrete, Vector3(-18, 3.3, -25))
	# Cloison et bureau.
	Stage.box(self, Vector3(8.0, 2.6, 0.15), concrete, Vector3(-20, 1.3, -28))
	Stage.box(self, Vector3(1.6, 0.8, 0.8), wood, Vector3(-18.2, 0.4, -21.2))
	Stage.visual(self, Vector3(0.42, 0.06, 0.32), Stage.flat(Color(0.85, 0.82, 0.74), 0.4), Vector3(-18.2, 0.84, -21.0))
	var manifest = Interact.new()
	manifest.kind = "manifest"
	manifest.prompt = "Photographier le manifeste"
	manifest.position = Vector3(-18.2, 1.0, -20.6)
	add_child(manifest)
	# Porte.
	door = StaticBody3D.new()
	door.position = Vector3(-12.05, 1.2, -22.05)
	door.collision_layer = 1
	add_child(door)
	var door_mesh = MeshInstance3D.new()
	var dm = BoxMesh.new()
	dm.size = Vector3(0.12, 2.4, 1.25)
	door_mesh.mesh = dm
	door_mesh.material_override = Stage.tex("wood", 0.8, Color(0.28, 0.18, 0.1), 0.6, 0.0)
	door.add_child(door_mesh)
	var ds = CollisionShape3D.new()
	var dshape = BoxShape3D.new()
	dshape.size = dm.size
	ds.shape = dshape
	door.add_child(ds)
	var pad = Interact.new()
	pad.kind = "keypad"
	pad.prompt = "Composer le code"
	pad.position = Vector3(-11.7, 1.35, -21.2)
	add_child(pad)
	Stage.label(self, "DOUANES", Vector3(-12.4, 2.5, -19.2), PI / 2.0, Color(0.85, 0.8, 0.7), 0.004)
	Stage.label(self, "GROUPE MÉRIDIEN", Vector3(-12.3, 2.15, -23.4), PI / 2.0, Color(0.75, 0.62, 0.4), 0.0025)
	_lamp("office", Vector3(-21.5, 0, -20.5), false, 4.2, 2.5)
	var desk_lamp = OmniLight3D.new()
	desk_lamp.light_color = Color(1.0, 0.72, 0.42)
	desk_lamp.light_energy = 1.6
	desk_lamp.omni_range = 7.5
	desk_lamp.position = Vector3(-19.2, 2.15, -21.4)
	desk_lamp.shadow_enabled = false
	add_child(desk_lamp)
	var cell_lamp = OmniLight3D.new()
	cell_lamp.light_color = Color(1.0, 0.62, 0.35)
	cell_lamp.light_energy = 1.35
	cell_lamp.omni_range = 6.5
	cell_lamp.position = Vector3(-19.4, 2.2, -30.6)
	cell_lamp.shadow_enabled = false
	add_child(cell_lamp)
	_refresh_light_registry()
	_build_keypad_ui()
	_build_photo_ui()


func _build_actors() -> void:
	_guard("approach", "Rondier", [Vector3(-4, 0, 1.5), Vector3(5, 0, 1.5), Vector3(5, 0, -5), Vector3(-4, 0, -5)], {})
	var docker = _guard("docker", "Docker", [], {"civilian": true, "has_outfit": true, "stationary": true})
	docker.position = Vector3(6.4, 0.05, -1.4)
	docker.sweep_base = -0.4
	var enf = _guard("enforcer", "Contrôleur", [], {"enforcer": true, "stationary": true})
	enf.position = Vector3(-5.9, 0.05, -10.6)
	enf.sweep_base = PI
	enf.sweep_amp = 0.85
	_guard("west", "Sentinelle ouest", [Vector3(-9.2, 0, -14), Vector3(-9.2, 0, -26), Vector3(-9.2, 0, -33)], {})
	_guard("prom", "Sentinelle quai", [Vector3(12.2, 0, -14), Vector3(12.2, 0, -28), Vector3(12.2, 0, -36)], {})
	_guard("office", "Brigadier", [Vector3(-17.5, 0, -22.5), Vector3(-21.5, 0, -22.5), Vector3(-19.5, 0, -24.5)], {"knows_code": true})
	hostage = Hostage.new()
	hostage.position = Vector3(-20.2, 0.05, -31.2)
	add_child(hostage)
	var chair = Stage.box(self, Vector3(0.5, 0.5, 0.5), Stage.tex("wood", 0.8, Color(0.35, 0.22, 0.12), 0.6, 0.0), Vector3(-20.2, 0.25, -31.2))
	chair.collision_layer = 0
	var free_node = Interact.new()
	free_node.kind = "hostage"
	free_node.prompt = "Libérer l'inspecteur"
	free_node.position = Vector3(-20.2, 1.0, -30.4)
	add_child(free_node)


func _guard(id: String, label: String, path: Array, flags: Dictionary) -> GuardActor:
	var g = GuardActor.new()
	g.civilian = bool(flags.get("civilian", false))
	g.enforcer = bool(flags.get("enforcer", false))
	g.knows_code = bool(flags.get("knows_code", false))
	g.stationary = bool(flags.get("stationary", false))
	g.has_outfit = bool(flags.get("has_outfit", false))
	g.training_dummy = bool(flags.get("dummy", false))
	if path.size() > 0:
		g.position = path[0]
	add_child(g)
	g.configure(id, label, path)
	guards[id] = g
	return g


func _build_skyline() -> void:
	var stone = Stage.tex("concrete", 0.15, Color(0.25, 0.22, 0.2), 0.85, 0.0)
	var hill = MeshInstance3D.new()
	var sphere = SphereMesh.new()
	sphere.radius = 16.0
	sphere.height = 20.0
	hill.mesh = sphere
	hill.material_override = stone
	hill.position = Vector3(4, -4, -86)
	add_child(hill)
	var root = Node3D.new()
	root.position = Vector3(4, 6.5, -84)
	add_child(root)
	Stage.visual(root, Vector3(7.5, 4.2, 11), stone, Vector3(0, 2.2, 0))
	Stage.visual(root, Vector3(3.2, 9.5, 3.2), stone, Vector3(0, 5.2, 4.2))
	var dome = MeshInstance3D.new()
	var dmesh = SphereMesh.new()
	dmesh.radius = 2.3
	dmesh.height = 2.6
	dome.mesh = dmesh
	dome.material_override = Stage.flat(Color(0.45, 0.42, 0.36), 0.4, 0.2)
	dome.position = Vector3(0, 11.2, 4.2)
	root.add_child(dome)
	Stage.visual(root, Vector3(0.18, 1.8, 0.18), Stage.flat(Color(0.05, 0.05, 0.06), 0.4), Vector3(0, 13.3, 4.2))
	Stage.visual(root, Vector3(1.1, 0.16, 0.16), Stage.flat(Color(0.05, 0.05, 0.06), 0.4), Vector3(0, 13.7, 4.2))
	var glow = OmniLight3D.new()
	glow.light_color = Color(1.0, 0.82, 0.55)
	glow.light_energy = 2.2
	glow.omni_range = 14.0
	glow.position = Vector3(0, 6, 6)
	root.add_child(glow)
	# Grue et coque, hors du parcours.
	var steel = Stage.tex("metal", 0.3, Color(0.18, 0.19, 0.2), 0.45, 0.6)
	Stage.visual(self, Vector3(0.6, 14, 0.6), steel, Vector3(24, 7, -18))
	Stage.visual(self, Vector3(12, 0.35, 0.35), steel, Vector3(18, 13.2, -18))
	Stage.visual(self, Vector3(0.08, 6, 0.08), steel, Vector3(14, 10, -18))
	Stage.visual(self, Vector3(16, 3.2, 4.5), Stage.flat(Color(0.03, 0.035, 0.04), 0.6), Vector3(-8, 1.4, -70))
	Stage.visual(self, Vector3(9, 2.2, 2.6), Stage.flat(Color(0.04, 0.045, 0.05), 0.55), Vector3(14, 1.0, -74))


func _cinematic() -> void:
	cine = Camera3D.new()
	cine.current = true
	cine.fov = 52.0
	cine.position = Vector3(16.5, 7.2, 2.5)
	add_child(cine)
	cine.look_at(Vector3(0, 2.2, -30))


func _spawn_player() -> void:
	player = Operative.new()
	player.position = Vector3(0, 0.08, 6.2)
	player.yaw = 0.0
	add_child(player)


func _briefing() -> void:
	Subtitles.sequence([
		["PHARE", "Mathis, ici Phare. Je te reçois au Vieux-Port. Il pleut sur les quais : les projecteurs au sodium seront ta seule vraie sentinelle.", 5.2],
		["PHARE", "Le Groupe Méridien fait passer une cargaison. Lucien Halvard ne se montre pas. Cassandre, son logiciel, est dans le conteneur MR-14.", 5.4],
		["PHARE", "Trois choses : le manifeste sur le bureau du contremaître, un traceur sur ce conteneur, et l'inspecteur Morel, retenu aux douanes.", 5.4],
		["QUARTZ", "Le bureau est sous code. Un des gris l'a en mémoire. Sinon, le vantail bas côté cour est assez large pour toi.", 4.8],
		["PHARE", "Le docker près des caisses a une tenue. Elle trompera les rondiers, pas le contrôleur du portail. Le canot est à l'est. Je reste en écoute.", 5.6],
	])


func perform(kind: String, _node: Node = null) -> void:
	match kind:
		"manifest":
			if Game.done("manifest"):
				Subtitles.line("QUARTZ", "J'ai déjà le cliché.")
				return
			Game.complete("manifest")
			Subtitles.line("QUARTZ", "Cliché reçu. MR-14, scellé Cassandre, destination Fos. Pose le traceur, je prends le relais.", 4.6)
			_show_photo(true)
		"tracker":
			if Game.done("tracker"):
				return
			Game.complete("tracker")
			Subtitles.line("QUARTZ", "Traceur calé. Signal propre.", 3.2)
			AudioFX.play("ui", -8.0)
		"hostage":
			if hostage and not hostage.freed:
				hostage.free_hostage()
				Game.complete("hostage")
		"exfil":
			try_exfil()
		"keypad":
			open_keypad()


func try_exfil() -> bool:
	if Game.done("exfil"):
		return true
	var missing: PackedStringArray = []
	if not Game.done("manifest"):
		missing.append("le manifeste")
	if not Game.done("tracker"):
		missing.append("le traceur")
	if not Game.done("hostage"):
		missing.append("l'inspecteur")
	if missing.size() > 0:
		Subtitles.line("PHARE", "Pas encore. Il manque %s." % ", ".join(missing))
		return false
	if hostage and player and hostage.global_position.distance_to(player.global_position) > 7.5:
		Subtitles.line("MOREL", "Attendez-moi. Je suis juste derrière.")
		return false
	Subtitles.line("PHARE", "Je vous vois sur le quai. Embarquez. Fin de contact.", 3.6)
	Game.complete("exfil")
	return true


func _exfil_prompt() -> String:
	if not Game.done("manifest") or not Game.done("tracker") or not Game.done("hostage"):
		return "Le canot n'est pas encore votre sortie"
	if hostage and player and hostage.global_position.distance_to(player.global_position) > 7.5:
		return "Attendre l'inspecteur"
	return "Embarquer"


func enter_code(code: String) -> bool:
	if code == Game.DOOR_CODE:
		_open_door()
		Subtitles.line("QUARTZ", "Serrure ouverte. Vas-y.")
		return true
	Subtitles.line("", "Code refusé. Quelqu'un a dû l'entendre.")
	if guards.has("office"):
		var g: GuardActor = guards["office"]
		g.last_known = Vector3(-12, 0, -22)
		g._set_mind(GuardActor.Mind.ALERTE)
	return false


func _open_door() -> void:
	if door_open or door == null:
		return
	door_open = true
	door.collision_layer = 0
	for c in door.get_children():
		if c is CollisionShape3D:
			c.disabled = true
	var tw = create_tween()
	tw.tween_property(door, "rotation:y", -1.45, 0.45)


func open_keypad() -> void:
	if door_open:
		Subtitles.line("", "La porte est déjà ouverte.")
		return
	code_buf = ""
	keypad_open = true
	_modal(true)
	_refresh_code_label()
	keypad_layer.visible = true


func _modal(on: bool) -> void:
	if player:
		player.can_control = not on
	Input.mouse_mode = Input.MOUSE_MODE_VISIBLE if on else Input.MOUSE_MODE_CAPTURED


func _build_keypad_ui() -> void:
	keypad_layer = CanvasLayer.new()
	keypad_layer.layer = 36
	keypad_layer.visible = false
	keypad_layer.process_mode = Node.PROCESS_MODE_ALWAYS
	add_child(keypad_layer)
	var panel = PanelContainer.new()
	panel.anchor_left = 0.5
	panel.anchor_right = 0.5
	panel.anchor_top = 0.5
	panel.anchor_bottom = 0.5
	panel.offset_left = -180
	panel.offset_right = 180
	panel.offset_top = -230
	panel.offset_bottom = 230
	keypad_layer.add_child(panel)
	var box = VBoxContainer.new()
	box.add_theme_constant_override("separation", 8)
	panel.add_child(box)
	var title = Label.new()
	title.text = "DIGICODE DU BUREAU"
	title.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	box.add_child(title)
	var shown = Label.new()
	shown.name = "CodeShown"
	shown.text = "_  _  _  _"
	shown.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	shown.add_theme_font_size_override("font_size", 28)
	box.add_child(shown)
	var grid = GridContainer.new()
	grid.columns = 3
	box.add_child(grid)
	for d in ["1", "2", "3", "4", "5", "6", "7", "8", "9", "C", "0", "OK"]:
		var b = Button.new()
		b.text = d
		b.custom_minimum_size = Vector2(72, 48)
		b.pressed.connect(_key_pressed.bind(d))
		grid.add_child(b)
	var hint = Label.new()
	hint.text = "Échap pour fermer. Le code s'obtient par un interrogatoire."
	hint.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	box.add_child(hint)


func _key_pressed(d: String) -> void:
	if d == "C":
		code_buf = ""
	elif d == "OK":
		var ok = enter_code(code_buf)
		if ok:
			_close_keypad()
		else:
			code_buf = ""
	elif code_buf.length() < 4:
		code_buf += d
		if code_buf.length() == 4:
			var ok2 = enter_code(code_buf)
			if ok2:
				_close_keypad()
			else:
				code_buf = ""
	_refresh_code_label()
	AudioFX.play("ui", -12.0)


func _refresh_code_label() -> void:
	if keypad_layer == null:
		return
	var shown = keypad_layer.find_child("CodeShown", true, false) as Label
	if shown == null:
		return
	var chars = code_buf
	while chars.length() < 4:
		chars += "_"
	shown.text = "%s  %s  %s  %s" % [chars[0], chars[1], chars[2], chars[3]]


func _close_keypad() -> void:
	keypad_open = false
	keypad_layer.visible = false
	_modal(false)


func _build_photo_ui() -> void:
	photo_layer = CanvasLayer.new()
	photo_layer.layer = 34
	photo_layer.visible = false
	photo_layer.process_mode = Node.PROCESS_MODE_ALWAYS
	add_child(photo_layer)
	var panel = PanelContainer.new()
	panel.anchor_left = 0.5
	panel.anchor_right = 0.5
	panel.anchor_top = 0.5
	panel.anchor_bottom = 0.5
	panel.offset_left = -280
	panel.offset_right = 280
	panel.offset_top = -160
	panel.offset_bottom = 160
	photo_layer.add_child(panel)
	var label = Label.new()
	label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	label.text = "GROUPE MÉRIDIEN\nMANIFESTE — QUAI 4, MARSEILLE\n\nConteneur MR-14\nScellé : CASSANDRE / lot C-19\nDestination : dépôt privé, Fos-sur-Mer\nTransitaire : Halvard\nMention : ne pas contrôler."
	panel.add_child(label)


func _show_photo(on: bool) -> void:
	photo_layer.visible = on
	if on:
		var t = get_tree().create_timer(4.2, true)
		t.timeout.connect(func() -> void: photo_layer.visible = false)


func _unhandled_input(event: InputEvent) -> void:
	if not keypad_open:
		return
	if event is InputEventKey and event.pressed and not event.echo:
		var k = event as InputEventKey
		if k.keycode == KEY_ESCAPE:
			_close_keypad()
			get_viewport().set_input_as_handled()
			return
		var ch = k.unicode
		if ch >= 48 and ch <= 57:
			_key_pressed(char(ch))
			get_viewport().set_input_as_handled()
		elif k.keycode == KEY_BACKSPACE:
			_key_pressed("C")
			get_viewport().set_input_as_handled()
		elif k.keycode == KEY_ENTER or k.keycode == KEY_KP_ENTER:
			_key_pressed("OK")
			get_viewport().set_input_as_handled()


func is_modal() -> bool:
	return keypad_open


func current_hint() -> Vector3:
	if not Game.done("infiltrate"):
		return Vector3(4.0, 1.2, -8.0)
	if not Game.done("manifest"):
		return Vector3(-18.2, 1.2, -21.0)
	if not Game.done("tracker"):
		return Vector3(4.1, 1.4, -26.0)
	if not Game.done("hostage"):
		return Vector3(-20.2, 1.2, -31.0)
	return Vector3(12.2, 1.2, -39.5)


func set_thermal_world(on: bool) -> void:
	for id in lamps.keys():
		lamps[id].set_thermal_dim(on)
	for h in get_tree().get_nodes_in_group("humanoids"):
		if h.has_method("set_thermal"):
			h.set_thermal(on)
	if env_node and env_node.environment:
		env_node.environment.adjustment_saturation = 0.25 if on else 0.9
		env_node.environment.ambient_light_energy = 0.05 if on else 0.16


func snapshot() -> Dictionary:
	var gs: Array = []
	for id in guards.keys():
		gs.append(guards[id].snapshot())
	var off: Array = []
	for id in lamps.keys():
		if not lamps[id].is_lit:
			off.append(id)
	return {
		"player": player.snapshot() if player else {},
		"guards": gs,
		"lights_off": off,
		"door_open": door_open,
		"hostage": {
			"freed": hostage.freed if hostage else false,
			"pos": Game.v3(hostage.global_position) if hostage else [0, 0, 0],
		},
	}


func apply_world(data: Dictionary) -> void:
	if player and typeof(data.get("player")) == TYPE_DICTIONARY:
		player.apply_state(data["player"])
	var by_id = {}
	for item in data.get("guards", []):
		if typeof(item) == TYPE_DICTIONARY:
			by_id[str(item.get("id", ""))] = item
	for id in guards.keys():
		if by_id.has(id):
			guards[id].apply_state(by_id[id])
	for id in data.get("lights_off", []):
		if lamps.has(str(id)):
			lamps[str(id)].set_lit(false)
	if bool(data.get("door_open", false)):
		_open_door()
	if hostage and typeof(data.get("hostage")) == TYPE_DICTIONARY:
		hostage.apply_state(data["hostage"])
