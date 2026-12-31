extends Node

# Plays every sound. Whoever wants something heard says its name, and this picks one of its
# variants, a pitch that is a little different every time, and a free voice. There are only so
# many voices, and what is loud, near and dangerous comes first. How far something can be heard
# follows Java Edition: 16 blocks, or so many times farther as it is louder than 1. The sounds
# themselves are our own (see tools/sound), and all are equally loud before the table below.
const Settings = preload("res://scripts/settings.gd")
const FOLDER := "res://sound"
const REACH := 16.0
const PLACED := 12 # Voices for sounds that come from somewhere,
const OWN := 6 # and for those that are right at the player.
const FAINT := 0.01 # Nobody hears what is quieter.
const SIDEWAYS := 1.4 # How clearly one hears the side that a sound comes from.
const MIDDLE := 0.71 # Of a sound that comes from somewhere each ear gets this much.
const FADES := 2.0 # So many seconds until something that hums is as loud as it should be.

enum Group { BLOCKS, MONSTERS, ANIMALS, YOU, WORLD, SCREEN }
const BUSES: Array[String] = ["Blocks", "Monsters", "Animals", "You", "Surroundings", "Screen"]

# To which group a sound belongs, how loud it is, how much its pitch varies up and down, and what
# the captions say when it comes from somewhere.
const ABOUT := {
	"cow_say": [Group.ANIMALS, 0.6, 0.12, "A cow lows"], "cow_hurt": [Group.ANIMALS, 0.7, 0.12, "A cow is hurt"], "cow_step": [Group.ANIMALS, 0.18, 0.06, ""],
	"pig_say": [Group.ANIMALS, 0.6, 0.15, "A pig grunts"], "pig_hurt": [Group.ANIMALS, 0.7, 0.12, "A pig is hurt"], "pig_step": [Group.ANIMALS, 0.18, 0.06, ""],
	"sheep_say": [Group.ANIMALS, 0.6, 0.12, "A sheep bleats"], "sheep_step": [Group.ANIMALS, 0.18, 0.06, ""],
	"hen_say": [Group.ANIMALS, 0.5, 0.12, "A chicken clucks"], "hen_hurt": [Group.ANIMALS, 0.6, 0.12, "A chicken is hurt"], "hen_step": [Group.ANIMALS, 0.12, 0.08, ""], "egg": [Group.ANIMALS, 0.6, 0.15, "A chicken lays an egg"],
	"villager_say": [Group.ANIMALS, 0.6, 0.1, "A villager murmurs"], "villager_hurt": [Group.ANIMALS, 0.7, 0.1, "A villager is hurt"], "villager_death": [Group.ANIMALS, 0.7, 0.08, "A villager dies"],
	"zombie_say": [Group.MONSTERS, 0.9, 0.12, "A zombie groans"], "zombie_hurt": [Group.MONSTERS, 0.9, 0.12, "A zombie is hurt"], "zombie_death": [Group.MONSTERS, 0.9, 0.1, "A zombie falls"], "zombie_step": [Group.MONSTERS, 0.25, 0.06, "Something drags its feet"],
	"skeleton_say": [Group.MONSTERS, 0.8, 0.12, "Bones rattle"], "skeleton_hurt": [Group.MONSTERS, 0.9, 0.12, "A skeleton is hurt"], "skeleton_death": [Group.MONSTERS, 0.9, 0.1, "A skeleton falls apart"], "skeleton_step": [Group.MONSTERS, 0.22, 0.06, "Bones on the ground"],
	"spider_say": [Group.MONSTERS, 0.8, 0.12, "A spider hisses"], "spider_death": [Group.MONSTERS, 0.9, 0.1, "A spider dies"], "spider_step": [Group.MONSTERS, 0.22, 0.08, "Many legs"],
	"smoulder_fuse": [Group.MONSTERS, 1.0, 0.0, "A smoulder is about to burst!"], "smoulder_hurt": [Group.MONSTERS, 0.9, 0.1, "A smoulder cracks"], "smoulder_death": [Group.MONSTERS, 0.9, 0.1, "A smoulder crumbles"],
	"walker_say": [Group.MONSTERS, 0.8, 0.1, "An ender walker whispers"], "walker_hurt": [Group.MONSTERS, 0.9, 0.1, "An ender walker is hurt"], "walker_death": [Group.MONSTERS, 0.9, 0.08, "An ender walker falls to dust"],
	"walker_stare": [Group.MONSTERS, 1.4, 0.04, "An ender walker has seen you staring!"], "vanish": [Group.MONSTERS, 0.8, 0.12, "Somebody vanishes"],
	"blaze_say": [Group.MONSTERS, 0.8, 0.1, "A blaze breathes"], "blaze_hurt": [Group.MONSTERS, 0.9, 0.1, "A blaze is hurt"], "blaze_death": [Group.MONSTERS, 0.9, 0.08, "A blaze goes out"], "fireball": [Group.MONSTERS, 0.9, 0.1, "A ball of fire"],
	"silverfish_say": [Group.MONSTERS, 0.6, 0.15, "A silverfish chirrs"], "silverfish_death": [Group.MONSTERS, 0.7, 0.1, "A silverfish dies"], "silverfish_step": [Group.MONSTERS, 0.15, 0.1, "Something scuttles"],
	"guard_say": [Group.MONSTERS, 0.7, 0.1, "A city guard hums"], "guard_hurt": [Group.MONSTERS, 0.9, 0.1, "A city guard is hurt"], "guard_death": [Group.MONSTERS, 0.9, 0.08, "A city guard falls to pieces"],
	"guard_open": [Group.MONSTERS, 0.7, 0.08, "A city guard opens its shell"], "guard_close": [Group.MONSTERS, 0.7, 0.08, "A city guard shuts its shell"], "guard_shoot": [Group.MONSTERS, 1.2, 0.08, "A spark is after you!"],
	"spark_hit": [Group.MONSTERS, 0.9, 0.1, "A spark strikes"], "spark_break": [Group.MONSTERS, 0.8, 0.1, "A spark goes out"],
	"hurt": [Group.YOU, 0.8, 0.1, ""], "hurt_fire": [Group.YOU, 0.7, 0.1, ""], "hurt_water": [Group.YOU, 0.7, 0.1, ""], "hurt_cold": [Group.YOU, 0.7, 0.1, ""], "hurt_thorn": [Group.YOU, 0.7, 0.1, ""],
	"fall_small": [Group.YOU, 0.6, 0.05, "Something lands"], "fall_big": [Group.YOU, 0.9, 0.05, "Something lands hard"], "death": [Group.YOU, 0.9, 0.0, ""],
	"eat": [Group.YOU, 0.5, 0.12, ""], "drink": [Group.YOU, 0.5, 0.06, ""], "burp": [Group.YOU, 0.4, 0.06, ""],
	"swim": [Group.YOU, 0.3, 0.12, ""], "splash": [Group.YOU, 0.5, 0.12, "Something splashes"], "splash_big": [Group.YOU, 0.8, 0.08, "A great splash"],
	"swing": [Group.YOU, 0.4, 0.08, ""], "blow": [Group.YOU, 0.7, 0.06, ""], "blow_weak": [Group.YOU, 0.55, 0.06, ""], "blow_crit": [Group.YOU, 0.75, 0.06, ""], "blow_sprint": [Group.YOU, 0.7, 0.06, ""], "blow_sweep": [Group.YOU, 0.7, 0.06, ""],
	"pop": [Group.YOU, 0.25, 0.25, ""], "tool_break": [Group.YOU, 0.8, 0.15, ""], "wear_cloth": [Group.YOU, 0.6, 0.05, ""], "wear_iron": [Group.YOU, 0.6, 0.05, ""], "wear_gold": [Group.YOU, 0.6, 0.05, ""], "wear_diamond": [Group.YOU, 0.6, 0.05, ""],
	"bow": [Group.YOU, 0.7, 0.08, "A bowstring snaps"], "arrow_hit": [Group.YOU, 0.8, 0.08, "An arrow strikes"], "shield": [Group.YOU, 0.9, 0.12, ""], "throw": [Group.YOU, 0.4, 0.12, ""],
	"bucket_fill": [Group.BLOCKS, 0.7, 0.05, ""], "bucket_empty": [Group.BLOCKS, 0.7, 0.05, ""], "bucket_fill_lava": [Group.BLOCKS, 0.7, 0.05, ""], "bucket_empty_lava": [Group.BLOCKS, 0.7, 0.05, ""],
	"milk": [Group.YOU, 0.6, 0.06, ""], "shears": [Group.YOU, 0.6, 0.06, ""], "dye": [Group.YOU, 0.6, 0.06, ""], "berries": [Group.BLOCKS, 0.6, 0.12, ""],
	"strike_flint": [Group.YOU, 0.6, 0.12, ""], "portal_light": [Group.BLOCKS, 1.0, 0.0, "A portal opens"], "portal_pass": [Group.YOU, 0.6, 0.0, ""],
	"eye_throw": [Group.YOU, 0.6, 0.04, ""], "eye_break": [Group.BLOCKS, 0.8, 0.05, "An eye of ender shatters"], "frame_fill": [Group.BLOCKS, 0.8, 0.04, "An eye goes into its frame"], "end_portal_open": [Group.BLOCKS, 1.0, 0.0, ""],
	"vault_open": [Group.BLOCKS, 0.6, 0.05, ""], "vault_close": [Group.BLOCKS, 0.6, 0.05, ""],
	"chest_open": [Group.BLOCKS, 0.5, 0.05, ""], "chest_close": [Group.BLOCKS, 0.5, 0.05, ""], "door_open": [Group.BLOCKS, 0.7, 0.08, "A door opens"], "door_close": [Group.BLOCKS, 0.7, 0.08, "A door shuts"],
	"trapdoor_open": [Group.BLOCKS, 0.6, 0.08, "A trapdoor opens"], "trapdoor_close": [Group.BLOCKS, 0.6, 0.08, "A trapdoor shuts"], "gate_open": [Group.BLOCKS, 0.6, 0.08, "A gate opens"], "gate_close": [Group.BLOCKS, 0.6, 0.08, "A gate shuts"], "click": [Group.SCREEN, 0.3, 0.0, ""], "page": [Group.SCREEN, 0.4, 0.06, ""],
	"fizz": [Group.BLOCKS, 0.5, 0.1, "Lava turns to stone"], "fire_out": [Group.BLOCKS, 0.6, 0.1, "Flames go out"], "lava_pop": [Group.BLOCKS, 0.35, 0.12, "Lava bubbles"], "explosion": [Group.BLOCKS, 4.0, 0.1, "Something bursts"], "furnace": [Group.BLOCKS, 0.5, 0.08, "A furnace crackles"],
	"dive": [Group.WORLD, 0.5, 0.05, ""], "surface": [Group.WORLD, 0.5, 0.05, ""],
	"fire": [Group.BLOCKS, 0.7, 0.0, "Fire crackles"], "lava": [Group.BLOCKS, 0.6, 0.0, "Lava gurgles"], "water": [Group.BLOCKS, 0.6, 0.0, "Water runs"], "underwater": [Group.WORLD, 0.6, 0.0, ""], "portal": [Group.BLOCKS, 0.7, 0.0, "A portal hums"],
	"rain": [Group.WORLD, 0.38, 0.0, "Rain falls"], "thunder": [Group.WORLD, 0.8, 0.09, "Thunder rolls"],
	"cave": [Group.WORLD, 0.8, 0.08, "Something stirs in the dark"],
	"nether_wastes": [Group.WORLD, 0.6, 0.0, ""], "crimson_forest": [Group.WORLD, 0.6, 0.0, ""], "warped_forest": [Group.WORLD, 0.6, 0.0, ""], "soul_valley": [Group.WORLD, 0.6, 0.0, ""], "basalt_deltas": [Group.WORLD, 0.6, 0.0, ""],
}
const FAR := [Group.WORLD, 0.7, 0.08, "Something far away"] # The sounds of the Nether that end with this.
const DIG := [Group.BLOCKS, 1.0, 0.04, "Something breaks"] # Of a material.
const STEP := [Group.YOU, 0.22, 0.05, "Steps"]
const URGENT: Array[String] = ["smoulder_fuse", "explosion", "hurt", "death", "bow", "fireball", "walker_stare", "guard_shoot"] # These always get a voice.

