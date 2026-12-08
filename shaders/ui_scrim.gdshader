shader_type canvas_item;

void fragment() {
	float a = smoothstep(0.72, 0.12, UV.x);
	COLOR = vec4(0.015, 0.016, 0.02, a * 0.88);
}
