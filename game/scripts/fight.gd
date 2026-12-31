extends RefCounted

# Hitting creatures and being hit by them, as in Java Edition: an arm that has to recover
# after every blow, bows, shields and armour. What a blow does to a creature is decided in
# core/combat.h and core/creatures.h.
const Items = preload("res://scripts/items.gd")
const World = preload("res://scripts/explore_world.gd")
const Bag = preload("res://scripts/bag.gd")
const Sounds = preload("res://scripts/sounds.gd")
const TICKS := 20.0
const REACH := 3.0 # Of a blow. What is a little farther away gets in the way of mining all the same.
const STANDS_BELOW := 3.33 # Only somebody slower than this sweeps with their sword.
const RESTING_SHARE := 0.6 # Of the usual speed, for a moment after a blow out of a sprint,
const RESTING_SECONDS := 0.25 # which lasts this long.
const THROWN := 1.5 # How fast eggs and snowballs begin, in blocks per tick,
const SHOT := 3.0 # and arrows from a bow that is fully drawn.
const LEAST_DRAWN := 0.1
const DRAWN_TICKS := 20.0
const SHIELD_TICKS := 5.0 # Until a shield is up.
const HARDEST := 8.0 # A push that throws the player this fast,
const CARRIED := 0.85 # and the share of it that suits the longer jumps here.
const JUMP := 0.42 # The start of a jump in Java Edition, in blocks per tick.
static var SPECIES: Array = CairnWorld.list_creatures()
static var BOW := Items.find("Bow")
static var SHIELD := Items.find("Shield")
static var ARROW := Items.find("Arrow")
static var PEARL := Items.find("Ender pearl")
static var THROWS: Array[int] = [Items.find("Egg"), Items.find("Snowball"), PEARL]
const PEARL_TICKS := 20.0 # Until one can throw the next one,
const PEARL_HURTS := 5.0 # and what it costs to follow one, as a fall.

var game: Node3D
var rested := INF # Ticks since the last blow, or since something else came into the hand,
var with := 0 # which was this.
var shows := false # The screen shows how far the arm has recovered.
var ahead := 0 # The creature under the crosshair, nearer than any block, or 0,
var ahead_m := INF # and how far away it is.
var species := 0
var pushed := Vector2.ZERO # How fast a blow still carries the player along, in blocks per second.
var resting := 0.0
var drawn := -1.0 # For how many ticks the player has been drawing a bow. Below 0 they are not.
var raised := -1.0 # The same for a shield.
var at := 0 # In which slot the bow or the shield is.
var since_pearl := INF # Ticks since the last pearl.

func _init(of: Node3D) -> void:
	game = of

# ---- The arm --------------------------------------------------------------

# From 0 right after a blow to 1.
func share() -> float:
	return CairnItems.recovered(game.in_hand(), rested)

# Looks for a creature under the crosshair that is nearer than the block there. If there is
# one, the player does not aim at the block.
func aim() -> void:
	ahead = 0
	ahead_m = INF
	var found: PackedFloat64Array = game.world.blocks.find_creature(game.camera.position, -game.camera.basis.z * game.REACH)
	if found.is_empty(): return
	var away: float = found[1] * game.REACH
	if game.target != null and game.target.distance < away: return
	ahead = int(found[0])
	ahead_m = away
	species = game.world.blocks.get_creature(ahead).species
	game.target = null
	game.target_block = 0

func has_prey() -> bool:
	return ahead != 0 and ahead_m <= REACH

# How far a blow goes before it meets somebody or a block.
func _reach() -> float:
	return minf(REACH, game.target.distance if game.target != null else ahead_m)

# The left button goes down. What it hits, if anything, is hit right away.
func swing() -> void:
	game.look_ahead()
	game.hand.strike()
	# A spark goes out if somebody hits it. What is behind it stays unhurt.
	if game.world.blocks.put_out_spark(game.world.terrain, game.camera.position, -game.camera.basis.z * _reach()):
		if game.survival.on: game.survival.life.strike()
		rested = 0
		shows = true
		return
	if ahead == 0 and game.target != null: return # The player begins to mine.
	if has_prey(): _strike()
	rested = 0
	shows = true

