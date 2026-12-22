extends RefCounted

# The pictures of all blocks and the three materials they are drawn with. The
# pictures are original and come from tools/art.
const TILE := 16
const ICON := 32
const ACROSS := 16 # Pictures in one row of either file.
const SHADERS: Array[String] = ["solid", "cutout", "water"]

var materials: Array[Material] = [] # In the order CairnMesher asks for them.
var icons: ImageTexture # One per block, for the screen.

func _init() -> void:
	var sheet := _read("blocks")
	var layers: Array[Image] = []
	for number: int in range(CairnWorld.list_tiles().size()):
		layers.append(_shrink(sheet.get_region(Rect2i(number % ACROSS * TILE, number / ACROSS * TILE, TILE, TILE))))
	var pictures := Texture2DArray.new()
	pictures.create_from_images(layers)
	for name: String in SHADERS:
		var material := ShaderMaterial.new()
		material.shader = load("res://art/%s.gdshader" % name)
		material.set_shader_parameter("pictures", pictures)
		materials.append(material)
	icons = ImageTexture.create_from_image(_read("icons"))

func set_light(color: Color) -> void:
	for material: ShaderMaterial in materials: material.set_shader_parameter("light", color)

static func icon_region(block: int) -> Rect2:
	return Rect2(block % ACROSS * ICON, block / ACROSS * ICON, ICON, ICON)

static func _read(name: String) -> Image:
	var image := Image.new()
	if image.load_png_from_buffer(FileAccess.get_file_as_bytes("res://art/%s.png" % name)) != OK: push_error("The pictures cannot be read")
	image.convert(Image.FORMAT_RGBA8)
	return image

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
