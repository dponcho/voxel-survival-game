extends RefCounted

# The pictures of all blocks and items, and what they are drawn with. The pictures are
# original and come from tools/art.
const Items = preload("res://scripts/items.gd")
static var BLOCK_ICONS: int = Items.BLOCKS.map(func(b: Dictionary) -> int: return b.icon).max() + 1
const TILE := 16
const ICON := 32
const ACROSS := 16 # Pictures in one row of either file.
const STAGES := 10 # Of cracks.
const FILM := 128 # The size of one picture of a film, in pixels.
const FILM_ACROSS := 8
const SPECKS := 10 # Pictures of sparks, smoke and the like (see core/chips.h).
const BOWS := 3 # Pictures of a bow that somebody draws.
const SHADERS: Array[String] = ["solid", "cutout", "water", "lava", "portal"]

var materials: Array[Material] = [] # Of the land, in the order CairnMesher asks for them.
var thing := make_material("thing") # For what lies around or is in the hand,
var chip := make_material("chip") # and for the pieces that fly off a block.
var creature := make_material("creature") # For all parts of all creatures.
var cracks := make_material("cracks") # Over the block that is being mined.
var skin := make_material("arm") # On the player's bare arm.
var icons: ImageTexture # One per item, for the screen.
var layers: Array[Image] = [] # The pictures of the blocks, then of what is no block, then the specks, and at last the bows.
var meshes := {} # What items look like, by their numbers, as soon as one was needed.
var bows: Array[Mesh] = [] # How far a bow is drawn.
var outlines := {} # Of the blocks that the player has aimed at, by their edges, and for most of them also by their numbers.

func _init() -> void:
	_read_layers("blocks", CairnWorld.list_tiles().size())
	_read_layers("items", Items.THINGS.size())
	_read_layers("specks", SPECKS)
	_read_layers("bow", BOWS)
	for stage: int in range(BOWS): bows.append(CairnMesher.make_flat(layers.size() - BOWS + stage, layers[layers.size() - BOWS + stage]))
	var pictures := Texture2DArray.new()
	pictures.create_from_images(layers)
	for name: String in SHADERS:
		var material := make_material(name)
		if name in ["water", "lava", "portal"]: material.set_shader_parameter("film", _read_film(name))
		else: material.set_shader_parameter("pictures", pictures)
		materials.append(material)
	for material: ShaderMaterial in [thing, chip, cracks]: material.set_shader_parameter("pictures", pictures)
	var stages: Array[Image] = []
	for stage: int in range(STAGES): stages.append(read_picture("cracks").get_region(Rect2i(stage * TILE, 0, TILE, TILE)))
	var spreading := Texture2DArray.new()
	spreading.create_from_images(stages)
	cracks.set_shader_parameter("cracks", spreading)
	icons = ImageTexture.create_from_image(read_picture("icons"))
	skin.set_shader_parameter("picture", ImageTexture.create_from_image(read_picture("arm")))
	creature.set_shader_parameter("pictures", ImageTexture.create_from_image(read_picture("creatures")))
	var parts := CairnWorld.list_parts()
	creature.set_shader_parameter("parts", ImageTexture.create_from_image(Image.create_from_data(parts.size() / 4, 1, false, Image.FORMAT_RGBAF, parts.to_byte_array())))

func _read_layers(name: String, count: int) -> void:
	var sheet := read_picture(name)
	for number: int in range(count): layers.append(_shrink(sheet.get_region(Rect2i(number % ACROSS * TILE, number / ACROSS * TILE, TILE, TILE))))

# What an item looks like in the world, one block wide around its middle.
func mesh_of(item: int) -> Mesh:
	if not meshes.has(item):
		var number := CairnMesher.get_item_picture(item)
		meshes[item] = CairnMesher.make_item(item, null if number < 0 else layers[number])
	return meshes[item]

# The player's arm, 4 x 4 x 12 pixels long, from the shoulder at the top to the hand below.
static func arm() -> ArrayMesh:
	var tool := SurfaceTool.new()
	tool.begin(Mesh.PRIMITIVE_TRIANGLES)
	var add := func(corners: Array[Vector3], piece: Rect2) -> void:
		tool.set_normal((corners[2] - corners[0]).cross(corners[1] - corners[0]).normalized())
		for index: int in [0, 1, 2, 0, 2, 3]:
			tool.set_uv((piece.position + piece.size * [Vector2(0, 0), Vector2(1, 0), Vector2(1, 1), Vector2(0, 1)][index]) / TILE)
			tool.add_vertex(corners[index] / TILE)
	for side: int in range(4):
		var out := Basis(Vector3.UP, side * PI / 2)
		add.call([out * Vector3(-2, 6, 2), out * Vector3(2, 6, 2), out * Vector3(2, -6, 2), out * Vector3(-2, -6, 2)] as Array[Vector3], Rect2(side * 4, 4, 4, 12))
	add.call([Vector3(-2, -6, 2), Vector3(2, -6, 2), Vector3(2, -6, -2), Vector3(-2, -6, -2)] as Array[Vector3], Rect2(0, 0, 4, 4))
	return tool.commit()

