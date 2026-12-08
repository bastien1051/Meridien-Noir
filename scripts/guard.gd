class_name GuardActor
extends CharacterBody3D
## Sentinelle : calme, méfiant, enquête, alerte, fouille.

enum Mind { CALME, MEFIANT, ENQUETE, ALERTE, FOUILLE }

const BARKS = {
	"calme": [
		"Rien à signaler sur le quai.",
		"Ce vent de mer, je ne le sens plus.",
		"Encore une ronde et je rentre.",
		"Le conteneur est scellé. On n'y touche pas.",
		"Halvard veut zéro témoin cette nuit.",
	],
	"mefiant": [
		"Vous avez entendu ?",
		"C'était quoi, ça ?",
		"Je n'aime pas ça.",
		"Une seconde...",
	],
	"enquete": [
		"Il y a quelqu'un ?",
		"Montrez-vous.",
		"Je vérifie le passage.",
		"Probablement un rat... ou pas.",
	],
	"alerte": [
		"Contact ! Intrus sur le quai !",
		"À toutes les unités, on a une intrusion !",
		"Là ! Je l'ai vu !",
		"Ne bougez plus !",
	],
	"fouille": [
		"Il est passé par ici.",
		"Je ratisse le secteur.",
		"Zone claire. Je reprends la ronde.",
		"Rien. On reste vigilants.",
	],
	"body": [
		"Homme à terre !",
		"Un des nôtres est au sol !",
		"Corps repéré, je demande un visuel !",
	],
	"disguise": [
		"Cette tenue... Vous n'êtes pas du port !",
		"Toi, tu n'es pas docker. On ne bouge plus.",
	],
	"docker": [
		"La pluie n'arrête pas la marée.",
		"Je finis ça et je rentre.",
		"Ces types en gris me disent rien qui vaille.",
	],
}

var guard_id = ""
var callsign = "Sentinelle"
var mind = Mind.CALME
var detect = 0.0
var points: Array[Vector3] = []
var wp = 0
var wait = 0.0
var civilian = false
var enforcer = false
var knows_code = false
var training_dummy = false
var stationary = false
var sweep_base = PI
var sweep_amp = 0.7
var sweep_t = 0.0
var health = 40.0
var melee_hits = 0
var down = false
var dead = false
var grabbed = false
var carried = false
var hidden_hard = false
var shadow_hidden = false
var has_outfit = false
var spotted = false
var counted_alert = false
var stun = 0.0
var shoot_cd = 1.0
var melee_cd = 0.8
var search_time = 0.0
var lost = 0.0
var last_known = Vector3.ZERO
var search_points: Array[Vector3] = []
var search_i = 0
var stuck = 0.0
var bark_cd = 0.0
var test_hold = false
var grabber: Node = null
var human: Humanoid
var shape: CapsuleShape3D
var col: CollisionShape3D

func _ready() -> void:
	add_to_group("guards")
	collision_layer = 2
	collision_mask = 1 | 2
	floor_snap_length = 0.3
	shape = CapsuleShape3D.new()
	shape.radius = 0.32
	shape.height = 1.7
	col = CollisionShape3D.new()
	col.shape = shape
	col.position = Vector3(0, 0.88, 0)
	add_child(col)
	process_priority = 8
	if human == null:
		human = Humanoid.new()
		if civilian:
			human.kind = "docker"
		elif enforcer:
			human.kind = "enforcer"
		elif training_dummy:
			human.kind = "dummy"
		else:
			human.kind = "guard"
	if human.get_parent() == null:
		add_child(human)
	if not Game.noise.is_connected(_on_noise):
		Game.noise.connect(_on_noise)
	last_known = global_position


func configure(id: String, label: String, path: Array) -> void:
	guard_id = id
	callsign = label
	points.clear()
	for p in path:
		points.append(p)
	if not points.is_empty():
		last_known = points[0]


func flat_forward() -> Vector3:
	var f = -global_transform.basis.z
	f.y = 0.0
	return f.normalized() if f.length() > 0.001 else Vector3(0, 0, -1)


func is_alert() -> bool:
	return mind == Mind.ALERTE and not down


func state_label() -> String:
	match mind:
		Mind.CALME: return "CALME"
		Mind.MEFIANT: return "MÉFIANT"
		Mind.ENQUETE: return "ENQUÊTE"
		Mind.ALERTE: return "ALERTE"
		Mind.FOUILLE: return "FOUILLE"
	return ""


