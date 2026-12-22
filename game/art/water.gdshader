shader_type spatial;
// Water, seen from above and from below.
render_mode unshaded, shadows_disabled, cull_disabled, depth_draw_never;
uniform sampler2DArray pictures : source_color, filter_nearest_mipmap, repeat_enable;
uniform vec3 light : source_color = vec3(1.0);
varying flat float picture;

void vertex() {
	picture = floor(UV.y / 64.0);
	UV.y -= picture * 64.0;
}

void fragment() {
	// The ripples move by one pixel at a time.
	vec2 drift = floor(vec2(0.7, 1.0) * TIME * 3.0) / 16.0;
	ALBEDO = texture(pictures, vec3(UV + drift, picture)).rgb * COLOR.rgb * light * COLOR.a;
	ALPHA = 0.72;
}
