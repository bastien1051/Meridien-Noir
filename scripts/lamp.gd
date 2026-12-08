class_name Lamp
extends StaticBody3D
## Projecteur au sodium. Un tir le brise.

var lamp_id = ""
var is_lit = true
var wants_shadow = false
var lux = 0.92
var light_range = 15.0
var is_spot = true
var spot_degrees = 46.0
var _spot: SpotLight3D
var _omni: OmniLight3D
var _bulb_mat: StandardMaterial3D
var _base_spot = 7.5
var _base_omni = 0.55

func _ready() -> void:
	add_to_group("lamps")
	collision_layer = 1
	collision_mask = 0


func build(id: String, shadow: bool, energy = 7.5, pole_h = 4.6) -> void:
	lamp_id = id
	wants_shadow = shadow
	_base_spot = energy
	var pole = MeshInstance3D.new()
	var cyl = CylinderMesh.new()
	cyl.top_radius = 0.07
	cyl.bottom_radius = 0.09
	cyl.height = pole_h
	pole.mesh = cyl
	pole.material_override = Stage.flat(Color(0.08, 0.08, 0.09), 0.55, 0.35)
	pole.position = Vector3(0, pole_h * 0.5, 0)
	pole.gi_mode = GeometryInstance3D.GI_MODE_STATIC
	add_child(pole)
	var head = MeshInstance3D.new()
	var box = BoxMesh.new()
	box.size = Vector3(0.55, 0.16, 0.28)
	head.mesh = box
	head.material_override = Stage.flat(Color(0.05, 0.05, 0.06), 0.4, 0.6)
	head.position = Vector3(0, pole_h + 0.05, 0.05)
	add_child(head)
	var bulb = MeshInstance3D.new()
	var sphere = SphereMesh.new()
	sphere.radius = 0.11
	sphere.height = 0.22
	bulb.mesh = sphere
	_bulb_mat = StandardMaterial3D.new()
	_bulb_mat.albedo_color = Color(1.0, 0.72, 0.35)
	_bulb_mat.emission_enabled = true
	_bulb_mat.emission = Color(1.0, 0.55, 0.18)
	_bulb_mat.emission_energy_multiplier = 6.0
	_bulb_mat.roughness = 0.25
	bulb.material_override = _bulb_mat
	bulb.position = Vector3(0, pole_h - 0.02, 0.16)
	add_child(bulb)
	_spot = SpotLight3D.new()
	_spot.light_color = Color(1.0, 0.58, 0.24)
	_spot.light_energy = energy
	_spot.spot_range = light_range
	_spot.spot_angle = spot_degrees
	_spot.spot_attenuation = 1.15
	_spot.shadow_enabled = shadow
	_spot.shadow_bias = 0.06
	_spot.position = bulb.position
	_spot.rotation_degrees = Vector3(-78, 0, 0)
	add_child(_spot)
	_omni = OmniLight3D.new()
	_omni.light_color = Color(1.0, 0.62, 0.3)
	_omni.light_energy = _base_omni
	_omni.omni_range = 5.5
	_omni.shadow_enabled = false
	_omni.position = bulb.position
	add_child(_omni)
	var col = CollisionShape3D.new()
	var shape = SphereShape3D.new()
	shape.radius = 0.28
	col.shape = shape
	col.position = bulb.position
	add_child(col)
	var pole_col = CollisionShape3D.new()
	var pshape = CylinderShape3D.new()
	pshape.radius = 0.12
	pshape.height = pole_h
	pole_col.shape = pshape
	pole_col.position = Vector3(0, pole_h * 0.5, 0)
	add_child(pole_col)


func light_pos() -> Vector3:
	if _spot:
		return _spot.global_position
	return global_position + Vector3(0, 4.4, 0)


func spot_dir() -> Vector3:
	if _spot:
		return -_spot.global_transform.basis.z
	return Vector3.DOWN


func on_shot(_pos: Vector3 = Vector3.ZERO, _normal: Vector3 = Vector3.UP) -> void:
	if not is_lit:
		return
	set_lit(false)
	AudioFX.play("glass", -2.0)
	Game.emit_noise(global_position, 11.0 * Game.hear_scale(), 0.7)
	Glyphs.rumble(0.05, 0.12, 0.05)


func set_lit(on: bool) -> void:
	is_lit = on
	if _spot:
		_spot.visible = on
		if not on:
			_spot.shadow_enabled = false
	if _omni:
		_omni.visible = on
	if _bulb_mat:
		_bulb_mat.emission_enabled = on
		_bulb_mat.albedo_color = Color(1.0, 0.72, 0.35) if on else Color(0.1, 0.09, 0.08)


func set_shadows(on: bool) -> void:
	if _spot and is_lit:
		_spot.shadow_enabled = on


func set_thermal_dim(on: bool) -> void:
	if _spot == null:
		return
	if not is_lit:
		return
	_spot.light_energy = _base_spot * (0.35 if on else 1.0)
	_omni.light_energy = _base_omni * (0.25 if on else 1.0)
	_bulb_mat.emission_energy_multiplier = 8.0 if on else 6.0
