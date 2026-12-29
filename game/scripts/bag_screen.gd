extends Control

# The bag, together with what the player crafts in or has opened: the small grid, a crafting
# table, a furnace or a chest. Slots work as in Java Edition: the left button takes a stack
# or puts it down, the right one takes half or puts down one. Dragging spreads a stack out,
# Shift sends it to the other side, a double click gathers all of a kind, the number keys
# swap with the hand, F with the other hand, Q throws, and so does a click outside. In the
# bag the player also sees themselves with what they wear. The world goes on meanwhile.
const Items = preload("res://scripts/items.gd")
const Bag = preload("res://scripts/bag.gd")
const Menu = preload("res://scripts/explore_menu.gd")
const Store = preload("res://scripts/store.gd")
const Art = preload("res://scripts/explore_art.gd")
const Sounds = preload("res://scripts/sounds.gd")
enum Kind { BAG, TABLE, FURNACE, CHEST, TRADE }
enum Part { HAND, PACK, GRID, RESULT, STORE, INPUT, FUEL, OUTPUT, ARMOUR, OTHER }
const NOTHING := Items.NOTHING
const PITCH := 50.0 # From one slot to the next.
const CELL := Vector2(46, 46)
const BOOK := Vector2i(6, 7) # Recipes that show at a time.
const TITLES := { Kind.BAG: "What you carry", Kind.TABLE: "Crafting table", Kind.FURNACE: "Furnace", Kind.CHEST: "Chest", Kind.TRADE: "Trade" }
const PANEL := Color("152c37f7")
const SLOT := Color("0c1b22")
const HOVER := Color("ffffff30")
const LIGHT := Color("fff9e5")
const GOLD := Color("ffcf82")
const RED := Color("e07a5f")
const FIGURE := Vector2(20, 36) # The size of the player in their picture. Beside them there is every piece of armour.
const FIGURE_ZOOM := 5
const RUSTLE_MS := 150 # The pages of the book rustle this often at most, because a touchpad scrolls in many small steps.
static var SHIELD := Items.find("Shield")
static var ARMOUR: Array = range(Items.THINGS.size()).filter(func(n: int) -> bool: return Items.THINGS[n].worn_on >= 0).map(func(n: int) -> int: return Items.FIRST + n)
static var figures: ImageTexture

# One slot on the screen, and which stack of which list lies in it.
class Place:
	var part: Part
	var list: Array[Vector3i]
	var at: int
	var box: Rect2
	var stack: Vector3i:
		get: return list[at]
		set(value): list[at] = value if value.y > 0 else NOTHING

static var only_possible := false # The recipe book hides what the player cannot make.

var game: Node3D
var bag: Bag
var wore: Array # The armour the player had on before the last click.
var kind: Kind
var merchant := 0
var response := ""
var stores: Array = [] # Of the furnace or the chest. A wide chest has two.
var places: Array[Place] = []
var panel: Rect2
var figure: Rect2
var book: Rect2
var grid_side := 0
var result: Array[Vector3i] = [NOTHING]
var pointer := Vector2(-1, -1)
var spreading := 0 # The button that is held down to spread a stack out, or none.
var spread: Array[Place] = []
var ghost: Array = [] # What a recipe needs that the player cannot make yet, cell by cell.
var search: LineEdit # Only beside the recipe book.
var filter: Button
var listed: Array[int] = [] # The recipes in the book, and which of them the player can make.
var possible := {}
var top_row := 0
var rustled := -RUSTLE_MS # When the pages of the book were heard last.

func _init(of: Node3D, what: Kind, opened: Array = []) -> void:
	game = of
	bag = game.bag
	wore = bag.worn.duplicate()
	kind = what
	if kind == Kind.TRADE: merchant = opened[0]
	else: stores = opened