func _physics_process(delta: float) -> void:
	if test_hold or carried or grabbed:
		if grabbed and human:
			human.drive(delta, "surrender", 0.0)
		return
	if down:
		return
	if bark_cd > 0.0:
		bark_cd -= delta
	if stun > 0.0:
		stun -= delta
		velocity = Vector3.ZERO
		move_and_slide()
		if human:
			human.drive(delta, "block", 0.0)
		return
	_vision(delta)
	_scan_bodies()
	_mind(delta)
	if human:
		var pose = "idle"
		if mind == Mind.ALERTE and melee_cd < 0.3:
			pose = "aim"
		var spd = Vector2(velocity.x, velocity.z).length()
		human.drive(delta, pose, spd)


func _vision(delta: float) -> void:
	if training_dummy:
		return
	var player = get_tree().get_first_node_in_group("player")
	if player == null or not player.alive:
		detect = max(0.0, detect - delta * 0.15)
		lost += delta
		return
	var to = player.global_position - global_position
	var dist = Vector2(to.x, to.z).length()
	var range = Game.vision_range()
	var seeing = false
	if dist <= range and _in_cone(player.global_position, deg_to_rad(50.0)) and _los(player.global_position + Vector3(0, 1.05, 0)):
		var exposure: float = player.visibility
		var hidden = exposure < 0.07 and dist > 3.2 and not player.sprinting
		if not hidden:
			seeing = true
			if player.disguised and not enforcer:
				player.note_watch(dist, delta)
				if player.suspicion >= 1.0:
					last_known = player.global_position
					_set_mind(Mind.ALERTE)
					bark("disguise")
				elif player.suspicion > 0.45 and mind == Mind.CALME:
					last_known = player.global_position
					_set_mind(Mind.MEFIANT)
				return
			var peripheral = 0.0
			var flat = Vector3(to.x, 0, to.z).normalized()
			var ang = flat_forward().angle_to(flat)
			peripheral = clampf(ang / deg_to_rad(50.0), 0.0, 1.0)
			var rate = Game.detect_rate() * (1.0 - dist / range) * (0.2 + exposure * 1.7)
			rate *= lerpf(1.0, 0.4, peripheral)
			if player.crouching:
				rate *= 0.55
			if player.in_cover:
				rate *= 0.5
			if player.sprinting:
				rate *= 1.3
			if dist < 2.5 and exposure > 0.05:
				rate += 0.35
			if player.disguised and enforcer:
				rate *= 0.9
			detect = min(1.0, detect + rate * delta)
			last_known = player.global_position
			lost = 0.0
	if not seeing:
		lost += delta
		if mind != Mind.ALERTE:
			detect = max(0.0, detect - delta * 0.14)
	if detect >= 1.0:
		_set_mind(Mind.ALERTE)
	elif detect > 0.28 and mind == Mind.CALME:
		_set_mind(Mind.MEFIANT)
	elif detect > 0.72 and mind == Mind.MEFIANT and not seeing:
		_set_mind(Mind.ENQUETE)


func _in_cone(point: Vector3, half: float) -> bool:
	var to = point - global_position
	to.y = 0.0
	if to.length() < 0.05:
		return true
	return flat_forward().angle_to(to.normalized()) <= half


func _los(point: Vector3) -> bool:
	var space = get_world_3d().direct_space_state
	var from = global_position + Vector3(0, 1.55, 0)
	var q = PhysicsRayQueryParameters3D.create(from, point)
	q.collision_mask = 1
	q.exclude = [self]
	var hit = space.intersect_ray(q)
	if hit.is_empty():
		return true
	return hit.position.distance_to(point) < 0.45


func _scan_bodies() -> void:
	if civilian or training_dummy or down:
		return
	for b in get_tree().get_nodes_in_group("bodies"):
		if b == self or b.hidden_hard or b.carried:
			continue
		var dist = global_position.distance_to(b.global_position)
		if b.shadow_hidden and dist > 2.2:
			continue
		if dist > 12.0:
			continue
		if not _in_cone(b.global_position, deg_to_rad(55.0)):
			continue
		if not _los(b.global_position + Vector3(0, 0.3, 0)):
			continue
		b.mark_spotted()
		last_known = b.global_position
		bark("body")
		_set_mind(Mind.ALERTE if b.dead else Mind.ENQUETE)
		return