# Something that hums for as long as it is wanted.
class Hum:
	var player: Node # An AudioStreamPlayer, or an AudioStreamPlayer3D for one that comes from somewhere.
	var wanted := 0.0
	var loud := 0.0
	var quick := 1.0 # How fast it fades, compared with others.

static var main: Node # The only one. Without it nothing is heard.

var sounds := {} # The variants of each, by name. Empty until all of them have been read.
var reading := -1 # The number of the task that reads them.
var placed: Array[AudioStreamPlayer3D] = []
var own: Array[AudioStreamPlayer] = []
var example := AudioStreamPlayer.new() # For the sliders. It is heard although the game is paused.
var worth := {} # How much each voice in use matters, by the voice.
var hums := {} # By name.
var last := {} # The variant of each sound that was played last.
var dice := RandomNumberGenerator.new() # Its own, so that sounds never change what else happens by chance.
var silent := false # The game is paused.
var captions: Array[Dictionary] = [] # What the screen says about sounds: the words, from where, and for how long already.
var history: Array = [] # The names of what was played, and where, while somebody wants to know. For checks.
var keeps_history := false

func _ready() -> void:
	main = self
	for bus: String in BUSES:
		if AudioServer.get_bus_index(bus) >= 0: continue
		AudioServer.add_bus()
		AudioServer.set_bus_name(AudioServer.bus_count - 1, bus)
		AudioServer.set_bus_send(AudioServer.bus_count - 1, "Master")
	if AudioServer.get_bus_effect_count(0) == 0: AudioServer.add_bus_effect(0, AudioEffectHardLimiter.new()) # Many at once must not crackle.
	follow_settings()
	for n: int in range(PLACED):
		var voice := AudioStreamPlayer3D.new()
		_set_up(voice)
		placed.append(voice)
	for n: int in range(OWN):
		var voice := AudioStreamPlayer.new()
		own.append(voice)
		add_child(voice)
	add_child(example)
	reading = WorkerThreadPool.add_task(_read_all)

