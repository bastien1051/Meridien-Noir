class_name Operative
extends CharacterBody3D
## Mathis Varenne — déplacement, couverture, escalade, tir, mêlée, déguisement.

signal died

var health = 100.0
var crouching = false
var sprinting = false
var sprint_latch = false
var in_cover = false
var cover_normal = Vector3.ZERO
var aiming = false
var blocking = false
var disguised = false
var carrying: Node = null
var grab_target: Node = null
var nv_on = false
var thermal_on = false
var mag = 12
var reserve = 24
var reloading = false
var reload_left = 0.0
var visibility = 0.04
var noise_level = 0.0
var suspicion = 0.0
var alive = true
var can_control = true
var vaulting = false
var yaw = 0.0
var pitch = 0.15
var weapon_linger = 0.0
var pebble_cd = 0.0
var melee_cd = 0.0
var melee_count = 0
var block_time = 0.0
var hurt_cd = 0.0
var regen_t = 0.0
var noise_tick = 0.0
var foot_tick = 0.0
var heart_tick = 0.0
var l1_held = false
var l1_time = 0.0
var l1_blocking = false
var use_debug_axis = false
var debug_axis = Vector2.ZERO
var force_sprint = false
var debug_visibility = -1.0
var watched = false

var human: Humanoid
var pivot: Node3D
var pitch_node: Node3D
var spring: SpringArm3D
var camera: Camera3D
var col: CollisionShape3D
var shape: CapsuleShape3D
var overlay_layer: CanvasLayer
var nv_rect: ColorRect
var th_rect: ColorRect

func _ready() -> void:
	add_to_group("player")
	process_priority = -2
	collision_layer = 2
	collision_mask = 1 | 2
	floor_snap_length = 0.25
	floor_max_angle = deg_to_rad(50.0)
	shape = CapsuleShape3D.new()
	shape.radius = 0.32
	shape.height = 1.75
	col = CollisionShape3D.new()
	col.shape = shape
	col.position = Vector3(0, 0.9, 0)
	add_child(col)
	human = Humanoid.new()
	human.kind = "mathis"
	add_child(human)
	_build_camera()
	_build_overlays()
	reserve = Game.starting_reserve()
	mag = 12


func _build_camera() -> void:
	pivot = Node3D.new()
	pivot.position = Vector3(0, 1.55, 0)
	add_child(pivot)
	pitch_node = Node3D.new()
	pivot.add_child(pitch_node)
	spring = SpringArm3D.new()
	spring.spring_length = 2.45
	spring.collision_mask = 1
	spring.margin = 0.12
	pitch_node.add_child(spring)
	camera = Camera3D.new()
	camera.current = true
	camera.fov = 68.0
	camera.near = 0.05
	camera.far = 280.0
	camera.position = Vector3(0.42, 0.08, 0.0)
	spring.add_child(camera)


func _build_overlays() -> void:
	overlay_layer = CanvasLayer.new()
	overlay_layer.layer = 8
	add_child(overlay_layer)
	nv_rect = _full_rect("res://shaders/night_vision.gdshader")
	th_rect = _full_rect("res://shaders/thermal.gdshader")
	overlay_layer.add_child(nv_rect)
	overlay_layer.add_child(th_rect)


func _full_rect(shader_path: String) -> ColorRect:
	var r = ColorRect.new()
	r.set_anchors_preset(Control.PRESET_FULL_RECT)
	r.mouse_filter = Control.MOUSE_FILTER_IGNORE
	r.visible = false
	var mat = ShaderMaterial.new()
	mat.shader = load(shader_path)
	r.material = mat
	return r


func flat_forward() -> Vector3:
	var f = -Basis(Vector3.UP, yaw).z
	f.y = 0.0
	return f.normalized() if f.length() > 0.001 else Vector3(0, 0, -1)


