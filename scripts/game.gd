extends Node
## État de mission, statistiques, points de contrôle.

signal objectives_changed
signal mission_completed(result)
signal checkpoint_saved(quiet: bool)
signal reload_requested
signal training_finished
signal noise(origin: Vector3, radius: float, loudness: float)

const SAVE_PATH = "user://meridien_noir_save.json"
const DOOR_CODE = "7421"
const DIFFICULTIES = ["recrue", "agent", "veteran", "fantome"]
const DIFF_LABELS = {
	"recrue": "Recrue",
	"agent": "Agent",
	"veteran": "Vétéran",
	"fantome": "Fantôme",
}
const DIFF_BLURBS = {
	"recrue": "Les gardes voient moins loin. Munitions généreuses. Un indice discret vous guide.",
	"agent": "Équilibre recommandé. Pas d'indice au sol.",
	"veteran": "Œil vif, ouïe fine, peu de balles.",
	"fantome": "Une ombre, ou rien. La moindre lumière vous trahit.",
}

var difficulty = "agent"
var level_id = ""
var mission_active = false
var elapsed = 0.0
var known_code = false
var objectives = {}
var stats = {}
var checkpoint = {}
var apply_on_load = false
var training_done = false
var bark_lock = 0.0
var hint_position = Vector3.ZERO

func _ready() -> void:
	stats = fresh_stats()
	difficulty = Settings.difficulty


func _process(delta: float) -> void:
	if mission_active:
		elapsed += delta
	if bark_lock > 0.0:
		bark_lock = max(0.0, bark_lock - delta)


func fresh_stats() -> Dictionary:
	return {"detections": 0, "kills": 0, "knockouts": 0, "bodies_found": 0}


func new_mission(diff: String) -> void:
	difficulty = diff if DIFFICULTIES.has(diff) else "agent"
	Settings.difficulty = difficulty
	Settings.save()
	level_id = "marseille"
	mission_active = true
	elapsed = 0.0
	known_code = false
	objectives = {}
	stats = fresh_stats()
	checkpoint = {}
	apply_on_load = false
	hint_position = Vector3.ZERO


func begin_training() -> void:
	level_id = "training"
	mission_active = false
	apply_on_load = false


func done(id: String) -> bool:
	return bool(objectives.get(id, false))


func complete(id: String) -> void:
	if done(id):
		return
	objectives[id] = true
	objectives_changed.emit()
	checkpoint_saved.emit(false)
	if id == "exfil":
		mission_active = false
		mission_completed.emit(make_result())


func add_detection() -> void:
	stats.detections = int(stats.detections) + 1


func add_kill() -> void:
	stats.kills = int(stats.kills) + 1


func add_ko() -> void:
	stats.knockouts = int(stats.knockouts) + 1


func add_body() -> void:
	stats.bodies_found = int(stats.bodies_found) + 1


func detect_rate() -> float:
	match difficulty:
		"recrue": return 0.4
		"veteran": return 1.12
		"fantome": return 1.5
		_: return 0.74


func vision_range() -> float:
	match difficulty:
		"recrue": return 11.5
		"veteran": return 18.0
		"fantome": return 21.0
		_: return 15.0


func hear_scale() -> float:
	match difficulty:
		"recrue": return 0.72
		"veteran": return 1.15
		"fantome": return 1.32
		_: return 1.0


func starting_reserve() -> int:
	match difficulty:
		"recrue": return 36
		"veteran": return 12
		"fantome": return 6
		_: return 24


func show_hints() -> bool:
	return difficulty == "recrue"


func rank() -> String:
	var d = int(stats.get("detections", 0))
	var k = int(stats.get("kills", 0))
	var b = int(stats.get("bodies_found", 0))
	if k == 0 and d == 0 and b == 0:
		return "Fantôme"
	if k == 0 and d <= 2:
		return "Panthère"
	return "Assaut"


func rank_line() -> String:
	match rank():
		"Fantôme":
			return "Ils n'ont rien vu. Le port dort encore."
		"Panthère":
			return "Des traces, mais la cargaison est à nous."
		_:
			return "Le quai se souviendra de cette nuit."


func make_result() -> Dictionary:
	return {
		"rank": rank(),
		"line": rank_line(),
		"stats": stats.duplicate(true),
		"elapsed": elapsed,
		"difficulty": difficulty,
	}


func emit_noise(origin: Vector3, radius: float, loudness: float) -> void:
	noise.emit(origin, radius, loudness)


func format_time(t: float) -> String:
	var s = int(t)
	return "%02d:%02d" % [int(s / 60.0), s % 60]


func store_checkpoint(snap: Dictionary) -> void:
	snap["level"] = level_id
	snap["stats"] = stats.duplicate(true)
	snap["elapsed"] = elapsed
	snap["objectives"] = objectives.duplicate(true)
	snap["known_code"] = known_code
	snap["difficulty"] = difficulty
	checkpoint = snap


func restore_meta() -> void:
	if checkpoint.is_empty():
		return
	stats = checkpoint.get("stats", fresh_stats()).duplicate(true)
	elapsed = float(checkpoint.get("elapsed", 0.0))
	objectives = checkpoint.get("objectives", {}).duplicate(true)
	known_code = bool(checkpoint.get("known_code", false))
	difficulty = str(checkpoint.get("difficulty", difficulty))


func write_save() -> void:
	var existing = _read_file()
	if typeof(existing) != TYPE_DICTIONARY:
		existing = {}
	if level_id == "marseille":
		existing["mission"] = {
			"difficulty": difficulty,
			"level_id": level_id,
			"elapsed": elapsed,
			"known_code": known_code,
			"objectives": objectives,
			"stats": stats,
			"checkpoint": checkpoint,
		}
	existing["training_done"] = training_done
	var f = FileAccess.open(SAVE_PATH, FileAccess.WRITE)
	if f:
		f.store_string(JSON.stringify(existing))


func has_mission_save() -> bool:
	var data = _read_file()
	return typeof(data) == TYPE_DICTIONARY and typeof(data.get("mission")) == TYPE_DICTIONARY


func load_mission() -> bool:
	var data = _read_file()
	if typeof(data) != TYPE_DICTIONARY:
		return false
	var m = data.get("mission", null)
	if typeof(m) != TYPE_DICTIONARY:
		return false
	training_done = bool(data.get("training_done", training_done))
	difficulty = str(m.get("difficulty", "agent"))
	level_id = "marseille"
	elapsed = float(m.get("elapsed", 0.0))
	known_code = bool(m.get("known_code", false))
	objectives = m.get("objectives", {})
	stats = m.get("stats", fresh_stats())
	checkpoint = m.get("checkpoint", {})
	apply_on_load = true
	mission_active = true
	return true


func mark_training_done() -> void:
	training_done = true
	write_save()
	training_finished.emit()


func _read_file():
	if not FileAccess.file_exists(SAVE_PATH):
		return {}
	var f = FileAccess.open(SAVE_PATH, FileAccess.READ)
	if f == null:
		return {}
	var data = JSON.parse_string(f.get_as_text())
	if typeof(data) != TYPE_DICTIONARY:
		return {}
	return data


static func v3(v: Vector3) -> Array:
	return [v.x, v.y, v.z]


static func to_v3(a) -> Vector3:
	if typeof(a) != TYPE_ARRAY or a.size() < 3:
		return Vector3.ZERO
	return Vector3(float(a[0]), float(a[1]), float(a[2]))
