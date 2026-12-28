extends RefCounted

# What the player hears: their own steps and doings, whatever the world has noted down (see
# core/noises.h), and what hums around them all the time. When something makes a noise, and how
# loud and high, follows Java Edition. sounds.gd plays it.
const World = preload("res://scripts/explore_world.gd")
const Items = preload("res://scripts/items.gd")
const Sounds = preload("res://scripts/sounds.gd")
const Materials = preload("res://scripts/materials.gd")
const Group = Sounds.Group
const TICKS := 20.0
const STEPS_A_METRE := 0.6 # Three on five blocks,
const DEEP_FALL := 4 # Points from which on a fall sounds bad.
# The voice of each species, by its number, and those that sound like something else.
const VOICES: Array[String] = ["cow", "pig", "sheep", "hen", "zombie", "skeleton", "spider", "smoulder", "villager", "spider", "walker", "blaze", "skeleton", "silverfish", "guard"]
const SILENT_FEET: Array[String] = ["smoulder", "villager", "walker", "blaze", "guard"] # They have nothing about them but the ground they walk on, or stay where they are.
const INSTEAD := {"silverfish_hurt": "silverfish_say", "sheep_hurt": "sheep_say", "cow_death": "cow_hurt", "pig_death": "pig_hurt", "sheep_death": "sheep_say", "hen_death": "hen_hurt", "spider_hurt": "spider_say"}
const HIGHER := {"sheep_hurt": 1.25, "sheep_death": 1.1, "cow_death": 0.85, "pig_death": 0.85, "spider_hurt": 1.2, "silverfish_hurt": 1.3} # So that one can tell them from these.
const TUNED := {"Cave spider": 1.35, "Charred skeleton": 0.78} # And those of some that are smaller or larger than others with the same voice.
const YOUNG := 1.5 # So much higher are the voices of the little ones.
const MURMURS: Array[String] = ["water", "lava", "fire", "portal"] # As they come from the world.
const DARK_SECONDS := 300.0 # Whoever has nothing but darkness around them for so long hears a cave stir.
const CAVE_M := 8 # So far away it looks for the dark,
const BEHIND := 2.0 # and the sound comes from this much farther away.
const FAR_EVERY := 4.5 # Something can be heard in the distance about this often in the Nether, in seconds.
const NETHER := {"Nether wastes": "nether_wastes", "Crimson forest": "crimson_forest", "Warped forest": "warped_forest", "Soul sand valley": "soul_valley", "Basalt deltas": "basalt_deltas"}
const HURT := {CairnLife.DROWNING: "hurt_water", CairnLife.LAVA: "hurt_fire", CairnLife.BURNING: "hurt_fire", CairnLife.FLAMES: "hurt_fire", CairnLife.MAGMA: "hurt_fire", CairnLife.CACTUS: "hurt_thorn",
	CairnLife.THORNS: "hurt_thorn", CairnLife.FREEZING: "hurt_cold", CairnLife.FIREBALL: "hurt_fire"}
const STROKE_SECONDS := 0.2 # While the player mines.
const MOST_AT_ONCE := 16 # Nobody can tell more noises apart in one moment, for example when a slope full of flowers comes loose.

var game: Node3D
var walked := 0.0 # The part of a step that the player has gone.
var stroke := 0.0 # Until the next one is heard.
var gloom := 0.0 # From 0 to 1, how long the dark has lasted. Then a cave stirs.
var clock := 0.0
var was_wet := true # Nobody has looked yet.
var was_under := false
var burnt := false
var lid := Vector3.ZERO # Of the chest that is open,
var box := "chest" # and what it sounds like.
var hummed := "" # What the land around the player hums now.
var dice := RandomNumberGenerator.new()

func _init(of: Node3D) -> void:
	game = of

# ---- Blocks -----------------------------------------------------------------

static func _middle(cell: Vector3i) -> Vector3:
	return Vector3(cell) + Vector3.ONE * 0.5