# What full sunlight looks like now, what there is where no light gets at all, and how far
# the player has brightened up dark places, from 0 to 1.
func set_light(daylight: Vector3, twilight: Vector3, brightness: float) -> void:
	for material: ShaderMaterial in materials + [thing, chip, skin, creature]:
		material.set_shader_parameter("daylight", daylight)
		material.set_shader_parameter("twilight", twilight)
		material.set_shader_parameter("brightness", brightness)

# What the distance looks like: its colour, from where on it hides things and from where on
# it hides everything. "gloom" says how dark it is around the eyes, "cave_m" the same
# distances for places where no daylight gets.
func set_air(colour: Color, air_m: Vector2, gloom: float, cave_air: Color, cave_m: Vector2) -> void:
	for material: ShaderMaterial in materials + [thing, chip, skin, creature]:
		material.set_shader_parameter("air", colour)
		material.set_shader_parameter("air_m", air_m)
		material.set_shader_parameter("gloom", gloom)
		material.set_shader_parameter("cave_air", cave_air)
		material.set_shader_parameter("cave_air_m", cave_m)

static func make_material(shader: String) -> ShaderMaterial:
	var material := ShaderMaterial.new()
	material.shader = load("res://art/%s.gdshader" % shader)
	return material

static func icon_region(item: int) -> Rect2:
	var number: int = Items.BLOCKS[item].icon if Items.is_block(item) else BLOCK_ICONS + item - Items.FIRST
	return Rect2(number % ACROSS * ICON, number / ACROSS * ICON, ICON, ICON)

# A stack in a slot on the screen: its icon, how many there are, and how worn a tool is.
func draw_stack(on: Control, box: Rect2, stack: Vector3i, tint: Color = Color.WHITE) -> void:
	if stack.y == 0: return
	var corner := (box.position + (box.size - Vector2(ICON, ICON)) / 2).round()
	on.draw_texture_rect_region(icons, Rect2(corner, Vector2(ICON, ICON)), icon_region(stack.x), tint)
	var uses := Items.uses_of(stack.x)
	if stack.z > 0 and uses > 0:
		var left := maxf(1.0 - stack.z / float(uses), 0)
		on.draw_rect(Rect2(corner + Vector2(3, 29), Vector2(26, 4)), Color.BLACK)
		on.draw_rect(Rect2(corner + Vector2(3, 29), Vector2(ceilf(26 * left), 2)), Color.from_hsv(left / 3, 0.9, 0.95))
	if stack.y > 1:
		var font := ThemeDB.fallback_font
		var at := box.position + Vector2(0, box.size.y - 5)
		on.draw_string_outline(font, at, str(stack.y), HORIZONTAL_ALIGNMENT_RIGHT, box.size.x - 5, 14, 5, Color("101c22"))
		on.draw_string(font, at, str(stack.y), HORIZONTAL_ALIGNMENT_RIGHT, box.size.x - 5, 14, Color("fff9e5"))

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

# The mesh for the outline of a block. "edges" are those of one that joins others beside it, as
# pairs of corners. Without them it looks the same everywhere.
func outline_of(block: int, edges: PackedVector3Array = PackedVector3Array()) -> Mesh:
	var key: Variant = block if edges.is_empty() else edges
	if not outlines.has(key):
		if outlines.size() > 500: outlines.clear()
		outlines[key] = make_outline(edges_of(Items.BLOCKS[block].box) if edges.is_empty() else edges)
	return outlines[key]

static func edges_of(box: AABB) -> PackedVector3Array:
	var edges := PackedVector3Array()
	for axis: int in range(3):
		for corner: int in range(4):
			var from := box.position
			from[(axis + 1) % 3] += box.size[(axis + 1) % 3] * (corner & 1)
			from[(axis + 2) % 3] += box.size[(axis + 2) % 3] * (corner >> 1)
			var to := from
			to[axis] += box.size[axis]
			edges.append_array([from, to])
	return edges

# Every edge is a strip of two triangles that the shader spreads out. All are a little away from
# the middle of the block, so that they do not sink into its faces.
static func make_outline(edges: PackedVector3Array) -> ArrayMesh:
	var vertices := PackedVector3Array()
	var ways := PackedVector2Array()
	var colours := PackedColorArray()
	var indices := PackedInt32Array()
	var middle := Vector3.ONE / 2
	for edge: int in range(0, edges.size(), 2):
		var ends := [middle + (edges[edge] - middle) * 1.004, middle + (edges[edge + 1] - middle) * 1.004]
		var axis: int = (ends[1] - ends[0]).max_axis_index()
		for index: int in [0, 1, 2, 0, 2, 3]: indices.push_back(vertices.size() + index)
		for item: Array in [[0, 1, 1], [0, -1, 1], [1, 1, -1], [1, -1, -1]]:
			vertices.push_back(ends[item[0]])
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
	return strips

# The outline of the block that the player aims at. It is made of the same things as the
# terrain, and drawn after everything else in the world.
static func outline() -> MeshInstance3D:
	var ink := make_material("outline")
	ink.render_priority = Material.RENDER_PRIORITY_MAX
	var result := MeshInstance3D.new()
	result.mesh = make_outline(edges_of(AABB(Vector3.ZERO, Vector3.ONE)))
	result.material_override = ink
	result.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	result.hide()
	return result
