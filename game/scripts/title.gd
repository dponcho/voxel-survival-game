extends Control

# Opens the menu and starts what the player picks. Automated checks use the same
# entry points through a command-line option after "--".
const Menu = preload("res://scripts/explore_menu.gd")
const Explore = preload("res://scripts/explore.gd")
const PerformanceCheck = preload("res://scripts/performance_check.gd")
const Settings = preload("res://scripts/settings.gd")
const WorldMenu = preload("res://scripts/world_menu.gd")
const Worlds = preload("res://scripts/worlds.gd")
const Sounds = preload("res://scripts/sounds.gd")
var home: Menu
var worlds: WorldMenu
var session: Node
var build_info: Dictionary = {}
var quitting := false # The window was closed: leave the world properly first.

func _ready() -> void:
	var saved: Variant = JSON.parse_string(FileAccess.get_file_as_string("res://build_info.json")) if FileAccess.file_exists("res://build_info.json") else null
	if saved is Dictionary: build_info = saved
	var options := OS.get_cmdline_user_args()
	if "--self-test" in options:
		var report: Dictionary = await preload("res://scripts/self_test.gd").run(self, build_info)
		print("CAIRN_SELF_TEST=" + JSON.stringify(report))
		get_tree().quit(0 if report.passed else 1)
		return
	if "--explore-check" in options or "--save-check" in options or "--performance-check" in options:
		Settings.remember = false
		Worlds.home = "user://checks/worlds"
	else: Settings.restore()
	Worlds.build = str(build_info.get("game_commit", "local")).left(12)
	get_tree().auto_accept_quit = false
	for option: String in options:
		if option.begins_with("--render-distance="): Settings.set_render_distance(float(option.get_slice("=", 1)))
	add_child(Sounds.new())
	home = Menu.new()
	home.build = "Build " + Worlds.build
	add_child(home)
	worlds = WorldMenu.new()
	worlds.hide()
	add_child(worlds)
	home.play.connect(func() -> void:
		home.hide()
		worlds.show()
		worlds.open())
	worlds.back.connect(func() -> void:
		worlds.hide()
		home.show()
		home.start.grab_focus())
	worlds.picked.connect(play)
	home.check.connect(func() -> void: _open(PerformanceCheck.new()))
	if "--explore-check" in options:
		add_child(load("res://scripts/explore_tests.gd").new())
	elif "--save-check" in options:
		add_child(load("res://scripts/save_tests.gd").new())
	elif "--performance-check" in options:
		_open(PerformanceCheck.new())

func play(folder: String) -> void:
	var why: Array[String] = []
	var save := Worlds.open(folder, why)
	if save == null:
		worlds.open()
		worlds.problem = why[0]
		return
	var game := Explore.new()
	game.save = save
	game.title = CairnSave.look(ProjectSettings.globalize_path(folder.path_join(Worlds.FILE))).name
	_open(game)

func _open(started: Node) -> void:
	if is_instance_valid(session): return
	home.hide()
	worlds.hide()
	session = started
	session.connect("leave", _close, CONNECT_ONE_SHOT)
	add_child(session)

func _close() -> void:
	session.queue_free()
	await session.tree_exited
	session = null
	if quitting: get_tree().quit()
	home.show()
	home.start.grab_focus()

func _notification(what: int) -> void:
	if what != NOTIFICATION_WM_CLOSE_REQUEST: return
	quitting = true
	if is_instance_valid(session) and session is Explore: session._leave()
	else: get_tree().quit()