# The player puts a block down or breaks it.
func block(cell: Vector3i, number: int, loud: float = 1, pitch: float = 0.8) -> void:
	var material := Materials.OF[number]
	if not material.is_empty(): Sounds.play_at(material + "_dig", _middle(cell), loud, pitch, -1, false)
	elif number != World.AIR and World.BLOCKS[number].level == 0: Sounds.play_at("fire_out", _middle(cell), 1, 1, -1, false)

# The player digs at it.
func dig(cell: Vector3i, number: int, delta: float) -> void:
	stroke -= delta
	if stroke > 0: return
	stroke = STROKE_SECONDS
	block(cell, number, 0.25, 0.5)

# ---- The player's own body --------------------------------------------------

# They have moved so far.
func follow(step: Vector3, delta: float) -> void:
	var survival: RefCounted = game.survival
	var wet: bool = survival.touches(CairnLife.IN_WATER)
	var speed := step / maxf(delta, 0.0001) / TICKS # In blocks per tick, as Java Edition counts.
	if wet and not was_wet:
		var strength := minf(sqrt((speed.x * speed.x + speed.z * speed.z) * 0.2 + speed.y * speed.y) * 0.5, 1)
		Sounds.play("splash_big" if strength > 0.6 else "splash", 0.3 + 0.7 * strength)
	was_wet = wet
	if game.flying or (game.grounded and game.sneaking): return
	var climbs: bool = survival.touches(CairnLife.CLIMBS)
	walked += (step.length() if climbs else Vector2(step.x, step.z).length()) * STEPS_A_METRE # Bobbing in the water does not count.
	if walked <= 1: return
	if wet:
		walked = 0
		Sounds.play("swim", clampf(speed.length() / 0.25, 0.3, 1))
		return
	var feet := Vector3i((game.player + Vector3.DOWN * 0.2).floor())
	var onto: int = game.world.block_at(feet)
	if onto == World.AIR and World.BLOCKS[game.world.block_at(feet + Vector3i.DOWN)].tall: onto = game.world.block_at(feet + Vector3i.DOWN)
	var inside: int = game.world.block_at(Vector3i((game.player + Vector3.UP * 0.05).floor()))
	# Snow and moss that lie on the ground are what the foot gets into.
	if climbs or (inside != onto and Materials.OF[inside] in ["snow", "moss", "sculk", "cloth"]): onto = inside
	if onto == World.AIR or World.BLOCKS[onto].level > 0: return # In the air. The step is heard once the player lands.
	walked = 0
	if not Materials.OF[onto].is_empty(): Sounds.play(Materials.OF[onto] + "_step")

# A fall has cost so many points.
func land(points: float) -> void:
	if points <= 0: return
	Sounds.play("fall_big" if points > DEEP_FALL else "fall_small")
	var onto := Materials.OF[game.world.block_at(Vector3i((game.player + Vector3.DOWN * 0.2).floor()))]
	if not onto.is_empty(): Sounds.play(onto + "_dig", 0.5, 0.75)

func hurt(by: int) -> void:
	Sounds.play("death" if game.survival.is_dead() else HURT.get(by, "hurt"))

# What comes of a blow, as CairnWorld.strike() says it.
func blow(outcome: int) -> void:
	if not outcome & CairnWorld.BLOW_HURT: return Sounds.play("swing")
	if outcome & CairnWorld.BLOW_SHOVED: Sounds.play("blow_sprint")
	if outcome & CairnWorld.BLOW_SWEPT: Sounds.play("blow_sweep")
	if outcome & CairnWorld.BLOW_CRITICAL: Sounds.play("blow_crit")
	if not outcome & (CairnWorld.BLOW_SWEPT | CairnWorld.BLOW_CRITICAL): Sounds.play("blow" if outcome & CairnWorld.BLOW_STRONG else "blow_weak")

