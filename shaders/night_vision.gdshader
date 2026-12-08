shader_type canvas_item;

uniform sampler2D screen_tex : hint_screen_texture, repeat_disable, filter_linear_mipmap;

float hash(vec2 p) {
	return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

void fragment() {
	vec2 uv = SCREEN_UV;
	vec3 c = texture(screen_tex, uv).rgb;
	float l = dot(c, vec3(0.25, 0.62, 0.18));
	l = pow(clamp(l * 2.35 + 0.045, 0.0, 1.0), 0.85);
	float scan = 0.9 + 0.1 * sin(uv.y * 780.0 + TIME * 6.0);
	float n = hash(floor(uv * vec2(640.0, 360.0)) + TIME);
	float vig = smoothstep(0.92, 0.28, length((uv - vec2(0.5)) * vec2(1.15, 1.0)));
	vec3 green = vec3(0.12, 0.92, 0.38) * l;
	green += vec3(0.02, 0.05, 0.02) * n;
	COLOR = vec4(green * scan * vig, 1.0);
}
