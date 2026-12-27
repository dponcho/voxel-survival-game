shader_type spatial;
// The film of a portal, seen from both sides. It shines by itself. Its pictures are made like those of water.
// Films that lie flat have no red in their colour. They are windows into another sky: its clouds and stars lie
// at several depths behind them and stay there while the eye moves.
render_mode unshaded, shadows_disabled, fog_disabled, cull_disabled, depth_draw_never;
#include "res://art/light.gdshaderinc"
uniform sampler2DArray film : source_color, filter_nearest_mipmap, repeat_enable;
varying flat float picture;
varying flat vec2 sky; // Whether there is one, and whether it is that of a gateway.
varying float inside;
varying vec3 place;

const vec3 CLOUDS[4] = { vec3(0.020, 0.016, 0.050), vec3(0.030, 0.034, 0.086), vec3(0.030, 0.070, 0.120), vec3(0.072, 0.126, 0.170) };
const vec3 STARS[3] = { vec3(0.62, 1.0, 0.86), vec3(0.72, 0.62, 1.0), vec3(1.0, 0.82, 0.55) };

// From 0 to 1, always the same for the same cell.
float luck(ivec2 cell, int layer) {
	uvec2 q = uvec2(cell) * uvec2(1597334673U, 3812015801U);
	uint n = (q.x ^ q.y ^ uint(layer) * 2654435769U) * 1597334673U;
	n = (n ^ (n >> 15U)) * 2246822519U;
	return float((n ^ (n >> 13U)) >> 8U) / 16777215.0;
}

float soft(vec2 at, int layer) {
	ivec2 cell = ivec2(floor(at));
	vec2 part = smoothstep(0.0, 1.0, fract(at));
	return mix(mix(luck(cell, layer), luck(cell + ivec2(1, 0), layer), part.x), mix(luck(cell + ivec2(0, 1), layer), luck(cell + ivec2(1, 1), layer), part.x), part.y);
}

vec3 look_through(vec3 way) {
	vec2 aside = way.xz / max(abs(way.y), 0.06);
	// Clouds far away, in few tones and large pixels like everything else.
	vec2 at = floor((place.xz + aside * 14.0 + vec2(0.11, 0.05) * TIME) * 2.0) / 2.0;
	float mist = 0.65 * soft(at * 0.16, 7) + 0.35 * soft(at * 0.43 + 9.0, 8);
	vec3 colour = CLOUDS[clamp(int(mist * 6.4 - 1.4), 0, 3)] * (1.0 + 0.9 * sky.y);
	for (int layer = 0; layer < 5; layer++) {
		float depth = 1.2 + 2.1 * float(layer), turn = 0.7 + 1.9 * float(layer);
		vec2 here = mat2(vec2(cos(turn), sin(turn)), vec2(-sin(turn), cos(turn))) * (place.xz + aside * depth) + vec2(0.0, 0.045 * TIME * float(5 - layer));
		ivec2 cell = ivec2(floor(here * 9.0));
		float bright = luck(cell, layer);
		if (bright < 0.982) continue;
		float shimmer = 0.75 + 0.25 * sin(TIME * (1.0 + 3.0 * luck(cell, layer + 20)) + 40.0 * bright);
		colour += STARS[(cell.x & 3) % 3] * shimmer * (1.0 - 0.15 * float(layer)) * (0.35 + 0.65 * (bright - 0.982) / 0.018);
	}
	return min(colour, vec3(1.0));
}

void vertex() {
	float u;
	inside = take_light(UV.x, u).a;
	UV = vec2(u, UV.y) / 8.0;
	picture = floor(mod(TIME * 9.0, 32.0));
	sky = vec2(1.0 - COLOR.r, COLOR.b);
	place = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
}

void fragment() {
	if (sky.x > 0.5) {
		ALBEDO = through_air(look_through(normalize(place - CAMERA_POSITION_WORLD)), length(VERTEX), inside);
		ALPHA = 1.0;
	} else {
		vec3 colour = texture(film, vec3(UV, picture)).rgb;
		ALBEDO = through_air(colour, length(VERTEX), inside);
		ALPHA = 0.55 + 0.4 * max(colour.r, colour.g);
	}
}
