shader_type spatial;
// The boxes that creatures, arrows and flames are built from. Every copy is a cube of one unit
// that brings its place and size, a colour, how red it is after a hit, the number of its part,
// how light it is there and how white it flashes.
render_mode unshaded, shadows_disabled, fog_disabled;
#include "res://art/light.gdshaderinc"
uniform sampler2D pictures : source_color, filter_nearest; // The unfolded sides of all parts,
uniform sampler2D parts : filter_nearest; // and where each begins there, its width and 64 times its height, and its depth.
varying flat vec4 tint;
varying flat float white;
varying vec4 light;

void vertex() {
	vec4 part = texelFetch(parts, ivec2(int(INSTANCE_CUSTOM.x + 0.5), 0), 0);
	float high = floor(part.z / 64.0), wide = part.z - high * 64.0, deep = part.w;
	// From 0 to 1 across, down and to the back, a hair inside of the edges.
	vec3 at = 0.5 - VERTEX * 0.998;
	vec2 place;
	vec3 out_there;
	if (abs(NORMAL.y) > 0.5) {
		place = vec2(deep + at.x * wide + (NORMAL.y < 0.0 ? wide : 0.0), at.z * deep);
		out_there = MODEL_MATRIX[1].xyz * NORMAL.y;
	} else {
		if (NORMAL.z < -0.5) place.x = deep + at.x * wide;
		else if (NORMAL.z > 0.5) place.x = 2.0 * deep + wide + (1.0 - at.x) * wide;
		else if (NORMAL.x > 0.5) place.x = at.z * deep;
		else place.x = deep + wide + (1.0 - at.z) * deep;
		place.y = deep + at.y * high;
		out_there = abs(NORMAL.x) > 0.5 ? MODEL_MATRIX[0].xyz * NORMAL.x : MODEL_MATRIX[2].xyz * NORMAL.z;
	}
	UV = (part.xy + place) / vec2(textureSize(pictures, 0));
	out_there = normalize(out_there);
	float u;
	light = take_light(64.0 * (INSTANCE_CUSTOM.y + 64.0 * INSTANCE_CUSTOM.z), u);
	light.rgb *= min(1.0, 0.45 + 0.6 * max(dot(out_there, vec3(-0.259, 0.864, -0.432)), 0.0) + 0.25 * max(dot(out_there, vec3(0.337, 0.842, 0.421)), 0.0));
	tint = COLOR;
	white = INSTANCE_CUSTOM.w;
}

void fragment() {
	vec4 texel = texture(pictures, UV);
	if (texel.a < 0.4) discard;
	// Where the picture is not quite opaque, it shines by itself.
	vec3 colour = texel.rgb * tint.rgb * (texel.a < 0.9 || white > 1.5 ? vec3(1.0) : light.rgb);
	colour = mix(colour, light.rgb * vec3(1.0, 0.12, 0.08), 0.42 * tint.a);
	if (white < 1.5) colour = mix(colour, vec3(1.0), white);
	ALBEDO = through_air(colour, length(VERTEX), light.a);
}
