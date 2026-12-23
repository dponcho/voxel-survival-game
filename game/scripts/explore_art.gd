extends RefCounted

# The pictures of all blocks and the materials they are drawn with. The pictures are
# original and come from tools/art.
const TILE := 16
const ICON := 32
const ACROSS := 16 # Pictures in one row of either file.
const FILM := 128 # The size of one picture of a film, in pixels.
const FILM_ACROSS := 8
const SHADERS: Array[String] = ["solid", "cutout", "water", "lava"]

var materials: Array[Material] = [] # In the order CairnMesher asks for them.
var icons: ImageTexture # One per block, for the screen.

func _init() -> void:
	var sheet := read_picture("blocks")
	var layers: Array[Image] = []
	for number: int in range(CairnWorld.list_tiles().size()):
		layers.append(_shrink(sheet.get_region(Rect2i(number % ACROSS * TILE, number / ACROSS * TILE, TILE, TILE))))
	var pictures := Texture2DArray.new()
	pictures.create_from_images(layers)
	for name: String in SHADERS:
		var material := make_material(name)
		if name in ["water", "lava"]: material.set_shader_parameter("film", _read_film(name))
		else: material.set_shader_parameter("pictures", pictures)
		materials.append(material)
	icons = ImageTexture.create_from_image(read_picture("icons"))

# What full sunlight looks like now, what there is where no light gets at all, and how far
# the player has brightened up dark places, from 0 to 1.
func set_light(daylight: Vector3, twilight: Vector3, brightness: float) -> void:
	for material: ShaderMaterial in materials:
		material.set_shader_parameter("daylight", daylight)
		material.set_shader_parameter("twilight", twilight)
		material.set_shader_parameter("brightness", brightness)

# What the distance looks like: its colour, from where on it hides things and from where on
# it hides everything. "gloom" says how dark it is around the eyes, "cave_m" the same
# distances for places where no daylight gets.
func set_air(colour: Color, air_m: Vector2, gloom: float, cave_air: Color, cave_m: Vector2) -> void:
	for material: ShaderMaterial in materials:
		material.set_shader_parameter("air", colour)
		material.set_shader_parameter("air_m", air_m)
		material.set_shader_parameter("gloom", gloom)
		material.set_shader_parameter("cave_air", cave_air)
		material.set_shader_parameter("cave_air_m", cave_m)

static func make_material(shader: String) -> ShaderMaterial:
	var material := ShaderMaterial.new()
	material.shader = load("res://art/%s.gdshader" % shader)
	return material

static func icon_region(block: int) -> Rect2:
	return Rect2(block % ACROSS * ICON, block / ACROSS * ICON, ICON, ICON)

static func read_picture(name: String) -> Image:
	var image := Image.new()
	if image.load_png_from_buffer(FileAccess.get_file_as_bytes("res://art/%s.png" % name)) != OK: push_error("The pictures cannot be read")
	image.convert(Image.FORMAT_RGBA8)
	return image

static func _read_film(name: String) -> Texture2DArray:
	var sheet := read_picture(name)
	var layers: Array[Image] = []
	for number: int in range(sheet.get_width() / FILM * sheet.get_height() / FILM):
		var picture := sheet.get_region(Rect2i(number % FILM_ACROSS * FILM, number / FILM_ACROSS * FILM, FILM, FILM))
		picture.generate_mipmaps()
		layers.append(picture)
	var film := Texture2DArray.new()
	film.create_from_images(layers)
	return film

# Adds the smaller copies that distant blocks use. Averaging would thin out plants
# until they vanish, so every copy of a picture with gaps keeps the same share of
# them.
static func _shrink(tile: Image) -> Image:
	var gaps := tile.detect_alpha() == Image.ALPHA_BIT
	if gaps: tile.fix_alpha_edges()
	tile.generate_mipmaps()
	if not gaps: return tile
	var data := tile.get_data()
	var share := 0
	for i: int in range(TILE * TILE): share += int(data[i * 4 + 3] > 127)
	for level: int in range(1, tile.get_mipmap_count() + 1):
		var start := tile.get_mipmap_offset(level)
		var size := (TILE >> level) * (TILE >> level)
		var strongest := range(size)
		strongest.sort_custom(func(a: int, b: int) -> bool: return data[start + a * 4 + 3] > data[start + b * 4 + 3])
		for i: int in range(size): data[start + strongest[i] * 4 + 3] = 255 if i < roundi(size * share / float(TILE * TILE)) else 0
	return Image.create_from_data(TILE, TILE, true, Image.FORMAT_RGBA8, data)

# The edges of a block, each a strip of two triangles that the shader spreads out. It is
# made of the same things as the terrain, and drawn after everything else in the world.
static func outline() -> MeshInstance3D:
	var vertices := PackedVector3Array()
	var ways := PackedVector2Array()
	var colours := PackedColorArray()
	var indices := PackedInt32Array()
	for axis: int in range(3):
		for a: float in [-0.002, 1.002]:
			for b: float in [-0.002, 1.002]:
				var corner := Vector3.ZERO
				corner[(axis + 1) % 3] = a
				corner[(axis + 2) % 3] = b
				for index: int in [0, 1, 2, 0, 2, 3]: indices.push_back(vertices.size() + index)
				for item: Array in [[-0.002, 1, 1], [-0.002, -1, 1], [1.002, 1, -1], [1.002, -1, -1]]:
					corner[axis] = item[0]
					vertices.push_back(corner)
					ways.push_back(Vector2(item[1], item[2] * (axis + 1)))
					colours.push_back(Color.WHITE)
	var arrays: Array = []
	arrays.resize(Mesh.ARRAY_MAX)
	arrays[Mesh.ARRAY_VERTEX] = vertices
	arrays[Mesh.ARRAY_TEX_UV] = ways
	arrays[Mesh.ARRAY_COLOR] = colours
	arrays[Mesh.ARRAY_INDEX] = indices
	var strips := ArrayMesh.new()
	strips.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, arrays)
	var ink := make_material("outline")
	ink.render_priority = Material.RENDER_PRIORITY_MAX
	var result := MeshInstance3D.new()
	result.mesh = strips
	result.material_override = ink
	result.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	result.hide()
	return result