func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_STOP
	if not game.scripted: pointer = get_local_mouse_position() # In the middle, until the mouse moves.
	var rows := 4 if kind == Kind.BAG else 3 * maxi(stores.size() if kind == Kind.CHEST else 1, 1)
	if kind == Kind.TRADE: rows = 5
	var has_book := kind in [Kind.BAG, Kind.TABLE]
	panel.size = Vector2(9 * PITCH + 32, (rows + 4) * PITCH + 96)
	panel.position = Vector2((1280 - panel.size.x + (344 if has_book else 0)) / 2, (720 - panel.size.y) / 2).floor()
	var left := panel.position.x + 18
	var top := panel.position.y + 44
	match kind:
		Kind.BAG:
			for piece: int in range(Bag.WORN): _add(Part.ARMOUR, bag.worn, piece, Vector2(left, top + piece * PITCH))
			figure = Rect2(Vector2(left + PITCH + 6, top + 4), FIGURE * FIGURE_ZOOM)
			_add(Part.OTHER, bag.slots, Bag.OTHER, Vector2(figure.end.x + 10, top + 3 * PITCH))
			_add_grid(2, Vector2(left + 4.6 * PITCH, top + 0.5 * PITCH))
			if figures == null:
				var sheet := Art.read_picture("figure")
				sheet.resize(sheet.get_width() * FIGURE_ZOOM, sheet.get_height() * FIGURE_ZOOM, Image.INTERPOLATE_NEAREST)
				figures = ImageTexture.create_from_image(sheet)
		Kind.TABLE: _add_grid(3, Vector2(left + 1.2 * PITCH, top))
		Kind.FURNACE:
			_add(Part.INPUT, stores[0].slots, Store.INPUT, Vector2(left + 2.7 * PITCH, top))
			_add(Part.FUEL, stores[0].slots, Store.FUEL, Vector2(left + 2.7 * PITCH, top + 2 * PITCH))
			_add(Part.OUTPUT, stores[0].slots, Store.OUTPUT, Vector2(left + 5.8 * PITCH, top + PITCH))
		Kind.CHEST:
			for number: int in range(stores.size()): for at: int in range(Store.CHEST_SLOTS):
				_add(Part.STORE, stores[number].slots, at, Vector2(left + at % 9 * PITCH, top + (at / 9 + 3 * number) * PITCH))
	top += rows * PITCH + 26
	for at: int in range(Bag.HAND, Bag.SLOTS): _add(Part.PACK, bag.slots, at, Vector2(left + at % 9 * PITCH, top + (at / 9 - 1) * PITCH))
	for at: int in range(Bag.HAND): _add(Part.HAND, bag.slots, at, Vector2(left + at * PITCH, top + 3 * PITCH + 10))
	if has_book:
		book = Rect2(panel.position - Vector2(344, 0), Vector2(332, panel.size.y))
		search = LineEdit.new()
		search.placeholder_text = "Search recipes"
		search.position = book.position + Vector2(16, 10)
		search.size = Vector2(300, 34)
		search.add_theme_font_size_override("font_size", 16)
		search.context_menu_enabled = false
		search.text_changed.connect(func(_text: String) -> void:
			top_row = 0
			_refresh())
		add_child(search)
		filter = Menu.button(self, "", book.position + Vector2(16, book.size.y - 42))
		filter.size = Vector2(300, 32)
		filter.focus_mode = Control.FOCUS_NONE
		filter.add_theme_font_size_override("font_size", 15)
		filter.pressed.connect(func() -> void:
			only_possible = not only_possible
			top_row = 0
			_refresh())
	_refresh()

func _add_grid(side: int, corner: Vector2) -> void:
	grid_side = side
	for at: int in range(side * side): _add(Part.GRID, bag.grid, at, corner + Vector2(at % side, at / side) * PITCH)
	_add(Part.RESULT, result, 0, corner + Vector2(side + 1.6, (side - 1) / 2.0) * PITCH)

func _add(part: Part, list: Array[Vector3i], at: int, corner: Vector2) -> void:
	var place := Place.new()
	place.part = part
	place.list = list
	place.at = at
	place.box = Rect2(corner.round(), CELL)
	places.append(place)

# The slot at a point of the screen, or null.
func place_at(point: Vector2) -> Place:
	for place: Place in places: if place.box.grow(2).has_point(point): return place
	return null

func parts(wanted: Array) -> Array:
	return places.filter(func(place: Place) -> bool: return place.part in wanted)

# ---- What the player does -------------------------------------------------

func _gui_input(event: InputEvent) -> void:
	if game.screen != self: return # Closed a moment ago.
	if event is InputEventMouseMotion:
		pointer = event.position
		_spread_to(place_at(pointer))
		queue_redraw()
	elif event is InputEventMouseButton:
		pointer = event.position
		if event.pressed and _is_typing(): search.release_focus()
		match event.button_index:
			MOUSE_BUTTON_LEFT, MOUSE_BUTTON_RIGHT:
				if event.pressed: _press(event)
				elif event.button_index == spreading: _finish_spreading()
			MOUSE_BUTTON_WHEEL_UP: if event.pressed: _scroll(-1)
			MOUSE_BUTTON_WHEEL_DOWN: if event.pressed: _scroll(1)
	accept_event()

