shader_type spatial;
render_mode unshaded, blend_add, cull_disabled, depth_draw_never, shadows_disabled, fog_disabled;
// Луч фонарика в пыльном воздухе. Дешёвый конус вместо объёмного тумана.

uniform sampler2D noise_tex : repeat_enable;
uniform float strength = 1.0;

void fragment() {
	float along = UV.y;
	float edge = pow(abs(dot(normalize(NORMAL), normalize(VIEW))), 2.5);
	float n = texture(noise_tex, vec2(UV.x * 2.0 + TIME * 0.015, along * 0.8 - TIME * 0.03)).r;
	float fade = smoothstep(0.0, 0.06, along) * pow(1.0 - along, 2.5);
	ALBEDO = vec3(1.0, 0.93, 0.8);
	ALPHA = edge * fade * mix(0.4, 1.2, n) * strength;
}
