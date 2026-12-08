extends Node3D

var hits = 0

func _ready() -> void:
	add_to_group("pell")


func hit() -> void:
	hits += 1
	scale = Vector3.ONE * (1.0 + 0.04 * float(hits % 2))
