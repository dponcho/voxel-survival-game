shader_type spatial;
// The dome behind everything. It gets lighter towards the horizon, where it has the colour
// of the fog, and burns where the sun rises and sets.
render_mode unshaded, shadows_disabled, fog_disabled, cull_disabled, depth_draw_never;
#include "res://art/sky.gdshaderinc"
uniform vec3 zenith = vec3(0.4, 0.6, 0.9);
uniform vec3 horizon = vec3(0.7, 0.8, 0.9);
uniform vec3 cave_air = vec3(0.0);
uniform vec4 fire = vec4(0.0); // The colour of dawn and dusk, and how strong it is.
uniform vec3 sun = vec3(0.0, 1.0, 0.0); // The way to it.
uniform float distance_m = 100.0;
varying vec3 way;

void vertex() {
	way = VERTEX;
	// Around the eye, wherever that is.
	POSITION = PROJECTION_MATRIX * vec4(mat3(VIEW_MATRIX) * VERTEX * distance_m, 1.0);
}

void fragment() {
	vec3 to = normalize(way);
	vec3 colour = mix(horizon, zenith, smoothstep(0.02, 0.55, to.y));
	float towards = clamp(dot(normalize(to.xz + vec2(0.0001)), normalize(sun.xz + vec2(0.0001))) * 0.5 + 0.5, 0.0, 1.0);
	colour = mix(colour, fire.rgb, fire.a * towards * towards * (1.0 - smoothstep(0.0, 0.45, abs(to.y))));
	ALBEDO = mix(colour, cave_air, buried(to));
}