func _exit_tree() -> void:
	if reading >= 0: WorkerThreadPool.wait_for_task_completion(reading)
	if main == self: main = null

func _set_up(voice: AudioStreamPlayer3D) -> void:
	voice.attenuation_model = AudioStreamPlayer3D.ATTENUATION_DISABLED # Only the distance counts, as below.
	voice.attenuation_filter_cutoff_hz = 20500
	voice.area_mask = 0
	voice.panning_strength = SIDEWAYS
	add_child(voice)

# ---- The files --------------------------------------------------------------

func _read_all() -> void:
	var list: Variant = JSON.parse_string(FileAccess.get_file_as_string(FOLDER + "/sounds.json"))
	var found := {}
	if list is Dictionary: for sound: String in list:
		var variants: Array[AudioStreamWAV] = []
		for n: int in range(int(list[sound].count)):
			var stream := read("%s/%s_%d.qoa" % [FOLDER, sound, n + 1], list[sound].loop)
			if stream != null: variants.append(stream)
		if not variants.is_empty(): found[sound] = variants
	(func() -> void: sounds = found).call_deferred()

# A sound in the format QOA (https://qoaformat.org), which the engine unpacks while it plays.
static func read(path: String, loops: bool = false) -> AudioStreamWAV:
	var bytes := FileAccess.get_file_as_bytes(path)
	if bytes.size() < 24 or bytes.slice(0, 4).get_string_from_ascii() != "qoaf":
		push_warning("There is no sound in " + path)
		return null
	var stream := AudioStreamWAV.new()
	stream.format = AudioStreamWAV.FORMAT_QOA
	stream.mix_rate = bytes[9] << 16 | bytes[10] << 8 | bytes[11]
	stream.data = bytes
	if loops:
		stream.loop_mode = AudioStreamWAV.LOOP_FORWARD
		stream.loop_end = bytes[4] << 24 | bytes[5] << 16 | bytes[6] << 8 | bytes[7]
	return stream

