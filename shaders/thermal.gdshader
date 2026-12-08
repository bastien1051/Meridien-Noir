shader_type canvas_item;

uniform sampler2D screen_tex : hint_screen_texture, repeat_disable, filter_linear_mipmap;

void fragment() {
	vec3 c = texture(screen_tex, SCREEN_UV).rgb;
	float l = max(c.r * 0.7 + c.g * 0.25 + c.b * 0.05, max(c.r, max(c.g, c.b)));
	vec3 cold = vec3(0.015, 0.04, 0.12);
	vec3 mid = vec3(0.55, 0.12, 0.28);
	vec3 hot = vec3(1.0, 0.86, 0.35);
	vec3 white = vec3(1.0, 0.98, 0.95);
	float t = smoothstep(0.05, 0.42, l);
	vec3 col = mix(cold, mid, t);
	col = mix(col, hot, smoothstep(0.28, 0.62, l));
	col = mix(col, white, smoothstep(0.62, 0.92, l));
	float vig = smoothstep(1.05, 0.35, length(SCREEN_UV - vec2(0.5)));
	COLOR = vec4(col * vig, 1.0);
}
