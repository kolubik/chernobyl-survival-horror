// Отражение комнаты без второго прохода: луч до стен коробки, лампы и пятно фонарика.
uniform sampler2D noise_tex : filter_linear_mipmap, repeat_enable;
uniform vec4 lamps[5]; // xyz, яркость
uniform vec4 spot;
const vec3 LAMP_COLOR = vec3(0.70, 0.22, 0.024);

vec3 mirror(vec3 pos, vec3 dir) {
	vec3 lo = vec3(-1.5, 0.0, -16.0);
	vec3 hi = vec3(1.5, 2.8, 0.0);
	if (pos.x > 5.1) {
		lo = vec3(5.2, -0.45, -21.2);
		hi = vec3(11.2, 2.8, -9.2);
	} else if (pos.z < -16.1) {
		lo = vec3(-5.0, 0.0, -26.2);
		hi = vec3(5.0, 2.8, -16.2);
	} else if (pos.x > 1.5) {
		lo = vec3(1.5, 0.0, -10.9);
		hi = vec3(5.2, 2.2, -9.4);
	}
	dir = dir + vec3(equal(dir, vec3(0.0))) * 0.0001;
	vec3 t = (mix(lo, hi, step(vec3(0.0), dir)) - pos) / dir;
	vec3 hit = pos + dir * min(t.x, min(t.y, t.z));
	float grime = texture(noise_tex, vec2((hit.x + hit.z) * 0.45, hit.y * 0.12)).r;
	vec3 wall = vec3(0.012, 0.014, 0.015);
	vec3 glow = vec3(0.0);
	for (int i = 0; i < 5; i++) {
		vec3 inside = step(lo - 0.3, lamps[i].xyz) * step(lamps[i].xyz, hi + 0.3);
		float power = lamps[i].w * inside.x * inside.y * inside.z;
		vec3 to_lamp = lamps[i].xyz - pos;
		vec3 to_hit = lamps[i].xyz - hit;
		wall += LAMP_COLOR * power * 0.55 / (1.0 + dot(to_hit, to_hit) * 1.6);
		glow += LAMP_COLOR * power * smoothstep(0.17, 0.04, length(cross(to_lamp, dir))) * step(0.0, dot(to_lamp, dir)) * 9.0;
	}
	wall += vec3(1.0, 0.85, 0.65) * spot.w * 0.9 * smoothstep(1.8, 0.2, distance(hit, spot.xyz));
	return wall * mix(0.35, 1.3, grime) + glow;
}