static func about(sound: String) -> Array:
	if ABOUT.has(sound): return ABOUT[sound]
	return FAR if sound.ends_with("_far") else DIG if sound.ends_with("_dig") else STEP

# ---- Playing ----------------------------------------------------------------

# Right at the player. "loud" and "pitch" count from what is usual for this sound.
static func play(sound: String, loud: float = 1, pitch: float = 1) -> void:
	if main != null: main._play(sound, null, loud, pitch, -1)

# Somewhere in the world. A sound can count to another group than it usually does, and what the
# player does needs no caption.
static func play_at(sound: String, place: Vector3, loud: float = 1, pitch: float = 1, group: int = -1, says: bool = true) -> void:
	if main != null: main._play(sound, place, loud, pitch, group, says)

# How loud something is right at the player, for the sliders.
static func try_out(sound: String) -> void:
	if main == null or not main.sounds.has(sound): return
	var variants: Array = main.sounds[sound]
	main.example.stream = variants[main.dice.randi() % variants.size()]
	main.example.volume_linear = about(sound)[1] * MIDDLE
	main.example.bus = BUSES[about(sound)[0]]
	main.example.play()

func _play(sound: String, place: Variant, loud: float, pitch: float, group: int, says: bool = false) -> void:
	if keeps_history: history.append([sound, place, loud, pitch])
	if silent and about(sound)[0] != Group.SCREEN: return
	var kind := about(sound)
	loud *= kind[1]
	var reach := REACH * maxf(loud, 1)
	var share := 1.0
	if place != null:
		var ear := get_viewport().get_camera_3d()
		if ear == null: return
		share = 1 - ear.global_position.distance_to(place) / reach
		if says and share > 0 and not str(kind[3]).is_empty(): _caption(kind[3], place)
	loud = minf(loud, sqrt(loud)) # Something four times as loud is only twice as strong right beside it.
	if loud * share < FAINT or not sounds.has(sound): return
	var voice: Node = _free_voice(own if place == null else placed, loud * share + (10.0 if sound in URGENT else 0.0))
	if voice == null: return
	var variants: Array = sounds[sound]
	var pick := dice.randi() % variants.size()
	if variants.size() > 1 and pick == last.get(sound, -1): pick = (pick + 1) % variants.size()
	last[sound] = pick
	voice.stream = variants[pick]
	voice.volume_linear = loud * (MIDDLE if place == null else 1.0)
	voice.pitch_scale = maxf(pitch * (1 + (dice.randf() - dice.randf()) * kind[2]), 0.05)
	voice.bus = BUSES[kind[0] if group < 0 else group]
	if place != null:
		voice.max_distance = reach
		voice.position = place
	voice.play()

