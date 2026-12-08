shader_type spatial;
render_mode unshaded, cull_disabled, blend_add, depth_draw_never;

void fragment() {
	float v = smoothstep(0.0, 0.15, UV.y) * smoothstep(1.0, 0.35, UV.y);
	ALBEDO = vec3(0.72, 0.78, 0.85);
	ALPHA = v * 0.28;
}
