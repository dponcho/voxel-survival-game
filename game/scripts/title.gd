extends Control

# Opens the menu and starts what the player picks. Automated checks use the same
# entry points through a command-line option after "--".
const Menu = preload("res://scripts/explore_menu.gd")
const Explore = preload("res://scripts/explore.gd")
const PerformanceCheck = preload("res://scripts/performance_check.gd")
const Settings = preload("res://scripts/settings.gd")
var home: Menu
var session: Node
var build_info: Dictionary = {}

func _ready() -> void:
	var saved: Variant = JSON.parse_string(FileAccess.get_file_as_string("res://build_info.json")) if FileAccess.file_exists("res://build_info.json") else null
	if saved is Dictionary: build_info = saved
	var options := OS.get_cmdline_user_args()
	if "--self-test" in options:
		var report: Dictionary = await preload("res://scripts/self_test.gd").run(self, build_info)
		print("CAIRN_SELF_TEST=" + JSON.stringify(report))
		get_tree().quit(0 if report.passed else 1)
		return
	if "--explore-check" in options or "--performance-check" in options: Settings.remember = false
	else: Settings.restore()
	for option: String in options:
		if option.begins_with("--render-distance="): Settings.set_render_distance(float(option.get_slice("=", 1)))
	home = Menu.new()
	home.build = "Build " + str(build_info.get("game_commit", "local")).left(12)
	add_child(home)
	home.play.connect(_open.bind(Explore))
	home.check.connect(_open.bind(PerformanceCheck))
	if "--explore-check" in options:
		add_child(load("res://scripts/explore_tests.gd").new())
	elif "--performance-check" in options:
		_open(PerformanceCheck)

func _open(kind: GDScript) -> void:
	if is_instance_valid(session): return
	home.hide()
	session = kind.new()
	session.connect("leave", _close, CONNECT_ONE_SHOT)
	add_child(session)

func _close() -> void:
	session.queue_free()
	await session.tree_exited
	session = null
	home.show()
	home.start.grab_focus()