func _unhandled_input(event: InputEvent) -> void:
	if not alive or not can_control:
		return
	if event is InputEventMouseMotion and Input.mouse_mode == Input.MOUSE_MODE_CAPTURED:
		var motion = event as InputEventMouseMotion
		yaw -= motion.relative.x * Settings.mouse_sensitivity
		var ysign = -1.0 if Settings.invert_y else 1.0
		pitch += motion.relative.y * Settings.mouse_sensitivity * ysign
		pitch = clampf(pitch, deg_to_rad(-55.0), deg_to_rad(42.0))
	if event is InputEventJoypadButton and (event as InputEventJoypadButton).button_index == JOY_BUTTON_LEFT_SHOULDER:
		if event.pressed:
			l1_held = true
			l1_time = 0.0
			l1_blocking = false
		else:
			if l1_time < 0.22 and not l1_blocking:
				_toggle_cover()
			l1_held = false
			l1_blocking = false
	if event.is_action_pressed("sprint") and event is InputEventJoypadButton:
		sprint_latch = not sprint_latch
	if event.is_action_pressed("crouch"):
		_toggle_crouch()
	if event.is_action_pressed("cover") and event is InputEventKey:
		_toggle_cover()
	if event.is_action_pressed("climb"):
		try_climb()
	if event.is_action_pressed("night_vision"):
		_toggle_nv()
	if event.is_action_pressed("thermal"):
		_toggle_thermal()
	if event.is_action_pressed("pebble"):
		throw_pebble()
	if event.is_action_pressed("reload"):
		try_reload()
	if event.is_action_pressed("melee"):
		melee()
	if event.is_action_pressed("fire"):
		try_fire()
	if event.is_action_pressed("takedown_kill"):
		_do_kill()
	if event.is_action_pressed("grab"):
		_do_grab_key()
	if event.is_action_pressed("interact") or event.is_action_pressed("takedown_ko"):
		_do_primary()


func _physics_process(delta: float) -> void:
	if vaulting:
		velocity = Vector3.ZERO
		return
	if not alive or not can_control:
		velocity.y -= 30.0 * delta
		move_and_slide()
		return
	_stick_look(delta)
	_apply_camera()
	if l1_held:
		l1_time += delta
		if l1_time >= 0.22:
			l1_blocking = true
	aiming = Input.is_action_pressed("aim")
	blocking = Input.is_action_pressed("block") or l1_blocking
	if blocking:
		block_time += delta
		aiming = false
	if aiming:
		weapon_linger = 0.45
	elif weapon_linger > 0.0:
		weapon_linger -= delta
	if pebble_cd > 0.0:
		pebble_cd -= delta
	if melee_cd > 0.0:
		melee_cd -= delta
	if hurt_cd > 0.0:
		hurt_cd -= delta
	if reloading:
		reload_left -= delta
		if reload_left <= 0.0:
			_finish_reload()
	_move(delta)
	_stick_cover()
	_sample_visibility()
	_resolve_suspicion(delta)
	_heartbeat(delta)
	_regen(delta)
	_animate()
	if carrying and is_instance_valid(carrying):
		var side = flat_forward().cross(Vector3.UP)
		carrying.global_position = global_position + Vector3(0, 1.05, 0) + side * 0.15
		carrying.rotation.y = yaw
	if grab_target and is_instance_valid(grab_target) and not grab_target.down:
		grab_target.global_position = global_position + flat_forward() * 0.85
		grab_target.rotation.y = yaw + PI


func _stick_look(delta: float) -> void:
	var lx = Input.get_joy_axis(0, JOY_AXIS_RIGHT_X)
	var ly = Input.get_joy_axis(0, JOY_AXIS_RIGHT_Y)
	if abs(lx) < 0.12:
		lx = 0.0
	if abs(ly) < 0.12:
		ly = 0.0
	if lx == 0.0 and ly == 0.0:
		return
	var sens = Settings.stick_sensitivity
	yaw -= lx * sens * delta
	var ysign = -1.0 if Settings.invert_y else 1.0
	pitch += ly * sens * delta * ysign
	pitch = clampf(pitch, deg_to_rad(-55.0), deg_to_rad(42.0))


