extends Control

# What lies over the whole view, behind everything else on the screen: water, lava or snow
# before the eyes, darkness inside of a block, flames, ice at the edge, and red after a hit.
const Art = preload("res://scripts/explore_art.gd")
const World = preload("res://scripts/explore_world.gd")
const VIEW := Rect2(0, 0, 1280, 720)
const FLAMES := Vector2(128, 48) # One picture of the film,
const FLAME_PICTURES := 8 # of so many,
const FLAMES_A_SECOND := 12.0 # which change this often.
const HIT_SECONDS := 0.4
const FILM := Vector2(128, 72) # Part of a picture of a portal's film,
const FILM_PICTURES := 32 # of so many, in rows of 8,
const FILM_A_SECOND := 9.0
var game: Node3D
var flames := ImageTexture.create_from_image(Art.read_picture("flames"))
var frost := ImageTexture.create_from_image(Art.read_picture("frost"))
var film := ImageTexture.create_from_image(Art.read_picture("portal"))

func _init(of: Node3D) -> void:
	game = of
	show_behind_parent = true
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST

func _draw() -> void:
	var life: CairnLife = game.survival.life
	var all: bool = game.hud.loading # Once behind the loading screen, so that nothing stutters later.
	if game.head_under != 0:
		var around: Dictionary = World.BLOCKS[game.head_under]
		draw_rect(VIEW, Color("d8500caa") if around.lava else Color(Color("1f4f9a") * game.brightness_here(), 0.27) if around.water else Color(Color("dfeaf5") * game.brightness_here(), 0.35))
	if all or game.survival.touches(CairnLife.SMOTHERED): draw_rect(VIEW, Color("0c0a08eb"))
	var cold := life.get_frost() / float(CairnLife.FROZEN)
	if all or cold > 0: draw_texture_rect(frost, VIEW, false, Color(1, 1, 1, cold))
	if all or (game.survival.on and life.is_burning()):
		var picture := int(Time.get_ticks_msec() / 1000.0 * FLAMES_A_SECOND) % FLAME_PICTURES
		draw_texture_rect_region(flames, Rect2(0, 300, 1280, 420), Rect2(Vector2(0, picture * FLAMES.y), FLAMES))
	var taken: float = game.portals.share()
	if all or taken > 0:
		var number := int(Time.get_ticks_msec() / 1000.0 * FILM_A_SECOND) % FILM_PICTURES
		draw_texture_rect_region(film, VIEW, Rect2(Vector2(number % 8, number / 8) * 128, FILM), Color(1, 1, 1, 0.85 * taken * taken))
	var hit: float = 1 - game.survival.hit_ago / HIT_SECONDS
	if hit > 0: draw_rect(VIEW, Color(Color("b3121a"), 0.3 * hit))
	if game.survival.is_dead(): draw_rect(VIEW, Color(Color("6d0a12"), 0.35 + 0.25 * smoothstep(0, 1, game.dead_seconds)))
