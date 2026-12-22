# Java Edition core reference contract

User-approved direction, 2026-09-26: make Cairn as close as practical to Minecraft
**Java Edition** in core mechanics, behaviour, features and appearance. Deliver
core survival/building in 1.0. Automation circuits, enchanting, brewing, additional
dimensions and boss progression are deferred until after 1.0. This supersedes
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
| Terrain/exploration | Seeded block terrain with recognisable land/soil/stone layering, forests, caves, ores, water and three optional landmark families across four regions | M2 deterministic golden chunks, safe spawn and cross-chunk structures; core resources reachable |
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

- Single-player, offline, finite 16,384 × 256 × 16,384 world; the existing
  coordinate range and safe world edge remain.
- Native Windows portable ZIP, Godot Compatibility and the same HD 620/RAM target.
  Keep the frame, memory and missing-terrain limits. The performance check keeps its
  6.5 m/s fast-travel speed regardless of future reference-tuned player movement.
- Creature counts, active simulation, geometry, lighting, fluids, dropped items
  and queues remain bounded. Behaviour beyond the supported envelope must be
  explicit; never silently omit accepted blocks or destroy overflow inventory.
- Original content and a finite selected block/creature set; exact Minecraft
  assets, branding, worlds and file/network compatibility are outside the product.
- No automation/redstone analogue, enchanting, brewing, additional dimensions,
  bosses, multiplayer or mod loader in core 1.0. Those are later work, not hidden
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
| Steps between natural blocks | One block, climbed by jumping | The same on every generated surface |
| Walking speed | [4.317 m/s](https://minecraft.wiki/w/Walking) | The same |
| Trees | Several kinds. [Leaves without a trunk disappear](https://minecraft.wiki/w/Tree) | One kind. Leaves stay |
| Render distance | [2 to 32 chunks, usually 12](https://minecraft.wiki/w/Options) | 4 to 24 chunks, usually 6 |
| Mining feedback | [Cracks spread until they cover the block](https://minecraft.wiki/w/Breaking), particles fly, and the drop pops out and flies to the player | A progress bar under the crosshair. The animations come with drops in M4 |
| Mining times and drops | By hardness, tool and tier; turf drops soil | Fixed times by hand; every block drops itself. M4 |

M4 owns the complete survival loop, including final movement, tools and drops.