func _apply_camera() -> void:
	pivot.rotation.y = yaw
	pitch_node.rotation.x = pitch
	var target_y = 1.05 if crouching else 1.55
	if in_cover:
		target_y = 1.15
	pivot.position.y = lerpf(pivot.position.y, target_y, 0.2)
	camera.fov = lerpf(camera.fov, 52.0 if aiming else 68.0, 0.18)


func _axis() -> Vector2:
	if use_debug_axis:
		return debug_axis
	return Input.get_vector("move_left", "move_right", "move_forward", "move_back")


func _move(delta: float) -> void:
	var axis = _axis()
	var wish = Vector3(axis.x, 0.0, axis.y)
	var dir = Basis(Vector3.UP, yaw) * wish
	if dir.length() > 1.0:
		dir = dir.normalized()
	var speed = 2.05
	var moving = dir.length() > 0.05
	sprinting = false
	if crouching:
		speed = 1.05
		sprint_latch = false
	elif (_sprint_held() or sprint_latch or force_sprint) and moving and not aiming and carrying == null and not blocking:
		speed = 4.35
		sprinting = true
	if carrying:
		speed *= 0.7
	if aiming or blocking:
		speed *= 0.62
	if in_cover:
		speed = min(speed, 1.35)
		dir = dir.slide(cover_normal)
	if not moving:
		sprint_latch = false
	var hv = Vector3(velocity.x, 0.0, velocity.z)
	hv = hv.move_toward(dir * speed, 16.0 * delta)
	velocity.x = hv.x
	velocity.z = hv.z
	if is_on_floor():
		velocity.y = -1.5
	else:
		velocity.y -= 32.0 * delta
	move_and_slide()
	_noise_from_speed(hv.length(), speed)
	if moving and not crouching:
		foot_tick -= delta
		if foot_tick <= 0.0:
			foot_tick = 0.42 if not sprinting else 0.28
			AudioFX.play("foot", -14.0 if not sprinting else -8.0)


func _sprint_held() -> bool:
	if use_debug_axis:
		return false
	for e in InputMap.action_get_events("sprint"):
		if e is InputEventKey and Input.is_physical_key_pressed((e as InputEventKey).physical_keycode):
			return true
	return false


func _noise_from_speed(spd: float, max_spd: float) -> void:
	if spd < 0.15:
		noise_level = move_toward(noise_level, 0.0, 0.05)
		return
	var radius = 3.0
	var loud = 0.26
	noise_level = 0.25
	if crouching:
		radius = 1.15
		loud = 0.1
		noise_level = 0.08
	elif sprinting:
		radius = 7.2
		loud = 0.72
		noise_level = 0.78
	if in_cover:
		radius *= 0.65
		noise_level *= 0.7
	noise_tick -= get_physics_process_delta_time()
	if noise_tick <= 0.0:
		noise_tick = 0.38
		Game.emit_noise(global_position, radius * Game.hear_scale(), loud)


func _toggle_crouch() -> void:
	if crouching:
		if _ceiling_blocked():
			return
		crouching = false
	else:
		crouching = true
		in_cover = false
	_fit_capsule()


func _fit_capsule() -> void:
	if crouching or in_cover:
		shape.height = 1.05
		col.position.y = 0.55
	else:
		shape.height = 1.75
		col.position.y = 0.9


func _ceiling_blocked() -> bool:
	var space = get_world_3d().direct_space_state
	var from = global_position + Vector3(0, 0.5, 0)
	var to = global_position + Vector3(0, 1.8, 0)
	var q = PhysicsRayQueryParameters3D.create(from, to)
	q.collision_mask = 1
	q.exclude = [self]
	return not space.intersect_ray(q).is_empty()


