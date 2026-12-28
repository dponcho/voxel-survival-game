shader_type spatial;
// The edges of the block under the crosshair. They are thin strips that turn towards the
// screen, and no real lines: after lines, Intel's OpenGL driver for the HD 620 sometimes
// draws nothing more, and most of the world vanished for as long as the player looked that way.
render_mode unshaded, shadows_disabled, fog_disabled, cull_disabled, depth_draw_never;
uniform float width = 2.5; // In pixels.
const float NEAREST = 0.06; // Just beyond where the camera begins to see.

void vertex() {
	// U is the side of the edge this corner lies on. V says where the edge goes from here:
	// 1 to 3 along an axis, or back along it if negative.
	vec3 along = vec3(equal(ivec3(int(round(abs(UV.y)))), ivec3(1, 2, 3))) * sign(UV.y);
	// A little nearer than the block, so that its faces do not hide half of a strip.
	vec3 here = (MODELVIEW_MATRIX * vec4(VERTEX, 1.0)).xyz * (1.0 - 1.0 / 256.0);
	vec3 there = (MODELVIEW_MATRIX * vec4(VERTEX + along, 1.0)).xyz * (1.0 - 1.0 / 256.0);
	if (here.z > -NEAREST && there.z < here.z) here = mix(here, there, clamp((-NEAREST - here.z) / (there.z - here.z), 0.0, 1.0));
	if (there.z > -NEAREST && here.z < there.z) there = mix(there, here, clamp((-NEAREST - there.z) / (here.z - there.z), 0.0, 1.0));
	vec4 from = PROJECTION_MATRIX * vec4(here, 1.0);
	vec4 to = PROJECTION_MATRIX * vec4(there, 1.0);
	vec2 way = (to.xy / to.w - from.xy / from.w) * VIEWPORT_SIZE;
	way = length(way) > 0.001 ? normalize(way) : vec2(1.0, 0.0);
	from.xy += vec2(-way.y, way.x) * UV.x * width / VIEWPORT_SIZE * from.w;
	POSITION = from;
}

void fragment() {
	ALBEDO = vec3(0.0);
	ALPHA = 0.45;
}