func _input(event: InputEvent) -> void:
	if game.screen != self or not event is InputEventKey or not event.pressed or event.echo: return
	if event.keycode == KEY_ESCAPE or (event.keycode == KEY_E and not _is_typing()):
		get_viewport().set_input_as_handled()
		game.close_screen()
		return
	if _is_typing(): return
	get_viewport().set_input_as_handled()
	var place := place_at(pointer)
	if place == null or spreading != 0: return
	if event.keycode > KEY_0 and event.keycode <= KEY_9: _swap(place, event.keycode - KEY_1)
	elif event.keycode == KEY_F: _swap(place, Bag.OTHER)
	elif event.keycode == KEY_Q and place.stack.y > 0:
		if place.part == Part.RESULT:
			if bag.held.y == 0:
				game.throw_away(place.stack)
				_use_up_grid()
		else:
			var many := place.stack.y if event.ctrl_pressed else 1
			game.throw_away(Vector3i(place.stack.x, many, place.stack.z))
			place.stack.y -= many
			place.stack = place.stack
			_changed()

func _is_typing() -> bool:
	return search != null and search.has_focus()

func _press(event: InputEventMouseButton) -> void:
	var place := place_at(pointer)
	var right: bool = event.button_index == MOUSE_BUTTON_RIGHT
	if spreading != 0: return
	if kind == Kind.TRADE and not right:
		for index: int in range(4):
			if _row(index).has_point(pointer):
				response = _trade(index)
				queue_redraw()
				return
	if place == null:
		var recipe := _recipe_at(pointer)
		if recipe >= 0: fill_grid(recipe, event.shift_pressed)
		elif bag.held.y > 0 and not panel.has_point(pointer) and not book.has_point(pointer):
			game.throw_away(Vector3i(bag.held.x, 1 if right else bag.held.y, bag.held.z))
			bag.held = NOTHING if not right or bag.held.y == 1 else bag.held - Vector3i(0, 1, 0)
			_changed()
	elif bag.held.y == 0:
		if event.shift_pressed: _send(place)
		else: _click(place, right)
	elif event.double_click and not right: _gather()
	elif place.part == Part.RESULT: _click(place, right)
	else:
		# Only once the button is let go it shows whether this was a click or the beginning of
		# spreading things out.
		spreading = event.button_index
		spread.clear()
		_spread_to(place)
	queue_redraw()

func accepts(place: Place, stack: Vector3i) -> bool:
	match place.part:
		Part.RESULT, Part.OUTPUT: return false
		Part.FUEL: return CairnItems.burns_for(stack.x) > 0
		Part.ARMOUR: return Items.worn_on(stack.x) == place.at
	return true

func _click(place: Place, right: bool) -> void:
	var there := place.stack
	if place.part == Part.RESULT:
		if there.y == 0 or (bag.held.y > 0 and (not Items.alike(there, bag.held) or there.y + bag.held.y > Items.stack_size(there.x))): return
		bag.held = Vector3i(there.x, bag.held.y + there.y, there.z)
		_use_up_grid()
		return
	if bag.held.y == 0:
		var many := ceili(there.y / 2.0) if right else there.y
		bag.held = Vector3i(there.x, many, there.z) if many > 0 else NOTHING
		place.stack = there - Vector3i(0, many, 0)
	elif not accepts(place, bag.held):
		# What has been smelted can still be taken along.
		if Items.alike(there, bag.held) and there.y + bag.held.y <= Items.stack_size(there.x):
			bag.held.y += there.y
			place.stack = NOTHING
	elif there.y == 0 or Items.alike(there, bag.held):
		var many := mini(1 if right else bag.held.y, Items.stack_size(bag.held.x) - there.y)
		place.stack = Vector3i(bag.held.x, there.y + many, bag.held.z)
		bag.held = NOTHING if many == bag.held.y else bag.held - Vector3i(0, many, 0)
	elif bag.held.y <= Items.stack_size(bag.held.x):
		place.stack = bag.held
		bag.held = there
	_changed()

func _swap(place: Place, number: int) -> void:
	var mine := bag.slots[number]
	var there := place.stack
	if place.part in [Part.RESULT, Part.OUTPUT]:
		if there.y == 0 or mine.y > 0: return
		bag.slots[number] = there
		if place.part == Part.RESULT:
			_use_up_grid()
			return
		place.stack = NOTHING
	else:
		if mine.y > 0 and not accepts(place, mine): return
		place.stack = mine
		bag.slots[number] = there
	_changed()