func _strike() -> void:
	var item: int = game.in_hand()
	var how := 0
	if not game.grounded and not game.flying and game.vertical < 0 and game.survival.fallen > 0 and not game.survival.touches(game.survival.SOFT): how |= CairnWorld.HOW_FALLS
	if game.runs: how |= CairnWorld.HOW_SPRINTS
	if game.grounded and Vector2(game.motion.x, game.motion.z).length() < STANDS_BELOW: how |= CairnWorld.HOW_STANDS
	var blocks: CairnWorld = game.world.blocks
	var outcome := blocks.strike(game.world.terrain, ahead, item, CairnItems.recovered(item, rested), how, game.camera.rotation.y)
	game.ears.blow(outcome)
	if outcome & CairnWorld.BLOW_SWEPT: blocks.sweep(game.player + Vector3.UP * 0.9 + Vector3.FORWARD.rotated(Vector3.UP, game.camera.rotation.y))
	if outcome & CairnWorld.BLOW_SHOVED: resting = RESTING_SECONDS
	if not outcome & CairnWorld.BLOW_HURT: return
	if game.survival.on: game.survival.life.strike()
	game.wear_out(game.slot, Items.about(item).get("blow_wear", 0))

# A block has been mined, and the arm needs a moment. Nobody has to see that.
func tire() -> void:
	rested = 0
	shows = false

# The share of the usual speed that is left.
func pace() -> float:
	return (game.survival.EATING_PACE if is_busy() else 1.0) * lerpf(1, RESTING_SHARE, resting / RESTING_SECONDS)

# The bow or the shield keeps the arms busy.
func is_busy() -> bool:
	return drawn >= 0 or raised >= 0

func is_blocking() -> bool:
	return raised >= SHIELD_TICKS

# How much narrower the view gets while a bow is drawn, from 0 to 1.
func focus() -> float:
	var part := clampf(drawn / DRAWN_TICKS, 0, 1)
	return part * part

func live(delta: float) -> void:
	rested += delta * TICKS
	since_pearl += delta * TICKS
	if with != game.in_hand():
		with = game.in_hand()
		rested = 0
	if shows and share() >= 1: shows = false
	resting = maxf(resting - delta, 0)
	pushed *= pow(0.546 if game.grounded else 0.91, delta * TICKS)
	if pushed.length() < 0.05: pushed = Vector2.ZERO
	if not is_busy(): return
	if game.bag.slots[at].x != (BOW if drawn >= 0 else SHIELD) or (at != Bag.OTHER and at != game.slot): return let_go()
	if game.placing:
		if drawn >= 0: drawn += delta * TICKS
		else: raised += delta * TICKS
		return
	if drawn >= 0: _loose()
	let_go()

# Nothing comes of it.
func let_go() -> void:
	drawn = -1
	raised = -1

# ---- What the other button does -------------------------------------------

# The player uses what is in one of their hands on the creature before them. Returns whether
# that did anything.
func use_on(slot: int) -> bool:
	if not has_prey(): return false
	var item: int = game.bag.slots[slot].x
	var outcome: int = game.world.blocks.use_on(game.world.terrain, ahead, item) if item != 0 else 0
	if outcome == 0: return false
	if outcome == -1:
		game.notice("Already fed")
		return true
	if outcome == 3 or outcome == 4:
		game.bag.use(slot)
		game.strike_with(slot)
		Sounds.play("eat")
		game.notice("Feed another nearby to breed" if outcome == 3 else "Growing faster")
		return true
	Sounds.play("strike_flint" if item == game.Portals.LIGHTER else {1: "shears", 2: "dye"}.get(outcome, "milk"))
	if outcome == 1: game.wear_out(slot, 1)
	elif outcome == 2: game.bag.use(slot)
	else: game.turn_into(outcome, slot)
	game.hand.strike()
	return true

