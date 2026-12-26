shader_type spatial;
// The film of a portal, seen from both sides. It shines by itself. Its pictures are made like those of water.
render_mode unshaded, shadows_disabled, fog_disabled, cull_disabled, depth_draw_never;
#include "res://art/light.gdshaderinc"
uniform sampler2DArray film : source_color, filter_nearest_mipmap, repeat_enable;
varying flat float picture;
varying float inside;

void vertex() {
	float u;
	inside = take_light(UV.x, u).a;
	UV = vec2(u, UV.y) / 8.0;
	picture = floor(mod(TIME * 9.0, 32.0));
}

void fragment() {
	vec3 colour = texture(film, vec3(UV, picture)).rgb;
	ALBEDO = through_air(colour, length(VERTEX), inside);
	ALPHA = 0.55 + 0.4 * max(colour.r, colour.g);
}
