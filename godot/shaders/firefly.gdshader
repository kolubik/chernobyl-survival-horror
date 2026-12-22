shader_type spatial;
// «Светляк»: обугленная плоть, фосфорно-зелёный свет из рёбер и глазниц.
// UV и UV2.x — точка в исходной позе, UV2.y — свечение, COLOR — затемнение и веса проекций.

uniform sampler2D char_tex : filter_linear_mipmap, repeat_enable; // R цвет, G высота, B затемнение
uniform float heat = 0.0; // 0 патруль, 1 охота

vec3 sample_char(vec3 p, vec3 w) {
	return texture(char_tex, p.zy * 3.1).rgb * w.x + texture(char_tex, p.xz * 3.1).rgb * w.y + texture(char_tex, p.xy * 3.1).rgb * w.z;
}

void fragment() {
	vec3 rest = vec3(UV, UV2.x);
	vec3 w = vec3(COLOR.g, COLOR.b, max(1.0 - COLOR.g - COLOR.b, 0.0)) + 0.02;
	w /= w.x + w.y + w.z;
	vec3 c = sample_char(rest, w);
	float ao = COLOR.r;
	float cavity = c.b * smoothstep(0.1, 0.7, c.g);

	vec3 n = normalize(NORMAL);
	vec3 px = dFdx(VERTEX);
	vec3 py = dFdy(VERTEX);
	vec3 r1 = cross(py, n);
	vec3 r2 = cross(n, px);
	float det = dot(px, r1);
	vec3 grad = sign(det) * (dFdx(c.g) * r1 + dFdy(c.g) * r2);
	NORMAL = normalize(abs(det) * n - grad * 0.018);

	float glow = clamp(UV2.y, 0.0, 1.5);
	float pulse = 0.8 + 0.2 * sin(TIME * mix(2.2, 9.0, heat) + rest.y * 5.0);
	float ash = smoothstep(0.55, 0.9, c.r) * 0.018;
	ALBEDO = (vec3(0.0035, 0.0032, 0.003) + c.r * c.r * vec3(0.030, 0.024, 0.020) + ash) * mix(0.35, 1.0, cavity) * mix(0.25, 1.0, ao) * (1.0 - min(glow, 1.0) * 0.8);
	ROUGHNESS = mix(0.38, 0.85, c.g);
	METALLIC = 0.0;
	SPECULAR = 0.35;
	AO = ao;
	AO_LIGHT_AFFECT = 0.3;

	vec3 green = vec3(0.30, 1.0, 0.36);
	float veins = smoothstep(0.36, 0.12, c.g) * smoothstep(0.42, 0.05, distance(rest, vec3(0.0, 1.58, 0.0)));
	float embers = smoothstep(0.22, 0.05, c.g) * (0.25 + heat);
	EMISSION = green * (glow * mix(0.15, 1.1, c.g * c.g) * mix(0.8, 1.7, heat) + veins * mix(0.25, 0.8, heat)) * pulse
			+ vec3(1.0, 0.22, 0.03) * embers * 0.35;
}
