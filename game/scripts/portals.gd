extends RefCounted

# Portals between the overworld and the Nether, by the rules of Java Edition (see
# core/portals.h): lighting one with flint and steel, standing in its film, and finding the
# one on the other side, or building it. The world remembers which ones there are, and saves
# that together with the player. The way into the End is a ring of frames in a stronghold, with
# an eye in each of them, and eyes that somebody lets go fly towards the nearest one. There is
# no dragon, so the way back from there stands open, and so do gates to the islands far out.
const World = preload("res://scripts/explore_world.gd")
const Items = preload("res://scripts/items.gd")
const Sounds = preload("res://scripts/sounds.gd")
const SECONDS := 4.0 # So long one has to stand in the film. In creative mode it takes along at once.
const COOLS := 4.0 # So many times faster that is undone outside.
const REACH: Array[int] = [128, 16] # How far aside from where one comes out another portal may stand, in the overworld and in the Nether.
const EDGE_M := 40.0 # Nobody comes out closer to the edge of a world.
const GATE_SHOWS_M := 160.0 # Gates in the End are set up when somebody is so near.
static var TNT := Items.find("TNT")
static var LIGHTER := Items.find("Flint and steel")
static var FIRE_CHARGE := Items.find("Fire charge") # It lights the same, but only once.
static var EYE := Items.find("Eye of ender")
static var FRAME := Items.find("End portal frame")
static var STRONGHOLD := CairnWorld.list_structures().find("Stronghold")
static var FIRE := World.BLOCKS.find_custom(func(block: Dictionary) -> bool: return block.name == "Fire")
static var SOUL_FIRE := World.BLOCKS.find_custom(func(block: Dictionary) -> bool: return block.name == "Soul fire")
static var FEEDS_SOUL_FIRE: Array = ["Soul sand", "Soul soil"].map(Items.find)

var game: Node3D
# Those of each world. Each is X, Y and Z of its lowest block, 1 if it runs along X, its width and its height.
var known: Array = [[], [], []]
var inside := 0.0 # For how many seconds the player has stood in one.
var spent := false # They came out of it and have not left it yet.
# While the player is on the way: X, Y and Z of where they should come out, 1 if the portal behind them runs along X, and then the portal they are taken to, if there is one already.
var passage: Array = []
var enters := false # They are on the way into the End.
var way_back: Variant = null # The cell above the way out of the End, as soon as they have been near it.
var gates: Array = [] # Where the gates in the End belong: first those of the main island, and then where each of them leads.
var films: Array = [] # The cell of the film of each that they have been near, or null.
var leaps := -1 # While they are on the way to one of them, which one.
var looks := 0.0 # Until they look around for these again.

func _init(of: Node3D) -> void:
	game = of

# Strikes a light at the block before the player: fills a frame of obsidian, or sets a fire.
# Returns whether there was anything to do.
func strike(slot: int) -> bool:
	var world: World = game.world
	if game.target == null: return false
	if game.target_block == TNT:
		if not world.blocks.light_tnt(world.terrain, game.target.position):
			game.notice("The fuse wouldn't catch. Try again")
			return true
		_pay_for_fire(slot)
		return true
	var cell: Vector3i = game.target.previous_position
	if (cell - game.target.position).length_squared() != 1 or world.block_at(cell) != World.AIR: return false
	var made: Array = [] if world.blocks.dimension == CairnWorld.THE_END else world.blocks.light_portal(world.terrain, cell)
	if made.is_empty():
		var fire := SOUL_FIRE if world.block_at(cell + Vector3i.DOWN) in FEEDS_SOUL_FIRE else FIRE
		if not world.has_support(cell, fire) or world.blocks.try_edit(world.terrain, cell, World.AIR, fire) != CairnWorld.EDIT_DONE: return false
	else:
		_remember(world.blocks.dimension, made)
		Sounds.play_at("portal_light", _middle(made))
	_pay_for_fire(slot)
	return true

func _pay_for_fire(slot: int) -> void:
	if game.bag.slots[slot].x == FIRE_CHARGE:
		Sounds.play("fireball")
		game.bag.use(slot)
	else:
		Sounds.play("strike_flint")
		game.wear_out(slot, 1)
	game.strike_with(slot)