func _mind(delta: float) -> void:
	match mind:
		Mind.CALME:
			if civilian:
				_idle_turn(delta)
				if bark_cd <= 0.0 and randf() < delta * 0.05:
					bark("docker")
			elif stationary:
				_sweep(delta)
			else:
				_patrol(delta)
			if bark_cd <= 0.0 and not civilian and randf() < delta * 0.03:
				bark("calme")
		Mind.MEFIANT:
			_face_point(last_known, delta)
			_halt(delta)
			search_time += delta
			if detect <= 0.05 and search_time > 2.6:
				_set_mind(Mind.CALME)
		Mind.ENQUETE:
			if Vector2(global_position.x - last_known.x, global_position.z - last_known.z).length() > 1.15:
				_steer_to(last_known, 2.15, delta)
			else:
				search_time += delta
				_sweep(delta)
				if search_time > 5.5:
					_set_mind(Mind.FOUILLE)
		Mind.ALERTE:
			_combat(delta)
			if lost > 7.5:
				_set_mind(Mind.FOUILLE)
		Mind.FOUILLE:
			_fouille(delta)


func _combat(delta: float) -> void:
	if civilian:
		var player = get_tree().get_first_node_in_group("player")
		var away = Vector3.FORWARD
		if player:
			away = global_position - player.global_position
			away.y = 0
		if away.length() < 0.1:
			away = Vector3.RIGHT
		_steer_to(global_position + away.normalized() * 4.0, 3.1, delta)
		return
	var player = get_tree().get_first_node_in_group("player")
	var dest = last_known
	var dist = 99.0
	if player and player.alive and lost < 1.2:
		dest = player.global_position
		dist = global_position.distance_to(player.global_position)
	else:
		dist = global_position.distance_to(last_known)
	if dist > 1.6:
		_steer_to(dest, 3.3, delta)
	else:
		_halt(delta)
		_face_point(dest, delta)
	if player == null or not player.alive:
		return
	shoot_cd -= delta
	melee_cd -= delta
	var d = global_position.distance_to(player.global_position)
	if d < 2.15 and melee_cd <= 0.0 and _los(player.global_position + Vector3(0, 1.0, 0)):
		melee_cd = 1.45
		player.receive_hit(14.0, global_position)
		AudioFX.play("melee", -8.0)
	elif d < 16.0 and shoot_cd <= 0.0 and _los(player.global_position + Vector3(0, 1.0, 0)) and lost < 0.8:
		shoot_cd = 1.35
		_shoot(player)


func _shoot(player) -> void:
	var from = global_position + Vector3(0, 1.45, 0)
	var to: Vector3 = player.global_position + Vector3(0, 1.1, 0)
	to += Vector3(randf_range(-0.35, 0.35), randf_range(-0.2, 0.25), randf_range(-0.35, 0.35))
	var space = get_world_3d().direct_space_state
	var q = PhysicsRayQueryParameters3D.create(from, to)
	q.collision_mask = 1 | 2
	q.exclude = [self]
	var hit = space.intersect_ray(q)
	AudioFX.play("shot", -6.0)
	Game.emit_noise(global_position, 18.0 * Game.hear_scale(), 1.0)
	if hit.is_empty():
		return
	if hit.collider == player or (hit.collider.is_in_group("player") if hit.collider else false):
		player.receive_hit(16.0, global_position)


func _fouille(delta: float) -> void:
	if search_points.is_empty():
		_pick_search()
	if search_points.is_empty():
		_set_mind(Mind.CALME)
		return
	var target: Vector3 = search_points[search_i]
	if Vector2(global_position.x - target.x, global_position.z - target.z).length() < 1.0:
		search_i += 1
		if search_i >= search_points.size():
			_set_mind(Mind.CALME)
			return
	else:
		_steer_to(target, 1.9, delta)


func _pick_search() -> void:
	search_points.clear()
	search_i = 0
	for i in 3:
		var ang = randf() * TAU
		search_points.append(last_known + Vector3(cos(ang), 0, sin(ang)) * randf_range(2.0, 5.0))


