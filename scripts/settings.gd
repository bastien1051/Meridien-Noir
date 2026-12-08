extends Node
## Réglages persistants : graphismes, audio, difficulté, commandes.

signal changed

const PATH = "user://meridien_noir_settings.json"
const PUBLISHER = "Éditions Bastien"

var mouse_sensitivity = 0.00215
var stick_sensitivity = 2.35
var invert_y = false
var volume_master = 0.85
var volume_music = 0.42
var volume_sfx = 0.8
var difficulty = "agent"
var graphics = "elevee"
var fullscreen = false
var vsync = true
var bindings = {}

var _env: Environment
var _lights: Array = []
var _base_ambient = 0.16

const ACTION_LABELS = {
	"move_forward": "Avancer",
	"move_back": "Reculer",
	"move_left": "Gauche",
	"move_right": "Droite",
	"crouch": "S'accroupir",
	"sprint": "Sprinter",
	"cover": "Couverture",
	"climb": "Escalader",
	"interact": "Interagir",
	"takedown_ko": "Assommer",
	"takedown_kill": "Neutraliser",
	"grab": "Maîtriser",
	"aim": "Viser",
	"fire": "Tirer",
	"reload": "Recharger",
	"melee": "Frapper",
	"block": "Parade",
	"night_vision": "Vision nocturne",
	"thermal": "Vision thermique",
	"pebble": "Distraire",
	"pause": "Pause",
}

func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	_load()
	install_bindings()
	_apply_window()
	_apply_audio()


func defaults() -> Dictionary:
	return {
		"move_forward": {"deadzone": 0.22, "events": [["key", KEY_W], ["axis", JOY_AXIS_LEFT_Y, -1.0]]},
		"move_back": {"deadzone": 0.22, "events": [["key", KEY_S], ["axis", JOY_AXIS_LEFT_Y, 1.0]]},
		"move_left": {"deadzone": 0.22, "events": [["key", KEY_A], ["axis", JOY_AXIS_LEFT_X, -1.0]]},
		"move_right": {"deadzone": 0.22, "events": [["key", KEY_D], ["axis", JOY_AXIS_LEFT_X, 1.0]]},
		"crouch": {"deadzone": 0.5, "events": [["key", KEY_CTRL], ["button", JOY_BUTTON_B]]},
		"sprint": {"deadzone": 0.5, "events": [["key", KEY_SHIFT], ["button", JOY_BUTTON_LEFT_STICK]]},
		"cover": {"deadzone": 0.5, "events": [["key", KEY_C]]},
		"climb": {"deadzone": 0.5, "events": [["key", KEY_SPACE], ["button", JOY_BUTTON_A]]},
		"interact": {"deadzone": 0.5, "events": [["key", KEY_E], ["button", JOY_BUTTON_X]]},
		"takedown_ko": {"deadzone": 0.5, "events": [["key", KEY_E], ["button", JOY_BUTTON_X]]},
		"takedown_kill": {"deadzone": 0.5, "events": [["key", KEY_F], ["button", JOY_BUTTON_Y]]},
		"grab": {"deadzone": 0.5, "events": [["key", KEY_X], ["button", JOY_BUTTON_DPAD_LEFT]]},
		"aim": {"deadzone": 0.45, "events": [["mouse", MOUSE_BUTTON_RIGHT], ["axis", JOY_AXIS_TRIGGER_LEFT, 1.0]]},
		"fire": {"deadzone": 0.45, "events": [["mouse", MOUSE_BUTTON_LEFT], ["axis", JOY_AXIS_TRIGGER_RIGHT, 1.0]]},
		"reload": {"deadzone": 0.5, "events": [["key", KEY_R], ["button", JOY_BUTTON_BACK]]},
		"melee": {"deadzone": 0.5, "events": [["key", KEY_V], ["button", JOY_BUTTON_RIGHT_SHOULDER]]},
		"block": {"deadzone": 0.5, "events": [["key", KEY_ALT]]},
		"night_vision": {"deadzone": 0.5, "events": [["key", KEY_N], ["button", JOY_BUTTON_DPAD_UP]]},
		"thermal": {"deadzone": 0.5, "events": [["key", KEY_T], ["button", JOY_BUTTON_DPAD_DOWN]]},
		"pebble": {"deadzone": 0.5, "events": [["key", KEY_G], ["button", JOY_BUTTON_RIGHT_STICK]]},
		"pause": {"deadzone": 0.5, "events": [["key", KEY_ESCAPE], ["button", JOY_BUTTON_START]]},
	}


