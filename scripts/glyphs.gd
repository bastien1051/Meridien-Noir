extends Node
## Glyphes clavier ou PlayStation selon le dernier périphérique utilisé.

signal device_changed

var using_pad = false

const BUTTONS = {
	JOY_BUTTON_A: "Croix",
	JOY_BUTTON_B: "Rond",
	JOY_BUTTON_X: "Carré",
	JOY_BUTTON_Y: "Triangle",
	JOY_BUTTON_LEFT_SHOULDER: "L1",
	JOY_BUTTON_RIGHT_SHOULDER: "R1",
	JOY_BUTTON_LEFT_STICK: "L3",
	JOY_BUTTON_RIGHT_STICK: "R3",
	JOY_BUTTON_BACK: "Create",
	JOY_BUTTON_START: "Options",
	JOY_BUTTON_GUIDE: "PS",
	JOY_BUTTON_DPAD_UP: "Haut",
	JOY_BUTTON_DPAD_DOWN: "Bas",
	JOY_BUTTON_DPAD_LEFT: "Gauche",
	JOY_BUTTON_DPAD_RIGHT: "Droite",
	JOY_BUTTON_TOUCHPAD: "Pavé tactile",
}

func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	set_process_unhandled_input(true)


func _input(event: InputEvent) -> void:
	_consider(event)


func _consider(event: InputEvent) -> void:
	var pad = false
	if event is InputEventJoypadButton and event.pressed:
		pad = true
	elif event is InputEventJoypadMotion and abs((event as InputEventJoypadMotion).axis_value) > 0.55:
		pad = true
	var keyb = event is InputEventKey and event.pressed
	var mouse = event is InputEventMouseButton and event.pressed
	if pad and not using_pad:
		using_pad = true
		device_changed.emit()
	elif (keyb or mouse) and using_pad:
		using_pad = false
		device_changed.emit()


func pad_name() -> String:
	var pads = Input.get_connected_joypads()
	if pads.is_empty():
		return ""
	var n = Input.get_joy_name(pads[0])
	var low = n.to_lower()
	if "dualsense" in low or "ps5" in low or "wireless controller" in low or "playstation" in low:
		return "DualSense"
	if n == "":
		return "Manette"
	return n


func btn(action: String) -> String:
	if not InputMap.has_action(action):
		return "?"
	var events = InputMap.action_get_events(action)
	if using_pad:
		for e in events:
			if e is InputEventJoypadButton:
				return BUTTONS.get((e as InputEventJoypadButton).button_index, "Manette")
			if e is InputEventJoypadMotion:
				var axis = (e as InputEventJoypadMotion).axis
				if axis == JOY_AXIS_TRIGGER_LEFT:
					return "L2"
				if axis == JOY_AXIS_TRIGGER_RIGHT:
					return "R2"
				if axis == JOY_AXIS_LEFT_X or axis == JOY_AXIS_LEFT_Y:
					return "Stick G"
				if axis == JOY_AXIS_RIGHT_X or axis == JOY_AXIS_RIGHT_Y:
					return "Stick D"
		return "Manette"
	for e in events:
		if e is InputEventKey:
			return _key_label(e as InputEventKey)
		if e is InputEventMouseButton:
			match (e as InputEventMouseButton).button_index:
				MOUSE_BUTTON_LEFT: return "Clic G"
				MOUSE_BUTTON_RIGHT: return "Clic D"
				MOUSE_BUTTON_MIDDLE: return "Clic M"
				_: return "Souris"
	return "?"


func _key_label(e: InputEventKey) -> String:
	var code = e.physical_keycode if e.physical_keycode != 0 else e.keycode
	var mapped = code
	if DisplayServer.get_name() != "headless" and DisplayServer.keyboard_get_keycode_from_physical(code) != 0:
		mapped = DisplayServer.keyboard_get_keycode_from_physical(code)
	var text = OS.get_keycode_string(mapped)
	if text == "":
		text = OS.get_keycode_string(code)
	return text


func event_label(e: InputEvent) -> String:
	if e is InputEventKey:
		return _key_label(e)
	if e is InputEventMouseButton:
		match (e as InputEventMouseButton).button_index:
			MOUSE_BUTTON_LEFT: return "Clic gauche"
			MOUSE_BUTTON_RIGHT: return "Clic droit"
			_: return "Souris"
	if e is InputEventJoypadButton:
		return BUTTONS.get((e as InputEventJoypadButton).button_index, "Bouton")
	if e is InputEventJoypadMotion:
		var axis = (e as InputEventJoypadMotion).axis
		if axis == JOY_AXIS_TRIGGER_LEFT:
			return "L2"
		if axis == JOY_AXIS_TRIGGER_RIGHT:
			return "R2"
		return "Stick"
	return "?"


func summary(action: String) -> String:
	if not InputMap.has_action(action):
		return "—"
	var parts: PackedStringArray = []
	for e in InputMap.action_get_events(action):
		var label = event_label(e)
		if label != "" and not parts.has(label):
			parts.append(label)
	return " / ".join(parts) if parts.size() else "—"


func rumble(weak: float, strong: float, duration: float) -> void:
	for d in Input.get_connected_joypads():
		Input.start_joy_vibration(d, weak, strong, duration)