# Shift and a click: the stack goes to the other side.
func _send(place: Place) -> void:
	if place.part == Part.RESULT:
		var made := place.stack
		while made.y > 0 and place.stack == made and bag.room_for(made.x) >= made.y:
			_put(made, _backwards(parts([Part.PACK, Part.HAND])))
			_use_up_grid()
		return
	var goals: Array = []
	match place.part:
		Part.STORE, Part.OUTPUT: goals = _backwards(parts([Part.PACK, Part.HAND]))
		Part.GRID, Part.INPUT, Part.FUEL, Part.ARMOUR, Part.OTHER: goals = parts([Part.PACK, Part.HAND])
		_:
			var other := parts([Part.HAND if place.part == Part.PACK else Part.PACK])
			match kind:
				Kind.BAG: goals = (parts([Part.OTHER]) if place.stack.x == SHIELD else parts([Part.ARMOUR])) + other
				Kind.CHEST: goals = parts([Part.STORE])
				Kind.TABLE: goals = parts([Part.GRID])
				Kind.FURNACE:
					if CairnItems.smelts_into(place.stack.x) != 0: goals = parts([Part.INPUT])
					elif CairnItems.burns_for(place.stack.x) > 0: goals = parts([Part.FUEL])
			if goals.is_empty() or kind == Kind.TABLE: goals = goals + other
	place.stack = _put(place.stack, goals)
	_changed()

func _backwards(list: Array) -> Array:
	list.reverse()
	return list

# Puts a stack into the first of these slots that take it, on top of its own kind first.
# Returns what is left.
func _put(stack: Vector3i, goals: Array) -> Vector3i:
	for free: bool in [false, true]:
		for place: Place in goals:
			if stack.y == 0: return NOTHING
			if not accepts(place, stack) or (place.stack.y > 0 if free else not Items.alike(place.stack, stack)): continue
			var many := mini(stack.y, Items.stack_size(stack.x) - place.stack.y)
			if many <= 0: continue
			place.stack = Vector3i(stack.x, place.stack.y + many, stack.z)
			stack.y -= many
	return stack if stack.y > 0 else NOTHING

# A double click: everything of this kind comes to the pointer.
func _gather() -> void:
	for whole: bool in [false, true]:
		for place: Place in places:
			var room := Items.stack_size(bag.held.x) - bag.held.y
			if room <= 0: break
			if place.part == Part.RESULT or not Items.alike(place.stack, bag.held) or (place.stack.y == Items.stack_size(bag.held.x)) != whole: continue
			var many := mini(room, place.stack.y)
			bag.held.y += many
			place.stack = place.stack - Vector3i(0, many, 0)
	_changed()

# ---- Spreading a stack out ------------------------------------------------

# Only free slots and those with the same kind take part.
func _spread_to(place: Place) -> void:
	if spreading == 0 or place == null or place in spread or spread.size() >= bag.held.y or not accepts(place, bag.held): return
	if place.stack.y == 0 or (Items.alike(place.stack, bag.held) and place.stack.y < Items.stack_size(bag.held.x)): spread.append(place)

# How many more each of the slots gets, in their order.
func _shares() -> Array[int]:
	var shares: Array[int] = []
	for place: Place in spread:
		var share := bag.held.y / spread.size() if spreading == MOUSE_BUTTON_LEFT else 1
		shares.append(clampi(share, 0, Items.stack_size(bag.held.x) - place.stack.y))
	return shares

func _finish_spreading() -> void:
	var right := spreading == MOUSE_BUTTON_RIGHT
	if spread.size() > 1:
		var shares := _shares()
		var item := bag.held
		for index: int in range(spread.size()):
			spread[index].stack = Vector3i(item.x, spread[index].stack.y + shares[index], item.z)
			bag.held.y -= shares[index]
		if bag.held.y <= 0: bag.held = NOTHING
	var single: Place = spread[0] if spread.size() == 1 else place_at(pointer) if spread.is_empty() else null
	spreading = 0
	spread.clear()
	if single != null: _click(single, right)
	else: _changed()

# ---- Crafting -------------------------------------------------------------

# Something moved. The stack that can be made follows from what lies in the grid.
func _changed() -> void:
	ghost.clear()
	for store: Store in stores: if store != game.vault: game.world.touch(store)
	for piece: int in range(wore.size()): if bag.worn[piece].x != wore[piece].x: game.ears.dress(bag.worn[piece].x)
	wore = bag.worn.duplicate()
	if bag.held.y == 0: bag.settle()
	_refresh()

