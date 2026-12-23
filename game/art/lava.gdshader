shader_type spatial;
// Lava. It glows by itself, moves slowly and cannot be looked into. Its film is made like that of water.
render_mode unshaded, shadows_disabled;
uniform sampler2DArray film : source_color, filter_nearest_mipmap, repeat_enable;
varying flat float picture;

void vertex() {
	if (UV.y >= 64.0) UV.y = (UV.y - 64.0) * 0.7 - 0.3 * TIME;
	UV /= 8.0;
	picture = floor(mod(TIME * 5.0, 32.0));
}

void fragment() {
	ALBEDO = texture(film, vec3(UV, picture)).rgb;
}
