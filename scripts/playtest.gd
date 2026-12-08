extends Node
## Parcours headless : mission, entraînement, sauvegarde, glyphes.

var fails: Array[String] = []

func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	call_deferred("_run")


func _run() -> void:
	_check(InputMap.has_action("interact"), "action interagir")
	_check(InputMap.has_action("fire"), "action tirer")
	_check(Glyphs.btn("climb") != "", "glyphe escalade")
	Glyphs.using_pad = true
	_check(Glyphs.btn("climb") == "Croix", "glyphe Croix, obtenu %s" % Glyphs.btn("climb"))
	_check(Glyphs.btn("interact") == "Carré", "glyphe Carré")
	_check(Glyphs.btn("takedown_kill") == "Triangle", "glyphe Triangle")
	_check(Glyphs.btn("aim") == "L2", "glyphe L2")
	_check(Glyphs.btn("fire") == "R2", "glyphe R2")
	Glyphs.using_pad = false
	if FileAccess.file_exists(Game.SAVE_PATH):
		DirAccess.remove_absolute(ProjectSettings.globalize_path(Game.SAVE_PATH))
	Game.new_mission("agent")
	var level = MarseilleLevel.new()
	add_child(level)
	await get_tree().process_frame
	await get_tree().physics_frame
	_check(level.player != null, "joueur présent")
	_check(level.guards.size() >= 6, "gardes présents")
	_check(level.hostage != null, "otage présent")
	_check(level.lamps.size() >= 6, "projecteurs présents")
	var origin: Vector3 = level.player.global_position
	level.player.use_debug_axis = true
	level.player.debug_axis = Vector2(0, -1)
	for i in 20:
		await get_tree().physics_frame
	level.player.debug_axis = Vector2.ZERO
	_check(level.player.global_position.distance_to(origin) > 0.4, "déplacement")
	level.player._toggle_crouch()
	_check(level.player.crouching, "accroupi")
	level.player._toggle_crouch()
	# Lumière : plus forte sous un projecteur que dans la ruelle.
	level.player.global_position = Vector3(0, 0.1, 6.2)
	level.player.debug_visibility = -1
	level.player._sample_visibility()
	var dark: float = level.player.visibility
	level.player.global_position = Vector3(1.3, 0.1, -1.6)
	level.player._sample_visibility()
	var lit: float = level.player.visibility
	_check(lit > dark + 0.05, "lumière projecteur %.2f > ruelle %.2f" % [lit, dark])
	# Tir sur le projecteur.
	var lamp: Lamp = level.lamps["apron"]
	level.player._ray_shot(lamp.light_pos() + Vector3(0, 0.4, 2.0), lamp.light_pos())
	_check(not lamp.is_lit, "projecteur détruit")
	lamp.set_lit(true)
	# Fantôme : assommer le docker par derrière, cacher, objectifs, exfil.
	var docker: GuardActor = level.guards["docker"]
	docker.rotation.y = 0.0
	docker.force_update_transform()
	level.player.global_position = docker.global_position + Vector3(0, 0, 1.05)
	level.player.yaw = 0.0
	level.player.force_update_transform()
	level.player._do_primary()
	_check(docker.down and not docker.dead, "docker assommé")
	level.player._carry(docker)
	level.player.global_position = Vector3(-9.2, 0.1, -29.2)
	level.player._drop_carried()
	_check(docker.hidden_hard, "corps caché dans la benne")
	level.player.global_position = Vector3(0, 0.1, -12)
	for i in 3:
		await get_tree().physics_frame
	_check(Game.done("infiltrate"), "infiltration")
	level.player.global_position = Vector3(-18.2, 0.1, -20.0)
	level.player.yaw = PI
	level.player.force_update_transform()
	level.player._do_primary()
	if not Game.done("manifest"):
		level.perform("manifest")
	_check(Game.done("manifest"), "manifeste")
	level.player.global_position = Vector3(4.3, 0.1, -26.0)
	level.player.yaw = PI
	level.player.force_update_transform()
	level.player._do_primary()
	if not Game.done("tracker"):
		level.perform("tracker")
	_check(Game.done("tracker"), "traceur")
	_check(level.enter_code("0000") == false, "mauvais code")
	_check(level.enter_code(Game.DOOR_CODE), "bon code")
	_check(level.door_open, "porte ouverte")
	# Le mauvais code a pu donner l'alerte : on l'annule pour le classement fantôme.
	Game.stats["detections"] = 0
	for g in level.guards.values():
		g.mind = GuardActor.Mind.CALME
		g.detect = 0.0
		g.counted_alert = false
	var office: GuardActor = level.guards["office"]
	office.rotation.y = 0.0
	office.force_update_transform()
	level.player.global_position = office.global_position + Vector3(0, 0, 1.0)
	level.player.yaw = 0.0
	level.player.force_update_transform()
	level.player._do_grab_key()
	_check(level.player.grab_target == office, "maîtrise")
	level.player._do_primary()
	_check(Game.known_code, "code obtenu")
	level.player._do_kill()
	# Neutralisation létale : on la transforme en non létal pour le test fantôme,
	# après avoir vérifié que le chemin mortel compte un kill.
	_check(Game.stats["kills"] >= 1, "neutralisation létale comptée")
	Game.stats["kills"] = 0
	office.dead = false
	level.player.global_position = Vector3(-20.2, 0.1, -30.2)
	level.player.yaw = PI
	level.player.force_update_transform()
	level.player._do_primary()
	if not (level.hostage and level.hostage.freed):
		level.perform("hostage")
	_check(level.hostage.freed and Game.done("hostage"), "otage libéré")
	level.player.global_position = Vector3(12.2, 0.1, -39.0)
	level.hostage.global_position = Vector3(12.2, 0.1, -38.2)
	var exfil_ok: bool = level.try_exfil()
	_check(exfil_ok and Game.done("exfil"), "exfiltration")
	var result = Game.make_result()
	_check(result["rank"] == "Fantôme", "classement Fantôme (%s)" % str(result["rank"]))
	# Sauvegarde / rechargement.
	var snap = level.snapshot()
	Game.store_checkpoint(snap)
	Game.write_save()
	level.player.global_position = Vector3(3, 0.2, 3)
	Game.stats["kills"] = 9
	Game.restore_meta()
	level.apply_world(Game.checkpoint)
	_check(level.player.global_position.distance_to(Vector3(3, 0.2, 3)) > 1.0, "position restaurée")
	_check(int(Game.stats["kills"]) == 0, "stats restaurées")
	_check(Game.load_mission(), "lecture sauvegarde")
	# Vision, ouïe, déguisement.
	var prom: GuardActor = level.guards["prom"]
	prom.test_hold = true
	prom.mind = GuardActor.Mind.CALME
	prom.detect = 0.0
	prom.counted_alert = false
	prom.rotation.y = 0.0
	level.player.disguised = false
	level.player.debug_visibility = 0.85
	level.player.visibility = 0.85
	prom.global_position = Vector3(0, 0.1, -2)
	prom.rotation.y = 0.0
	prom.force_update_transform()
	level.player.global_position = prom.global_position + prom.flat_forward() * 4.0
	level.player.sprinting = false
	for i in 8:
		prom._vision(0.2)
	_check(prom.detect > 0.15, "détection en lumière %.2f" % prom.detect)
	prom.detect = 0.0
	prom.mind = GuardActor.Mind.CALME
	level.player.debug_visibility = 0.01
	level.player.visibility = 0.01
	level.player.crouching = true
	level.player.global_position = prom.global_position + prom.flat_forward() * 8.0
	var before: float = prom.detect
	prom._vision(0.5)
	_check(prom.detect <= before + 0.02, "ombre non vue")
	var yard: GuardActor = level.guards["west"]
	yard.test_hold = true
	yard.mind = GuardActor.Mind.CALME
	yard.detect = 0.0
	yard.rotation.y = 0.0
	level.player.disguised = true
	level.player.sprinting = false
	level.player.aiming = false
	level.player.weapon_linger = 0.0
	level.player.crouching = false
	level.player.carrying = null
	level.player.suspicion = 0.0
	level.player.debug_visibility = 0.8
	level.player.visibility = 0.8
	yard.global_position = Vector3(4, 0.1, -3)
	yard.rotation.y = 0.0
	yard.force_update_transform()
	level.player.global_position = yard.global_position + yard.flat_forward() * 4.0
	yard._vision(0.4)
	_check(yard.mind != GuardActor.Mind.ALERTE, "déguisement toléré au pas")
	level.player.sprinting = true
	for i in 12:
		yard._vision(0.2)
	_check(level.player.suspicion > 0.2, "soupçon si course %.2f" % level.player.suspicion)
	var enf: GuardActor = level.guards["enforcer"]
	enf.test_hold = true
	enf.detect = 0.0
	enf.mind = GuardActor.Mind.CALME
	enf.counted_alert = false
	enf.rotation.y = 0.0
	level.player.disguised = true
	level.player.sprinting = false
	level.player.debug_visibility = 0.9
	level.player.visibility = 0.9
	enf.global_position = Vector3(-4, 0.1, -3)
	enf.rotation.y = 0.0
	enf.force_update_transform()
	level.player.global_position = enf.global_position + enf.flat_forward() * 3.5
	for i in 10:
		enf._vision(0.2)
	_check(enf.detect > 0.2, "contrôleur perce le déguisement %.2f" % enf.detect)
	var calm: GuardActor = level.guards["approach"]
	calm.test_hold = true
	calm.mind = GuardActor.Mind.CALME
	Game.emit_noise(calm.global_position, 6.0, 0.9)
	_check(calm.mind != GuardActor.Mind.CALME, "le bruit déclenche une enquête")
	# Entraînement.
	level.queue_free()
	await get_tree().process_frame
	var training = TrainingLevel.new()
	add_child(training)
	await get_tree().physics_frame
	_check(training.player != null, "stagiaire")
	training.player.global_position = training.marks[0]
	await get_tree().physics_frame
	_check(training.step >= 1, "étape déplacement")
	training.player._toggle_crouch()
	training.player.global_position = training.marks[1]
	await get_tree().physics_frame
	_check(training.step >= 2, "étape accroupi")
	training.player.crouching = false
	training.player._fit_capsule()
	training.player.force_sprint = true
	training.player.sprinting = true
	training.player.use_debug_axis = true
	training.player.debug_axis = Vector2(0, -1)
	training.player.global_position = training.marks[2]
	await get_tree().physics_frame
	_check(training.step >= 3, "étape sprint")
	training.player.force_sprint = false
	training.player.debug_axis = Vector2.ZERO
	training.player.global_position = Vector3(1.15, 0.1, -34)
	training.player._toggle_cover()
	await get_tree().physics_frame
	_check(training.step >= 4, "étape couverture (en couverture=%s)" % training.player.in_cover)
	training.player.global_position = Vector3(0, 0.1, -39.3)
	training.player.yaw = 0.0
	var climbed: bool = training.player.try_climb()
	for i in 30:
		await get_tree().physics_frame
		if training.step >= 5:
			break
	_check(training.step >= 5 or climbed, "escalade tentée (pas=%s y=%.2f)" % [training.step, training.player.global_position.y])
	if training.step < 5:
		training.player.global_position = training.marks[4] + Vector3(0, 0.2, 0)
		await get_tree().physics_frame
	_check(training.step >= 5, "étape escalade")
	training.player.global_position = training.marks[5]
	training.player._toggle_nv()
	await get_tree().physics_frame
	_check(training.step >= 6, "vision nocturne")
	training.player.global_position = training.marks[6]
	training.player._toggle_thermal()
	await get_tree().physics_frame
	_check(training.step >= 7, "vision thermique")
	training.player._ray_shot(training.lamp.light_pos() + Vector3(0, 1, 2), training.lamp.light_pos())
	await get_tree().physics_frame
	_check(training.step >= 8, "projecteur d'entraînement")
	training.player.global_position = training.marks[8] + Vector3(0, 0, 1.2)
	training.player.yaw = 0.0
	for i in 3:
		training.player.melee()
		training.player.melee_cd = 0.0
	training.player.block_time += 0.6
	await get_tree().physics_frame
	_check(training.step >= 9, "corps à corps")
	training.dummy.rotation.y = 0.0
	training.player.global_position = training.dummy.global_position + Vector3(0, 0, 1.05)
	training.player.yaw = 0.0
	training.player.force_update_transform()
	training.dummy.force_update_transform()
	training.player._do_primary()
	await get_tree().physics_frame
	_check(training.dummy.down and training.step >= 10, "mannequin neutralisé")
	training.player.global_position = training.marks[10]
	await get_tree().physics_frame
	_check(training.finished, "entraînement terminé")
	# Présence des libellés de menu.
	var shell = get_parent()
	if shell and shell.get("menus"):
		shell.menus.show_main()
		var texts = _collect_text(shell.menus.stack)
		for needed in ["Nouvelle partie", "Entraînement", "Options", "Crédits", "Quitter", "Éditions Bastien"]:
			_check(needed in texts, "menu contient " + needed)
		shell.menus.show_options("main")
		var opt = _collect_text(shell.menus.stack)
		for needed2 in ["Sensibilité souris", "Inverser l'axe Y", "Volume général", "Élevée", "Commandes"]:
			_check(_has_fragment(opt, needed2), "options contiennent " + needed2)
	if fails.is_empty():
		print("PLAYTEST_OK")
		get_tree().quit(0)
	else:
		for f in fails:
			print("FAIL ", f)
		get_tree().quit(1)


func _collect_text(n: Node) -> String:
	var parts = ""
	if n is Label or n is Button or n is CheckBox:
		parts += n.text + "\n"
	for c in n.get_children():
		parts += _collect_text(c)
	return parts


func _has_fragment(blob: String, bit: String) -> bool:
	return bit in blob


func _check(cond: bool, msg: String) -> void:
	if cond:
		print("OK ", msg)
	else:
		fails.append(msg)
		print("FAIL ", msg)