func _toggle_cover() -> void:
	if in_cover:
		in_cover = false
		return
	var hit = _nearest_wall(0.9)
	if hit.is_empty():
		return
	var n: Vector3 = hit.normal
	if abs(n.y) > 0.45:
		return
	cover_normal = Vector3(n.x, 0, n.z).normalized()
	in_cover = true
	crouching = true
	_fit_capsule()
	AudioFX.play("vault", -16.0)


func _nearest_wall(reach: float) -> Dictionary:
	var space = get_world_3d().direct_space_state
	var origin = global_position + Vector3(0, 1.0, 0)
	var best = {}
	var best_d = reach
	for i in 12:
		var ang = float(i) / 12.0 * TAU
		var dir = Vector3(cos(ang), 0, sin(ang))
		var q = PhysicsRayQueryParameters3D.create(origin, origin + dir * reach)
		q.collision_mask = 1
		q.exclude = [self]
		var hit = space.intersect_ray(q)
		if hit.is_empty():
			continue
		var d = origin.distance_to(hit.position)
		if d < best_d:
			best_d = d
			best = hit
	return best


func _stick_cover() -> void:
	if not in_cover:
		return
	var space = get_world_3d().direct_space_state
	var origin = global_position + Vector3(0, 1.0, 0)
	var q = PhysicsRayQueryParameters3D.create(origin, origin - cover_normal * 1.15)
	q.collision_mask = 1
	q.exclude = [self]
	if space.intersect_ray(q).is_empty():
		in_cover = false


func try_climb() -> bool:
	if vaulting or carrying != null:
		return false
	var space = get_world_3d().direct_space_state
	var fwd = flat_forward()
	var low_from = global_position + Vector3(0, 0.35, 0)
	var qlow = PhysicsRayQueryParameters3D.create(low_from, low_from + fwd * 0.85)
	qlow.collision_mask = 1
	qlow.exclude = [self]
	var low_hit = space.intersect_ray(qlow)
	if low_hit.is_empty():
		return false
	var high_from = global_position + Vector3(0, 1.7 if not crouching else 1.15, 0)
	var qhigh = PhysicsRayQueryParameters3D.create(high_from, high_from + fwd * 0.85)
	qhigh.collision_mask = 1
	qhigh.exclude = [self]
	if not space.intersect_ray(qhigh).is_empty():
		return false
	var top_from = low_hit.position + fwd * 0.35 + Vector3(0, 2.0, 0)
	var qtop = PhysicsRayQueryParameters3D.create(top_from, top_from + Vector3(0, -2.4, 0))
	qtop.collision_mask = 1
	qtop.exclude = [self]
	var top_hit = space.intersect_ray(qtop)
	if top_hit.is_empty():
		return false
	var height = top_hit.position.y - global_position.y
	if height < 0.28 or height > 1.65:
		return false
	var dest = Vector3(top_hit.position.x, top_hit.position.y + 0.05, top_hit.position.z) + fwd * 0.28
	vaulting = true
	can_control = false
	var tw = create_tween()
	tw.tween_property(self, "global_position", dest, 0.42)
	tw.tween_callback(func() -> void:
		vaulting = false
		can_control = true
		velocity = Vector3.ZERO
	)
	AudioFX.play("vault", -8.0)
	Game.emit_noise(global_position, 3.5, 0.35)
	return true


