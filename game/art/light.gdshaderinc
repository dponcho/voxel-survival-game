// How the world is lit, much as in Java Edition. Sunlight and lamplight are worked out
// together with the faces and come in their corners. What they look like at this hour is
// decided here, so that night falls without any new faces.
uniform vec3 daylight = vec3(1.0); // What full sunlight looks like now.
uniform vec3 twilight = vec3(0.0); // What there is even where no light gets.
uniform float brightness = 0.5; // How much lighter dark places are to look.
// Everything fades into the air until nothing more is drawn. To eyes that are in the dark
// themselves, the air is dark too, but only where no daylight gets: they see out of a cave.
uniform vec3 air = vec3(0.0);
uniform vec2 air_m = vec2(80.0, 100.0); // Where that begins and where it ends.
uniform vec3 cave_air = vec3(0.0);
uniform vec2 cave_air_m = vec2(40.0, 96.0);
uniform float gloom = 0.0; // From 0 to 1, how dark it is around the eyes.

float strength(float level) {
	return level / (4.0 - 3.0 * level);
}

// U holds the light at this corner above the place in the picture, which comes back. The
// alpha of the light says how dark the air in front of this corner is.
vec4 take_light(float light_and_u, out float u) {
	float both = floor(light_and_u / 64.0);
	u = light_and_u - both * 64.0;
	float sun = mod(both, 64.0) / 60.0;
	float inside = gloom * (1.0 - clamp(sun * 4.0, 0.0, 1.0));
	float lamp = 1.5 * strength(floor(both / 64.0) / 60.0);
	// Weak lamplight is orange, strong lamplight nearly white.
	vec3 glow = lamp * vec3(1.0, 0.36 * lamp + 0.64, 0.6 * lamp * lamp + 0.4);
	vec3 light = mix(min(twilight + daylight * strength(sun) + glow, vec3(1.0)), vec3(0.75), 0.04);
	vec3 dark = 1.0 - light;
	return vec4(mix(mix(light, 1.0 - dark * dark * dark * dark, brightness), vec3(0.75), 0.04), inside);
}

vec3 through_air(vec3 colour, float away_m, float inside) {
	vec2 span = mix(air_m, cave_air_m, inside);
	return mix(colour, mix(air, cave_air, inside), smoothstep(span.x, span.y, away_m));
}
