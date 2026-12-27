extends RefCounted

# Tells the rules of survival (core/survival.h) what the player does and touches, eats for
# them, and remembers what the screen shows of all that. The rules count 20 ticks in a
# second. What it means for the game when somebody dies is in explore.gd.
const Items = preload("res://scripts/items.gd")
const World = preload("res://scripts/explore_world.gd")
const Sounds = preload("res://scripts/sounds.gd")
const TICKS := 20.0
const TILT_SECONDS := 0.5 # So long the view leans over after a hit,
const TILT := deg_to_rad(14) # and that far.
const LOST_SECONDS := 1.0 # Hearts that are gone can still be seen for a moment.
const SOFT := CairnLife.IN_WATER | CairnLife.CLIMBS | CairnLife.IN_BUSH | CairnLife.IN_POWDER | CairnLife.IN_WEB # Nobody falls hard into these.
const LEAST_MOVE := 0.003 # In one tick. Thorns leave alone who stays still.
const EATING_PACE := 0.2 # Of the usual speed.
const NEXT_BITE_SECONDS := 0.2
static var CHORUS := Items.find("Chorus fruit")
static var MILK := Items.find("Milk bucket")
static var POWDER := World.BLOCKS.find_custom(func(block: Dictionary) -> bool: return block.name == "Powder snow")

var game: Node3D
var on := false # Otherwise nothing hurts, and nobody gets hungry.
var life := CairnLife.new()
var feels := 0 # What the body touches: some of CairnLife.Feeling.
var fallen := 0.0 # So many blocks down since there was something to stand on or to hold on to.
var clock := 0.0 # The part of a tick that has passed.
var stood := Vector2.ZERO # Where the player was at the last tick, seen from above.
var hits := 0 # Those that the screen has shown,
var hit_ago := INF # how many seconds ago the last one was,
var leans := 1.0 # and to which side the view leans after it.
var had := float(CairnLife.FULL) # The health before it.
var meal := 0 # What the player is eating, or 0,
var meal_at := 0 # in which slot it is,
var bites := 0 # and for how many ticks.

func _init(of: Node3D) -> void:
	game = of

func touches(what: int) -> bool:
	return feels & what != 0

# The body has moved this far. A fall goes on, ends softly, or ends hard.
func follow(step: Vector3, delta: float) -> void:
	feels = game.world.blocks.feel(game.world.terrain, game.player, game.eye_m, game.grounded and not game.sneaking)
	if game.flying or touches(SOFT): fallen = 0
	else: fallen += maxf(-step.y, 0)
	if touches(CairnLife.IN_LAVA): fallen *= pow(0.5, delta * TICKS)
	if not game.grounded: return
	if fallen > 0.5: game.fields.land(Vector3i((game.player + Vector3.DOWN * 0.2).floor()), fallen)
	if on and fallen > 1:
		var before := life.get_health()
		if life.land(fallen, game.world.block_at(Vector3i((game.player + Vector3.DOWN * 0.2).floor()))): game.ears.land(before - life.get_health())
	fallen = 0

# What the way there cost. Walking costs nothing.
func tire(step: Vector3, runs: bool) -> void:
	if not on: return
	if touches(CairnLife.UNDER_WATER): life.swim(step.length())
	elif touches(CairnLife.IN_WATER): life.swim(Vector2(step.x, step.z).length())
	elif runs and game.grounded: life.sprint(Vector2(step.x, step.z).length())

# The share of the usual speed that is left to somebody who eats, fights or freezes.
func pace() -> float:
	return (1 - 0.5 * life.get_frost() / CairnLife.FROZEN) * (EATING_PACE if meal != 0 else 1.0) * game.fight.pace()

func can_run() -> bool:
	return meal == 0 and not game.fight.is_busy() and (not on or life.can_sprint())

func is_dead() -> bool:
	return on and life.is_dead()

func live(delta: float) -> void:
	hit_ago += delta
	clock = minf(clock + delta * TICKS, 3)
	while clock > 0.999: # Three steps of a sixtieth of a second are not quite one tick.
		clock -= 1
		_tick()
	if hits != life.get_hits():
		hits = life.get_hits()
		hit_ago = 0
		leans = -leans
		game.ears.hurt(life.get_harm())
	elif hit_ago > LOST_SECONDS: had = life.get_health()

# The view leans away from where a blow came from.
func lean(from: Vector3) -> void:
	var side: float = game.camera.basis.x.dot(from - game.player)
	if absf(side) > 0.05: leans = signf(side) # It turns over once more with the hit itself.

# What the player wears protects them, and wears out with every blow.
func _dress() -> void:
	var armour := 0.0
	var toughness := 0.0
	var warm := false
	var worn := life.take_wear()
	for piece: int in range(game.bag.worn.size()):
		var about := Items.about(game.bag.worn[piece].x)
		if about.is_empty(): continue
		if game.bag.wear_out(piece, worn):
			game.notice("Your %s broke" % str(about.name).to_lower(), 3)
			Sounds.play("tool_break")
			continue
		armour += about.covers
		toughness += about.toughness
		warm = warm or about.warm
	life.wear(armour, toughness, warm)

