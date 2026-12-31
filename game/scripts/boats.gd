extends Node3D

# A boat is part of the saved world even when its owner leaves. Only the
# occupied one takes input. The terrain owns collision, as it does on foot.
const Items = preload("res://scripts/items.gd")
const World = preload("res://scripts/explore_world.gd")
const Sounds = preload("res://scripts/sounds.gd")
const LIMIT := 64
const SEAT := Vector3(0, 0.24, 0)
const HULL := AABB(Vector3(-0.74, 0, -0.74), Vector3(1.48, 0.56, 1.48))
static var FIRST := Items.find("Oak boat")
static var LAST := Items.find("Mangrove boat")

class Boat:
	var item: int
	var dimension: int
	var keel: Vector3
	var yaw: float
	var speed := Vector3.ZERO
	var hull: MeshInstance3D
	var stroke := 0.0

var fleet: Array[Boat] = []
var riding: Boat
var shapes := {}
var dirty := false

static func carries(item: int) -> bool:
	return item >= FIRST and item <= LAST

func describe() -> Array:
	var rows := []
	for b: Boat in fleet:
		rows.append([b.item, b.dimension, b.keel.x, b.keel.y, b.keel.z, b.yaw, b == riding])
	return rows

func restore(rows: Array, dimension: int) -> void:
	for row: Variant in rows:
		if not row is Array or row.size() != 7 or not carries(int(row[0])): continue
		if fleet.size() >= LIMIT: break
		var b := Boat.new()
		b.item = int(row[0])
		b.dimension = int(row[1])
		b.keel = Vector3(row[2], row[3], row[4])
		b.yaw = float(row[5])
		if not b.keel.is_finite() or not is_finite(b.yaw) or b.dimension < 0 or b.dimension > 2: continue
		fleet.append(b)
		if bool(row[6]) and dimension == b.dimension: riding = b

# Cut the hull, gunwales, benches and oars from the actual planks. The
# boards share the terrain material and the hull uses a single surface.
static func _board(tool: SurfaceTool, plank: Mesh, centre: Vector3, size: Vector3) -> void:
	tool.append_from(plank, 0, Transform3D(Basis.from_scale(size), centre - size * 0.5))

func _build(b: Boat, game: Node3D) -> void:
	if not shapes.has(b.item):
		var wood := Items.find(Items.name_of(b.item).replace(" boat", " planks"))
		var plank := CairnMesher.make_block(wood, Vector2i(15, 0))
		var hull := SurfaceTool.new()
		_board(hull, plank, Vector3(0, 0.065, 0), Vector3(0.88, 0.13, 1.28))
		for side: int in [-1, 1]:
			_board(hull, plank, Vector3(0.445 * side, 0.235, 0), Vector3(0.10, 0.37, 1.28))
			_board(hull, plank, Vector3(0.47 * side, 0.445, 0), Vector3(0.12, 0.06, 1.40))
			_board(hull, plank, Vector3(0, 0.29, 0.655 * side), Vector3(0.88, 0.43, 0.10))
			_board(hull, plank, Vector3(0, 0.515, 0.665 * side), Vector3(0.89, 0.05, 0.15))
			_board(hull, plank, Vector3(0, 0.285, 0.36 * side), Vector3(0.8, 0.075, 0.25))
		var oar := SurfaceTool.new()
		_board(oar, plank, Vector3(0.18, 0, 0), Vector3(0.94, 0.055, 0.055))
		_board(oar, plank, Vector3(0.71, 0, 0), Vector3(0.31, 0.065, 0.15))
		shapes[b.item] = [hull.commit(), oar.commit()]
	b.hull = MeshInstance3D.new()
	b.hull.mesh = shapes[b.item][0]
	b.hull.material_override = game.art.materials[0]
	add_child(b.hull)
	for side: int in [-1, 1]:
		var oar := MeshInstance3D.new()
		oar.mesh = shapes[b.item][1]
		oar.material_override = game.art.materials[0]
		oar.position = Vector3(side * 0.48, 0.48, 0)
		b.hull.add_child(oar)

func _show(b: Boat, game: Node3D) -> void:
	if b.hull == null: _build(b, game)
	b.hull.show()
	b.hull.position = b.keel
	b.hull.rotation.y = b.yaw
	for i: int in range(2):
		var side := i * 2 - 1
		var oar: MeshInstance3D = b.hull.get_child(i)
		oar.rotation = Vector3(0, (PI if i == 0 else 0.0) + side * (0.25 + sin(b.stroke) * 0.52), -0.36 + 0.23 * cos(b.stroke))

func _overlaps(dimension: int, box: AABB, except: Boat = null) -> bool:
	for b: Boat in fleet:
		if b != except and b.dimension == dimension and box.intersects(AABB(b.keel + HULL.position, HULL.size)): return true
	return false

func in_way(dimension: int, cell: Vector3i) -> bool:
	return not fleet.is_empty() and _overlaps(dimension, AABB(Vector3(cell), Vector3.ONE))