# One that is not in use, or else the one that matters least, if it matters less than this.
func _free_voice(voices: Array, matters: float) -> Node:
	var least: Node = null
	for voice: Node in voices:
		if not voice.playing and not voice.stream_paused:
			worth[voice] = matters
			return voice
		if least == null or worth[voice] < worth[least]: least = voice
	if worth[least] >= matters: return null
	worth[least] = matters
	return least

# Something hums on and on, from 0 for silence to 1, everywhere around the player or somewhere
# in the world. It fades in and out by itself.
static func hum(sound: String, loud: float, place: Variant = null, quick: float = 1) -> void:
	if main != null: main._hum(sound, loud, place, quick)

func _hum(sound: String, loud: float, place: Variant, quick: float) -> void:
	var one: Hum = hums.get(sound)
	if one == null:
		if loud <= 0 or not sounds.has(sound): return
		one = Hum.new()
		if place == null:
			one.player = AudioStreamPlayer.new()
			add_child(one.player)
		else:
			one.player = AudioStreamPlayer3D.new()
			_set_up(one.player)
		one.player.stream = sounds[sound][0]
		one.player.bus = BUSES[about(sound)[0]]
		hums[sound] = one
	one.wanted = loud
	one.quick = quick
	if place != null: one.player.position = place

func _process(delta: float) -> void:
	for note: Dictionary in captions: note.age += delta
	while not captions.is_empty() and captions[0].age > CAPTION_SECONDS: captions.pop_front()
	if silent: return _hold(true) # Again and again, because some voices only begin a moment later.
	for sound: String in hums:
		var one: Hum = hums[sound]
		one.loud = move_toward(one.loud, one.wanted, delta / FADES * one.quick)
		if one.loud <= 0:
			if one.player.playing: one.player.stop()
			continue
		one.player.volume_linear = one.loud * about(sound)[1] * (1.0 if one.player is AudioStreamPlayer3D else MIDDLE)
		if not one.player.playing: one.player.play(dice.randf() * one.player.stream.get_length())

