shader_type spatial;
render_mode unshaded, shadows_disabled, fog_disabled, cull_disabled, depth_draw_never;
uniform float seconds;
uniform float amount;
uniform float brightness;
varying float above;
varying float opacity;
varying float snow;

vec3 scatter(vec2 column) {
	vec3 p = fract(vec3(column.xyx) * vec3(0.1031, 0.1030, 0.0973));
	p += dot(p, p.yzx + 33.33);
	return fract((p.xxy + p.yzz) * p.zyx);
}

void vertex() {
	vec2 column = MODEL_MATRIX[3].xz;
	vec3 seed = scatter(column + vec2(12.0, -8.0));
	snow = step(1.5, INSTANCE_CUSTOM.y);
	float speed = mix(14.0 + 7.0 * seed.y, 1.0 + 1.6 * seed.y, snow);
	float fall = seed.z * 12.0 - seconds * speed;
	float drop = floor((fall - CAMERA_POSITION_WORLD.y + 6.0) / 12.0);
	vec2 inset = scatter(column + vec2(drop, 17.0)).xz;
	vec3 centre;
	centre.xz = column + 0.16 + 0.68 * inset;
	centre.x += snow * 0.12 * sin(seconds * 1.8 + seed.x * 24.0);
	centre.y = fall - 12.0 * drop;
	vec3 offset = centre - CAMERA_POSITION_WORLD;
	float fade = (1.0 - smoothstep(4.5, 7.5, length(offset.xz))) * (1.0 - smoothstep(4.8, 6.0, abs(offset.y)));
	opacity = amount * fade * smoothstep(0.35, 1.3, length(offset)) * mix(0.54, 0.96, snow);
	vec3 across = INV_VIEW_MATRIX[0].xyz;
	vec3 down = mix(vec3(-0.09, 1.0, 0.0), INV_VIEW_MATRIX[1].xyz, snow);
	float size = 0.045 + seed.x * 0.05;
	vec3 point = centre + VERTEX.x * across * mix(0.023, size, snow) + VERTEX.y * down * mix(0.5 + 0.36 * seed.x, size, snow);
	above = point.y - INSTANCE_CUSTOM.x;
	POSITION = PROJECTION_MATRIX * VIEW_MATRIX * vec4(point, 1.0);
}

void fragment() {
	if (above < 0.0) discard;
	ALBEDO = mix(vec3(0.57, 0.72, 0.88), vec3(0.99, 0.99, 1.0), snow) * (0.28 + brightness * 0.72);
	ALPHA = opacity;
}
