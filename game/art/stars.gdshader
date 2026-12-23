shader_type spatial;
// Sun, moon and stars. They are added to the colour of the dome, and go down in the haze.
render_mode unshaded, shadows_disabled, fog_disabled, cull_disabled, depth_draw_never, blend_add;
#include "res://art/sky.gdshaderinc"
uniform sampler2D picture : source_color, filter_nearest, repeat_disable, hint_default_white;
uniform float strength = 1.0;
uniform float distance_m = 100.0;
varying vec3 way;

void vertex() {
	way = mat3(MODEL_MATRIX) * VERTEX;
	POSITION = PROJECTION_MATRIX * vec4(mat3(VIEW_MATRIX) * way * distance_m, 1.0);
}

void fragment() {
	ALBEDO = texture(picture, UV).rgb * COLOR.rgb;
	ALPHA = strength * smoothstep(-0.12, 0.02, way.y) * (1.0 - buried(way));
}
