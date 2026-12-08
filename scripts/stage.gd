class_name Stage
extends RefCounted
## Fabrique de géométrie, matériaux PBR et ambiance.

static var _cache = {}

static func tex(folder: String, uv: float, albedo: Color, rough: float, metal: float) -> StandardMaterial3D:
	var key = "%s|%.2f|%s|%.2f|%.2f" % [folder, uv, albedo, rough, metal]
	if _cache.has(key):
		return _cache[key]
	var m = StandardMaterial3D.new()
	var base = "res://assets/textures/%s" % folder
	var albedo_path = base + "/albedo.jpg"
	if ResourceLoader.exists(albedo_path):
		m.albedo_texture = load(albedo_path)
	var rough_path = base + "/roughness.jpg"
	if ResourceLoader.exists(rough_path):
		m.roughness_texture = load(rough_path)
	var normal_path = base + "/normal.jpg"
	if ResourceLoader.exists(normal_path):
		m.normal_enabled = true
		m.normal_texture = load(normal_path)
		m.normal_scale = 0.55
	var metal_path = base + "/metalness.jpg"
	if metal < 0.0 and ResourceLoader.exists(metal_path):
		m.metallic_texture = load(metal_path)
		m.metallic = 1.0
	else:
		m.metallic = max(metal, 0.0)
	m.albedo_color = albedo
	m.roughness = rough
	m.uv1_scale = Vector3(uv, uv, uv)
	m.uv1_triplanar = true
	m.uv1_triplanar_sharpness = 1.2
	m.texture_filter = BaseMaterial3D.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS_ANISOTROPIC
	m.specular_mode = BaseMaterial3D.SPECULAR_SCHLICK_GGX
	_cache[key] = m
	return m


static func flat(color: Color, rough: float, metal: float = 0.0) -> StandardMaterial3D:
	var key = "flat|%s|%.2f|%.2f" % [color, rough, metal]
	if _cache.has(key):
		return _cache[key]
	var m = StandardMaterial3D.new()
	m.albedo_color = color
	m.roughness = rough
	m.metallic = metal
	_cache[key] = m
	return m


static func box(parent: Node, size: Vector3, mat: Material, pos: Vector3, rot_y: float = 0.0) -> StaticBody3D:
	var body = StaticBody3D.new()
	body.collision_layer = 1
	body.collision_mask = 0
	body.position = pos
	body.rotation.y = rot_y
	parent.add_child(body)
	var mesh = MeshInstance3D.new()
	var box_mesh = BoxMesh.new()
	box_mesh.size = size
	mesh.mesh = box_mesh
	mesh.material_override = mat
	mesh.gi_mode = GeometryInstance3D.GI_MODE_STATIC
	mesh.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_ON
	body.add_child(mesh)
	var col = CollisionShape3D.new()
	var shape = BoxShape3D.new()
	shape.size = size
	col.shape = shape
	body.add_child(col)
	return body


static func visual(parent: Node, size: Vector3, mat: Material, pos: Vector3, rot = Vector3.ZERO) -> MeshInstance3D:
	var mesh = MeshInstance3D.new()
	var box_mesh = BoxMesh.new()
	box_mesh.size = size
	mesh.mesh = box_mesh
	mesh.material_override = mat
	mesh.position = pos
	mesh.rotation = rot
	mesh.gi_mode = GeometryInstance3D.GI_MODE_STATIC
	mesh.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_ON
	parent.add_child(mesh)
	return mesh


static func cylinder(parent: Node, radius: float, height: float, mat: Material, pos: Vector3) -> MeshInstance3D:
	var mesh = MeshInstance3D.new()
	var c = CylinderMesh.new()
	c.top_radius = radius
	c.bottom_radius = radius
	c.height = height
	mesh.mesh = c
	mesh.material_override = mat
	mesh.position = pos
	mesh.gi_mode = GeometryInstance3D.GI_MODE_STATIC
	parent.add_child(mesh)
	return mesh


static func label(parent: Node, text: String, pos: Vector3, rot_y: float, color: Color, size = 0.004) -> Label3D:
	var l = Label3D.new()
	l.text = text
	l.font = load("res://assets/fonts/Inter-Bold.ttf")
	l.font_size = 72
	l.pixel_size = size
	l.modulate = color
	l.position = pos
	l.rotation.y = rot_y
	l.outline_size = 6
	l.outline_modulate = Color(0, 0, 0, 0.65)
	l.billboard = BaseMaterial3D.BILLBOARD_DISABLED
	l.double_sided = false
	l.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	parent.add_child(l)
	return l


