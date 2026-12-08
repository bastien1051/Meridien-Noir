extends Node
## Ambiance et effets générés pour le jeu (création originale).

var _sounds = {}
var _pool: Array[AudioStreamPlayer] = []
var _music: AudioStreamPlayer
var _rain: AudioStreamPlayer

func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	Settings._ensure_buses()
	_build()
	for i in 10:
		var p = AudioStreamPlayer.new()
		p.bus = "Effets"
		p.process_mode = Node.PROCESS_MODE_ALWAYS
		add_child(p)
		_pool.append(p)
	_music = AudioStreamPlayer.new()
	_music.bus = "Musique"
	_music.process_mode = Node.PROCESS_MODE_ALWAYS
	_music.stream = _sounds["drone"]
	add_child(_music)
	_rain = AudioStreamPlayer.new()
	_rain.bus = "Effets"
	_rain.process_mode = Node.PROCESS_MODE_ALWAYS
	_rain.stream = _sounds["rain"]
	_rain.volume_db = -8.0
	add_child(_rain)


func start_ambience() -> void:
	Settings._apply_audio()
	if not _music.playing:
		_music.play()


func set_rain(on: bool) -> void:
	if on:
		if not _rain.playing:
			_rain.play()
	else:
		_rain.stop()


func play(id: String, db: float = 0.0) -> void:
	if not _sounds.has(id):
		return
	var p = _free()
	p.stream = _sounds[id]
	p.volume_db = db
	p.play()


func _free() -> AudioStreamPlayer:
	for p in _pool:
		if not p.playing:
			return p
	return _pool[0]


func _build() -> void:
	_sounds["drone"] = _pcm(_drone(), true)
	_sounds["rain"] = _pcm(_rain_loop(), true)
	_sounds["shot"] = _pcm(_thump(0.09, 120.0, 0.7), false)
	_sounds["glass"] = _pcm(_glass(), false)
	_sounds["ko"] = _pcm(_thump(0.16, 70.0, 0.9), false)
	_sounds["ui"] = _pcm(_tone(880.0, 0.045, 0.25), false)
	_sounds["radio"] = _pcm(_noise_burst(0.12, 0.35, 1800.0), false)
	_sounds["pebble"] = _pcm(_thump(0.06, 420.0, 0.35), false)
	_sounds["vault"] = _pcm(_tone(180.0, 0.08, 0.3), false)
	_sounds["block"] = _pcm(_tone(240.0, 0.07, 0.4), false)
	_sounds["melee"] = _pcm(_thump(0.07, 90.0, 0.55), false)
	_sounds["foot"] = _pcm(_noise_burst(0.04, 0.22, 300.0), false)


func _pcm(samples: PackedFloat32Array, loop: bool) -> AudioStreamWAV:
	var bytes = PackedByteArray()
	bytes.resize(samples.size() * 2)
	for i in samples.size():
		var v = int(clamp(samples[i], -1.0, 1.0) * 32767.0)
		bytes.encode_s16(i * 2, v)
	var wav = AudioStreamWAV.new()
	wav.format = AudioStreamWAV.FORMAT_16_BITS
	wav.mix_rate = 22050
	wav.stereo = false
	wav.data = bytes
	wav.loop_mode = AudioStreamWAV.LOOP_FORWARD if loop else AudioStreamWAV.LOOP_DISABLED
	return wav


func _tone(freq: float, dur: float, amp: float) -> PackedFloat32Array:
	var n = int(22050 * dur)
	var s = PackedFloat32Array()
	s.resize(n)
	for i in n:
		var t = float(i) / 22050.0
		var env = 1.0 - t / dur
		s[i] = sin(TAU * freq * t) * amp * env
	return s


func _thump(dur: float, freq: float, amp: float) -> PackedFloat32Array:
	var n = int(22050 * dur)
	var s = PackedFloat32Array()
	s.resize(n)
	for i in n:
		var t = float(i) / 22050.0
		var env = pow(1.0 - t / dur, 1.6)
		var noise = (randf() * 2.0 - 1.0) * 0.35
		s[i] = (sin(TAU * freq * t) * 0.75 + noise) * amp * env
	return s


func _noise_burst(dur: float, amp: float, _cut: float) -> PackedFloat32Array:
	var n = int(22050 * dur)
	var s = PackedFloat32Array()
	s.resize(n)
	var acc = 0.0
	for i in n:
		var t = float(i) / 22050.0
		acc = lerpf(acc, randf() * 2.0 - 1.0, 0.35)
		var env = pow(1.0 - t / max(dur, 0.001), 0.8)
		s[i] = acc * amp * env
	return s


func _glass() -> PackedFloat32Array:
	var n = int(22050 * 0.18)
	var s = PackedFloat32Array()
	s.resize(n)
	for i in n:
		var t = float(i) / 22050.0
		var env = exp(-t * 28.0)
		s[i] = (sin(TAU * 1680.0 * t) * 0.4 + (randf() * 2.0 - 1.0) * 0.5) * env * 0.55
	return s


func _drone() -> PackedFloat32Array:
	var n = 22050 * 8
	var s = PackedFloat32Array()
	s.resize(n)
	for i in n:
		var t = float(i) / 22050.0
		var lfo = 0.65 + 0.35 * sin(TAU * 0.07 * t)
		var a = sin(TAU * 55.0 * t) * 0.22
		var b = sin(TAU * 82.4 * t) * 0.12
		var c = sin(TAU * 110.0 * t + sin(t * 0.3)) * 0.05
		s[i] = (a + b + c) * lfo
	return s


func _rain_loop() -> PackedFloat32Array:
	var n = 22050 * 2
	var s = PackedFloat32Array()
	s.resize(n)
	var acc = 0.0
	for i in n:
		acc = lerpf(acc, randf() * 2.0 - 1.0, 0.15)
		var hiss = randf() * 2.0 - 1.0
		s[i] = (acc * 0.35 + hiss * 0.08) * 0.55
	return s
