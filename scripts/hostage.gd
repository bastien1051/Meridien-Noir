class_name Hostage
extends CharacterBody3D
## Inspecteur des douanes retenu dans les bureaux.

var freed = false
var human: Humanoid
var stuck = 0.0
var _shape: CapsuleShape3D

func _ready() -> void:
	add_to_group("hostage")
	collision_layer = 2
	collision_mask = 1
	floor_snap_length = 0.25
	_shape = CapsuleShape3D.new()
	_shape.radius = 0.3
	_shape.height = 1.65
	var col = CollisionShape3D.new()
	col.shape = _shape
	col.position = Vector3(0, 0.85, 0)
	add_child(col)
	human = Humanoid.new()
	human.kind = "hostage"
	add_child(human)


func _physics_process(delta: float) -> void:
	if human:
		human.drive(delta, "idle" if freed else "sit", Vector2(velocity.x, velocity.z).length())
	if not freed:
		velocity = Vector3.ZERO
		return
	var player = get_tree().get_first_node_in_group("player")
	if player == null:
		return
	var to = player.global_position - global_position
	to.y = 0.0
	var dist = to.length()
	if dist > 16.0:
		stuck += delta
		if stuck > 3.5:
			global_position = player.global_position - player.flat_forward() * 1.6
			stuck = 0.0
			return
	else:
		stuck = 0.0
	if dist > 2.3:
		var dir = to.normalized()
		var hv = Vector3(velocity.x, 0, velocity.z).move_toward(dir * 2.45, 10.0 * delta)
		velocity.x = hv.x
		velocity.z = hv.z
		var face = Basis.looking_at(dir, Vector3.UP).get_euler().y
		rotation.y = lerp_angle(rotation.y, face, 0.2)
	else:
		velocity.x = move_toward(velocity.x, 0.0, 12.0 * delta)
		velocity.z = move_toward(velocity.z, 0.0, 12.0 * delta)
	if is_on_floor():
		velocity.y = -2.0
	else:
		velocity.y -= 30.0 * delta
	move_and_slide()


func free_hostage() -> void:
	if freed:
		return
	freed = true
	Subtitles.line("MATHIS", "Morel. Cellule Argus. On part.")
	Subtitles.line("MOREL", "Ils voulaient ma signature sans lecture. Halvard paie le silence.", 4.0)


func apply_state(data: Dictionary) -> void:
	freed = bool(data.get("freed", false))
	if data.has("pos"):
		global_position = Game.to_v3(data["pos"])