# A chest opens, or it falls shut again. The lids of ender chests are of stone.
func open_lid(cell: Vector3i) -> void:
	lid = _middle(cell)
	box = "vault" if World.is_vault(game.world.block_at(cell)) else "chest"
	Sounds.play_at(box + "_open", lid)

func shut_lid() -> void:
	Sounds.play_at(box + "_close", lid)

# A door, a trapdoor or a gate that was like this has been opened or shut.
func swing(cell: Vector3i, number: int) -> void:
	Sounds.play_at("%s_%s" % [World.BLOCKS[number].opens, "close" if World.BLOCKS[number].open else "open"], _middle(cell))

# A piece of armour is put on.
func dress(item: int) -> void:
	var about := Items.about(item)
	if about.get("covers", 0) == 0: return
	for material: Array in [["Leather", "cloth"], ["Iron", "iron"], ["Gold", "gold"], ["Diamond", "diamond"], ["", "iron"]]:
		if not str(about.name).begins_with(material[0]): continue
		Sounds.play("wear_" + material[1])
		return

# ---- The world --------------------------------------------------------------

# For every tick that the world goes on.
func live(delta: float) -> void:
	for noise: Array in game.world.blocks.take_noises().slice(0, MOST_AT_ONCE): _hear(noise[0], noise[1], noise[2], noise[3], noise[4], noise[5])
	var under: bool = game.head_under != 0 and World.BLOCKS[game.head_under].water
	if under != was_under: Sounds.play("dive" if under else "surface")
	was_under = under
	var burns: bool = game.survival.on and game.survival.life.is_burning()
	if burnt and not burns and game.survival.touches(CairnLife.IN_WATER | CairnLife.IN_POWDER): Sounds.play("fire_out")
	burnt = burns
	clock += delta
	if clock < 0.25: return
	_listen(clock)
	clock = 0

func _hear(what: int, kind: int, onto: int, young: bool, place: Vector3, strength: float) -> void:
	var pitch := YOUNG if young else 1.0
	if what <= CairnWorld.NOISE_STEPS: pitch *= TUNED.get(game.Fight.SPECIES[kind].name, 1.0)
	match what:
		CairnWorld.NOISE_SAYS: _speak(VOICES[kind] + "_say", place, pitch)
		CairnWorld.NOISE_HURTS: _speak(VOICES[kind] + "_hurt", place, pitch)
		CairnWorld.NOISE_DIES: _speak(VOICES[kind] + "_death", place, pitch)
		CairnWorld.NOISE_HISSES: Sounds.play_at("smoulder_fuse", place)
		CairnWorld.NOISE_STEPS:
			if not VOICES[kind] in SILENT_FEET: Sounds.play_at(VOICES[kind] + "_step", place, 1, pitch)
			elif not Materials.OF[onto].is_empty(): Sounds.play_at(Materials.OF[onto] + "_step", place, 1, 1, _group_of(kind))
		CairnWorld.NOISE_SHOOTS: Sounds.play_at({"blaze": "fireball", "guard": "guard_shoot"}.get(VOICES[kind], "bow"), place, 1, 0.95, Group.MONSTERS)
		CairnWorld.NOISE_SCREAMS: Sounds.play_at("walker_stare", place)
		CairnWorld.NOISE_VANISHES: Sounds.play_at("vanish", place)
		CairnWorld.NOISE_SHATTERS: Sounds.play_at("eye_break", place)
		CairnWorld.NOISE_OPENS: Sounds.play_at("guard_open", place)
		CairnWorld.NOISE_SHUTS: Sounds.play_at("guard_close", place)
		CairnWorld.NOISE_FADES: Sounds.play_at("spark_break" if strength > 0 else "spark_hit", place)
		CairnWorld.NOISE_LAYS: Sounds.play_at("egg", place)
		CairnWorld.NOISE_FALLS: Sounds.play_at("fall_big" if strength > DEEP_FALL else "fall_small", place, 1, 1, _group_of(kind))
		CairnWorld.NOISE_SPLASHES: if strength > 0.07: Sounds.play_at("splash", place, minf(strength * 3, 1), 1, _group_of(kind))
		CairnWorld.NOISE_GOES_OUT: Sounds.play_at("fire_out", place)
		CairnWorld.NOISE_BREAKS: if not Materials.OF[kind].is_empty(): Sounds.play_at(Materials.OF[kind] + "_dig", place, 0.7, 0.8)
		CairnWorld.NOISE_STICKS: Sounds.play_at("arrow_hit", place)
		CairnWorld.NOISE_BURSTS: Sounds.play_at("explosion", place)
		CairnWorld.NOISE_FIZZES: Sounds.play_at("fizz", place)
		CairnWorld.NOISE_POPS: Sounds.play_at("lava_pop", place)
		CairnWorld.NOISE_SWINGS: Sounds.play_at("door_open" if strength > 0 else "door_close", place)