# Puts an eye into a frame, or lets it fly. Returns whether there was anything to do.
func use_eye(slot: int) -> bool:
	var world: World = game.world
	if game.target != null and game.target_block == FRAME:
		var cell: Vector3i = game.target.position
		var outcome := world.blocks.fill_frame(world.terrain, cell)
		if outcome == 0: return false
		Sounds.play_at("frame_fill", Vector3(cell) + Vector3.ONE * 0.5)
		if outcome == 2: Sounds.play("end_portal_open")
	else:
		var goal: Variant = world.blocks.find_structure(STRONGHOLD, Vector3i(game.player.floor())) if world.blocks.dimension == CairnWorld.OVERWORLD else null
		if goal == null: return false
		world.blocks.send_eye(game.player + Vector3.UP * 0.9, World.standing_on(goal))
		Sounds.play("eye_throw")
	game.bag.use(slot)
	game.strike_with(slot)
	return true

# Whether the land at the other end has to be made ready before the player arrives.
func is_under_way() -> bool:
	return enters or leaps >= 0 or not passage.is_empty()

func live(delta: float) -> void:
	_look_around(delta)
	if game.survival.touches(CairnLife.IN_POOL) and not game.rest.is_down(): return _drop_in()
	if game.survival.touches(CairnLife.IN_GATEWAY) and not game.rest.is_down(): return _leap()
	if not game.survival.touches(CairnLife.IN_PORTAL) or game.rest.is_down():
		inside = maxf(inside - COOLS * delta, 0)
		spent = false
	elif not spent:
		inside += delta
		if inside >= (SECONDS if game.survival.on else 0.0): _go_through()

# How far the player has been taken along already, from 0 to 1.
func share() -> float:
	return clampf(inside / SECONDS, 0, 1) if game.survival.on else 0.0

# The view sways a little meanwhile.
func sway() -> float:
	return share() * share() * 0.09 * sin(inside * 2.7)

# The film that lies flat takes along whoever touches it at once: into the End, and from there home.
func _drop_in() -> void:
	inside = 0
	game.close_screen()
	Sounds.play("portal_pass")
	if game.world.blocks.dimension == CairnWorld.THE_END: return game.go_home(game.Return.FROM_THE_END)
	enters = true
	game.pass_to(CairnWorld.THE_END, World.standing_on(game.blocks_of(CairnWorld.THE_END).get_arrival()))

# The film of a gate takes them to the other one that belongs to it.
func _leap() -> void:
	_find_gates()
	var nearest := -1
	for n: int in range(gates.size()):
		if gates[n] != null and (nearest < 0 or game.player.distance_squared_to(gates[n]) < game.player.distance_squared_to(gates[nearest])): nearest = n
	var there := posmod(nearest + gates.size() / 2, gates.size())
	if nearest < 0 or gates[there] == null: return
	inside = 0
	game.close_screen()
	Sounds.play("portal_pass")
	leaps = there
	game.pass_to(CairnWorld.THE_END, World.standing_on(gates[there]))

func _find_gates() -> void:
	if not gates.is_empty(): return
	gates = game.blocks_of(CairnWorld.THE_END).list_gates()
	films.resize(gates.size())

# Whoever comes near the middle of the End finds the way back there, and gates around it.
func _look_around(delta: float) -> void:
	if game.world.blocks.dimension != CairnWorld.THE_END: return
	looks -= delta
	if looks > 0: return
	looks = 1
	if way_back == null:
		var film: Variant = game.world.blocks.raise_way_back(game.world.terrain)
		if film != null: way_back = film + Vector3i.UP
	_find_gates()
	for n: int in range(gates.size()):
		if films[n] == null and gates[n] != null and game.player.distance_to(gates[n]) < GATE_SHOWS_M: films[n] = game.world.blocks.raise_gate(game.world.terrain, gates[n])