# The game is paused, or goes on.
static func pause(value: bool) -> void:
	if main == null: return
	main.silent = value
	main._hold(value)
	if not value: main.example.stop()

func _hold(value: bool) -> void:
	for voice: Node in placed + own: if voice.bus != BUSES[Group.SCREEN]: voice.stream_paused = value
	for sound: String in hums: hums[sound].player.stream_paused = value

# Everything falls silent at once, for example because the player leaves this place.
static func hush() -> void:
	if main == null: return
	main.example.stop()
	for voice: Node in main.placed + main.own: if voice.bus != BUSES[Group.SCREEN]: voice.stop()
	for sound: String in main.hums:
		main.hums[sound].wanted = 0
		main.hums[sound].loud = 0
		main.hums[sound].player.stop()
	main.captions.clear()

# How many voices are in use.
func count_voices() -> int:
	return placed.filter(func(voice: Node) -> bool: return voice.playing).size() + own.filter(func(voice: Node) -> bool: return voice.playing).size() \
			+ hums.values().filter(func(one: Hum) -> bool: return one.player.playing).size()

# ---- Volume and captions ----------------------------------------------------

# The player has moved one of the sliders. The screen follows the first one only.
static func follow_settings() -> void:
	if main == null: return
	AudioServer.set_bus_volume_linear(0, Settings.volumes[0] / 100.0)
	for n: int in range(Settings.VOLUMES.size() - 1): AudioServer.set_bus_volume_linear(AudioServer.get_bus_index(BUSES[n]), Settings.volumes[n + 1] / 100.0)

const CAPTION_SECONDS := 3.0
const MOST_CAPTIONS := 7
# What can be heard is written on the screen too, if the player wants that. The same words do
# not appear twice.
func _caption(words: String, place: Vector3) -> void:
	if not Settings.captions: return
	for n: int in range(captions.size()):
		if captions[n].words != words: continue
		captions[n].place = place
		captions[n].age = 0.0
		captions.append(captions.pop_at(n))
		return
	captions.append({"words": words, "place": place, "age": 0.0})
	if captions.size() > MOST_CAPTIONS: captions.pop_front()
