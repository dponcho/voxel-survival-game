shader_type spatial;
// Something that lies around or is in the player's hand. Every copy of it says how light it is there.
render_mode unshaded, shadows_disabled, fog_disabled;
#include "res://art/light.gdshaderinc"
uniform sampler2DArray pictures : source_color, filter_nearest_mipmap, repeat_enable;
varying flat float picture;
varying vec4 light;

void vertex() {
	picture = floor(UV.y / 64.0);
	UV.y -= picture * 64.0;
	float u;
	light = take_light(64.0 * (INSTANCE_CUSTOM.x + 64.0 * INSTANCE_CUSTOM.y), u);
	light.rgb *= COLOR.a;
}

void fragment() {
	vec4 texel = texture(pictures, vec3(UV, picture));
	if (texel.a < 0.4) discard;
	// Where the picture is fully opaque it takes the biome's colour.
	vec3 tint = mix(vec3(1.0), COLOR.rgb, clamp(texel.a * 2.0 - 1.0, 0.0, 1.0));
	ALBEDO = through_air(texel.rgb * tint * light.rgb, length(VERTEX), light.a);
}
