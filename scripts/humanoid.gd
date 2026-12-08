class_name Humanoid
extends Node3D
## Silhouette articulée. Pas une copie d'un personnage existant.

var kind = "mathis"
var pelvis: Node3D
var head: Node3D
var arm_l: Node3D
var arm_r: Node3D
var elbow_l: Node3D
var elbow_r: Node3D
var leg_l: Node3D
var leg_r: Node3D
var knee_l: Node3D
var knee_r: Node3D
var phase = 0.0
var strike = 0.0
var helmet: MeshInstance3D
var vest: MeshInstance3D
var goggles: MeshInstance3D
var pistol: MeshInstance3D
var _skin: StandardMaterial3D
var _cloth: StandardMaterial3D
var _cloth2: StandardMaterial3D
var _dark: StandardMaterial3D
var _hair: StandardMaterial3D
var _vest_mat: StandardMaterial3D
var _base_cloth: Color
var _thermal = false

func _ready() -> void:
	add_to_group("humanoids")
	_skin = _mat(Color(0.58, 0.42, 0.34), 0.58)
	_base_cloth = _palette()
	_cloth = _mat(_base_cloth, 0.72)
	_cloth2 = _mat(_base_cloth.darkened(0.18), 0.68)
	_dark = _mat(Color(0.035, 0.035, 0.04), 0.5, 0.15)
	_hair = _mat(Color(0.06, 0.045, 0.04), 0.45)
	_vest_mat = _mat(Color(0.92, 0.38, 0.06), 0.55)
	_assemble()


func _palette() -> Color:
	match kind:
		"guard": return Color(0.16, 0.17, 0.18)
		"enforcer": return Color(0.22, 0.23, 0.25)
		"docker": return Color(0.14, 0.2, 0.3)
		"hostage": return Color(0.72, 0.7, 0.66)
		"dummy": return Color(0.2, 0.16, 0.12)
		_: return Color(0.07, 0.075, 0.09)


func _mat(c: Color, r: float, metal = 0.0) -> StandardMaterial3D:
	var m = StandardMaterial3D.new()
	m.albedo_color = c
	m.roughness = r
	m.metallic = metal
	return m


func _assemble() -> void:
	pelvis = Node3D.new()
	pelvis.position = Vector3(0, 0.9, 0)
	add_child(pelvis)
	_capsule(pelvis, 0.13, 0.28, _cloth2, Vector3(0, 0.06, 0))
	_box(pelvis, Vector3(0.4, 0.32, 0.22), _cloth, Vector3(0, 0.32, 0))
	_box(pelvis, Vector3(0.46, 0.08, 0.24), _cloth2, Vector3(0, 0.46, 0))
	head = Node3D.new()
	head.position = Vector3(0, 0.52, 0)
	pelvis.add_child(head)
	_capsule(head, 0.105, 0.24, _skin, Vector3(0, 0.12, 0))
	_sphere(head, 0.112, _hair, Vector3(0, 0.2, 0.01), 0.14)
	# nez discret, côté regard (-Z)
	_box(head, Vector3(0.03, 0.025, 0.04), _skin, Vector3(0, 0.1, -0.1))
	goggles = _box(head, Vector3(0.16, 0.045, 0.04), _emissive(Color(0.15, 0.9, 0.4), 2.0), Vector3(0, 0.12, -0.1))
	goggles.visible = false
	var arm_len = 0.3
	arm_l = _pivot(pelvis, Vector3(-0.24, 0.42, 0))
	elbow_l = _hang(arm_l, arm_len, 0.05, _cloth, 0.26, _skin)
	arm_r = _pivot(pelvis, Vector3(0.24, 0.42, 0))
	elbow_r = _hang(arm_r, arm_len, 0.05, _cloth, 0.26, _skin)
	leg_l = _pivot(pelvis, Vector3(-0.09, -0.02, 0))
	knee_l = _hang(leg_l, 0.4, 0.07, _cloth2, 0.4, _dark)
	leg_r = _pivot(pelvis, Vector3(0.09, -0.02, 0))
	knee_r = _hang(leg_r, 0.4, 0.07, _cloth2, 0.4, _dark)
	pistol = _box(elbow_r, Vector3(0.04, 0.08, 0.16), _dark, Vector3(0, -0.28, -0.06))
	pistol.visible = false
	vest = _box(pelvis, Vector3(0.42, 0.34, 0.16), _vest_mat, Vector3(0, 0.3, -0.06))
	vest.visible = kind == "docker"
	helmet = _sphere(head, 0.13, _mat(Color(0.85, 0.68, 0.12), 0.4), Vector3(0, 0.16, 0), 0.16)
	helmet.visible = kind == "docker"
	if kind == "guard" or kind == "enforcer" or kind == "dummy":
		var beanie = _sphere(head, 0.12, _dark, Vector3(0, 0.18, 0), 0.12)
		beanie.scale = Vector3(1.05, 0.7, 1.05)
	if kind == "enforcer":
		_box(arm_l, Vector3(0.08, 0.06, 0.08), _mat(Color(0.9, 0.82, 0.62), 0.45), Vector3(0, -0.18, 0))
	if kind == "hostage":
		_box(pelvis, Vector3(0.04, 0.16, 0.02), _mat(Color(0.45, 0.08, 0.1), 0.4), Vector3(0, 0.28, -0.12))


