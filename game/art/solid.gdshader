shader_type spatial;
// Solid blocks. The colour of a corner holds the biome's colour, and its alpha the shade.
render_mode unshaded, shadows_disabled, fog_disabled;
#include "res://art/light.gdshaderinc"
uniform sampler2DArray pictures : source_color, filter_nearest_mipmap, repeat_enable;
varying flat float picture;
varying vec4 light;

void vertex() {
	// V holds the number of the picture too, times 64.
	picture = floor(UV.y / 64.0);
	UV.y -= picture * 64.0;
	float u;
	light = take_light(UV.x, u);
	light.rgb *= COLOR.a;
	UV.x = u;
}

void fragment() {
	vec4 texel = texture(pictures, vec3(UV, picture));
	// Where the picture is fully opaque it takes the biome's colour.
	vec3 tint = mix(vec3(1.0), COLOR.rgb, clamp(texel.a * 2.0 - 1.0, 0.0, 1.0));
	ALBEDO = through_air(texel.rgb * tint * light.rgb, length(VERTEX), light.a);
}