func _sample_visibility() -> void:
	if debug_visibility >= 0.0:
		visibility = debug_visibility
		return
	var lum = 0.04
	var space = get_world_3d().direct_space_state
	var pos = global_position + Vector3(0, 1.0, 0)
	for lamp in get_tree().get_nodes_in_group("lamps"):
		if not lamp.is_lit:
			continue
		var lp: Vector3 = lamp.light_pos()
		var dist = lp.distance_to(pos)
		var rng: float = lamp.light_range
		if dist > rng:
			continue
		var dir = (pos - lp).normalized()
		if lamp.is_spot and lamp.spot_dir().dot(dir) < cos(deg_to_rad(lamp.spot_degrees)):
			continue
		var q = PhysicsRayQueryParameters3D.create(lp, pos)
		q.collision_mask = 1
		q.exclude = [self, lamp]
		var hit = space.intersect_ray(q)
		if not hit.is_empty() and hit.position.distance_to(pos) > 0.45:
			continue
		var att = pow(1.0 - dist / rng, 1.35)
		lum += att * lamp.lux
	if crouching:
		lum *= 0.42
	elif sprinting:
		lum *= 1.12
	if in_cover:
		lum *= 0.55
	visibility = clampf(lum, 0.0, 1.0)


func note_watch(dist: float, delta: float = -1.0) -> void:
	watched = true
	var bump = 0.0
	if sprinting:
		bump += 0.45
	if aiming or weapon_linger > 0.0:
		bump += 0.7
	if carrying:
		bump += 0.5
	if crouching:
		bump += 0.22
	if dist < 2.15:
		bump += 0.28
	elif dist < 4.5:
		bump += 0.1
	var dt = delta if delta > 0.0 else get_physics_process_delta_time()
	if bump > 0.0:
		suspicion = min(1.0, suspicion + bump * dt * Game.detect_rate())
	else:
		suspicion = max(0.0, suspicion - dt * 0.08)


func _resolve_suspicion(delta: float) -> void:
	if not disguised:
		suspicion = 0.0
		watched = false
		return
	if not watched:
		suspicion = max(0.0, suspicion - delta * 0.16)
	watched = false


func _heartbeat(delta: float) -> void:
	var worst = 0.0
	for g in get_tree().get_nodes_in_group("guards"):
		if g.down:
			continue
		worst = max(worst, float(g.detect))
	if worst < 0.28:
		return
	heart_tick -= delta
	if heart_tick <= 0.0:
		heart_tick = lerpf(0.95, 0.38, worst)
		Glyphs.rumble(0.02 + worst * 0.08, 0.04 + worst * 0.2, 0.08)


func _regen(delta: float) -> void:
	var danger = false
	for g in get_tree().get_nodes_in_group("guards"):
		if g.has_method("is_alert") and g.is_alert():
			danger = true
			break
	if danger or health >= 100.0:
		regen_t = 0.0
		return
	regen_t += delta
	if regen_t > 7.0:
		health = min(100.0, health + 8.0 * delta)


func try_fire() -> void:
	if not alive or reloading:
		return
	if mag <= 0:
		try_reload()
		return
	mag -= 1
	weapon_linger = 0.6
	var from = camera.global_position
	var dir = -camera.global_transform.basis.z
	if not aiming:
		dir = (dir + camera.global_transform.basis.x * randf_range(-0.045, 0.045) + camera.global_transform.basis.y * randf_range(-0.04, 0.04)).normalized()
	_ray_shot(from, from + dir * 70.0)
	AudioFX.play("shot", -4.0)
	Glyphs.rumble(0.12, 0.32, 0.07)
	Game.emit_noise(global_position, 8.0 * Game.hear_scale(), 0.55)
	human.play_strike()


func _ray_shot(from: Vector3, to: Vector3) -> void:
	var space = get_world_3d().direct_space_state
	var q = PhysicsRayQueryParameters3D.create(from, to)
	q.collision_mask = 1 | 2
	q.exclude = [self]
	var hit = space.intersect_ray(q)
	if hit.is_empty():
		return
	var n = hit.collider
	var pos: Vector3 = hit.position
	if n.has_method("on_shot"):
		n.on_shot(pos, hit.normal)
	elif n.is_in_group("guards") and n.has_method("take_damage"):
		var head = pos.y > n.global_position.y + 1.42
		n.take_damage(46.0 if head else 22.0, head, global_position)


