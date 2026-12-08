class_name Interact
extends Node3D

var kind = ""
var prompt = "Interagir"
var enabled = true

func _ready() -> void:
	add_to_group("interact")
