shader_type canvas_item;
render_mode unshaded, blend_disabled;
// Интро и меню (ТЗ-73): все слои акта складываются в одном непрозрачном материале.
// Время, вспышки и цвета приходят из intro.gd, поэтому паузу и перемотку знает только он.

uniform sampler2D sky : source_color, filter_linear, repeat_disable;
uniform sampler2D far : source_color, filter_linear, repeat_disable;
uniform sampler2D mid : source_color, filter_linear, repeat_disable;
uniform sampler2D near : source_color, filter_linear, repeat_disable;
uniform sampler2D ash : filter_linear, repeat_enable;

uniform int act = 1;
uniform float t = 0.0;          // секунды сцены, для шума и пепла
uniform float aspect = 1.78;
uniform vec2 pan = vec2(0.0);   // сдвиг камеры: 1.0 = предел слоя
uniform float zoom = 1.05;
uniform float windows = 1.0;    // Акт I: свет в окнах
uniform float grey = 0.0;       // Акт II: консервация
uniform float dome = 0.0;       // Акт II: рост купола
uniform float flash = 0.0;
uniform vec3 pulse = vec3(0.0); // цветной отсвет купола
uniform float glitch = 0.0;
uniform float lamp = 1.0;       // Акт III: аварийная лампа
uniform vec4 shade = vec4(0.0); // цвет и доля затемнения

const vec2 BLOCK = vec2(0.555, 0.575); // Блок №4 на картинке
const float HORIZON = 0.62;
const vec2 LAMP = vec2(0.7365, 0.395);

float hash(vec2 p) {
	vec3 q = fract(vec3(p.xyx) * 0.1031);
	q += dot(q, q.yzx + 33.33);
	return fract((q.x + q.y) * q.z);
}

// Картинка 2:1 закрывает экран: на узком режутся края, на широком — верх и низ.
vec2 cover(vec2 uv) {
	vec2 k = aspect < 2.0 ? vec2(aspect * 0.5, 1.0) : vec2(1.0, 2.0 / aspect);
	vec2 centre = vec2(0.5, 0.54);
	return centre + (uv - centre) * k;
}

vec2 layer(vec2 uv, float depth) {
	vec2 centre = vec2(0.53, 0.58);
	return centre + (uv - centre) / (1.0 + (zoom - 1.0) * (0.55 + 0.45 * depth)) + pan * depth * 0.02;
}

vec3 over(vec3 base, vec4 top) {
	return mix(base, top.rgb, top.a);
}

float falling_ash(vec2 uv) {
	vec2 p = vec2(uv.x * 2.0, uv.y);
	float a = texture(ash, p * 1.3 + vec2(t * 0.012 + 0.01 * sin(t * 0.4), -t * 0.035) + pan * 0.02).r;
	float b = texture(ash, p * 0.62 + vec2(0.37 - t * 0.016, 0.2 - t * 0.055) + pan * 0.05).r;
	return a * 0.30 + b * 0.45;
}

void fragment() {
	vec2 uv = cover(UV);
	if (glitch > 0.0) {
		float row = floor(UV.y * 46.0);
		float beat = floor(t * 11.0);
		float jump = hash(vec2(row, beat));
		uv.x += ((jump - 0.5) * step(0.80, jump) * 0.10 + sin(UV.y * 90.0 + t * 25.0) * 0.0014) * glitch;
	}

	vec3 c = texture(sky, layer(uv, 0.15)).rgb;
	if (act == 1) {
		vec2 p = layer(uv, 0.45);
		c = over(c, texture(far, p));
		c += texture(mid, p).r * vec3(1.0, 0.60, 0.25) * windows;
		c = over(c, texture(near, layer(uv, 1.0)));
	} else if (act == 2) {
		vec2 p = layer(uv, 0.4);
		// До консервации кадр ночной и тёплый
		c = mix(c * vec3(0.62, 0.40, 0.30), c, grey);
		float reach = length((uv - BLOCK) * vec2(1.0, 0.62));
		if (dome > 0.0) {
			vec2 root = vec2(0.545, HORIZON + 0.02);
			vec2 boil = vec2(sin(uv.y * 21.0 + t * 0.9), cos(uv.x * 25.0 - t * 0.7)) * 0.0022;
			vec4 cloud = texture(near, root + (layer(uv, 0.25) - root) / mix(0.12, 1.12, dome) + boil);
			float halo = exp(-reach * 5.5 / (0.35 + dome));
			c += vec3(0.34, 0.075, 0.035) * halo * dome;
			c += pulse * halo * 0.55;
			float heat = max(cloud.r - cloud.b * 1.6, 0.0);
			cloud.rgb = cloud.rgb * 1.15 + pulse * (0.25 + 2.2 * heat);
			c = over(c, cloud);
		}
		vec4 plant = texture(far, p);
		vec4 tomb = texture(mid, p);
		tomb.a *= grey;
		vec4 front = vec4(over(plant.rgb, tomb), max(plant.a, tomb.a));
		front.rgb = mix(front.rgb * vec3(0.75, 0.46, 0.32), front.rgb, grey);
		front.rgb += (vec3(0.20, 0.035, 0.015) * dome + pulse * 0.16) * exp(-reach * 3.5) * front.a;
		c = over(c, front);
		// Вспышка: ядро над блоком и засветка всего неба
		float core = exp(-reach * mix(16.0, 3.0, flash));
		c += flash * (vec3(1.0, 0.86, 0.66) * core * 1.6 + vec3(0.62, 0.42, 0.28));
		c += vec3(0.5) * falling_ash(UV) * smoothstep(0.6, 1.0, dome);
	} else {
		c = over(c, texture(far, layer(uv, 0.4)));
		vec2 p = layer(uv, 0.75);
		float spot = length((p - LAMP) * vec2(2.0, 1.0));
		vec3 amber = vec3(0.85, 0.51, 0.17);
		vec4 frame = texture(near, p);
		vec4 twigs = texture(mid, layer(uv, 1.0));
		frame.rgb *= mix(0.30, 1.12, lamp);
		twigs.rgb *= mix(0.45, 1.25, lamp);
		c = over(over(c, twigs), frame);
		c += amber * lamp * (0.20 * exp(-spot * 7.0) + 0.45 * exp(-spot * 34.0));
		c += mix(vec3(0.42), amber * 1.5, exp(-spot * 6.0) * lamp) * falling_ash(UV);
	}

	// Зерно и виньетка: заодно скрывают ступеньки на тёмном небе
	c += (hash(floor(FRAGCOORD.xy / 1.5) + floor(t * 24.0) * 17.0) - 0.5) * 0.030;
	float r = length((UV - 0.5) * vec2(1.05, 1.0));
	c *= 1.0 - smoothstep(0.34, 0.88, r) * 0.55;
	COLOR = vec4(mix(clamp(c, 0.0, 1.0), shade.rgb, shade.a), 1.0);
}
