shader_type spatial;
// Непрозрачная мутная вода (бюджет ТЗ): нормали, отражение комнаты, круги от шагов.

#include "res://shaders/room_mirror.gdshaderinc"

uniform sampler2D wave_tex : hint_normal, filter_linear_mipmap, repeat_enable;
uniform vec4 rings[6]; // x, z, возраст, сила

varying vec3 world_pos;

void vertex() {
	world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
}

void fragment() {
	vec2 p = world_pos.xz;
	vec2 slope = (texture(wave_tex, p * 0.22 + vec2(TIME * 0.012, TIME * 0.007)).xy - 0.5)
			+ (texture(wave_tex, p * 0.55 - vec2(TIME * 0.017, -TIME * 0.011)).xy - 0.5) * 0.6;
	slope *= 0.34;
	for (int i = 0; i < 6; i++) {
		vec2 away = p - rings[i].xy;
		float d = length(away);
		float front = rings[i].z * 1.1;
		float wave = sin((d - front) * 30.0) * smoothstep(0.45, 0.0, abs(d - front)) * exp(-rings[i].z * 1.5) * rings[i].w;
		slope += away / max(d, 0.02) * wave * 0.22;
	}
	vec3 normal = normalize(vec3(slope.x, 1.0, slope.y));
	vec3 view = normalize(world_pos - CAMERA_POSITION_WORLD);
	float facing = clamp(dot(-view, normal), 0.0, 1.0);
	vec3 dir = reflect(view, normal);
	dir.y = abs(dir.y);
	ALBEDO = vec3(0.014, 0.017, 0.013) * mix(0.7, 1.3, texture(noise_tex, p * 0.3 + TIME * 0.004).r);
	ROUGHNESS = 0.10;
	SPECULAR = 0.5;
	NORMAL = normalize((VIEW_MATRIX * vec4(normal, 0.0)).xyz);
	EMISSION = mirror(world_pos, dir) * mix(0.09, 1.0, pow(1.0 - facing, 3.2));
}