func _go_through() -> void:
	var here: int = game.world.blocks.dimension
	if here == CairnWorld.THE_END: return
	var there := CairnWorld.NETHER if here == CairnWorld.OVERWORLD else CairnWorld.OVERWORLD
	var scale := 1.0 / CairnWorld.NETHER_SCALE if there == CairnWorld.NETHER else float(CairnWorld.NETHER_SCALE)
	var room: AABB = game.blocks_of(there).get_world_bounds()
	var middle := room.get_center()
	var most := room.size / 2 - Vector3.ONE * EDGE_M
	var to := Vector3i((game.player * Vector3(scale, 1, scale)).floor())
	to.x = clampi(to.x, floori(middle.x - most.x), floori(middle.x + most.x))
	to.z = clampi(to.z, floori(middle.z - most.z), floori(middle.z + most.z))
	var film: int = game.world.block_at(Vector3i((game.player + Vector3.UP * 0.5).floor()))
	passage = [to.x, to.y, to.z, int(film != World.FILM_ALONG_Z)]
	inside = 0
	game.close_screen()
	_head_for(there)

# To the nearest portal around the end of the way, or to where one has to be built.
func _head_for(there: CairnWorld.Dimension) -> void:
	var to := Vector3i(passage[0], passage[1], passage[2])
	var best := INF
	passage.resize(4)
	for portal: Array in known[there]:
		var at := Vector3i(portal[0], portal[1], portal[2])
		if maxi(absi(at.x - to.x), absi(at.z - to.z)) > REACH[there] or (at - to).length_squared() >= best: continue
		best = (at - to).length_squared()
		passage = passage.slice(0, 4) + [portal]
	game.pass_to(there, _middle(passage[4]) if passage.size() > 4 else World.standing_on(to))

# The land at the other end is loaded. False if the way leads on, because the portal that the
# world remembers is gone.
func arrive() -> bool:
	var world: World = game.world
	var there := world.blocks.dimension
	if enters:
		enters = false
		world.blocks.raise_arrival(world.terrain)
		game.player = World.standing_on(world.blocks.get_arrival())
		game.camera.rotation = Vector3(0, PI / 2, 0) # Towards the middle of the island.
		game.unsaved_seconds = INF
		game.notice("The way back stands in the middle of the island, and gates around it lead far out", 10)
		return true
	if leaps >= 0:
		_find_gates()
		var film: Variant = world.blocks.raise_gate(world.terrain, gates[leaps])
		films[leaps] = film
		if film != null:
			# Beside it: far out with the back to the middle, and on the main island facing it.
			var out := 1 if leaps >= gates.size() / 2 else -1
			var off := Vector3i(signi(film.x), 0, 0) if absi(film.x) > absi(film.z) else Vector3i(0, 0, signi(film.z))
			game.player = World.standing_on(film + off * 2 * out)
			game.camera.rotation = Vector3(0, atan2(-off.x * out, -off.z * out), 0)
		leaps = -1
		game.unsaved_seconds = INF
		return true
	var portal: Array = passage[4] if passage.size() > 4 else []
	if not portal.is_empty() and not world.blocks.has_portal(world.terrain, portal):
		known[there].erase(portal)
		_head_for(there)
		return false
	if portal.is_empty():
		portal = world.blocks.raise_portal(world.terrain, Vector3i(passage[0], passage[1], passage[2]), passage[3] == 1)
		_remember(there, portal)
	game.player = _middle(portal)
	if portal[3] != passage[3]: game.camera.rotation.y = wrapf(game.camera.rotation.y + PI / 2, -PI, PI)
	passage = []
	spent = true
	game.unsaved_seconds = INF
	Sounds.play("portal_pass")
	return true

func _remember(dimension: int, portal: Array) -> void:
	known[dimension] = known[dimension].filter(func(other: Array) -> bool: return other.slice(0, 3) != portal.slice(0, 3)) + [portal]

# Where somebody stands who comes out of it.
static func _middle(portal: Array) -> Vector3:
	var half: float = portal[4] / 2.0
	return Vector3(portal[0] + (half if portal[3] == 1 else 0.5), portal[1] + 0.05, portal[2] + (0.5 if portal[3] == 1 else half))

func describe() -> Dictionary:
	return {"known": known, "passage": passage, "spent": spent, "enters": enters, "leaps": leaps}

func restore(saved: Dictionary) -> void:
	var whole := func(numbers: Array) -> Array: return numbers.map(func(number: Variant) -> Variant: return int(number) if not number is Array else number.map(func(each: float) -> int: return int(each)))
	if saved.has("known"): known = saved.known.map(func(some: Array) -> Array: return some.map(whole))
	passage = whole.call(saved.get("passage", []))
	spent = saved.get("spent", false)
	enters = saved.get("enters", false)
	leaps = int(saved.get("leaps", -1))
