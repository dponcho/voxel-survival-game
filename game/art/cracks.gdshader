shader_type spatial;
// The cracks in the block that is being mined. They darken its own faces, wherever its
// picture shows anything.
render_mode unshaded, shadows_disabled, fog_disabled, cull_disabled, depth_draw_never, blend_mul;
uniform sampler2DArray pictures : filter_nearest, repeat_enable;
uniform sampler2DArray cracks : filter_nearest, repeat_enable;
uniform float stage = 0.0; // From 0 to 9.
varying flat float picture;

void vertex() {
	picture = floor(UV.y / 64.0);
	UV.y -= picture * 64.0;
	UV.x = fract(UV.x / 64.0) * 64.0;
	// A little nearer than the block, in the same place on the screen.
	VERTEX = (MODELVIEW_MATRIX * vec4(VERTEX, 1.0)).xyz * (1.0 - 1.0 / 512.0);
	POSITION = PROJECTION_MATRIX * vec4(VERTEX, 1.0);
}

void fragment() {
	if (texture(pictures, vec3(UV, picture)).a < 0.4) discard;
	ALBEDO = texture(cracks, vec3(UV, stage)).rgb;
}