func try_reload() -> void:
	if reloading or mag >= 12 or reserve <= 0:
		return
	reloading = true
	reload_left = 1.25


func _finish_reload() -> void:
	reloading = false
	var need = 12 - mag
	var take = mini(need, reserve)
	mag += take
	reserve -= take


func melee() -> void:
	if melee_cd > 0.0 or not alive:
		return
	melee_cd = 0.48
	melee_count += 1
	human.play_strike()
	AudioFX.play("melee", -6.0)
	Game.emit_noise(global_position, 3.2, 0.32)
	var fwd = flat_forward()
	for g in get_tree().get_nodes_in_group("guards"):
		if g.down:
			continue
		var to = g.global_position - global_position
		to.y = 0.0
		if to.length() > 2.05:
			continue
		if to.length() > 0.01 and fwd.dot(to.normalized()) < 0.25:
			continue
		g.take_melee(self)
	for p in get_tree().get_nodes_in_group("pell"):
		var to2 = p.global_position - global_position
		to2.y = 0.0
		if to2.length() < 2.0:
			if p.has_method("hit"):
				p.hit()


func throw_pebble() -> void:
	if pebble_cd > 0.0:
		return
	pebble_cd = 2.6
	var from = camera.global_position
	var dir = -camera.global_transform.basis.z
	var space = get_world_3d().direct_space_state
	var q = PhysicsRayQueryParameters3D.create(from, from + dir * 12.0)
	q.collision_mask = 1
	q.exclude = [self]
	var hit = space.intersect_ray(q)
	var pos: Vector3 = hit.position if not hit.is_empty() else from + dir * 8.0
	pos.y = max(pos.y, 0.2)
	Game.emit_noise(pos, 8.5 * Game.hear_scale(), 0.8)
	AudioFX.play("pebble", -6.0)


func _do_primary() -> void:
	if grab_target and is_instance_valid(grab_target):
		grab_target.interrogate()
		return
	var back = best_backstab()
	if back:
		_ko(back)
		return
	if carrying:
		_drop_carried()
		return
	var body = best_body()
	if body:
		_carry(body)
		return
	var it = nearest_interact()
	if it:
		var lvl = get_tree().get_first_node_in_group("level")
		if lvl and lvl.has_method("perform"):
			lvl.perform(it.kind, it)
		return


func _do_kill() -> void:
	if grab_target and is_instance_valid(grab_target) and not grab_target.down:
		_kill(grab_target)
		grab_target = null
		return
	var back = best_backstab()
	if back:
		_kill(back)


func _do_grab_key() -> void:
	if grab_target and is_instance_valid(grab_target):
		grab_target.release_grab()
		grab_target = null
		return
	var back = best_backstab()
	if back:
		grab_target = back
		back.grabbed = true
		back.grabber = self
		return
	var body = best_body()
	if body and body.has_outfit and not disguised:
		if body.take_outfit():
			disguised = true
			human.set_disguise(true)
			Subtitles.line("MATHIS", "Tenue de docker. Je marche, je ne cours pas.")
			AudioFX.play("ui", -10.0)
		return
	if disguised and nearest_interact() == null and best_body() == null:
		disguised = false
		human.set_disguise(false)
		Subtitles.line("", "Vous retirez la tenue.")


func best_backstab():
	var best = null
	var best_d = 1.55
	var fwd = flat_forward()
	for g in get_tree().get_nodes_in_group("guards"):
		if g.down or g.grabbed or g.carried:
			continue
		var to = g.global_position - global_position
		to.y = 0.0
		var d = to.length()
		if d > best_d or d < 0.05:
			continue
		if fwd.dot(to.normalized()) < 0.35:
			continue
		var behind = (global_position - g.global_position)
		behind.y = 0.0
		if g.flat_forward().dot(behind.normalized()) > -0.35:
			continue
		best = g
		best_d = d
	return best


