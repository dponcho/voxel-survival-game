extends RefCounted

# The player's worlds. Each has a folder in the game's data folder, with the world in
# one file and copies of how it was on earlier days beside it.
const FILE := "world.cairn"
const BACKUPS := 3
const NEW_NAME := "New world"
static var backup_seconds := 20 * 3600 # At most about one a day. Automated checks cannot wait that long.
static var home := "user://worlds" # Automated checks use another place.
static var build := "local" # The commit of this game. Every world remembers who wrote it last.

# Every world there is, the one played last first. "error" says why one cannot be played.
static func list() -> Array[Dictionary]:
	var found: Array[Dictionary] = []
	if not DirAccess.dir_exists_absolute(home): return found
	for name: String in DirAccess.get_directories_at(home):
		var folder := home.path_join(name)
		if not FileAccess.file_exists(folder.path_join(FILE)): continue
		var world := CairnSave.look(_real(folder.path_join(FILE)))
		world.folder = folder
		if str(world.name).is_empty(): world.name = name
		world.played = int(world.played)
		world.megabytes = FileAccess.get_size(folder.path_join(FILE)) / 1048576.0
		found.append(world)
	found.sort_custom(func(a: Dictionary, b: Dictionary) -> bool: return a.played > b.played)
	return found

# As in Java Edition, words work as a seed too, and nothing gives a random world.
static func seed_from(text: String) -> int:
	text = text.strip_edges()
	if text.is_empty(): return randi()
	return int(text) & 0xFFFFFFFF if text.is_valid_int() else text.hash()

# Gives the folder of a new world, or an empty text and the reason in "problem". Whether the
# player has to survive in it is for good.
static func create(name: String, world_seed: int, problem: Array[String] = [], survival: bool = false) -> String:
	name = name.strip_edges()
	if name.is_empty(): name = NEW_NAME
	var folder := home.path_join(free_name(name))
	# Windows keeps a few names for itself.
	if DirAccess.make_dir_recursive_absolute(folder) != OK: folder = home.path_join(free_name(NEW_NAME))
	return folder if make(folder, name, world_seed, problem, survival) != null else ""

# Makes a world in this folder and leaves it open.
static func make(folder: String, name: String, world_seed: int, problem: Array[String] = [], survival: bool = false) -> CairnSave:
	var error := "The folder for the world cannot be created."
	if FileAccess.file_exists(folder.path_join(FILE)): error = "There is a world in this folder already."
	elif DirAccess.make_dir_recursive_absolute(folder) == OK:
		var save := CairnSave.new()
		error = save.create(_real(folder.path_join(FILE)), name, world_seed, build, survival)
		if error.is_empty(): return save
		erase(folder)
	problem.append(error)
	return null

# The name for a folder, with a number if there is such a world already.
static func free_name(name: String) -> String:
	var plain := name.validate_filename().left(60).rstrip(". ")
	if plain.is_empty(): plain = NEW_NAME
	var free := plain
	var number := 2
	while DirAccess.dir_exists_absolute(home.path_join(free)):
		free = "%s (%d)" % [plain, number]
		number += 1
	return free

# Opens a world to play in it. Says what is wrong in "problem" if that does not work.
static func open(folder: String, problem: Array[String] = []) -> CairnSave:
	var path := folder.path_join(FILE)
	var before := CairnSave.look(_real(path))
	var save := CairnSave.new()
	var error := save.open(_real(path), build)
	if not error.is_empty():
		problem.append(error)
		return null
	for name: String in DirAccess.get_files_at(folder): if name.ends_with(".part"): DirAccess.remove_absolute(folder.path_join(name))
	var copies := backups(folder)
	var latest: int = copies[0].time if not copies.is_empty() else int(before.created)
	var copy := _new_backup(folder)
	if int(before.format) < CairnSave.FORMAT:
		# From an earlier version of the game, which cannot read what this one will write.
		# Nothing is written before there is a copy as it was.
		if DirAccess.copy_absolute(path, copy + ".part") != OK or DirAccess.rename_absolute(copy + ".part", copy) != OK:
			save.give_up()
			problem.append("This world is from an earlier version of Cairn and needs a backup first, but there is no room for one.")
			return null
	elif int(before.played) > latest and Time.get_unix_time_from_system() - latest > backup_seconds: save.back_up(_real(copy))
	else: return save
	for old: Dictionary in copies.slice(BACKUPS - 1): DirAccess.remove_absolute(old.path)
	return save

# The place for a copy made now. Its name tells when that was.
static func _new_backup(folder: String) -> String:
	var time := int(Time.get_unix_time_from_system())
	while FileAccess.file_exists(folder.path_join("backup %d.cairn" % time)): time += 1
	return folder.path_join("backup %d.cairn" % time)

# The copies of a world, the latest first, each with the time when it was made.
static func backups(folder: String) -> Array[Dictionary]:
	var found: Array[Dictionary] = []
	for name: String in DirAccess.get_files_at(folder):
		if name.begins_with("backup ") and name.ends_with(".cairn"):
			var path := folder.path_join(name)
			found.append({"path": path, "time": int(name), "megabytes": FileAccess.get_size(path) / 1048576.0})
	found.sort_custom(func(a: Dictionary, b: Dictionary) -> bool: return a.time > b.time)
	return found

# Goes back to a copy. The world as it was until now becomes a copy itself. Returns
# what is wrong, or nothing.
static func restore(folder: String, backup: String) -> String:
	var path := folder.path_join(FILE)
	var part := folder.path_join("restoring.part")
	var problem := str(CairnSave.look(_real(backup)).error)
	if not problem.is_empty(): return problem
	if DirAccess.copy_absolute(backup, part) != OK: return "The backup cannot be copied. Is the disk full?"
	CairnSave.look(_real(path)) # This brings in what a crash may have left in the journal beside it.
	if FileAccess.file_exists(path) and DirAccess.rename_absolute(path, _new_backup(folder)) != OK:
		DirAccess.remove_absolute(part)
		return "This world is in use. Close it first."
	for rest: String in ["-wal", "-shm"]: DirAccess.remove_absolute(path + rest)
	return "" if DirAccess.rename_absolute(part, path) == OK else "The backup cannot be put in place."

# Moves a world to the recycle bin.
static func discard(folder: String) -> String:
	return "" if OS.move_to_trash(_real(folder)) == OK else "It could not be moved to the recycle bin. Its folder is %s" % _real(folder)

# Removes a world that was only made for a check.
static func erase(folder: String) -> void:
	if not DirAccess.dir_exists_absolute(folder): return
	for name: String in DirAccess.get_files_at(folder): DirAccess.remove_absolute(folder.path_join(name))
	DirAccess.remove_absolute(folder)

# For the player: "today, 21:40" or "22 December 2026".
static func say_time(unix: int, with_clock: bool = false) -> String:
	var bias := int(Time.get_time_zone_from_system().bias) * 60
	var then := Time.get_datetime_dict_from_unix_time(unix + bias)
	var now := Time.get_datetime_dict_from_system()
	var clock := "%d:%02d" % [then.hour, then.minute]
	if then.year == now.year and then.month == now.month and then.day == now.day: return "today, " + clock
	var months: Array[String] = ["January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"]
	return "%d %s %d" % [then.day, months[then.month - 1], then.year] + (", " + clock if with_clock else "")

static func _real(path: String) -> String:
	return ProjectSettings.globalize_path(path)
