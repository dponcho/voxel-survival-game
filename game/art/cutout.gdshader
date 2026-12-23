shader_type spatial;
// Plants and other pictures with gaps, seen from both sides.
render_mode unshaded, shadows_disabled, fog_disabled, cull_disabled;
#include "res://art/light.gdshaderinc"
uniform sampler2DArray pictures : source_color, filter_nearest_mipmap, repeat_enable;
varying flat float picture;
varying vec4 light;

void vertex() {
	picture = floor(UV.y / 64.0);
	UV.y -= picture * 64.0;
	float u;
	light = take_light(UV.x, u);
	light.rgb *= COLOR.a;
	UV.x = u;
}

void fragment() {
	vec4 texel = texture(pictures, vec3(UV, picture));
	if (texel.a < 0.5) discard;
	ALBEDO = through_air(texel.rgb * COLOR.rgb * light.rgb, length(VERTEX), light.a);
}
