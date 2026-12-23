extends Node

# Moves stones between the world and the bag and saves all the time, until
# tools/ci/pipeline.py ends the game by force in the middle of it. Every start counts
# them first. None may be lost or doubled, and nothing that was reported as saved may be
# missing. The number of moves is kept as dirt in the bag, so that it is saved with them.
const Explore = preload("res://scripts/explore.gd")
const World = preload("res://scripts/explore_world.gd")
const Worlds = preload("res://scripts/worlds.gd")
const STONES := 600
const ACROSS := 40 # So wide that they lie in several columns of the file.
const LAYERS := 3
const HEIGHT := 60 # Above the player, where nothing grows. The player never moves.
var game: Explore

func _ready() -> void:
	_run.call_deferred()

# Not held back until there is more to print, as the output for ordinary text may be.
func _say(what: String, value: Variant) -> void:
	printerr("CAIRN_%s=%s" % [what, JSON.stringify(value)])

func _run() -> void:
	var title := get_parent()
	var worlds := Worlds.list()
	title.play(worlds[0].folder if not worlds.is_empty() else Worlds.create("Save check", World.SEED))
	game = title.session
	if not is_instance_valid(game):
		_say("SAVE", {"problem": title.worlds.problem})
		get_tree().quit(1)
		return
	game.scripted = true
	while game.hud.loading: await get_tree().process_frame
	var corner := Vector3i(game.player.floor()) + Vector3i(-ACROSS / 2, HEIGHT, -ACROSS / 2)
	if game.carried[World.SOIL] == 0: game.carried[World.STONE] = STONES
	var stones := game.carried[World.STONE]
	for index: int in range(ACROSS * ACROSS * LAYERS): stones += int(game.world.block_at(corner + _cell(index)) == World.STONE)
	_say("SAVE", {"stones": stones, "expected": STONES, "moves": game.carried[World.SOIL], "land": _sum_up(corner), "message": game.hud.message,
		"missing": game.probe.missing_terrain(game.world.terrain, game.camera).missing})
	if "--finish" in OS.get_cmdline_user_args():
		title.propagate_notification(NOTIFICATION_WM_CLOSE_REQUEST)
		return
	var trouble := ""
	var handed := 0
	while true:
		for turn: int in range(10):
			var cell := corner + _cell(randi() % (ACROSS * ACROSS * LAYERS))
			var result := game.world.mine(cell, World.STONE) if game.world.block_at(cell) == World.STONE else game.world.place(cell, World.STONE)
			if result == CairnWorld.EDIT_DONE: game.carried[World.SOIL] += 1
		# This only succeeds once everything handed over before is in the file.
		if game.save.write(game._describe_player()):
			_say("SAVED", handed)
			handed = game.carried[World.SOIL]
		if game.save.get_error() != trouble:
			trouble = game.save.get_error()
			_say("TROUBLE", trouble)
		await get_tree().process_frame

# A checksum of the land below the stones, down to the bottom of the world.
func _sum_up(corner: Vector3i) -> String:
	var blocks := PackedInt32Array()
	for x: int in range(0, ACROSS, 3): for z: int in range(0, ACROSS, 3):
		for y: int in range(int(game.world.bounds.position.y), corner.y): blocks.append(game.world.block_at(Vector3i(corner.x + x, y, corner.z + z)))
	var sum := HashingContext.new()
	sum.start(HashingContext.HASH_SHA256)
	sum.update(blocks.to_byte_array())
	return sum.finish().hex_encode().left(16)

func _cell(index: int) -> Vector3i:
	return Vector3i(index % ACROSS, index / (ACROSS * ACROSS), index / ACROSS % ACROSS)