func best_body():
	var best = null
	var best_d = 1.7
	for g in get_tree().get_nodes_in_group("bodies"):
		if g.carried or g == carrying:
			continue
		var d = global_position.distance_to(g.global_position)
		if d < best_d:
			best_d = d
			best = g
	return best


func nearest_interact():
	var best = null
	var best_d = 2.15
	var fwd = flat_forward()
	for n in get_tree().get_nodes_in_group("interact"):
		if not n.enabled:
			continue
		var to = n.global_position - global_position
		var d = Vector2(to.x, to.z).length()
		if d > best_d:
			continue
		var flat = Vector3(to.x, 0, to.z)
		if flat.length() > 0.2 and fwd.dot(flat.normalized()) < -0.15:
			continue
		best = n
		best_d = d
	return best


func _ko(g) -> void:
	g.neutralize(false)
	if grab_target == g:
		grab_target = null
	human.play_strike()
	AudioFX.play("ko", -4.0)
	Glyphs.rumble(0.2, 0.45, 0.12)
	Subtitles.line("", "Assommé.")


func _kill(g) -> void:
	g.neutralize(true)
	human.play_strike()
	AudioFX.play("ko", -2.0)
	Glyphs.rumble(0.25, 0.55, 0.14)
	Subtitles.line("", "Neutralisé.")


func _carry(g) -> void:
	carrying = g
	g.carried = true
	g.hidden_hard = false
	g.shadow_hidden = false
	g.collision_layer = 0
	g.collision_mask = 0
	if g.human:
		g.human.visible = true


func _drop_carried() -> void:
	if carrying == null:
		return
	var g = carrying
	carrying = null
	g.carried = false
	g.collision_layer = 2
	g.collision_mask = 1
	var hide = _hide_here()
	g.global_position = global_position + flat_forward() * 0.7
	g.global_position.y = 0.05
	if hide != null:
		var kind = str(hide.get_meta("kind", "shadow"))
		g.global_position = hide.global_position
		g.global_position.y = 0.05
		if kind == "container":
			g.hidden_hard = true
			g.shadow_hidden = false
			if g.human:
				g.human.visible = false
			Subtitles.line("", "Corps dissimulé dans le conteneur.")
		else:
			g.hidden_hard = false
			g.shadow_hidden = true
			Subtitles.line("", "Corps laissé dans l'ombre.")
	else:
		g.hidden_hard = false
		g.shadow_hidden = false


func _hide_here():
	var best = null
	var best_d = 1.6
	for h in get_tree().get_nodes_in_group("hides"):
		var d = global_position.distance_to(h.global_position)
		if d < best_d:
			best_d = d
			best = h
	return best


func _toggle_nv() -> void:
	nv_on = not nv_on
	if nv_on:
		thermal_on = false
	_sync_vision()


func _toggle_thermal() -> void:
	thermal_on = not thermal_on
	if thermal_on:
		nv_on = false
	_sync_vision()


func _sync_vision() -> void:
	nv_rect.visible = nv_on
	th_rect.visible = thermal_on
	human.set_nv_goggles(nv_on)
	var lvl = get_tree().get_first_node_in_group("level")
	if lvl and lvl.has_method("set_thermal_world"):
		lvl.set_thermal_world(thermal_on)


func receive_hit(amount: float, source: Vector3) -> void:
	if not alive or hurt_cd > 0.0:
		return
	if blocking:
		AudioFX.play("block", -4.0)
		Glyphs.rumble(0.15, 0.2, 0.08)
		for g in get_tree().get_nodes_in_group("guards"):
			if g.down:
				continue
			if global_position.distance_to(g.global_position) < 2.4:
				g.stun = max(g.stun, 1.15)
		return
	hurt_cd = 0.35
	health -= amount
	Glyphs.rumble(0.3, 0.7, 0.18)
	var push = global_position - source
	push.y = 0
	if push.length() > 0.01:
		velocity += push.normalized() * 2.5
	if health <= 0.0:
		_die()


