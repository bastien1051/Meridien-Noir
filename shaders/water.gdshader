shader_type spatial;
render_mode specular_schlick_ggx, cull_disabled;

uniform vec4 deep_color : source_color = vec4(0.012, 0.025, 0.038, 1.0);
uniform vec4 edge_color : source_color = vec4(0.05, 0.07, 0.08, 1.0);

void vertex() {
	float w = sin(VERTEX.x * 0.42 + TIME * 0.85) * 0.055;
	w += cos(VERTEX.z * 0.27 + TIME * 0.62) * 0.045;
	w += sin((VERTEX.x + VERTEX.z) * 0.18 + TIME * 1.15) * 0.028;
	VERTEX.y += w;
}

void fragment() {
	float fres = pow(1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0), 2.6);
	ALBEDO = mix(deep_color.rgb, edge_color.rgb, fres * 0.65);
	ROUGHNESS = mix(0.06, 0.22, fres);
	METALLIC = 0.18;
	SPECULAR = 0.55;
	EMISSION = vec3(0.0, 0.015, 0.02) + fres * vec3(0.05, 0.04, 0.02);
}