func _emissive(c: Color, energy: float) -> StandardMaterial3D:
	var m = _mat(c, 0.3)
	m.emission_enabled = true
	m.emission = c
	m.emission_energy_multiplier = energy
	return m


func _pivot(parent: Node, pos: Vector3) -> Node3D:
	var n = Node3D.new()
	n.position = pos
	parent.add_child(n)
	return n


func _hang(pivot: Node3D, length: float, radius: float, upper_mat: Material, lower_len: float, lower_mat: Material) -> Node3D:
	_capsule(pivot, radius, length, upper_mat, Vector3(0, -length * 0.5, 0))
	var lower = Node3D.new()
	lower.position = Vector3(0, -length, 0)
	pivot.add_child(lower)
	_capsule(lower, radius * 0.86, lower_len, lower_mat, Vector3(0, -lower_len * 0.5, 0))
	return lower


func _capsule(parent: Node, radius: float, height: float, mat: Material, pos: Vector3) -> MeshInstance3D:
	var mi = MeshInstance3D.new()
	var mesh = CapsuleMesh.new()
	mesh.radius = radius
	mesh.height = max(height, radius * 2.05)
	mi.mesh = mesh
	mi.material_override = mat
	mi.position = pos
	mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_ON
	parent.add_child(mi)
	return mi


func _box(parent: Node, size: Vector3, mat: Material, pos: Vector3) -> MeshInstance3D:
	var mi = MeshInstance3D.new()
	var mesh = BoxMesh.new()
	mesh.size = size
	mi.mesh = mesh
	mi.material_override = mat
	mi.position = pos
	mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_ON
	parent.add_child(mi)
	return mi


func _sphere(parent: Node, radius: float, mat: Material, pos: Vector3, height: float) -> MeshInstance3D:
	var mi = MeshInstance3D.new()
	var mesh = SphereMesh.new()
	mesh.radius = radius
	mesh.height = height
	mi.mesh = mesh
	mi.material_override = mat
	mi.position = pos
	parent.add_child(mi)
	return mi


func set_disguise(on: bool) -> void:
	vest.visible = on or kind == "docker"
	helmet.visible = on or kind == "docker"
	if kind == "mathis":
		_cloth.albedo_color = Color(0.16, 0.22, 0.32) if on else _base_cloth


func set_nv_goggles(on: bool) -> void:
	if goggles:
		goggles.visible = on


func set_weapon(on: bool) -> void:
	if pistol:
		pistol.visible = on


func set_thermal(on: bool) -> void:
	_thermal = on
	_skin.emission_enabled = on
	_skin.emission = Color(1.0, 0.62, 0.22)
	_skin.emission_energy_multiplier = 3.2 if on else 0.0
	_cloth.emission_enabled = on
	_cloth.emission = Color(0.85, 0.28, 0.08)
	_cloth.emission_energy_multiplier = 1.4 if on else 0.0
	_cloth2.emission_enabled = on
	_cloth2.emission = Color(0.7, 0.22, 0.06)
	_cloth2.emission_energy_multiplier = 1.0 if on else 0.0