func launch(game: Node3D, slot: int) -> void:
	var cell: Vector3i = game._liquid_ahead()
	var world: World = game.world
	if cell == Vector3i.MIN or not World.BLOCKS[world.block_at(cell)].water:
		game.notice("Aim at the surface of the water")
		return
	if fleet.size() >= LIMIT:
		game.notice("Pick up a boat before launching another")
		return
	var keel := Vector3(cell) + Vector3(0.5, 0.65, 0.5)
	var box := AABB(keel + HULL.position, HULL.size)
	if World.BLOCKS[world.block_at(cell + Vector3i.UP)].water or not world.is_loaded(box.grow(0.1)) or _overlaps(world.blocks.dimension, box) or world.blocks.move_boat(world.terrain, keel, Vector3.ZERO, false) == null:
		game.notice("A boat needs open water and room on each side")
		return
	var b := Boat.new()
	b.keel = keel
	b.dimension = world.blocks.dimension
	b.item = game.bag.slots[slot].x
	b.yaw = game.camera.rotation.y
	game.bag.use(slot)
	fleet.append(b)
	dirty = true
	_show(b, game)
	game.strike_with(slot)
	Sounds.play_at("splash", b.keel)
	game.notice("Right-click to board · Left-click to pick up", 3)

# Only take the click if the hull is closer than a wall or a creature.
func interact(game: Node3D, collect: bool) -> bool:
	if riding != null or fleet.is_empty(): return false
	var eye: Vector3 = game.camera.position
	var reach: float = game.target.distance if game.target != null else game.REACH
	if game.fight.has_prey(): reach = minf(reach, game.fight.ahead_m)
	var nearest: Boat
	for b: Boat in fleet:
		if b.dimension != game.world.blocks.dimension or b.hull == null or not b.hull.visible: continue
		var hit: Variant = AABB(b.keel + HULL.position, HULL.size).intersects_ray(eye, -game.camera.basis.z)
		if hit != null and eye.distance_to(hit) < reach:
			nearest = b
			reach = eye.distance_to(hit)
	if nearest == null: return false
	if collect:
		if game.bag.add(Vector3i(nearest.item, 1, 0), game.slot).y > 0:
			game.notice("Make room in your bag first")
			return true
		nearest.hull.queue_free()
		fleet.erase(nearest)
		Sounds.play("pop")
		game.hand.strike()
	elif game.world.blocks.move_boat(game.world.terrain, nearest.keel, Vector3.ZERO, true) == null:
		game.notice("There isn't room to board here")
		return true
	else:
		riding = nearest
		game.player = nearest.keel + SEAT
		game.survival.fallen = 0
		game.flying = false
		game.vertical = 0
		game._sync_pose()
		game.notice("W / S to row · A / D to turn · Shift to leave", 4)
	dirty = true
	return true

func leave() -> void:
	if riding == null: return
	riding.speed = Vector3.ZERO
	riding = null
	dirty = true

# The passenger leaves in the current cell. No teleport across a bank or wall.
func live(game: Node3D, delta: float) -> bool:
	if riding != null and (game.sneaking or game.rest.is_down() or game.player.distance_squared_to(riding.keel) > 4 or riding.dimension != game.world.blocks.dimension):
		leave()
	for b: Boat in fleet:
		if b.dimension != game.world.blocks.dimension or game.player.distance_squared_to(b.keel) > 96 * 96 or not game.world.is_loaded(AABB(b.keel + HULL.position, HULL.size).grow(0.5)):
			if b.hull != null: b.hull.hide()
			continue
		_row(b, game, delta)
		_show(b, game)
	if riding == null: return false
	game.eye_m = move_toward(game.eye_m, 1.0, delta * 4)
	game.flying = false
	game.in_water = false
	game.grounded = false
	game.runs = false
	game.vertical = 0.0
	game.motion = riding.speed
	var step: Vector3 = riding.keel + SEAT - game.player
	game.player += step
	game.survival.follow(step, delta)
	game.survival.fallen = 0
	game._sync_pose()
	return true

func _row(b: Boat, game: Node3D, delta: float) -> void:
	var world: World = game.world
	var cell := Vector3i(b.keel.floor())
	var water: Dictionary = World.BLOCKS[world.block_at(cell)]
	var afloat: bool = water.water
	var rowing := b == riding and afloat
	if rowing: b.yaw -= game.wish.x * delta * 2.1
	var effort: float = -game.wish.y if rowing else 0.0
	var goal := Vector3.FORWARD.rotated(Vector3.UP, b.yaw) * effort * (7.8 if effort > 0 else 2.6)
	var speed := Vector3(b.speed.x, 0, b.speed.z).move_toward(goal, delta * (5.8 if afloat else 25.0))
	if afloat:
		var surface := cell.y + (1.0 if World.BLOCKS[world.block_at(cell + Vector3i.UP)].water else float(water.level))
		speed.y = clampf((surface - 0.24 - b.keel.y) * 10, -3, 3)
	else: speed.y = maxf(-14, b.speed.y - 18 * delta)
	if rowing and (effort != 0 or game.wish.x != 0):
		var before := b.stroke
		b.stroke = fmod(b.stroke + 6 * delta, TAU)
		if b.stroke < before: Sounds.play_at("swim", b.keel)
	var moved: Variant = world.blocks.move_boat(world.terrain, b.keel, speed * delta, b == riding)
	if moved == null:
		if b == riding: leave()
		return
	var step: Vector3 = moved
	if _overlaps(b.dimension, AABB(b.keel + HULL.position + step, HULL.size), b): step = Vector3.ZERO
	b.speed = step / delta
	b.keel += step