func _use_up_grid() -> void:
	for at: int in range(grid_side * grid_side):
		if bag.grid[at].y == 0: continue
		bag.grid[at].y -= 1
		if bag.grid[at].y == 0: bag.grid[at] = NOTHING
	_changed()

func _find_recipe() -> int:
	return CairnItems.find_recipe(PackedInt32Array(bag.grid.slice(0, grid_side * grid_side).map(func(stack: Vector3i) -> int: return stack.x)))

# Two worn things of a kind make one that has the uses of both, and a few more.
func _mend() -> Vector3i:
	var worn := bag.grid.slice(0, grid_side * grid_side).filter(func(stack: Vector3i) -> bool: return stack.y > 0)
	if worn.size() != 2 or worn[0].x != worn[1].x or Items.uses_of(worn[0].x) == 0: return NOTHING
	var uses := Items.uses_of(worn[0].x)
	return Vector3i(worn[0].x, 1, maxi(worn[0].z + worn[1].z - uses - uses * 5 / 100, 0))

func _refresh() -> void:
	queue_redraw()
	if grid_side == 0: return
	var recipe := _find_recipe()
	result[0] = _mend() if recipe < 0 else Vector3i(Items.RECIPES[recipe].makes, Items.RECIPES[recipe].count, 0)
	var have := {}
	for list: Array[Vector3i] in [bag.slots.slice(0, Bag.SLOTS), bag.grid]: for stack: Vector3i in list: if stack.y > 0: have[stack.x] = have.get(stack.x, 0) + stack.y
	listed.clear()
	possible.clear()
	var wanted := search.text.strip_edges().to_lower()
	for number: int in range(Items.RECIPES.size()):
		var about: Dictionary = Items.RECIPES[number]
		if maxi(about.across, about.down) > grid_side and not (about.any_order and about.across <= grid_side * grid_side): continue
		possible[number] = about.wants.all(func(want: Array) -> bool: return Array(want[2]).reduce(func(sum: int, item: int) -> int: return sum + have.get(item, 0), 0) >= want[1])
		if only_possible and not possible[number]: continue
		if wanted.is_empty() or Items.name_of(about.makes).to_lower().contains(wanted): listed.append(number)
	filter.text = "Show all recipes" if only_possible else "Show only what I can make"
	_scroll(0)

func _scroll(rows: int) -> void:
	var before := top_row
	if book.has_point(pointer) or rows == 0: top_row = clampi(top_row + rows, 0, maxi(ceili(listed.size() / float(BOOK.x)) - BOOK.y, 0))
	if top_row != before and rows != 0 and Time.get_ticks_msec() - rustled > RUSTLE_MS:
		rustled = Time.get_ticks_msec()
		Sounds.play("page")
	queue_redraw()

func _book_cell(index: int) -> Rect2:
	return Rect2(book.position + Vector2(17 + index % BOOK.x * PITCH, 52 + index / BOOK.x * PITCH), CELL)

# The recipe that is shown at a point of the screen, or -1.
func _recipe_at(point: Vector2) -> int:
	if not book.has_point(point): return -1
	for index: int in range(mini(BOOK.x * BOOK.y, listed.size() - top_row * BOOK.x)): if _book_cell(index).grow(2).has_point(point): return listed[top_row * BOOK.x + index]
	return -1

# Where the ingredients of a recipe go: which items will do, for each cell of the grid.
func _lay_out(about: Dictionary) -> Array:
	var cells: Array = []
	cells.resize(grid_side * grid_side)
	cells.fill(PackedInt32Array())
	var across: int = mini(about.across, grid_side)
	var from: int = (grid_side - across) / 2
	for index: int in range(about.needs.size()): cells[index / across * grid_side + from + index % across] = about.needs[index]
	return cells

