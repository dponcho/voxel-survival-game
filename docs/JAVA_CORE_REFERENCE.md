# Java Edition core reference contract

User-approved direction, 2026-09-26: make Cairn as close as practical to Minecraft
**Java Edition** in core mechanics, behaviour, features and appearance. Deliver
core survival/building in 1.0. Automation circuits, enchanting, brewing and boss
progression are deferred until after 1.0. On 2026-12-22 the user added world generation
as close to Java Edition as possible: all biomes up to 1.19, the Nether and the End. This supersedes
the earlier list-only crafting, 8+24 inventory, independent stamina/exposure and
mandatory cairn/storm quest design. It states requirements. The last section lists
what the game does today.

Use project-owned code and original or appropriately licensed textures, models,
audio and interface art. Familiar functional conventions and common materials
are intentional. Cairn has its own name/branding. It does not load Minecraft
worlds, data packs, mods, assets or network protocols.

## Behaviour and appearance required for core 1.0

| Area | Cairn requirement | Acceptance evidence |
| --- | --- | --- |
| Movement/input | Java-style WASD, Space jump, Ctrl sprint, Shift sneak with ledge protection, E inventory, mouse attack/use, hotbar 1–9/wheel, Q drop, F swap hands; remappable | Movement/reach/ledge and input/focus cases against documented reference settings |
| Mining/placement | Hardness, appropriate tool/tier, durability and drops; target outline and break cracks; face/orientation placement, support rules and player/actor occupancy | Boundary edits, denied edits without consumption, tool/drop accounting and visual feedback checks |
| Inventory | Nine hotbar + 27 backpack slots, four armour slots, offhand; ordinary stacks 64, declared exceptions 16 or one; split, shift-transfer, drag and quick selection | Full-inventory, cursor-stack, transfer, stacking and save/reload transaction tests |
| Crafting | Inventory 2×2 and table 3×3 grids; shaped and shapeless recipes; recipe-book search/preview/assistance; basic recipes have no narrative lock | Independent matching/quantity tests; full output slots, cancelled interactions and crash-safe ingredient/output transfer |
| Materials/equipment | Wood → stone → smelted metal → advanced mining tools; pickaxe, axe, shovel, hoe, sword, bow, shield, armour, buckets; explicit harvest/drop tables | All scoped material tiers and food/building recipes reachable from ordinary spawn resources |
| Building set | Grass/dirt/stone, logs/planks/leaves, ores, sand/gravel, glass, lights, stairs/slabs, fences, doors/trapdoors, storage, beds, crafting table/furnace and water/lava | Shape/orientation/support rules, seams, light propagation and construction-envelope admission |
| Smelting/cooking | Furnace input, fuel, output and timed progress; persist state; pause when its area stops ticking | Fuel accounting, output blocking and unload/reload tests without offline production |
| Survival/combat | Health, hunger/saturation, regeneration, armour, attack cooldown/knockback, bow/shield, fall/fire/drowning damage and difficulty; no extra stamina/exposure meters | Explicit versioned numeric rules; damage/food/sprint/cooldown and item accounting cases |
| Spawn/sleep/death | Safe initial spawn; bed respawn with safe fallback; sleep advances to morning when allowed; inventory/equipment drop on death and age only while loaded | Bed removal/obstruction, hazard death, expiry, cap pressure, save/reload and no duplication |
| Farming/creatures | Three crops with tilling/hydration/light rules; feeding/breeding of passive animals; at least two passive and three hostile species with night/light spawning | Bounded active population/pathfinding; growth, breeding and spawn cases; no unloaded-time production |
| Terrain/exploration | Seeded block terrain shaped and divided into biomes as in Java Edition 1.18 and 1.19, with its land/soil/stone layering, plants, caves, ores, water and three optional landmark families; the Nether and the End as worlds of their own | M2 deterministic golden chunks, every built biome found and entered, safe arrival, cross-chunk structures; core resources reachable |
| Fluids/falling blocks | Source/flow levels, bucket placement/removal, water/lava interaction and gravity-driven sand/gravel within explicit finite work limits | Source removal, border/unload, cancellation and saturation convergence tests |
| Free-build mode | Creative-style block catalogue, flight, instant break and no survival item consumption; retain world/edit safety caps | Flight/control and creation/selection tests; independent survival inventory rules |
| Visual language | One-metre cubes, squared trees, crisp original 16×16 pixel tiles, blocky mobs/tools, simple sky/clouds, readable grass/stone layers, hotbar/health/hunger and grid inventory | Rendered gameplay comparisons at 720p, including movement, mining, placement, inventory and night lighting |

