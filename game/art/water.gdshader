shader_type spatial;
// Water, seen from above and from below. Its film has 32 pictures of 8 x 8 blocks each.
render_mode unshaded, shadows_disabled, fog_disabled, cull_disabled, depth_draw_never;
#include "res://art/light.gdshaderinc"
uniform sampler2DArray film : source_color, filter_nearest_mipmap, repeat_enable;
varying flat float picture;
varying vec4 light;

void vertex() {
	// V is 64 higher where the water runs. There it follows the current.
	if (UV.y >= 64.0) UV.y = (UV.y - 64.0) * 0.7 - 1.3 * TIME;
	float u;
	light = take_light(UV.x, u);
	light.rgb *= COLOR.a;
	UV = vec2(u, UV.y) / 8.0;
	picture = floor(mod(TIME * 7.0, 32.0));
}

void fragment() {
	ALBEDO = through_air(texture(film, vec3(UV, picture)).rgb * COLOR.rgb * light.rgb, length(VERTEX), light.a);
	ALPHA = 0.72;
}