func _set_mind(next: Mind) -> void:
	if mind == next:
		return
	var prev = mind
	mind = next
	search_time = 0.0
	if next == Mind.ALERTE and not counted_alert and not training_dummy:
		counted_alert = true
		if not civilian or true:
			Game.add_detection()
		_radio()
		bark("alerte")
		Glyphs.rumble(0.2, 0.45, 0.2)
	elif next == Mind.MEFIANT and prev == Mind.CALME:
		bark("mefiant")
	elif next == Mind.ENQUETE:
		bark("enquete")
	elif next == Mind.FOUILLE:
		bark("fouille")
		_pick_search()
	elif next == Mind.CALME:
		counted_alert = false
		detect = 0.0


func _radio() -> void:
	if civilian:
		Subtitles.line(callsign, "Hé ! Il y a quelqu'un qui ne devrait pas être là !")
		return
	Subtitles.line(callsign, "Ici %s. Contact sur le quai, je demande un renfort." % callsign)
	for g in get_tree().get_nodes_in_group("guards"):
		if g == self or g.down or g.civilian:
			continue
		if global_position.distance_to(g.global_position) < 28.0:
			g.receive_radio(last_known)


func receive_radio(pos: Vector3) -> void:
	if down or training_dummy or mind == Mind.ALERTE:
		return
	last_known = pos
	_set_mind(Mind.ENQUETE)


func bark(kind: String) -> void:
	if bark_cd > 0.0 and kind != "alerte" and kind != "body":
		return
	if Game.bark_lock > 0.0 and kind != "alerte":
		return
	var pool: Array = BARKS.get(kind, ["..."])
	var text: String = pool[randi() % pool.size()]
	Subtitles.line(callsign, text)
	bark_cd = 3.2
	Game.bark_lock = 1.6


func _on_noise(origin: Vector3, radius: float, loudness: float) -> void:
	if down or grabbed or carried or training_dummy:
		return
	var d = global_position.distance_to(origin)
	if d > radius:
		return
	last_known = origin
	if civilian:
		if loudness > 0.6 and d < radius * 0.75:
			_set_mind(Mind.ALERTE)
		return
	if mind == Mind.ALERTE:
		if d < 8.0:
			last_known = origin
		return
	if d < 4.0 and loudness > 0.65:
		_set_mind(Mind.ALERTE)
	elif loudness > 0.45 or d < radius * 0.55:
		_set_mind(Mind.ENQUETE)
	elif mind == Mind.CALME:
		_set_mind(Mind.MEFIANT)


func take_damage(amount: float, _head: bool, from: Vector3) -> void:
	if down:
		return
	health -= amount
	last_known = from
	if civilian and health > 0.0:
		_set_mind(Mind.ALERTE)
	elif not civilian:
		_set_mind(Mind.ALERTE)
	if health <= 0.0:
		neutralize(true)


func take_melee(from) -> void:
	if down:
		return
	if stun > 0.0:
		Subtitles.line(callsign, "—")
		neutralize(false)
		return
	melee_hits += 1
	stun = 0.4
	last_known = from.global_position
	if not civilian:
		_set_mind(Mind.ALERTE)
	if melee_hits >= 3:
		neutralize(false)


func neutralize(lethal: bool) -> void:
	if down:
		return
	down = true
	dead = lethal
	grabbed = false
	if grabber and grabber.grab_target == self:
		grabber.grab_target = null
	grabber = null
	if lethal:
		Game.add_kill()
	else:
		Game.add_ko()
	add_to_group("bodies")
	shape.height = 0.55
	shape.radius = 0.28
	col.position.y = 0.2
	collision_mask = 1
	if human:
		human.drive(0.016, "slump", 0.0)
	mind = Mind.CALME
	detect = 0.0


func interrogate() -> void:
	if knows_code:
		Game.known_code = true
		Subtitles.line(callsign, "D'accord, d'accord ! Le code du bureau est 7, 4, 2, 1. Halvard l'a changé ce soir.")
	else:
		Subtitles.line(callsign, "Je ne sais rien. Je fais la ronde, c'est tout.")


func release_grab() -> void:
	grabbed = false
	grabber = null
	if not down:
		last_known = global_position
		_set_mind(Mind.ALERTE)


func take_outfit() -> bool:
	if not has_outfit or not down:
		return false
	has_outfit = false
	return true


func mark_spotted() -> void:
	if spotted or hidden_hard or carried:
		return
	spotted = true
	Game.add_body()


