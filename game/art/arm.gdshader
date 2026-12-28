shader_type spatial;
// The player's own arm, which they see while they hold nothing.
render_mode unshaded, shadows_disabled, fog_disabled;
#include "res://art/light.gdshaderinc"
uniform sampler2D picture : source_color, filter_nearest;
uniform vec2 level = vec2(60.0, 0.0); // Sunlight and lamplight where the player is, up to 60.
varying vec4 light;

void vertex() {
	float u;
	light = take_light(64.0 * (level.x + 64.0 * level.y), u);
	light.rgb *= 0.74 + 0.26 * dot(normalize(MODELVIEW_NORMAL_MATRIX * NORMAL), normalize(vec3(-0.4, 1.0, 0.5)));
}

void fragment() {
	ALBEDO = texture(picture, UV).rgb * light.rgb;
}