# Puts what a recipe needs into the grid, once, or as often as there is enough for. Asked
# again, it adds more. If something is missing it only shows where everything belongs.
func fill_grid(number: int, all: bool) -> void:
	var cells := _lay_out(Items.RECIPES[number])
	var again := _find_recipe() == number and not all
	if not again:
		for at: int in range(bag.grid.size()): bag.grid[at] = bag.add(bag.grid[at])
		if bag.grid.any(func(stack: Vector3i) -> bool: return stack.y > 0): return _changed()
	var have := {}
	for stack: Vector3i in bag.slots.slice(0, Bag.SLOTS): if stack.y > 0: have[stack.x] = have.get(stack.x, 0) + stack.y
	# For every cell the kind that there is most of.
	var chosen: Array[int] = []
	var uses := {}
	for at: int in range(cells.size()):
		var best := 0
		for item: int in cells[at]:
			if again and bag.grid[at].x != item: continue
			if have.get(item, 0) - uses.get(item, 0) > have.get(best, 0) - uses.get(best, 0): best = item
		chosen.append(best)
		if best != 0: uses[best] = uses.get(best, 0) + 1
	var missing := range(cells.size()).any(func(at: int) -> bool: return not cells[at].is_empty() and chosen[at] == 0)
	_changed()
	if missing:
		if not again: ghost = cells
		return
	var sets := 64 if all else 1
	for item: int in uses: sets = mini(sets, mini(have[item] / uses[item], Items.stack_size(item)))
	for at: int in range(cells.size()):
		if chosen[at] == 0 or bag.grid[at].y + sets > Items.stack_size(chosen[at]): continue
		bag.grid[at] = Vector3i(chosen[at], bag.grid[at].y + sets, 0)
		_take(chosen[at], sets)
	_changed()

func _take(item: int, many: int) -> void:
	for at: int in range(Bag.SLOTS - 1, -1, -1):
		if bag.slots[at].x != item: continue
		var part := mini(many, bag.slots[at].y)
		bag.slots[at].y -= part
		if bag.slots[at].y == 0: bag.slots[at] = NOTHING
		many -= part
		if many == 0: return

# The same slots are also the backing lists of the visible places. Try the
# whole exchange on a copy before committing either the price or the stock.
func _trade(index: int) -> String:
	var person: Dictionary = game.world.blocks.get_creature(merchant)
	if index < 0 or index >= person.get("offers", []).size(): return "Trade unavailable"
	var offer: Array = person.offers[index]
	if offer[4] <= 0: return "Sold out. Villagers restock during the day."
	var trial := Bag.new()
	trial.slots.assign(bag.slots)
	var due: int = offer[1]
	for at: int in range(trial.slots.size()):
		if trial.slots[at].x != offer[0]: continue
		var paid := mini(due, trial.slots[at].y)
		trial.use(at, paid)
		due -= paid
		if due == 0: break
	if due > 0: return "You need %d more × %s" % [due, Items.name_of(offer[0])]
	if trial.add(Vector3i(offer[2], offer[3], 0), game.slot).y > 0: return "Make room in your bag"
	if not game.world.blocks.take_offer(merchant, index): return "Trade unavailable"
	bag.slots.assign(trial.slots)
	_changed()
	Sounds.play("pop")
	return "Received %d × %s" % [offer[3], Items.name_of(offer[2])]

func _row(index: int) -> Rect2:
	return Rect2(panel.position + Vector2(18, 66 + index * PITCH), Vector2(446, 46))

func _draw_trade() -> void:
	var person: Dictionary = game.world.blocks.get_creature(merchant)
	if not person.has("trade"): return
	_text(person.trade, panel.position + Vector2(90, 30), 18)
	for column: Array in [["You give", 26], ["You get", 212], ["Stock", 418]]:
		_text(column[0], panel.position + Vector2(column[1], 58), 14, Menu.PALE)
	for index: int in range(person.offers.size()):
		var offer: Array = person.offers[index]
		var row := _row(index)
		var active: bool = offer[4] > 0
		var tint := LIGHT if active else Menu.PALE
		draw_rect(row, SLOT)
		if active and row.has_point(pointer): draw_rect(row, HOVER)
		for side: int in [0, 2]:
			var origin := row.position + Vector2(4 + side * 93, 3)
			game.art.draw_stack(self, Rect2(origin, Vector2(40, 40)), Vector3i(offer[side], offer[side + 1], 0))
			_text(Items.name_of(offer[side]), origin + Vector2(46, 25), 14, tint)
		_text("→", row.position + Vector2(164, 29), 18, GOLD)
		_text(str(offer[4]) if active else "Out", row.position + Vector2(405, 29), 15, GOLD if active else RED)
	_text("Click a row to trade. Stock returns in daylight." if response.is_empty() else response, panel.position + Vector2(18, 285), 14, GOLD)

# ---- Drawing --------------------------------------------------------------

func _process(_delta: float) -> void:
	if kind == Kind.FURNACE: queue_redraw()
	if kind == Kind.TRADE and game.screen == self:
		var person: Dictionary = game.world.blocks.get_creature(merchant)
		if not person.has("trade") or person.position.distance_to(game.player) > 5:
			game.close_screen()
		else: queue_redraw()

func _text(words: String, at: Vector2, size_px: int, tint: Color = LIGHT) -> void:
	draw_string(ThemeDB.fallback_font, at, words, HORIZONTAL_ALIGNMENT_LEFT, -1, size_px, tint)