func install_bindings() -> void:
	var spec: Dictionary = defaults()
	if typeof(bindings) == TYPE_DICTIONARY:
		for k in bindings.keys():
			spec[k] = bindings[k]
	for action in spec.keys():
		if not InputMap.has_action(action):
			InputMap.add_action(action, float(spec[action].get("deadzone", 0.5)))
		else:
			InputMap.action_set_deadzone(action, float(spec[action].get("deadzone", 0.5)))
		InputMap.action_erase_events(action)
		for ev in spec[action]["events"]:
			var built = _make_event(ev)
			if built:
				InputMap.action_add_event(action, built)


func rebind(action: String, event: InputEvent) -> void:
	var kept: Array[InputEvent] = []
	for e in InputMap.action_get_events(action):
		if _same_device_class(e, event):
			continue
		kept.append(e)
	InputMap.action_erase_events(action)
	for e in kept:
		InputMap.action_add_event(action, e)
	InputMap.action_add_event(action, event)
	_capture_bindings()
	save()
	changed.emit()


func reset_bindings() -> void:
	bindings = {}
	install_bindings()
	save()
	changed.emit()


func _capture_bindings() -> void:
	bindings = {}
	for action in defaults().keys():
		var events: Array = []
		for e in InputMap.action_get_events(action):
			var s = _serialize_event(e)
			if s.size() > 0:
				events.append(s)
		bindings[action] = {
			"deadzone": InputMap.action_get_deadzone(action),
			"events": events,
		}


func _same_device_class(a: InputEvent, b: InputEvent) -> bool:
	if (a is InputEventKey or a is InputEventMouseButton) and (b is InputEventKey or b is InputEventMouseButton):
		return true
	if (a is InputEventJoypadButton or a is InputEventJoypadMotion) and (b is InputEventJoypadButton or b is InputEventJoypadMotion):
		return true
	return false


func _serialize_event(e: InputEvent) -> Array:
	if e is InputEventKey:
		return ["key", (e as InputEventKey).physical_keycode]
	if e is InputEventMouseButton:
		return ["mouse", (e as InputEventMouseButton).button_index]
	if e is InputEventJoypadButton:
		return ["button", (e as InputEventJoypadButton).button_index]
	if e is InputEventJoypadMotion:
		var m = e as InputEventJoypadMotion
		return ["axis", m.axis, m.axis_value]
	return []


func _make_event(spec) -> InputEvent:
	if typeof(spec) != TYPE_ARRAY or spec.size() < 2:
		return null
	match str(spec[0]):
		"key":
			var e = InputEventKey.new()
			e.physical_keycode = int(spec[1])
			return e
		"mouse":
			var e = InputEventMouseButton.new()
			e.button_index = int(spec[1])
			return e
		"button":
			var e = InputEventJoypadButton.new()
			e.button_index = int(spec[1])
			return e
		"axis":
			var e = InputEventJoypadMotion.new()
			e.axis = int(spec[1])
			e.axis_value = float(spec[2]) if spec.size() > 2 else 1.0
			return e
	return null


func register_world(env: Environment, lights: Array) -> void:
	_env = env
	_lights = lights
	if env:
		_base_ambient = env.ambient_light_energy
	apply_graphics()


func apply_graphics() -> void:
	var vp = get_viewport() if is_inside_tree() else null
	if vp:
		match graphics:
			"basse":
				vp.msaa_3d = Viewport.MSAA_DISABLED
				vp.screen_space_aa = Viewport.SCREEN_SPACE_AA_DISABLED
				vp.scaling_3d_scale = 0.75
			"moyenne":
				vp.msaa_3d = Viewport.MSAA_2X
				vp.screen_space_aa = Viewport.SCREEN_SPACE_AA_FXAA
				vp.scaling_3d_scale = 0.9
			"ultra":
				vp.msaa_3d = Viewport.MSAA_4X
				vp.screen_space_aa = Viewport.SCREEN_SPACE_AA_FXAA
				vp.scaling_3d_scale = 1.0
			_:
				vp.msaa_3d = Viewport.MSAA_2X
				vp.screen_space_aa = Viewport.SCREEN_SPACE_AA_FXAA
				vp.scaling_3d_scale = 1.0
	if _env:
		var low = graphics == "basse"
		var mid = graphics == "moyenne"
		var ultra = graphics == "ultra"
		_env.ssao_enabled = not low
		_env.ssao_radius = 1.15
		_env.ssao_intensity = 1.35
		_env.ssr_enabled = ultra or graphics == "elevee"
		_env.ssr_max_steps = 32 if ultra else 20
		_env.sdfgi_enabled = ultra
		_env.glow_enabled = true
		_env.glow_intensity = 0.35 if low else 0.65
		_env.glow_bloom = 0.06
		_env.glow_hdr_threshold = 0.9
		_env.volumetric_fog_enabled = not low
		_env.volumetric_fog_density = 0.008 if mid else 0.014
		_env.fog_enabled = true
		_env.fog_density = 0.004 if low else 0.007
		var shadow_budget = 0
		if mid:
			shadow_budget = 3
		elif graphics == "elevee":
			shadow_budget = 5
		elif ultra:
			shadow_budget = 8
		var used = 0
		for lamp in _lights:
			if lamp == null or not is_instance_valid(lamp):
				continue
			var allow: bool = used < shadow_budget and lamp.get("wants_shadow") == true
			lamp.set_shadows(allow and lamp.is_lit)
			if allow:
				used += 1
	_apply_window()