func _patrol(delta: float) -> void:
	if points.is_empty():
		_halt(delta)
		return
	var target: Vector3 = points[wp]
	if Vector2(global_position.x - target.x, global_position.z - target.z).length() < 0.7:
		wp = (wp + 1) % points.size()
		wait = 0.35
		return
	if wait > 0.0:
		wait -= delta
		_halt(delta)
		return
	_steer_to(target, 1.5, delta)


func _steer_to(target: Vector3, speed: float, delta: float) -> void:
	var to = target - global_position
	to.y = 0.0
	if to.length() < 0.12:
		_halt(delta)
		return
	var dir = _avoid(to.normalized())
	_face_dir(dir, delta)
	var hv = Vector3(velocity.x, 0, velocity.z)
	hv = hv.move_toward(dir * speed, 10.0 * delta)
	velocity.x = hv.x
	velocity.z = hv.z
	if is_on_floor():
		velocity.y = -2.0
	else:
		velocity.y -= 30.0 * delta
	move_and_slide()
	var real = Vector2(velocity.x, velocity.z).length()
	if speed > 0.4 and real < 0.06:
		stuck += delta
		if stuck > 1.7:
			stuck = 0.0
			if not points.is_empty():
				wp = (wp + 1) % points.size()
	else:
		stuck = max(0.0, stuck - delta)


func _avoid(dir: Vector3) -> Vector3:
	var space = get_world_3d().direct_space_state
	var from = global_position + Vector3(0, 0.8, 0)
	var q = PhysicsRayQueryParameters3D.create(from, from + dir * 1.25)
	q.collision_mask = 1
	q.exclude = [self]
	if space.intersect_ray(q).is_empty():
		return dir
	var side = dir.cross(Vector3.UP)
	if side.length() < 0.01:
		return dir
	side = side.normalized()
	for s in [side, -side]:
		var q2 = PhysicsRayQueryParameters3D.create(from, from + s * 1.2)
		q2.collision_mask = 1
		q2.exclude = [self]
		if space.intersect_ray(q2).is_empty():
			return (dir * 0.4 + s).normalized()
	return side


func _halt(delta: float) -> void:
	velocity.x = move_toward(velocity.x, 0.0, 14.0 * delta)
	velocity.z = move_toward(velocity.z, 0.0, 14.0 * delta)
	if is_on_floor():
		velocity.y = -2.0
	else:
		velocity.y -= 30.0 * delta
	move_and_slide()


func _face_dir(dir: Vector3, delta: float) -> void:
	if dir.length() < 0.01:
		return
	var target = Basis.looking_at(dir.normalized(), Vector3.UP).get_euler().y
	rotation.y = lerp_angle(rotation.y, target, 1.0 - exp(-8.0 * delta))


func _face_point(point: Vector3, delta: float) -> void:
	var to = point - global_position
	to.y = 0
	_face_dir(to, delta)


func _sweep(delta: float) -> void:
	sweep_t += delta * 0.55
	rotation.y = sweep_base + sin(sweep_t) * sweep_amp
	_halt(delta)


func _idle_turn(delta: float) -> void:
	sweep_t += delta * 0.35
	rotation.y = sweep_base + sin(sweep_t) * 0.5
	_halt(delta)


func snapshot() -> Dictionary:
	return {
		"id": guard_id,
		"pos": Game.v3(global_position),
		"yaw": rotation.y,
		"down": down,
		"dead": dead,
		"hidden_hard": hidden_hard,
		"shadow_hidden": shadow_hidden,
		"has_outfit": has_outfit,
		"health": health,
	}


func apply_state(data: Dictionary) -> void:
	global_position = Game.to_v3(data.get("pos", Game.v3(global_position)))
	rotation.y = float(data.get("yaw", rotation.y))
	has_outfit = bool(data.get("has_outfit", has_outfit))
	health = float(data.get("health", health))
	if bool(data.get("down", false)):
		if not down:
			# Restaure sans recompter les statistiques.
			down = true
			dead = bool(data.get("dead", false))
			add_to_group("bodies")
			shape.height = 0.55
			col.position.y = 0.2
			if human:
				human.drive(0.016, "slump", 0.0)
		hidden_hard = bool(data.get("hidden_hard", false))
		shadow_hidden = bool(data.get("shadow_hidden", false))
		if human:
			human.visible = not hidden_hard
	else:
		hidden_hard = false
		shadow_hidden = false