func _die() -> void:
	if not alive:
		return
	alive = false
	can_control = false
	health = 0.0
	Subtitles.line("", "Vous êtes hors de combat.")
	var t = get_tree().create_timer(1.35, true)
	t.timeout.connect(func() -> void:
		Game.reload_requested.emit()
	)


func debug_look_at(world_point: Vector3) -> void:
	var eye = global_position + Vector3(0, 1.55, 0)
	var to = world_point - eye
	var flat = Vector3(to.x, 0.0, to.z)
	if flat.length() < 0.05:
		return
	yaw = Basis.looking_at(flat.normalized(), Vector3.UP).get_euler().y
	pitch = -atan2(to.y, flat.length())
	pitch = clampf(pitch, deg_to_rad(-55.0), deg_to_rad(42.0))
	_apply_camera()
	force_update_transform()
	if camera:
		camera.force_update_transform()


func apply_state(data: Dictionary) -> void:
	global_position = Game.to_v3(data.get("pos", [0, 0, 0]))
	yaw = float(data.get("yaw", 0.0))
	health = float(data.get("health", 100.0))
	mag = int(data.get("mag", 12))
	reserve = int(data.get("reserve", reserve))
	disguised = bool(data.get("disguised", false))
	crouching = bool(data.get("crouching", false))
	human.set_disguise(disguised)
	_fit_capsule()
	_apply_camera()
	alive = true
	can_control = true


func snapshot() -> Dictionary:
	return {
		"pos": Game.v3(global_position),
		"yaw": yaw,
		"health": health,
		"mag": mag,
		"reserve": reserve,
		"disguised": disguised,
		"crouching": crouching,
	}


func prompt_text() -> String:
	if not alive:
		return ""
	if grab_target and is_instance_valid(grab_target):
		return "%s Interroger    %s Assommer    %s Neutraliser    %s Relâcher" % [
			Glyphs.btn("interact"), Glyphs.btn("takedown_ko"), Glyphs.btn("takedown_kill"), Glyphs.btn("grab")]
	var back = best_backstab()
	if back:
		var who = "le docker" if back.civilian else "la sentinelle"
		return "%s Assommer %s    %s Neutraliser    %s Maîtriser" % [
			Glyphs.btn("takedown_ko"), who, Glyphs.btn("takedown_kill"), Glyphs.btn("grab")]
	if carrying:
		if _hide_here():
			return "%s Cacher le corps" % Glyphs.btn("interact")
		return "%s Déposer le corps" % Glyphs.btn("interact")
	var body = best_body()
	if body:
		if body.has_outfit and not disguised:
			return "%s Porter le corps    %s Enfiler la tenue" % [Glyphs.btn("interact"), Glyphs.btn("grab")]
		return "%s Porter le corps" % Glyphs.btn("interact")
	var it = nearest_interact()
	if it:
		return "%s %s" % [Glyphs.btn("interact"), it.prompt]
	if disguised:
		return "%s Retirer la tenue" % Glyphs.btn("grab")
	return ""


func _animate() -> void:
	var spd = Vector2(velocity.x, velocity.z).length()
	var pose = "idle"
	if not alive:
		pose = "slump"
	elif blocking:
		pose = "block"
	elif aiming or weapon_linger > 0.2:
		pose = "aim"
	elif in_cover or crouching:
		pose = "crouch"
	human.set_weapon(aiming or weapon_linger > 0.05)
	human.drive(get_physics_process_delta_time(), pose, spd)
	if spd > 0.2 and not aiming:
		var dir = Vector3(velocity.x, 0, velocity.z)
		if dir.length() > 0.1:
			var face = Basis.looking_at(dir.normalized(), Vector3.UP).get_euler().y
			human.rotation.y = lerp_angle(human.rotation.y, face, 0.25)
	else:
		human.rotation.y = lerp_angle(human.rotation.y, yaw, 0.3)