func _group_of(species: int) -> int:
	return Group.MONSTERS if game.Fight.SPECIES[species].hunts else Group.ANIMALS

static func _speak(sound: String, place: Vector3, pitch: float) -> void:
	Sounds.play_at(INSTEAD.get(sound, sound), place, 1, pitch * HIGHER.get(sound, 1.0))

# Several times in a second: what hums around the player, and whether it is dark.
func _listen(seconds: float) -> void:
	var here := Vector3i(game.player.floor())
	var murmurs: PackedFloat32Array = game.world.blocks.get_murmurs(here)
	for n: int in range(MURMURS.size()):
		var place := Vector3(here) + Vector3(murmurs[n * 4 + 1], murmurs[n * 4 + 2], murmurs[n * 4 + 3])
		Sounds.hum(MURMURS[n], 0.0 if was_under else murmurs[n * 4], place, 2)
	Sounds.hum("underwater", float(was_under), null, 4)
	for cell: Vector3i in game.world.fires:
		if dice.randf() < seconds / 3 and Vector3(cell).distance_to(game.player) < Sounds.REACH and World.is_furnace(game.world.block_at(cell)): Sounds.play_at("furnace", _middle(cell))
	var land: String = World.BIOMES[game.world.blocks.get_biome(here)].name
	var hums: String = "" if was_under else NETHER.get(land, "")
	if hums != hummed and not hummed.is_empty(): Sounds.hum(hummed, 0)
	hummed = hums
	if not hums.is_empty():
		Sounds.hum(hums, 1)
		if dice.randf() < seconds / FAR_EVERY: Sounds.play_at(hums + "_far", game.camera.position + _anywhere() * dice.randf_range(4, 10))
	_brood(seconds)

func _anywhere() -> Vector3:
	return Vector3(dice.randf_range(-1, 1), dice.randf_range(-0.5, 0.5), dice.randf_range(-1, 1)).normalized()

# One place after the other around the player: where there is no light at all the dark gathers,
# and every light drives it away.
func _brood(seconds: float) -> void:
	var cell := Vector3i(game.camera.position.floor()) + Vector3i(dice.randi_range(-CAVE_M, CAVE_M), dice.randi_range(-CAVE_M, CAVE_M), dice.randi_range(-CAVE_M, CAVE_M))
	if not game.world.is_loaded(AABB(Vector3(cell), Vector3.ONE)): return
	var light: Vector2i = game.world.blocks.get_light(game.world.terrain, cell)
	if light.x > 0: gloom -= light.x / 15.0 * 0.02 * seconds
	else: gloom -= (light.y - 1) * seconds / DARK_SECONDS
	gloom = maxf(gloom, 0)
	if gloom < 1: return
	gloom = 0
	var way: Vector3 = (_middle(cell) - game.camera.position).normalized()
	Sounds.play_at("cave", _middle(cell) + way * BEHIND)

# The player is somewhere else all of a sudden, or gone.
func forget() -> void:
	Sounds.hush()
	hummed = ""
	was_wet = true
	was_under = false
	burnt = false
	walked = 0