func _tick() -> void:
	var here := Vector2(game.player.x, game.player.z)
	var way := (here - stood).abs()
	stood = here
	if not on or life.is_dead(): return
	if life.is_burning() and touches(CairnLife.IN_POWDER): _melt()
	_dress()
	life.tick(feels, maxf(way.x, way.y) >= LEAST_MOVE)
	if meal != 0: _chew()

# Whoever burns goes out in powder snow, and the snow is gone.
func _melt() -> void:
	var from := Vector3i((game.player + game.BODY.position + Vector3.ONE * 0.001).floor())
	var to := Vector3i((game.player + game.BODY.end - Vector3.ONE * 0.001).floor())
	for x: int in range(from.x, to.x + 1): for y: int in range(from.y, to.y + 1): for z: int in range(from.z, to.z + 1):
		var cell := Vector3i(x, y, z)
		if game.world.block_at(cell) != POWDER: continue
		if game.world.blocks.try_edit(game.world.terrain, cell, POWDER, World.AIR) == CairnWorld.EDIT_DONE:
			game.world.blocks.burst(game.world.terrain, cell, POWDER)
			game.ears.block(cell, POWDER)

# ---- Eating ---------------------------------------------------------------

# The player holds the right button with something in one of their hands. Returns whether they eat it.
func begin_meal(at: int) -> bool:
	if not on or not life.wants(game.bag.slots[at].x): return false
	meal = game.bag.slots[at].x
	meal_at = at
	bites = 0
	return true

# From 0 to 1. Below 0 when the player is not eating at all.
func meal_share() -> float:
	return bites / float(Items.THINGS[meal - Items.FIRST].eaten_in) if meal != 0 else -1.0

func _chew() -> void:
	if not game.placing or game.bag.slots[meal_at].x != meal or (meal_at != game.slot and meal_at != game.Bag.OTHER) or life.is_dead():
		meal = 0
		return
	bites += 1
	var about: Dictionary = Items.THINGS[meal - Items.FIRST]
	if bites >= 7 and (about.eaten_in - bites) % 4 == 0:
		game.world.blocks.crumble(game.world.terrain, meal, game.camera.transform)
		Sounds.play("drink" if meal == MILK else "eat", 1.2 if bites % 8 < 4 else 0.8)
	if bites < about.eaten_in: return
	Sounds.play("burp")
	life.eat(meal, randi_range(0, 99))
	if about.leaves != 0: game.turn_into(about.leaves, meal_at)
	else: game.bag.use(meal_at)
	game.place_pause = NEXT_BITE_SECONDS
	if meal == CHORUS: _hop()
	meal = 0

# Chorus fruit takes whoever eats it to some place nearby, by the rules of Java Edition.
func _hop() -> void:
	game.place_pause = 1
	for attempt: int in range(16):
		var cell := Vector3i((game.player + Vector3(randf_range(-8, 8), randi_range(-8, 7), randf_range(-8, 8))).floor())
		if not game.world.is_loaded(AABB(Vector3(cell), Vector3.ONE)): continue
		while cell.y > game.world.bounds.position.y and not World.BLOCKS[game.world.block_at(cell + Vector3i.DOWN)].solid: cell.y -= 1
		if cell.y <= game.world.bounds.position.y or not game.world.has_room(cell): continue
		game.player = World.standing_on(cell)
		fallen = 0
		return

# ---- What the screen shows ------------------------------------------------

# How far the view leans over.
func tilt() -> float:
	var left := 1 - hit_ago / TILT_SECONDS
	return sin(pow(left, 4) * PI) * TILT * leans if left > 0 else 0.0

# The hearts light up a few times after a hit.
func blinks() -> bool:
	return hit_ago < LOST_SECONDS and int(hit_ago * TICKS / 3) % 2 == 0

# ---- Beginning anew -------------------------------------------------------

# As on the first day, for somebody who comes back.
func renew() -> void:
	life.renew()
	_forget()

# For somebody whom nothing hurts any more: no flames, no frost, and enough to breathe.
func calm() -> void:
	life.put_out()
	life.restore({"frost": 0, "air": CairnLife.BREATH, "sick": 0, "poisoned": 0, "withered": 0, "lifted": 0})
	_forget()

# What happened a moment ago does not go on.
func _forget() -> void:
	fallen = 0
	meal = 0
	hits = life.get_hits()
	hit_ago = INF
	had = life.get_health()

# For the file.
func describe() -> Dictionary:
	return {"on": on, "life": life.describe(), "fallen": fallen}

func restore(saved: Dictionary) -> void:
	on = on or saved.get("on", false) == true
	life.restore(saved.get("life", {}))
	_forget()
	fallen = maxf(float(saved.get("fallen", 0)), 0)
