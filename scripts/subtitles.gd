extends CanvasLayer
## Sous-titres de radio et aboiements.

var _queue: Array = []
var _playing = false
var _panel: PanelContainer
var _speaker: Label
var _body: Label

func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	layer = 24
	_panel = PanelContainer.new()
	_panel.anchor_left = 0.5
	_panel.anchor_right = 0.5
	_panel.anchor_top = 1.0
	_panel.anchor_bottom = 1.0
	_panel.offset_left = -420
	_panel.offset_right = 420
	_panel.offset_top = -168
	_panel.offset_bottom = -96
	_panel.visible = false
	_panel.mouse_filter = Control.MOUSE_FILTER_IGNORE
	var style = StyleBoxFlat.new()
	style.bg_color = Color(0.02, 0.02, 0.025, 0.72)
	style.border_color = Color(0.85, 0.62, 0.32, 0.35)
	style.set_border_width_all(1)
	style.set_content_margin_all(10)
	style.corner_radius_top_left = 2
	style.corner_radius_top_right = 2
	style.corner_radius_bottom_left = 2
	style.corner_radius_bottom_right = 2
	_panel.add_theme_stylebox_override("panel", style)
	var box = VBoxContainer.new()
	box.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_speaker = Label.new()
	_speaker.add_theme_font_size_override("font_size", 13)
	_speaker.add_theme_color_override("font_color", Color(0.93, 0.72, 0.38))
	_speaker.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_body = Label.new()
	_body.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	_body.add_theme_font_size_override("font_size", 18)
	_body.add_theme_color_override("font_color", Color(0.94, 0.93, 0.9))
	_body.mouse_filter = Control.MOUSE_FILTER_IGNORE
	box.add_child(_speaker)
	box.add_child(_body)
	_panel.add_child(box)
	add_child(_panel)


func line(speaker: String, text: String, seconds: float = 3.4) -> void:
	_queue.append({"s": speaker, "t": text, "d": seconds})
	if speaker == "PHARE" or speaker == "QUARTZ" or speaker == "CORBEAU":
		AudioFX.play("radio", -8.0)
	if not _playing:
		_advance()


func sequence(lines: Array) -> void:
	for item in lines:
		var sec = 3.8
		if item.size() > 2:
			sec = float(item[2])
		line(str(item[0]), str(item[1]), sec)


func clear_all() -> void:
	_queue.clear()
	_playing = false
	_panel.visible = false


func _advance() -> void:
	if _queue.is_empty():
		_playing = false
		_panel.visible = false
		return
	_playing = true
	var item: Dictionary = _queue.pop_front()
	_speaker.text = str(item["s"])
	_body.text = str(item["t"])
	_panel.visible = true
	var timer = get_tree().create_timer(float(item["d"]), true)
	timer.timeout.connect(_advance, CONNECT_ONE_SHOT)