func _apply_window() -> void:
	if not is_inside_tree():
		return
	if fullscreen:
		DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_FULLSCREEN)
	else:
		if DisplayServer.window_get_mode() == DisplayServer.WINDOW_MODE_FULLSCREEN:
			DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_WINDOWED)
	DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_ENABLED if vsync else DisplayServer.VSYNC_DISABLED)


func toggle_fullscreen() -> void:
	fullscreen = not fullscreen
	_apply_window()
	save()
	changed.emit()


func _apply_audio() -> void:
	if not is_inside_tree():
		return
	_ensure_buses()
	AudioServer.set_bus_volume_db(0, _db(volume_master))
	var music = AudioServer.get_bus_index("Musique")
	var sfx = AudioServer.get_bus_index("Effets")
	if music >= 0:
		AudioServer.set_bus_volume_db(music, _db(volume_music))
	if sfx >= 0:
		AudioServer.set_bus_volume_db(sfx, _db(volume_sfx))


func _ensure_buses() -> void:
	if AudioServer.get_bus_index("Musique") == -1:
		AudioServer.add_bus()
		var i = AudioServer.bus_count - 1
		AudioServer.set_bus_name(i, "Musique")
		AudioServer.set_bus_send(i, "Master")
	if AudioServer.get_bus_index("Effets") == -1:
		AudioServer.add_bus()
		var j = AudioServer.bus_count - 1
		AudioServer.set_bus_name(j, "Effets")
		AudioServer.set_bus_send(j, "Master")


func _db(linear: float) -> float:
	if linear <= 0.001:
		return -80.0
	return linear_to_db(linear)


func set_value(key: String, value) -> void:
	set(key, value)
	if key.begins_with("volume"):
		_apply_audio()
	if key == "graphics" or key == "fullscreen" or key == "vsync":
		apply_graphics()
	save()
	changed.emit()


func save() -> void:
	if bindings.is_empty():
		_capture_bindings()
	var data = {
		"mouse_sensitivity": mouse_sensitivity,
		"stick_sensitivity": stick_sensitivity,
		"invert_y": invert_y,
		"volume_master": volume_master,
		"volume_music": volume_music,
		"volume_sfx": volume_sfx,
		"difficulty": difficulty,
		"graphics": graphics,
		"fullscreen": fullscreen,
		"vsync": vsync,
		"bindings": bindings,
	}
	var f = FileAccess.open(PATH, FileAccess.WRITE)
	if f:
		f.store_string(JSON.stringify(data))


func _load() -> void:
	if not FileAccess.file_exists(PATH):
		return
	var f = FileAccess.open(PATH, FileAccess.READ)
	if f == null:
		return
	var data = JSON.parse_string(f.get_as_text())
	if typeof(data) != TYPE_DICTIONARY:
		return
	mouse_sensitivity = float(data.get("mouse_sensitivity", mouse_sensitivity))
	stick_sensitivity = float(data.get("stick_sensitivity", stick_sensitivity))
	invert_y = bool(data.get("invert_y", invert_y))
	volume_master = float(data.get("volume_master", volume_master))
	volume_music = float(data.get("volume_music", volume_music))
	volume_sfx = float(data.get("volume_sfx", volume_sfx))
	difficulty = str(data.get("difficulty", difficulty))
	graphics = str(data.get("graphics", graphics))
	fullscreen = bool(data.get("fullscreen", fullscreen))
	vsync = bool(data.get("vsync", vsync))
	var b = data.get("bindings", {})
	if typeof(b) == TYPE_DICTIONARY:
		bindings = b
