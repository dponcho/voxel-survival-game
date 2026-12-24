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
| Walking and sprinting speed | [4.317](https://minecraft.wiki/w/Walking) and 5.612 m/s | The same. Ctrl sprints; it costs nothing yet |
| Flight | Creative mode only: Space twice, 10.92 m/s, ends on the ground | Always there for now, to look at the world. The same speed |
| Shape of the land and place of the biomes | [Five slow noises](https://minecraft.wiki/w/World_generation): temperature, humidity, continentalness, erosion and weirdness | The same five fields, the same levels and tables, own noise. Other seeds give other worlds |
| Biomes | 62 in version 1.19, besides the Void of flat worlds | All 62 |
| Swimming | Space rises, Shift sinks; against a bank the player climbs out; currents carry | The same. No drowning or sprint swimming yet |
| [Water](https://minecraft.wiki/w/Water) and [lava](https://minecraft.wiki/w/Lava) | Run 7 and 3 blocks from a source, lava 7 in the Nether; look for a way down within 4 and 2; two sources of water make a third; together they make obsidian, cobblestone or stone, and basalt over soul soil beside blue ice | The same, at the same speeds. They wash away plants and torches. Lava burns what falls into it, but sets nothing on fire yet |
| Falling blocks | Sand and gravel fall when nothing is under them | The same, red sand too |
| Trees | Many kinds. [Leaves without a trunk disappear](https://minecraft.wiki/w/Tree) | The kinds of all built biomes, in shapes of their own. Leaves stay |
| [Light](https://minecraft.wiki/w/Light) | Sunlight and lamplight in 16 levels, smooth at corners, with a brightness setting | The same levels, rules and curves. Lava, torches, glowstone, fire, glow berries, lichen and others shine |
| Day and night | [20 minutes](https://minecraft.wiki/w/Daylight_cycle), sun, stars and a moon with 8 phases | The same length and course. Until there are beds, the travel page can skip to an hour |
| Teleporting | `/tp` where cheats are allowed: X, Y and Z, with `~` for where the player is | The same on the travel page. X and Z alone lead to the ground there. Inside rock it takes the first free place above |
| Render distance | [2 to 32 chunks, usually 12](https://minecraft.wiki/w/Options) | 4 to 24 chunks, usually 6 |
| Mining feedback | [Cracks spread in ten steps](https://minecraft.wiki/w/Breaking), particles fly, and the drop pops out | The same, and the hand swings with what it holds |
| Mining times | By hardness, tool and tier; five times slower under water and off the ground | The same, also while swimming. Flying does not slow it down as long as everybody can fly |
| What a block leaves | By tool and tier: stone leaves cobblestone, turf soil, ores raw metal or gems | The same without enchantments, so ice, glass, corals and sculk leave nothing. There are no seeds, saplings, apples and flint yet, and melons, cocoa pods, berries and chorus leave themselves |
| Tools | Pickaxe, axe, shovel, hoe, sword and shears; wood, stone, iron, gold and diamond; each lasts a certain number of blocks | The same speeds and numbers. No netherite. Tools only mine: axes strip no logs, shovels make no paths and hoes no farmland |
| [Things on the ground](https://minecraft.wiki/w/Item_(entity)) | Turn and bob, fly to the player nearby, join others, float, burn in lava and go after five minutes in which they were loaded | The same. At most 1,024 heaps in each world; then the oldest goes |
| Bag | 36 slots with stacks of 64, 16 or one; all clicks, dragging, Shift, double click, number keys, Q | The same. No slots for armour and the other hand yet |
| Crafting | 2 × 2 in the bag, 3 × 3 at a table, recipe book | The same, with 103 recipes for everything there is so far. All of them are known from the start |
| [Furnace](https://minecraft.wiki/w/Smelting) | 10 seconds a piece; fuel burns on even if nothing is left to smelt; works while loaded | The same. It gives no experience, and there is nothing to cook yet |
| Chest | 27 slots, two side by side make 54, a solid block on the lid keeps it shut, everything falls out when it breaks | The same. The lid does not move yet |
| Buckets | Take up a source of water or lava, pour it out again; water turns to steam in the Nether | The same |
| Blocks to craft | | Planks, bricks, polished and cut stone, blocks of metal and gems, glass. No stairs, slabs, doors and fences yet, and logs always stand upright |

M4 owns the complete survival loop, including final movement, tools and drops.
