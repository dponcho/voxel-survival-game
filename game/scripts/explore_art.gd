extends RefCounted

# Original 16 px tiles in one opaque picture that all blocks share: stone, turf
# top, turf side, soil, bark, sawn wood and leaves. Distant blocks use smaller
# copies of the picture, which keeps them from flickering. So that those copies
# never mix two tiles, each tile fills a patch of 8 x 8 and blocks use its middle.
const TILES := 8
const PATCH := 8
const ATLAS_SIZE := Vector2i(TILES * PATCH, PATCH)

static func tile(index: int) -> Vector2i:
	return Vector2i(index * PATCH + PATCH / 2, PATCH / 2)

static func atlas() -> ImageTexture:
	var image := Image.create(16 * TILES, 16, false, Image.FORMAT_RGB8)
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
	noise.seed = 4177
	for x: int in range(16):
		var furrow := x % 5 == 1 or x % 7 == 3
		var gap := noise.randi_range(0, 15)
		for y: int in range(16):
			var bark := Color("4f3d2e") if furrow and absi(y - gap) > 1 else Color("6e553f")
			image.set_pixel(x + 64, y, bark * noise.randf_range(0.9, 1.1))
			var ring := maxi(absi(2 * x - 15), absi(2 * y - 15)) / 2
			var wood := Color("6e553f") if ring == 7 else (Color("c09a66") if ring % 3 != 1 else Color("a37c4d"))
			image.set_pixel(x + 80, y, wood * noise.randf_range(0.94, 1.06))
			# Dark gaps and sunlit tips, so that solid leaves still look like leaves.
			var spot := noise.randf()
			var leaf := Color("31552f") if spot < 0.24 else (Color("6d9d4e") if spot > 0.84 else Color("4c7c3f"))
			image.set_pixel(x + 96, y, leaf * noise.randf_range(0.92, 1.08))
	var picture := Image.create(16 * ATLAS_SIZE.x, 16 * ATLAS_SIZE.y, false, Image.FORMAT_RGB8)
	for x: int in range(ATLAS_SIZE.x): for y: int in range(ATLAS_SIZE.y):
		picture.blit_rect(image, Rect2i(x / PATCH * 16, 0, 16, 16), Vector2i(x, y) * 16)
	picture.generate_mipmaps()
	return ImageTexture.create_from_image(picture)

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