func _draw() -> void:
	draw_rect(Rect2(0, 0, 1280, 720), Color("0a161c99"))
	draw_rect(panel, PANEL)
	_text("Large chest" if stores.size() > 1 else "Ender chest" if stores.has(game.vault) else TITLES[kind], panel.position + Vector2(18, 30), 18, GOLD)
	if kind == Kind.TRADE: _draw_trade()
	var below := panel.end.y - 4 * PITCH - 32
	if kind != Kind.BAG: _text(TITLES[Kind.BAG], Vector2(panel.position.x + 18, below), 14, Menu.PALE)
	if not bag.rest.is_empty(): draw_string(ThemeDB.fallback_font, Vector2(panel.position.x, below), "%d more things wait for free slots" % bag.count_rest(), HORIZONTAL_ALIGNMENT_RIGHT, panel.size.x - 18, 14, GOLD)
	var over := place_at(pointer)
	var shares: Array[int] = []
	if spreading != 0 and spread.size() > 1: shares = _shares()
	for place: Place in places:
		draw_rect(place.box, SLOT)
		if place.part == Part.HAND and place.at == game.slot: draw_rect(place.box, Color(GOLD, 0.6), false, 2)
		if place.stack.y == 0 and place.part == Part.ARMOUR: game.art.draw_stack(self, place.box, Vector3i(ARMOUR[Bag.WORN + place.at], 1, 0), Color(0.6, 0.8, 0.9, 0.13))
		if place.stack.y == 0 and place.part == Part.OTHER: game.art.draw_stack(self, place.box, Vector3i(SHIELD, 1, 0), Color(0.6, 0.8, 0.9, 0.13))
		var stack := place.stack
		if place in spread and spread.size() > 1: stack = Vector3i(bag.held.x, stack.y + shares[spread.find(place)], bag.held.z)
		if stack.y == 0 and place.part == Part.GRID and not ghost.is_empty() and not ghost[place.at].is_empty():
			draw_rect(place.box, Color(RED, 0.25))
			var fits: PackedInt32Array = ghost[place.at]
			game.art.draw_stack(self, place.box, Vector3i(fits[Time.get_ticks_msec() / 1000 % fits.size()], 1, 0), Color(1, 1, 1, 0.45))
		game.art.draw_stack(self, place.box, stack)
		if place == over or place in spread: draw_rect(place.box, HOVER)
	_draw_ways()
	if figure.has_area(): _draw_figure()
	if book.has_area(): _draw_book()
	if bag.held.y > 0:
		var left := bag.held
		for share: int in shares: left.y -= share
		game.art.draw_stack(self, Rect2(pointer - CELL / 2, CELL), left)
	elif over != null and over.stack.y > 0: _explain(_describe(over.stack))
	elif _recipe_at(pointer) >= 0: _explain_recipe(_recipe_at(pointer))

# The arrow to what is made, and the fire of a furnace.
func _draw_ways() -> void:
	var goal: Array = parts([Part.RESULT, Part.OUTPUT])
	if goal.is_empty(): return
	var middle: Vector2 = goal[0].box.get_center() - Vector2(1.35 * PITCH, 0)
	var arrow := PackedVector2Array([Vector2(-22, -6), Vector2(4, -6), Vector2(4, -15), Vector2(22, 0), Vector2(4, 15), Vector2(4, 6), Vector2(-22, 6)])
	draw_colored_polygon(Transform2D(0, middle) * arrow, Color("35505c"))
	if kind != Kind.FURNACE: return
	var store: Store = stores[0]
	var part := store.done / float(Store.SMELTING_TICKS)
	if part > 0:
		var filled := Geometry2D.intersect_polygons(arrow, PackedVector2Array([Vector2(-22, -20), Vector2(-22 + 44 * part, -20), Vector2(-22 + 44 * part, 20), Vector2(-22, 20)]))
		for shape: PackedVector2Array in filled: draw_colored_polygon(Transform2D(0, middle) * shape, LIGHT)
	var hearth: Vector2 = parts([Part.FUEL])[0].box.get_center() - Vector2(0, PITCH)
	var flame := PackedVector2Array([Vector2(0, -16), Vector2(9, -2), Vector2(11, 8), Vector2(6, 15), Vector2(-6, 15), Vector2(-11, 8), Vector2(-7, 0), Vector2(-4, 3)])
	draw_colored_polygon(Transform2D(0, hearth) * flame, Color("35505c"))
	if store.burns > 0:
		var high := 15 - 31 * store.burns / float(maxi(store.burnt_at_first, 1))
		for shape: PackedVector2Array in Geometry2D.intersect_polygons(flame, PackedVector2Array([Vector2(-20, high), Vector2(20, high), Vector2(20, 20), Vector2(-20, 20)])): draw_colored_polygon(Transform2D(0, hearth) * shape, Color("f59a2f"))

