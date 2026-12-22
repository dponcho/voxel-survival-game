extends RefCounted

# Four original 16 px tiles in one shared opaque atlas. No file I/O, no RNG state.
static func atlas() -> ImageTexture:
	var image := Image.create(64, 16, false, Image.FORMAT_RGB8)
	var noise := RandomNumberGenerator.new()
	noise.seed = 7291
	for x: int in range(16):
		var roots := noise.randi_range(3, 6)
		for y: int in range(16):
			var stone := Color("869199")
			if (y == 4 and x < 7) or (y == 11 and x > 8): stone = Color("707b82")
			var turf := Color("84af57") if (x + 2 * y) % 9 != 0 else Color("9abd60")
			var soil := Color("956b49")
			var shade := noise.randf_range(0.88, 1.10)
			if x == 0 or y == 0: shade *= 0.94
			image.set_pixel(x, y, stone * shade)
			image.set_pixel(x + 16, y, turf * shade)
			image.set_pixel(x + 32, y, (turf if y < roots else soil) * shade)
			image.set_pixel(x + 48, y, soil * shade)
	return ImageTexture.create_from_image(image)

static func outline() -> MeshInstance3D:
	var vertices := PackedVector3Array()
	for axis: int in range(3):
		for a: float in [-0.003, 1.003]:
			for b: float in [-0.003, 1.003]:
				var corner := Vector3.ZERO
				corner[(axis + 1) % 3] = a
				corner[(axis + 2) % 3] = b
				corner[axis] = -0.003
				vertices.push_back(corner)
				corner[axis] = 1.003
				vertices.push_back(corner)
	var arrays: Array = []
	arrays.resize(Mesh.ARRAY_MAX)
	arrays[Mesh.ARRAY_VERTEX] = vertices
	var lines := ArrayMesh.new()
	lines.add_surface_from_arrays(Mesh.PRIMITIVE_LINES, arrays)
	var ink := StandardMaterial3D.new()
	ink.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	ink.albedo_color = Color("fff2ac")
	var result := MeshInstance3D.new()
	result.mesh = lines
	result.material_override = ink
	result.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	result.hide()
	return result