func drive(delta: float, pose: String, speed: float) -> void:
	if strike > 0.0:
		strike = max(0.0, strike - delta * 2.4)
	if pose == "slump":
		position = Vector3(0, 0.22, 0.15)
		rotation.x = -1.45
		pelvis.rotation.x = 0.2
		return
	position = Vector3.ZERO
	rotation.x = 0.0
	var crouch = pose == "crouch" or pose == "cover"
	var sit = pose == "sit"
	var target_y = 0.58 if crouch else (0.5 if sit else 0.9)
	pelvis.position.y = lerpf(pelvis.position.y, target_y, 1.0 - exp(-10.0 * delta))
	pelvis.rotation.x = lerpf(pelvis.rotation.x, 0.4 if crouch else (0.15 if sit else 0.0), 0.2)
	if pose == "slump":
		return
	if sit:
		_set_leg(leg_l, knee_l, -1.35, 1.45)
		_set_leg(leg_r, knee_r, -1.35, 1.45)
		_set_arm(arm_l, elbow_l, 0.4, 0.8, 0.3)
		_set_arm(arm_r, elbow_r, 0.4, 0.8, -0.3)
		return
	if crouch and speed < 0.2:
		_set_leg(leg_l, knee_l, -1.2, 1.35)
		_set_leg(leg_r, knee_r, -1.2, 1.35)
	elif speed > 0.2:
		phase += delta * (8.0 if speed > 3.2 else 5.0)
		var s = sin(phase)
		_set_leg(leg_l, knee_l, s * 0.6, max(0.0, -s) * 0.9)
		_set_leg(leg_r, knee_r, -s * 0.6, max(0.0, s) * 0.9)
		if pose != "aim" and pose != "block" and strike <= 0.0:
			_set_arm(arm_l, elbow_l, -s * 0.5, 0.15, 0.0)
			_set_arm(arm_r, elbow_r, s * 0.5, 0.15, 0.0)
	else:
		phase += delta * 1.4
		var breathe = sin(phase) * 0.015
		pelvis.position.y += breathe
		_relax_limbs(delta)
	if pose == "aim":
		_set_arm(arm_r, elbow_r, -1.45, -0.25, -0.2)
		_set_arm(arm_l, elbow_l, -1.15, -0.4, 0.35)
	elif pose == "block":
		_set_arm(arm_l, elbow_l, -1.2, -0.5, 0.7)
		_set_arm(arm_r, elbow_r, -1.15, -0.4, -0.55)
	elif strike > 0.0:
		_set_arm(arm_r, elbow_r, -0.3 - strike, -0.2, -0.7)
	elif pose == "surrender":
		_set_arm(arm_l, elbow_l, -2.4, -0.4, 0.3)
		_set_arm(arm_r, elbow_r, -2.4, -0.4, -0.3)
	elif pose == "carrypose":
		pelvis.rotation.x = 0.8


func _set_leg(upper: Node3D, lower: Node3D, ux: float, lx: float) -> void:
	upper.rotation.x = ux
	lower.rotation.x = lx


func _set_arm(upper: Node3D, lower: Node3D, ux: float, lx: float, uz: float) -> void:
	upper.rotation.x = ux
	upper.rotation.z = uz
	lower.rotation.x = lx


func _relax_limbs(delta: float) -> void:
	for n in [arm_l, arm_r, leg_l, leg_r]:
		n.rotation.x = lerpf(n.rotation.x, 0.0, 8.0 * delta)
		n.rotation.z = lerpf(n.rotation.z, 0.0, 8.0 * delta)
	for n in [elbow_l, elbow_r, knee_l, knee_r]:
		n.rotation.x = lerpf(n.rotation.x, 0.08, 8.0 * delta)


func play_strike() -> void:
	strike = 1.0