# Draws a bow, raises a shield, throws something or puts on armour. Returns whether what is
# in this hand is good for that.
func use(slot: int) -> bool:
	var item: int = game.bag.slots[slot].x
	if item == BOW:
		drawn = 0
		at = slot
	elif item == SHIELD:
		raised = 0
		at = slot
	elif item in THROWS:
		if item == PEARL:
			if since_pearl < PEARL_TICKS: return true
			since_pearl = 0
		_send(item, THROWN, false)
		Sounds.play("throw")
		game.bag.use(slot)
		game.hand.strike()
		game.place_pause = game.NEXT_PLACE_SECONDS
	elif Items.worn_on(item) >= 0:
		var piece := Items.worn_on(item)
		var before: Vector3i = game.bag.worn[piece]
		game.bag.worn[piece] = game.bag.slots[slot]
		game.bag.slots[slot] = before
		game.ears.dress(item)
		game.placing = false
		game.hand.strike()
	else: return false
	return true

func _loose() -> void:
	var part := CairnItems.drawn(int(drawn))
	var arrow: int = game.bag.find(ARROW)
	if part < LEAST_DRAWN or arrow < 0: return
	_send(ARROW, SHOT * part, part >= 1)
	Sounds.play("bow", 1, 0.8 + 0.25 * part)
	game.bag.use(arrow)
	game.wear_out(at, 1)

# Something leaves the player's eyes and takes their own speed along.
func _send(item: int, speed: float, critical: bool) -> void:
	var own: Vector3 = game.motion / TICKS
	if game.grounded: own.y = 0
	game.world.blocks.shoot(item, game.camera.position + Vector3.DOWN * 0.1, -game.camera.basis.z, own, speed, critical)

# ---- Being hit ------------------------------------------------------------

# Everything that has hit the player since the last time.
func suffer() -> void:
	for blow: Array in game.world.blocks.take_attacks():
		var by: int = blow[0]
		if not game.survival.on or game.survival.is_dead(): continue
		if blow[4]: # The shield was in the way.
			if raised >= 0: game.wear_out(at, CairnItems.shield_wear(blow[1]))
			Sounds.play("shield")
			continue
		var hurts: bool = by != CairnLife.UNHURT and game.survival.life.hurt(by, blow[1])
		if hurts: game.survival.lean(blow[2])
		if hurts and blow[5] > 0: game.survival.life.poison(blow[5])
		if hurts and blow[6] > 0: game.survival.life.wither(blow[6])
		if hurts and blow[7] > 0: game.survival.life.catch_fire(blow[7])
		if hurts and blow[8] > 0:
			if not game.survival.life.is_lifted(): game.notice("The ground lets go of you", 4)
			game.survival.life.lift(blow[8])
		if hurts or by in [CairnLife.UNHURT, CairnLife.BURST, CairnLife.BLAST, CairnLife.DETONATION]: _push(blow[3])

func _push(way: Vector3) -> void:
	pushed = (pushed / 2 + Vector2(way.x, way.z) * TICKS * CARRIED).limit_length(HARDEST * 3)
	if way.y > 0: game.vertical = maxf(game.vertical, minf(way.y, 1.0) / JUMP * game.JUMP_SPEED)

# A pearl has come down, and whoever has thrown it is there.
func follow_pearl(place: Vector3) -> void:
	var there: Variant = game.world.blocks.make_room(game.world.terrain, place)
	if there == null or game.survival.is_dead() or game.rest.is_down(): return
	Sounds.play_at("vanish", game.player + Vector3.UP)
	game.player = there
	game.vertical = 0
	game.eye_lag = 0
	game.survival.fallen = 0
	pushed = Vector2.ZERO
	game._sync_pose()
	Sounds.play("vanish")
	if game.survival.on: game.survival.life.hurt(CairnLife.FALL, PEARL_HURTS)

# How much of the player's own will is left while something throws them.
func will() -> float:
	return clampf(1 - pushed.length() / HARDEST, 0.2, 1)

func forget() -> void:
	let_go()
	pushed = Vector2.ZERO
	resting = 0
	rested = INF
	shows = false
