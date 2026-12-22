shader_type spatial;
// Plants and other pictures with gaps, seen from both sides.
render_mode unshaded, shadows_disabled, cull_disabled;
uniform sampler2DArray pictures : source_color, filter_nearest_mipmap, repeat_enable;
uniform vec3 light : source_color = vec3(1.0);
varying flat float picture;

void vertex() {
	picture = floor(UV.y / 64.0);
	UV.y -= picture * 64.0;
}

void fragment() {
	vec4 texel = texture(pictures, vec3(UV, picture));
	if (texel.a < 0.5) discard;
	ALBEDO = texel.rgb * COLOR.rgb * light * COLOR.a;
}
