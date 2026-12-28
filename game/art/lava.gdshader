shader_type spatial;
// Lava. It glows by itself, moves slowly and cannot be looked into. Its film is made like that of water.
render_mode unshaded, shadows_disabled, fog_disabled;
#include "res://art/light.gdshaderinc"
uniform sampler2DArray film : source_color, filter_nearest_mipmap, repeat_enable;
varying flat float picture;
varying float inside;

void vertex() {
	if (UV.y >= 64.0) UV.y = (UV.y - 64.0) * 0.7 - 0.3 * TIME;
	float u;
	inside = take_light(UV.x, u).a;
	UV = vec2(u, UV.y) / 8.0;
	picture = floor(mod(TIME * 5.0, 32.0));
}

void fragment() {
	ALBEDO = through_air(texture(film, vec3(UV, picture)).rgb, length(VERTEX), inside);
}