static func make_environment() -> WorldEnvironment:
	var we = WorldEnvironment.new()
	var env = Environment.new()
	var sky_mat = ProceduralSkyMaterial.new()
	sky_mat.sky_top_color = Color(0.008, 0.01, 0.02)
	sky_mat.sky_horizon_color = Color(0.045, 0.04, 0.05)
	sky_mat.sky_curve = 0.08
	sky_mat.ground_bottom_color = Color(0.01, 0.01, 0.012)
	sky_mat.ground_horizon_color = Color(0.05, 0.04, 0.03)
	sky_mat.sun_angle_max = 0.0
	sky_mat.energy_multiplier = 0.35
	var sky = Sky.new()
	sky.sky_material = sky_mat
	env.background_mode = Environment.BG_SKY
	env.sky = sky
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color(0.07, 0.08, 0.11)
	env.ambient_light_energy = 0.16
	env.reflected_light_source = Environment.REFLECTION_SOURCE_DISABLED
	env.tonemap_mode = Environment.TONE_MAPPER_ACES
	env.tonemap_exposure = 1.05
	env.tonemap_white = 6.0
	env.ssao_enabled = true
	env.ssr_enabled = true
	env.glow_enabled = true
	env.glow_intensity = 0.65
	env.glow_strength = 0.85
	env.glow_bloom = 0.08
	env.glow_hdr_threshold = 0.85
	env.fog_enabled = true
	env.fog_mode = Environment.FOG_MODE_EXPONENTIAL
	env.fog_density = 0.004
	env.fog_light_color = Color(0.22, 0.16, 0.12)
	env.fog_aerial_perspective = 0.2
	env.volumetric_fog_enabled = true
	env.volumetric_fog_density = 0.007
	env.volumetric_fog_albedo = Color(0.28, 0.2, 0.14)
	env.volumetric_fog_length = 42.0
	env.volumetric_fog_ambient_inject = 0.35
	env.adjustment_enabled = true
	env.adjustment_contrast = 1.06
	env.adjustment_saturation = 0.9
	env.adjustment_brightness = 1.0
	env.sdfgi_enabled = false
	we.environment = env
	return we


static func moon(parent: Node) -> DirectionalLight3D:
	var light = DirectionalLight3D.new()
	light.light_color = Color(0.62, 0.72, 0.9)
	light.light_energy = 0.22
	light.rotation_degrees = Vector3(-38, -30, 0)
	light.shadow_enabled = true
	light.directional_shadow_mode = DirectionalLight3D.SHADOW_PARALLEL_2_SPLITS
	light.directional_shadow_max_distance = 55.0
	light.sky_mode = DirectionalLight3D.SKY_MODE_LIGHT_ONLY
	parent.add_child(light)
	return light


static func rain(parent: Node) -> GPUParticles3D:
	var p = GPUParticles3D.new()
	p.amount = 900
	p.lifetime = 1.35
	p.preprocess = 1.35
	p.visibility_aabb = AABB(Vector3(-28, -8, -28), Vector3(56, 24, 56))
	p.position = Vector3(0, 12, 0)
	var mesh = QuadMesh.new()
	mesh.size = Vector2(0.012, 0.62)
	p.draw_pass_1 = mesh
	var mat = ShaderMaterial.new()
	mat.shader = load("res://shaders/rain_streak.gdshader")
	p.material_override = mat
	var ppm = ParticleProcessMaterial.new()
	ppm.emission_shape = ParticleProcessMaterial.EMISSION_SHAPE_BOX
	ppm.emission_box_extents = Vector3(16, 0.4, 16)
	ppm.direction = Vector3(0.18, -1, 0.04)
	ppm.spread = 6.0
	ppm.initial_velocity_min = 9.0
	ppm.initial_velocity_max = 13.0
	ppm.gravity = Vector3(1.4, -18, 0.3)
	ppm.particle_flag_align_y = true
	p.process_material = ppm
	parent.add_child(p)
	return p


static func water(parent: Node, pos: Vector3, size: Vector2) -> MeshInstance3D:
	var mesh = MeshInstance3D.new()
	var plane = PlaneMesh.new()
	plane.size = size
	plane.subdivide_width = 48
	plane.subdivide_depth = 48
	mesh.mesh = plane
	var mat = ShaderMaterial.new()
	mat.shader = load("res://shaders/water.gdshader")
	mesh.material_override = mat
	mesh.position = pos
	mesh.gi_mode = GeometryInstance3D.GI_MODE_STATIC
	parent.add_child(mesh)
	return mesh


static func puddle(parent: Node, pos: Vector3, size: Vector2) -> MeshInstance3D:
	var mesh = MeshInstance3D.new()
	var plane = PlaneMesh.new()
	plane.size = size
	mesh.mesh = plane
	var m = StandardMaterial3D.new()
	m.albedo_color = Color(0.015, 0.018, 0.022, 0.72)
	m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	m.roughness = 0.04
	m.metallic = 0.22
	mesh.material_override = m
	mesh.position = pos + Vector3(0, 0.025, 0)
	mesh.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	parent.add_child(mesh)
	return mesh
