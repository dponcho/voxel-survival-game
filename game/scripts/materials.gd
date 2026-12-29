extends RefCounted

# What every block sounds like when somebody walks on it, digs at it or puts it down. The names
# are those of the sounds, which have "_step" and "_dig" behind them.
const World = preload("res://scripts/explore_world.gd")
# Blocks with one of these words in their name. What comes later in the list counts more, and
# whatever is not in it sounds like stone.
const WORDS := [
	["wood", ["Oak ", "Birch ", "Spruce ", "Jungle ", "Acacia ", "Dark oak ", "Mangrove ", "Crimson ", "Warped ", "wood", "planks", "bark", "Crafting table", "Chest", "Bookshelf", " bed", "Torch", "Bee nest", "Cocoa", "Pumpkin", "Melon", "Chorus", "Crimson stem", "Warped stem", "Mangrove roots"]],
	["leaves", ["leaves", "zalea", "dried kelp", "berry bush"]],
	["plant", ["Grass", "Fern", "fern", "Dead bush", "Dandelion", "Poppy", "orchid", "Allium", "bluet", "tulip", "daisy", "mushroom", "Sugar cane", "Tall grass", "Sunflower", "Lilac", "Rose bush", "Peony", "Lily", "vines", "Vines", "Hanging roots",
		"Glow berries", "Spore blossom", "dripleaf", "Crimson roots", "Warped roots", "sprouts", " fungus", "Seagrass", "Kelp", "Cornflower", "propagule", "sapling"]],
	["fungus", ["mushroom cap", "Mushroom stem", "wart", "Fungus light", "Crimson turf", "Warped turf", "Sea pickles"]],
	["turf", ["Turf", "Snowy turf", "Mycelium"]],
	["soil", ["Soil", "soil", "Podzol", "Clay"]],
	["sand", ["Sand", "Red sand", "concrete powder"]],
	["stone", ["sandstone", "Sandstone"]],
	["soul", ["Soul sand", "Soul soil"]],
	["gravel", ["Gravel"]],
	["snow", ["Snow", "Powder snow"]],
	["turf", ["Snowy turf"]],
	["glass", ["Glass", "Ice", " ice", "Glowstone", "Nether portal"]],
	["cloth", ["wool", "carpet", "Cactus"]],
	["moss", ["Moss", "lichen"]],
	["stone", ["Mossy"]],
	["mud", ["Mud"]],
	["bamboo", ["Bamboo"]],
	["metal", ["Block of iron", "Block of gold", "Block of diamond", "Block of emerald", "Block of redstone"]],
	["copper", ["Block of copper", "Cut copper"]],
	["deepslate", ["eepslate"]],
	["netherrack", ["Nether rock", "Quartz ore", "Nether gold ore", "Magma"]],
	["nether_brick", ["Nether brick", "nether brick", "Ancient debris"]],
	["basalt", ["asalt"]],
	["bone", ["Bone"]],
	["crystal", ["Amethyst", "End rod"]],
	["sculk", ["Sculk"]],
	["coral", [" coral"]],
	["wood", ["Ladder"]],
	["metal", ["Iron bars", "Iron door", "Iron trapdoor", "Lantern", "Monster spawner"]],
	["plant", ["Wheat plant", "Carrot plant", "Potato plant", "Beetroot plant"]],
	["turf", ["Dirt path", "Hay bale"]],
	["soil", ["Farmland"]],
	["cloth", ["Cobweb"]],
	["", ["Air", "Fire", "Soul fire", "End portal", "End gateway"]],
	["stone", ["End portal frame"]],
]
static var OF: Array[String] = _sort() # The material of each block, by its number. Empty where nothing is to be heard.

static func _sort() -> Array[String]:
	var found: Array[String] = []
	for number: int in range(World.BLOCKS.size()):
		var block: Dictionary = World.BLOCKS[number]
		var material := "stone"
		for entry: Array in WORDS: if entry[1].any(func(word: String) -> bool: return block.name.contains(word)): material = entry[0]
		if block.level > 0 and not block.grows_in_water: material = "" # Water and lava.
		# There are two of most ores, and the second lies in deepslate.
		if block.name.ends_with(" ore") and number > 0 and World.BLOCKS[number - 1].name == block.name: material = "deepslate"
		found.append(material)
	return found
