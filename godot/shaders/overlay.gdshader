shader_type canvas_item;
// Зерно и виньетка (ТЗ-37). Кадр не читает.

uniform float film_grain = 0.15;
uniform float vignette = 0.2;

float hash(vec2 p) {
	vec3 q = fract(vec3(p.xyx) * 0.1031);
	q += dot(q, q.yzx + 33.33);
	return fract((q.x + q.y) * q.z);
}

void fragment() {
	float g = hash(floor(FRAGCOORD.xy / 1.5) + floor(TIME * 24.0) * 17.0) - 0.5;
	float r = length((UV - 0.5) * vec2(1.05, 1.0));
	float edge = smoothstep(0.32, 0.85, r) * (0.25 + vignette);
	// Светлая или тёмная крупинка, затем затемнение краёв поверх неё.
	float grain = abs(g) * film_grain * (g > 0.0 ? 0.22 : 0.9);
	float light = g > 0.0 ? 0.6 * grain * (1.0 - edge) : 0.0;
	float alpha = 1.0 - (1.0 - grain) * (1.0 - edge);
	COLOR = vec4(vec3(light / max(alpha, 0.001)), alpha);
}
