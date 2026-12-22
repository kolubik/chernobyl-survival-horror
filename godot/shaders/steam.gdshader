shader_type spatial;
render_mode unshaded, blend_mix, depth_draw_never, shadows_disabled;

uniform sampler2D noise_tex : repeat_enable;
uniform vec3 color : source_color = vec3(0.35, 0.2, 0.1);

void vertex() {
	MODELVIEW_MATRIX = VIEW_MATRIX * mat4(INV_VIEW_MATRIX[0], INV_VIEW_MATRIX[1], INV_VIEW_MATRIX[2], MODEL_MATRIX[3]);
	MODELVIEW_MATRIX = MODELVIEW_MATRIX * mat4(vec4(length(MODEL_MATRIX[0].xyz), 0.0, 0.0, 0.0), vec4(0.0, length(MODEL_MATRIX[1].xyz), 0.0, 0.0), vec4(0.0, 0.0, 1.0, 0.0), vec4(0.0, 0.0, 0.0, 1.0));
}

void fragment() {
	float d = length(UV - 0.5) * 2.0;
	float n = texture(noise_tex, UV * 0.4 + vec2(0.0, TIME * 0.05)).r;
	ALBEDO = color;
	ALPHA = smoothstep(1.0, 0.1, d) * smoothstep(0.25, 0.8, n) * COLOR.a;
}
