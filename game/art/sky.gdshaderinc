// Caves are not drawn all the way. For eyes in the dark the sky is black as far up as there
// is solid ground where drawing ends, so that it does not shine through.
const int DIRECTIONS = 64; // Around the eyes, from west through north. As in sky.gd.
uniform float ground[DIRECTIONS]; // How steeply one would have to look up to see over it.
uniform float gloom = 0.0; // From 0 to 1, how dark it is around the eyes.

float buried(vec3 way) {
	if (gloom <= 0.0) return 0.0;
	float around = (atan(way.z, way.x) / TAU + 0.5) * float(DIRECTIONS);
	int left = int(floor(around)) % DIRECTIONS;
	float edge = mix(ground[left], ground[(left + 1) % DIRECTIONS], fract(around));
	return gloom * (1.0 - smoothstep(edge - 0.01, edge + 0.01, way.y / max(length(way.xz), 0.001)));
}