# The player, with everything they wear: trousers and boots first, the helmet last.
func _draw_figure() -> void:
	draw_rect(figure.grow(4), SLOT)
	draw_texture_rect_region(figures, figure, Rect2(Vector2.ZERO, figure.size))
	for piece: int in [2, 3, 1, 0]:
		var number := ARMOUR.find(bag.worn[piece].x)
		if number >= 0: draw_texture_rect_region(figures, figure, Rect2(Vector2(figure.size.x * (1 + number), 0), figure.size))

func _draw_book() -> void:
	draw_rect(book, PANEL)
	for index: int in range(mini(BOOK.x * BOOK.y, listed.size() - top_row * BOOK.x)):
		var number := listed[top_row * BOOK.x + index]
		var box := _book_cell(index)
		var about: Dictionary = Items.RECIPES[number]
		draw_rect(box, Color("1f4a3c") if possible[number] else SLOT)
		game.art.draw_stack(self, box, Vector3i(about.makes, about.count, 0), Color.WHITE if possible[number] else Color(1, 1, 1, 0.4))
		if box.grow(2).has_point(pointer): draw_rect(box, HOVER)
	if listed.is_empty(): _text("Nothing yet" if search.text.is_empty() else "There is no such recipe", book.position + Vector2(18, 84), 16, Menu.PALE)
	var rows := ceili(listed.size() / float(BOOK.x))
	if rows > BOOK.y:
		var track := Rect2(book.end.x - 10, book.position.y + 52, 4, BOOK.y * PITCH - 4)
		draw_rect(track, SLOT)
		draw_rect(Rect2(track.position + Vector2(0, track.size.y * top_row / rows), Vector2(4, track.size.y * BOOK.y / rows)), Color("5a7f8c"))

func _describe(stack: Vector3i) -> Array:
	var lines: Array = [[Items.name_of(stack.x), LIGHT]]
	var about := Items.about(stack.x)
	if about.get("is_weapon", false): lines.append(["%s points of damage, %s blows a second" % [_number(about.points), _number(about.a_second)], Menu.PALE])
	if about.get("covers", 0) > 0: lines.append(["%d points of armour%s" % [about.covers, ", %d of toughness" % about.toughness if about.toughness > 0 else ""], Menu.PALE])
	var uses := Items.uses_of(stack.x)
	if uses > 0: lines.append(["%d of %d uses left" % [uses - stack.z, uses], Menu.PALE])
	var food := Items.food_of(stack.x) # Two points are a loaf.
	if food > 0: lines.append(["Fills %s" % ("half a loaf" if food == 1 else "a loaf" if food == 2 else "%d loaves" % (food / 2)), Menu.PALE])
	return lines

static func _number(value: float) -> String:
	return str(snappedf(value, 0.1)).trim_suffix(".0")

func _explain_recipe(number: int) -> void:
	var about: Dictionary = Items.RECIPES[number]
	var lines: Array = [[Items.name_of(about.makes) + ("  × %d" % about.count if about.count > 1 else ""), LIGHT]]
	for want: Array in about.wants:
		var have := Array(want[2]).reduce(func(sum: int, item: int) -> int: return sum + bag.count(item), 0) as int
		lines.append(["%d  %s" % [want[1], want[0]], Menu.PALE if have >= want[1] else RED])
	_explain(lines)

# A small sign beside the pointer.
func _explain(lines: Array) -> void:
	var font := ThemeDB.fallback_font
	var wide := 0.0
	for line: Array in lines: wide = maxf(wide, font.get_string_size(line[0], HORIZONTAL_ALIGNMENT_LEFT, -1, 16).x)
	var box := Rect2(pointer + Vector2(18, -18), Vector2(wide + 20, lines.size() * 22 + 10))
	box.position = box.position.clamp(Vector2.ZERO, Vector2(1280, 720) - box.size)
	draw_rect(box, Color("0b1419f5"))
	draw_rect(box, Color("4a6b78"), false, 1)
	for index: int in range(lines.size()): _text(lines[index][0], box.position + Vector2(10, 21 + index * 22), 16, lines[index][1])
