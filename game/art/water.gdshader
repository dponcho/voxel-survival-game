shader_type spatial;
// Water, seen from above and from below. Its film has 32 pictures of 8 x 8 blocks each.
render_mode unshaded, shadows_disabled, cull_disabled, depth_draw_never;
uniform sampler2DArray film : source_color, filter_nearest_mipmap, repeat_enable;
uniform vec3 light : source_color = vec3(1.0);
varying flat float picture;

void vertex() {
	// V is 64 higher where the water runs. There it follows the current.
	if (UV.y >= 64.0) UV.y = (UV.y - 64.0) * 0.7 - 1.3 * TIME;
	UV /= 8.0;
	picture = floor(mod(TIME * 7.0, 32.0));
}

void fragment() {
	ALBEDO = texture(film, vec3(UV, picture)).rgb * COLOR.rgb * light * COLOR.a;
	ALPHA = 0.72;
}