Match ordinary interactions closely before inventing additional systems. Before
implementing a subsystem, record the specific Java reference version/behaviour,
numeric settings and any deliberate deviation in its tests/design notes. The
reference contract is a fixed scope of core features, not a promise to chase
every future Minecraft update or duplicate its entire content catalogue.

The input and crafting conventions are grounded in Mojang's
[controls guide](https://www.minecraft.net/en-us/article/minecraft-controls) and
[crafting guide](https://www.minecraft.net/en-us/article/how-craft).
Mojang's [spawn/death guide](https://www.minecraft.net/en-us/article/spawning-and-dying)
describes bed respawning and items remaining at death with loaded-time expiry;
use it as behavioural context, then specify Cairn's bounded transactions and
expiry rules before implementation. These sources describe reference behaviour,
not evidence of implemented Cairn functionality.

## Explicit differences and unchanged constraints

- Single-player, offline, finite 16,384 × 384 × 16,384 world with a safe edge. Heights and
  sea level are Java Edition's. Climate zones are less than half as wide, so that the finite
  world holds every biome.
- Native Windows portable ZIP, Godot Compatibility and the same HD 620/RAM target.
  Keep the frame, memory and missing-terrain limits. The performance check keeps its
  6.5 m/s fast-travel speed regardless of future reference-tuned player movement.
- Creature counts, active simulation, geometry, lighting, fluids, dropped items
  and queues remain bounded. Behaviour beyond the supported envelope must be
  explicit; never silently omit accepted blocks or destroy overflow inventory.
- Original content and a finite selected block/creature set; exact Minecraft
  assets, branding, worlds and file/network compatibility are outside the product.
- No automation/redstone analogue, enchanting, brewing, bosses, multiplayer or mod loader
  in core 1.0. Those are later work, not hidden
  completion requirements for M8.

## Implemented so far

| Behaviour | Java Edition | Cairn today |
| --- | --- | --- |
| Block reach in survival | [4.5 blocks](https://minecraft.wiki/w/Interaction_range) | 4.5 m |
| Holding the attack button | Goes on to the next block after a five-tick pause | The same, 0.25 s |
| Holding the use button | Tries to place every four ticks | Places every 0.2 s. A refused spot is tried again at once, so a block goes down as soon as it can |
| Placing where the player stands | Refused without a word | Refused. A click that placed nothing says why |
| Sneaking | [About 1.3 m/s, eyes 0.35 lower, no step off a drop of more than 0.6 blocks](https://minecraft.wiki/w/Sneak) | The same. The body stays 1.8 m tall |
| Bridging | Back out over an edge while sneaking and place against the block underfoot | The same |
| Holding jump | Jumps again on landing | The same |
| Walking and sprinting speed | [4.317](https://minecraft.wiki/w/Walking) and 5.612 m/s | The same. Ctrl sprints, which makes hungry and needs 7 points of hunger |
| Modes | [Survival and creative](https://minecraft.wiki/w/Game_mode), chosen for a new world; commands change it where they are allowed | The same choice. Survival worlds stay so. In creative worlds a button on the pause screen switches survival on and off. Creative has no page with all blocks, no endless blocks and no instant mining yet |
| Flight | Creative mode only: Space twice, 10.92 m/s, ends on the ground | The same |
| [Climbing](https://minecraft.wiki/w/Vines) | Vines: up 2.35 m/s, down 3 m/s, sneaking holds | The same, on every kind of vines and on ladders, also through a trapdoor that stands open over one |
| [Stairs](https://minecraft.wiki/w/Stairs) and [slabs](https://minecraft.wiki/w/Slab) | The high side of stairs is the far one; upside down at a ceiling or the upper half of a side; inner and outer corners by themselves. A slab takes half a block, two of a kind fill it. Bodies step up 0.6 blocks | The same, for 9 kinds of wood and 29 of stone, and slabs of smooth and cut stone besides. The view follows a step up a moment later. Water does not flow into them: there are no waterlogged blocks |
| [Fences](https://minecraft.wiki/w/Fence), walls, panes, bars, [gates](https://minecraft.wiki/w/Fence_Gate) | Join what stands beside them. Nobody jumps over fences, walls and gates: they stop bodies up to one and a half blocks. Gates open away from the player | The same |
| [Doors](https://minecraft.wiki/w/Door) and [trapdoors](https://minecraft.wiki/w/Trapdoor) | The hinge turns away from a wall or another door, or is where the player aims. Iron ones need redstone | The same. Without redstone nothing opens iron yet. Zombies do not break doors |
| Logs and pillars | Lie along the face they are put against | The same |
| Shape of the land and place of the biomes | [Five slow noises](https://minecraft.wiki/w/World_generation): temperature, humidity, continentalness, erosion and weirdness | The same five fields, the same levels and tables, own noise. Other seeds give other worlds |
| Biomes | 62 in version 1.19, besides the Void of flat worlds | All 62 |
| [Ores](https://minecraft.wiki/w/Ore) and lumps of other rock | 28 kinds of veins in the overworld and 10 in the Nether, each with its number, size, heights and biomes. Iron is most common around 232 in mountains and around 16 below, diamonds and redstone at the bottom, coal up to the top of the world | The same numbers, checked against the data of version 1.19: iron, coal, copper, gold, redstone, lapis, diamonds, emeralds, quartz, gold of the Nether and debris, and soil, gravel, granite, diorite, andesite, tuff, clay, magma, soul sand and blackstone. Stone with silverfish in it is only in strongholds |
| [Great veins](https://minecraft.wiki/w/Ore_vein) | Copper in granite from 0 to 50 and iron in tuff from -60 to -8, with a few blocks of raw metal | The same rule and the same numbers |
| Swimming | Space rises, Shift sinks; against a bank the player climbs out; currents carry | The same. Lava is as slow as it should be. No sprint swimming yet |
| [Water](https://minecraft.wiki/w/Water) and [lava](https://minecraft.wiki/w/Lava) | Run 7 and 3 blocks from a source, lava 7 in the Nether; look for a way down within 4 and 2; two sources of water make a third; together they make obsidian, cobblestone or stone, and basalt over soul soil beside blue ice | The same, at the same speeds. They wash away plants and torches. Lava burns what falls into it and sets the player on fire, but no blocks yet |
| Falling blocks | Sand and gravel fall when nothing is under them | The same, red sand and concrete powder too. The powder sets where water touches it |
| Trees | Many kinds. [Leaves without a trunk disappear](https://minecraft.wiki/w/Tree) | The kinds of all built biomes, in shapes of their own. Leaves stay |
| [Light](https://minecraft.wiki/w/Light) | Sunlight and lamplight in 16 levels, smooth at corners, with a brightness setting | The same levels, rules and curves. Lava, torches, glowstone, fire, glow berries, lichen and others shine |
| Day and night | [20 minutes](https://minecraft.wiki/w/Daylight_cycle), sun, stars and a moon with 8 phases | The same length and course. In creative worlds the travel page can skip to an hour |
| [Beds](https://minecraft.wiki/w/Bed) | Skip the night, unless there are monsters within 8 blocks. The player comes back beside the last one they used. In the other two worlds they burst | The same, in all 16 colours. Falling asleep takes five seconds, and any key ends it |
| [Portals](https://minecraft.wiki/w/Nether_portal) to the Nether | A frame of obsidian around 2 × 3 to 21 × 21 blocks, lit with flint and steel or any fire. Four seconds in it, or none in creative. One block there is eight in the overworld. It leads to the nearest portal within 128 blocks, or 16 in the Nether, and otherwise a new one appears on solid ground nearby | The same, lit with flint and steel or a fire charge. Creatures and things do not go through, and no piglins come out |
| The [portal to the End](https://minecraft.wiki/w/End_portal) | Twelve frames in the hall of a stronghold, each with an eye in one of ten cases. The last eye opens it, and it takes along whoever touches it, to a platform of obsidian at 100 49 0. The way back opens once the dragon is dead | The same twelve frames and the same odds. One arrives on firm ground on the coast of the island, because our land would be above that place. There is no dragon, so the way back stands open from the start, in the middle of the island, and leads to the bed or to where the world began |
| [End gateways](https://minecraft.wiki/w/End_Gateway) | Up to 20 around the main island, one more each time the dragon is beaten. They hang in the air and lead to the outer islands, where another one leads back. Others far out lead to the platform | Eight of them from the start, on the ground between the pillars and the coast, with steps up to them. Each leads to the first level ground on its side, 800 to 2,600 blocks away, where another one leads back. No others |
| Teleporting | `/tp` where cheats are allowed: X, Y and Z, with `~` for where the player is | The same on the travel page of creative worlds. X and Z alone lead to the ground there. Inside rock it takes the first free place above |
| Render distance | [2 to 32 chunks, usually 12](https://minecraft.wiki/w/Options) | 4 to 24 chunks, usually 6 |
| Mining feedback | [Cracks spread in ten steps](https://minecraft.wiki/w/Breaking), particles fly, and the drop pops out | The same, and the hand swings with what it holds |
| Mining times | By hardness, tool and tier; five times slower under water and off the ground | The same, also while swimming and climbing. Flying does not slow it down |
| What a block leaves | By tool and tier: stone leaves cobblestone, turf soil, ores raw metal or gems | The same without enchantments, so ice, glass, corals and sculk leave nothing. Leaves of oak and dark oak leave an apple once in 200 times, gravel a flint once in ten, melons three to seven slices, and chorus plants fruit every other time. Grass leaves seeds once in eight times, and a web string. Leaves can drop saplings or sticks. Shears preserve the leaf block. Cocoa pods leave themselves |
| Tools | Pickaxe, axe, shovel, hoe, sword and shears; wood, stone, iron, gold and diamond; each lasts a certain number of blocks | The same speeds and numbers. Hoes till, and shovels tread paths. No netherite, and axes strip no logs yet |
| [Things on the ground](https://minecraft.wiki/w/Item_(entity)) | Turn and bob, fly to the player nearby, join others, float, burn in lava, end at a cactus and go after five minutes in which they were loaded | The same. At most 1,024 heaps in each world; then the oldest goes |
| Bag | 36 slots with stacks of 64, 16 or one; all clicks, dragging, Shift, double click, number keys, Q | The same, with four slots for armour and one for the other hand. F swaps what is in the hands, and the other one places, eats, shoots and blocks as well |
| Crafting | 2 × 2 in the bag, 3 × 3 at a table, recipe book | 515 recipes, all known from the start. Cairn also accepts charcoal for black dye. Two worn tools of a kind make one again. [MISSING_RECIPES.md](MISSING_RECIPES.md) lists what is still missing |
| [Furnace](https://minecraft.wiki/w/Smelting) | 10 seconds a piece; fuel burns on even if nothing is left to smelt; works while loaded | The same. It gives no experience |
| Chest | 27 slots, two side by side make 54, a solid block on the lid keeps it shut, everything falls out when it breaks | The same. The lid does not move yet |
| Buckets | Take up a source of water or lava, or powder snow, and empty again; water turns to steam in the Nether | The same |
| Health and [damage](https://minecraft.wiki/w/Damage) | 20 points, two for a heart. After a hit only a harder one counts for half a second, and only by the difference | The same. The hearts light up, the view leans over and turns red for a moment |
| [Falling](https://minecraft.wiki/w/Damage#Fall_damage) | A point for each block beyond three, [twice that on a stalagmite](https://minecraft.wiki/w/Pointed_Dripstone). Water, vines, berry bushes and powder snow cancel it, lava shortens it | The same, rounded up as in 1.19. No hay and slime to land on yet, and beds do not soften a fall |
| Drowning | 15 seconds of breath, then two points a second. A bubble comes back every four ticks | The same |
| Lava, [fire](https://minecraft.wiki/w/Fire), burning | Lava four points each half second and 15 seconds of burning; fire one, soul fire two, and 8 seconds of burning after a second in it; burning one a second. Water and powder snow put it out | [Flint and steel](https://minecraft.wiki/w/Flint_and_Steel) lights ordinary fires that can spread to fuel. They expire in 10 to 25 seconds or go out in exposed rain. Nether rock sustains fire. Soul fire does not spread |
| [Magma](https://minecraft.wiki/w/Magma_Block), [cacti](https://minecraft.wiki/w/Cactus), thorns, being buried | One point each half second: standing on magma without sneaking, touching a cactus, moving in a berry bush, eyes inside of a block | The same. Somebody buried can dig free |
| [Powder snow](https://minecraft.wiki/w/Powder_Snow) | In groves and on snowy slopes. One sinks in, gets slower, and after 7 seconds loses a point every two seconds | The same, in strips up to four blocks deep. Anything of leather keeps the cold off, but leather boots do not walk on top yet. No snow that builds up in cauldrons |
| The void | Four points each half second from 64 blocks below the world | The same in survival. In creative worlds the player is brought back |
| [Hunger](https://minecraft.wiki/w/Hunger) | 20 points and a hidden reserve. Sprinting, swimming, jumping, mining and healing use them up. 18 points heal, a full stomach heals quickly, none hurt | The same numbers. Without food one goes down to ten points on Easy, to one on Normal, and dies on Hard |
| [Food](https://minecraft.wiki/w/Food) | Eaten with the use button in 1.6 seconds | The same, with apples, melon slices, sweet and glow berries, dried kelp, mushroom stew, chorus fruit, and beef, pork, mutton and chicken, raw and cooked. Raw chicken and rotten flesh can make sick, spider eyes poison, and milk helps. Bread, biscuits, pumpkin pie, carrots, potatoes and beetroots too. A golden apple mends for five seconds and lends two hearts for two minutes. No cake, fish and rabbit yet |
| [Berries](https://minecraft.wiki/w/Sweet_Berry_Bush) | The use button picks them and plants them. A bush needs about 11 minutes for new ones | The same. A bush has them or not, without steps in between, and those on vines in caves only come back with bone meal |
| [Dying](https://minecraft.wiki/w/Death) | Everything carried falls out. The player comes back at the bed or the starting place | The same. If the bed is gone or walled in, it is the starting place, on the nearest firm ground. The screen says where the things are |
| [Blows](https://minecraft.wiki/w/Melee_attack) | Reach 3 blocks. The arm recovers for 5 to 25 ticks, depending on what it holds, and a blow before that is weaker | The same numbers for every weapon and tool, with a bar under the crosshair. A miss, a broken block and something else in the hand start it again |
| Critical hits, sweeps, blows out of a sprint | All need an arm that has almost recovered. Half as much again on the way down from a jump; a point for everybody around with a sword on the ground; a harder push out of a sprint, which slows the player down | The same |
| Being hit | Throws the one who is hit. Creatures light up in red for half a second | The same |
| [Armour](https://minecraft.wiki/w/Armor) | Each point takes off a twenty-fifth, less of hard hits, and every hit wears it out | The same for leather, iron, gold and diamond. No chain mail and netherite. One sees it on the player in the bag |
| [Bow](https://minecraft.wiki/w/Bow) | Fully drawn after a second, slows the player down, and then its arrows hit critically. They get stuck and can be taken back | The same. No crossbow and trident, and one kind of arrow |
| [Shield](https://minecraft.wiki/w/Shield) | Up after five ticks, keeps off blows, arrows and bursts from the front, and wears out | The same, without banners on it |
| [Difficulty](https://minecraft.wiki/w/Difficulty) | Peaceful, Easy, Normal, Hard | The same. New worlds are on Normal, and the pause screen changes it. In a peaceful world there are no monsters, and hearts and loaves come back by themselves. It does not grow with time |
| [Animals](https://minecraft.wiki/w/Animal) | Many kinds. Herds come with new land, run away when they are hurt, and leave meat. Sheep eat grass and grow new wool, hens lay eggs | Cows, pigs, sheep and hens by the same rules, in the same biomes. Shears and dyes work on sheep, buckets on cows, and out of one egg in eight that is thrown comes a chick. All four follow food and breed. Young grow faster when fed. Villages have pens with some of them |
| Monsters | Many kinds | [Zombies](https://minecraft.wiki/w/Zombie), [skeletons](https://minecraft.wiki/w/Skeleton) and [spiders](https://minecraft.wiki/w/Spider) by the same rules, and the smoulder, which is Cairn's own: a heap of stones with embers in it that comes close, swells up for a second and a half, and bursts. [Cave spiders](https://minecraft.wiki/w/Cave_Spider) sit in mines, and their bite is poison from Normal on. They wear and pick up nothing |
| [Endermen](https://minecraft.wiki/w/Enderman) | 40 points of health and 7 for a blow. They mind nobody until somebody looks into their eyes from up to 64 blocks away, then they come, stand still while they are looked at, and are suddenly elsewhere. Water hurts them, and no arrow hits them. They carry blocks about | Ender walkers of our own looks, by the same numbers, rare in the overworld, many in the End and in the warped forest. They carry no blocks |
| [Blazes](https://minecraft.wiki/w/Blaze) | In fortresses. 20 points of health; three balls of fire in a row every five seconds, five points each, which set on fire; a blow costs six. Snowballs and water hurt them | The same, behind masks of iron |
| [Wither skeletons](https://minecraft.wiki/w/Wither_Skeleton) | In fortresses. 20 points of health, a stone sword that costs eight, and ten seconds of withering: a point every two seconds, down to nothing | Charred skeletons by the same numbers. They leave coal and bones, but no swords and skulls |
| [Silverfish](https://minecraft.wiki/w/Silverfish) | Come out of blocks that look like stone and out of the cage in strongholds. One that was hit calls others out of the walls | The same. They do not creep back into stone |
| [Shulkers](https://minecraft.wiki/w/Shulker) | In End cities, for good. 30 points of health, and armour of 20 as long as the shell is shut, which no arrow gets through. Every 1 to 5.5 seconds a bullet follows whoever is within 16 blocks, costs four points and lets them float for ten seconds. Below half of its health it is suddenly elsewhere in one of four cases. Those around it help it | City guards of our own looks, by the same numbers: buds of stone with a light inside. They sit on floors only, and a bullet that hits one does not make two of it. Their shells have no use yet, because boxes that keep what is in them do not exist here |
| [Where monsters come from](https://minecraft.wiki/w/Mob_spawning) | Out of complete darkness, at night also under the open sky, 24 to 128 blocks away, up to 70 of them. The undead burn by day | The same, 24 to 72 blocks away and up to 20 of them, which is just as dense |
| [Explosions](https://minecraft.wiki/w/Explosion) | Rays tear blocks apart, and a part of these is left. Walls protect | The same, for smoulders and for beds in the other two worlds |
| [Sounds](https://minecraft.wiki/w/Sound) | Everything makes one, from 16 blocks away or farther, with sliders for each kind and subtitles | The same moments, loudness and distances, with sounds of its own, sliders for five kinds, and captions that say where something comes from. Rain and distant thunder are included. No music |
| Trees | Saplings, large variants, bone meal and leaf support | Oak, birch, spruce, jungle, acacia, dark oak and mangrove, plus azaleas with bone meal. Dark oak requires four saplings. Decay checks for logs within six face-connected steps. Newly hand-placed leaves persist |
| Weather | Clear periods, precipitation by biome and thunderstorms | Overworld showers, storms, shelter and morning clearing. Rain hydrates soil and puts out exposed ordinary fires. Natural snow reaches four layers. Lightning hurts exposed players and creatures, ignites TNT and seeks exposed rods within 16 blocks |
| [Farming](https://minecraft.wiki/w/Farming) | Tilled soil stays moist within four blocks of water, or dries out. Crops need light of 9 and grow faster in rows on moist soil. Bone meal takes them two to five steps on. A fall treads the soil down | The same for wheat, carrots, potatoes and beetroots, and nether wart on soul sand, with the same numbers. No melons, pumpkins and sugar cane that one can plant yet |
| [Structures](https://minecraft.wiki/w/Structure) of the overworld | In fields of so many squares, with one place in each: villages 34, temples, igloos and huts 32, ships 24, ruined portals 40; mines in one square of 250, wells in one of a desert's 1,000 | The same numbers and biomes, with buildings of its own design. No rails and carts in mines, no traps in temples, and ruined portals only at the surface of the overworld. Outposts, mansions, monuments, ocean ruins, buried treasure, ancient cities and bastions are missing |
| [Villages](https://minecraft.wiki/w/Village) | In five styles, with people who have a trade, buy and sell, breed, and are hunted by zombies. Iron golems and cats | The five styles, with the houses of nine trades. People stroll, open and shut doors, go home at night and run from monsters, which do nothing to them. Six trades with four offers each, finite stock and daylight restocking. No villager breeding, golems or cats |
| [Rooms with a spawner](https://minecraft.wiki/w/Monster_Room) | Fourteen tries in every square, wherever there is a cave. Monsters come out of the cage every 10 to 40 seconds while somebody is within 16 blocks and it is dark, up to six at a time | The same rooms and the same rule for the cage. The places that are tried lie beside caves, because Cairn's are wider and hardly any room would fit otherwise |
| [What is in the chests](https://minecraft.wiki/w/Chest_loot) | Drawn from lists of its own for each kind of place, when somebody opens one | The same lists and odds. Where Cairn does not have a thing yet, there is nothing in its place |
| [Strongholds](https://minecraft.wiki/w/Stronghold) | 128 in eight rings, the first three 1,280 to 2,816 blocks from the middle. Eleven kinds of rooms, always with the hall of the portal, and a library or two | The same rings, as far as our land goes: 16 to 18 of them. The same kinds of rooms with the same odds, in drawings of our own. Doors of iron are rusted open, because nothing moves iron yet |
| [Fortresses of the Nether](https://minecraft.wiki/w/Nether_Fortress) | In two of five fields of 27 squares, the rest are bastions. Bridges, halls, stairs with nether wart, platforms with a cage of blazes | The same fields and rooms, in drawings of our own. Where a bastion would be there is nothing yet |
| [End cities](https://minecraft.wiki/w/End_City) | On the wide islands, in fields of 20 squares with one place in each. Towers and bridges full of shulkers, rooms with treasure, and beside some of them a ship with elytra | The same fields and the same finds, in drawings of our own. A city may stand up to 32 blocks beside its place, because there is less land here. Every one has a treasury, and not quite half of them a ship. No elytra and no dragon's heads |
| [Eyes of ender](https://minecraft.wiki/w/Eye_of_Ender) and [ender pearls](https://minecraft.wiki/w/Ender_Pearl) | An eye flies 12 blocks towards the nearest stronghold and bursts in one of five cases. A pearl takes whoever has thrown it to where it lands, for five points, once a second | The same. No endermites come out of pearls, and nobody ends up inside of a wall |
| [Ender chest](https://minecraft.wiki/w/Ender_Chest) | All of them have the same 27 slots, different ones for every player. Breaks into eight obsidian | The same |
| [Webs](https://minecraft.wiki/w/Cobweb) | Slow everybody down to a quarter, and falling to a twentieth. Swords and shears cut them quickly | The same. Spiders do not mind them |
| Blocks to craft | | Planks, bricks, polished, cut and chiselled stone, stairs, slabs, fences, walls, doors, blocks of metal and gems, glass, wool, carpets, beds, bookshelves, lanterns, terracotta and concrete. There is no black and no grey dye, because ink comes from squid; wool of these colours comes from sheep that have them |

M4 owns the complete survival loop, including final movement, tools and drops.
