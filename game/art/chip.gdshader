shader_type spatial;
// Small pieces of a block that fly around, and smoke, sparks and the like. Each is a square
// that faces the player and shows 4 x 4 pixels of a picture, 8 x 8 or all of it.
render_mode unshaded, shadows_disabled, fog_disabled, cull_disabled;
#include "res://art/light.gdshaderinc"
uniform sampler2DArray pictures : source_color, filter_nearest_mipmap, repeat_enable;
varying flat float picture;
varying vec4 light;

void vertex() {
	picture = INSTANCE_CUSTOM.x;
	float zoom = floor(INSTANCE_CUSTOM.y / 256.0), corner = INSTANCE_CUSTOM.y - zoom * 256.0;
	vec2 piece = vec2(mod(corner, 16.0), floor(corner / 16.0));
	float u;
	light = take_light(64.0 * (INSTANCE_CUSTOM.z + 64.0 * INSTANCE_CUSTOM.w), u);
	UV = (piece + vec2(VERTEX.x + 1.0, 1.0 - VERTEX.y) * 1.996 * exp2(zoom)) / 16.0;
	vec3 middle = (MODELVIEW_MATRIX * vec4(0.0, 0.0, 0.0, 1.0)).xyz;
	POSITION = PROJECTION_MATRIX * vec4(middle + vec3(VERTEX.xy * length(MODEL_MATRIX[0].xyz), 0.0), 1.0);
	VERTEX = middle;
}

void fragment() {
	vec4 texel = texture(pictures, vec3(UV, picture));
	if (texel.a < 0.4) discard;
	ALBEDO = through_air(texel.rgb * COLOR.rgb * light.rgb * COLOR.a, length(VERTEX), light.a);
}
