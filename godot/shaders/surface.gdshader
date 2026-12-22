shader_type spatial;
// Стены, пол, трубы. Цвет вершин — запечённое затемнение углов (вместо SSAO).

#include "res://shaders/room_mirror.gdshaderinc"

uniform sampler2D albedo_tex : source_color, filter_linear_mipmap_anisotropic, repeat_enable;
uniform sampler2D normal_tex : hint_normal, filter_linear_mipmap_anisotropic, repeat_enable;
uniform sampler2D arm_tex : filter_linear_mipmap, repeat_enable;
uniform vec3 tint : source_color = vec3(1.0);
uniform vec2 uv_scale = vec2(1.0);
uniform float normal_depth = 1.0;
uniform float puddles = 0.0; // доля луж на полу, 0..1
uniform float damp = 0.0; // сырость: потёки и низ стен

varying vec3 world_pos;

void vertex() {
	world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
}

void fragment() {
	vec2 uv = UV * uv_scale;
	vec3 albedo = texture(albedo_tex, uv).rgb * tint;
	vec3 arm = texture(arm_tex, uv).rgb;
	vec3 n = texture(normal_tex, uv).xyz;
	float large = texture(noise_tex, world_pos.xz * 0.11 + world_pos.y * 0.07).r;
	albedo *= mix(0.7, 1.15, large);

	// Потёки: шум, вытянутый по вертикали; снизу стена темнее и влажнее.
	float streak = texture(noise_tex, vec2((world_pos.x + world_pos.z) * 0.45, world_pos.y * 0.05)).r;
	float wet = damp * clamp(smoothstep(0.5, 0.75, streak) + smoothstep(0.7, 0.0, world_pos.y) * 0.8, 0.0, 1.0);

	float level = texture(noise_tex, world_pos.xz * 0.16 + 0.37).r + (arm.g - 0.5) * 0.12;
	float puddle = smoothstep(1.02 - puddles, 1.05 - puddles, level) * step(0.001, puddles);
	wet = max(wet, smoothstep(0.8 - puddles, 1.06 - puddles, level) * step(0.001, puddles) * 0.8);

	albedo *= mix(1.0, 0.5, wet);
	float roughness = mix(arm.g, arm.g * 0.45, wet);
	ALBEDO = mix(albedo, albedo * 0.45, puddle) * COLOR.r;
	ROUGHNESS = mix(roughness, 0.04, puddle);
	METALLIC = arm.b * 0.15; // отражать металлу почти нечего
	SPECULAR = mix(0.4, 0.5, puddle);
	if (puddles > 0.001) {
		float grazing = 1.0 - clamp(normalize(CAMERA_POSITION_WORLD - world_pos).y, 0.0, 1.0);
		vec2 ripple = texture(noise_tex, world_pos.xz * 0.7 + TIME * 0.01).rr - 0.5;
		vec3 dir = reflect(normalize(world_pos - CAMERA_POSITION_WORLD), normalize(vec3(ripple.x * 0.03, 1.0, ripple.y * 0.03)));
		EMISSION = mirror(world_pos, dir) * mix(0.1, 1.0, pow(grazing, 3.0)) * max(puddle, wet * 0.12);
	}
	NORMAL_MAP = mix(n, vec3(0.5, 0.5, 1.0), puddle);
	NORMAL_MAP_DEPTH = normal_depth;
	AO = mix(arm.r * COLOR.r, 1.0, puddle);
	AO_LIGHT_AFFECT = 0.4;
}
