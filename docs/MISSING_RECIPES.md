# Crafting recipes of Java Edition that Cairn does not have yet

Java Edition 1.19 has recipes for 667 things. Cairn makes 235 of them today, each exactly as
there, and 432 are missing. The last group is about more ways to make some of the 235. The user wants
almost all recipes in the end. This list is made by `tools/missing_recipes.py`, which also checks that
Cairn has every recipe that it has all the parts for. Run it again after adding recipes.

**Gives** says how many one gets. **Grid** shows the rows of the crafting grid from the top, with "/"
between them: A is the first thing under **Needs**, B the second, and a dot is an empty place. Any kind of
planks, wool or dye will do where no kind is named.

- [Shapes of blocks](#shapes-of-blocks-119): 119
- [Doors, fences and things on walls](#doors-fences-and-things-on-walls-56): 56
- [Light and fire](#light-and-fire-27): 27
- [Workshops and stores](#workshops-and-stores-20): 20
- [Coloured glass and banners](#coloured-glass-and-banners-53): 53
- [Copper that ages](#copper-that-ages-26): 26
- [Farming, food and bees](#farming-food-and-bees-25): 25
- [Getting around](#getting-around-26): 26
- [Things from the Nether, the End and the sea](#things-from-the-nether-the-end-and-the-sea-14): 14
- [Redstone, after 1.0](#redstone-after-10-48): 48
- [Enchanting and brewing, after 1.0](#enchanting-and-brewing-after-10-5): 5
- [Other ways to something that is there already](#other-ways-to-something-that-is-there-already-24): 24

## Shapes of blocks: 119

Everything for these is there. They need shapes that Cairn cannot draw or walk on yet: half blocks, steps and thin walls.

| What | Gives | Needs | Grid |
|---|---|---|---|
| Slab, 33 kinds: andesite, blackstone, brick, cobbled deepslate, cobblestone, cut copper, cut red sandstone, cut sandstone, dark prismarine, deepslate brick, deepslate tile, diorite, end stone brick, granite, mossy cobble, mossy stone brick, mud brick, nether brick, polished andesite, polished blackstone, polished blackstone brick, polished deepslate, polished diorite, polished granite, prismarine, prismarine brick, red nether brick, smooth quartz, smooth red sandstone, smooth sandstone, smooth stone, stone, stone brick | 6 | 3 of the material | `AAA` |
| Slab, 9 kinds: acacia, birch, crimson, dark oak, jungle, mangrove, oak, spruce, warped | 6 | 3 planks | `AAA` |
| Sandstone slab | 6 | 3 of the material | `AAA` |
|  | 6 | 3 chiselled sandstone | `AAA` |
| Quartz slab | 6 | 3 chiselled quartz blocks | `AAA` |
|  | 6 | 3 of the material | `AAA` |
|  | 6 | 3 quartz pillars | `AAA` |
| Red sandstone slab | 6 | 3 of the material | `AAA` |
|  | 6 | 3 chiselled red sandstone | `AAA` |
| Purpur slab | 6 | 3 of the material | `AAA` |
|  | 6 | 3 purpur pillars | `AAA` |
| Stairs, 30 kinds: andesite, blackstone, brick, cobbled deepslate, cobblestone, cut copper, dark prismarine, deepslate brick, deepslate tile, diorite, end stone brick, granite, mossy cobble, mossy stone brick, mud brick, nether brick, polished andesite, polished blackstone, polished blackstone brick, polished deepslate, polished diorite, polished granite, prismarine, prismarine brick, red nether brick, smooth quartz, smooth red sandstone, smooth sandstone, stone, stone brick | 4 | 6 of the material | `A../AA./AAA` |
| Purpur stairs | 4 | 6 of the material | `A../AA./AAA` |
|  | 4 | 6 purpur pillars | `A../AA./AAA` |
| Sandstone stairs | 4 | 6 of the material | `A../AA./AAA` |
|  | 4 | 6 chiselled sandstone | `A../AA./AAA` |
|  | 4 | 6 cut sandstone | `A../AA./AAA` |
| Stairs, 9 kinds: acacia, birch, crimson, dark oak, jungle, mangrove, oak, spruce, warped | 4 | 6 planks | `A../AA./AAA` |
| Quartz stairs | 4 | 6 chiselled quartz blocks | `A../AA./AAA` |
|  | 4 | 6 of the material | `A../AA./AAA` |
|  | 4 | 6 quartz pillars | `A../AA./AAA` |
| Red sandstone stairs | 4 | 6 of the material | `A../AA./AAA` |
|  | 4 | 6 chiselled red sandstone | `A../AA./AAA` |
|  | 4 | 6 cut red sandstone | `A../AA./AAA` |
| Wall, 22 kinds: andesite, blackstone, brick, cobbled deepslate, cobblestone, deepslate brick, deepslate tile, diorite, end stone brick, granite, mossy cobble, mossy stone brick, mud brick, nether brick, polished blackstone, polished blackstone brick, polished deepslate, prismarine, red nether brick, red sandstone, sandstone, stone brick | 6 | 6 of the material | `AAA/AAA` |
| Chiselled sandstone | 1 | 2 sandstone slabs | `A/A` |
| Chiselled stone bricks | 1 | 2 stone brick slabs | `A/A` |
| Chiselled deepslate | 1 | 2 cobbled deepslate slabs | `A/A` |
| Chiselled nether bricks | 1 | 2 nether brick slabs | `A/A` |
| Chiselled quartz block | 1 | 2 quartz slabs | `A/A` |
| Chiselled red sandstone | 1 | 2 red sandstone slabs | `A/A` |
| Chiselled polished blackstone | 1 | 2 polished blackstone slabs | `A/A` |
| Purpur pillar | 1 | 2 purpur slabs | `A/A` |

## Doors, fences and things on walls: 56

Thin and moving parts. Everything for most of these is there.

| What | Gives | Needs | Grid |
|---|---|---|---|
| Fence, 9 kinds: acacia, birch, crimson, dark oak, jungle, mangrove, oak, spruce, warped | 3 | 4 planks, 2 sticks | `ABA/ABA` |
| Nether brick fence | 6 | 6 of the material | `AAA/AAA` |
| Fence gate, 9 kinds: acacia, birch, crimson, dark oak, jungle, mangrove, oak, spruce, warped | 1 | 4 sticks, 2 planks | `ABA/ABA` |
| Door, 9 kinds: acacia, birch, crimson, dark oak, jungle, mangrove, oak, spruce, warped | 3 | 6 planks | `AA/AA/AA` |
| Trapdoor, 9 kinds: acacia, birch, crimson, dark oak, jungle, mangrove, oak, spruce, warped | 2 | 6 planks | `AAA/AAA` |
| Sign, 9 kinds: acacia, birch, crimson, dark oak, jungle, mangrove, oak, spruce, warped | 3 | 6 planks, 1 stick | `AAA/AAA/.B.` |
| Ladder | 3 | 7 sticks | `A.A/AAA/A.A` |
| Scaffolding | 6 | 6 bamboo, 1 string | `ABA/A.A/A.A` |
| Iron bars | 16 | 6 iron ingots | `AAA/AAA` |
| Chain | 1 | 2 iron nuggets, 1 iron ingot | `A/B/A` |
| Glass pane | 16 | 6 glass | `AAA/AAA` |
| Item frame | 1 | 8 sticks, 1 leather | `AAA/ABA/AAA` |
| Glow item frame | 1 | 1 item frame, 1 glow ink sac | any order |
| Painting | 1 | 8 sticks, 1 wool | `AAA/ABA/AAA` |
| Flower pot | 1 | 3 bricks | `A.A/.A.` |
| Armour stand | 1 | 6 sticks, 1 smooth stone slab | `AAA/.A./ABA` |

## Light and fire: 27

Lamps, candles, and ways to light a fire.

| What | Gives | Needs | Grid |
|---|---|---|---|
| Lantern | 1 | 8 iron nuggets, 1 torch | `AAA/ABA/AAA` |
| Soul lantern | 1 | 8 iron nuggets, 1 soul torch | `AAA/ABA/AAA` |
| Campfire | 1 | 3 sticks, 1 coal, 3 logs | `.A./ABA/CCC` |
|  | 1 | 3 sticks, 1 coal, 3 stripped logs | `.A./ABA/CCC` |
|  | 1 | 3 sticks, 1 charcoal, 3 logs | `.A./ABA/CCC` |
|  | 1 | 3 sticks, 1 charcoal, 3 stripped logs | `.A./ABA/CCC` |
| Soul campfire | 1 | 3 sticks, 1 soul sand, 3 logs | `.A./ABA/CCC` |
|  | 1 | 3 sticks, 1 soul sand, 3 stripped logs | `.A./ABA/CCC` |
|  | 1 | 3 sticks, 1 soul soil, 3 logs | `.A./ABA/CCC` |
|  | 1 | 3 sticks, 1 soul soil, 3 stripped logs | `.A./ABA/CCC` |
| Soul torch | 4 | 1 coal, 1 stick, 1 soul sand | `A/B/C` |
|  | 4 | 1 charcoal, 1 stick, 1 soul sand | `A/B/C` |
|  | 4 | 1 coal, 1 stick, 1 soul soil | `A/B/C` |
|  | 4 | 1 charcoal, 1 stick, 1 soul soil | `A/B/C` |
| Jack o'lantern | 1 | 1 carved pumpkin, 1 torch | `A/B` |
| Candle | 1 | 1 string, 1 honeycomb | `A/B` |
| Candle, 16 kinds: black, blue, brown, cyan, green, grey, light blue, light grey, lime, magenta, orange, pink, purple, red, white, yellow | 1 | 1 candle, 1 dye | any order |
| End rod | 4 | 1 blaze rod, 1 popped chorus fruit | `A/B` |
| Flint and steel | 1 | 1 iron ingot, 1 flint | any order |
| Fire charge | 3 | 1 gunpowder, 1 blaze powder, 1 coal | any order |
|  | 3 | 1 gunpowder, 1 blaze powder, 1 charcoal | any order |
| TNT | 1 | 5 gunpowder, 4 sand | `ABA/BAB/ABA` |
|  | 1 | 5 gunpowder, 4 red sand | `ABA/BAB/ABA` |

## Workshops and stores: 20

Blocks with a page of their own, or that hold something.

| What | Gives | Needs | Grid |
|---|---|---|---|
| Barrel | 1 | 6 planks, 2 wooden slabs | `ABA/A.A/ABA` |
| Smoker | 1 | 4 logs, 1 furnace | `.A./ABA/.A.` |
|  | 1 | 4 stripped logs, 1 furnace | `.A./ABA/.A.` |
| Blast furnace | 1 | 5 iron ingots, 1 furnace, 3 smooth stone | `AAA/ABA/CCC` |
| Stonecutter | 1 | 1 iron ingot, 3 stone | `.A./BBB` |
| Smithing table | 1 | 2 iron ingots, 4 planks | `AA/BB/BB` |
| Grindstone | 1 | 2 sticks, 1 stone slab, 2 planks | `ABA/C.C` |
| Anvil | 1 | 3 blocks of iron, 4 iron ingots | `AAA/.B./BBB` |
| Loom | 1 | 2 string, 2 planks | `AA/BB` |
| Cartography table | 1 | 2 paper, 4 planks | `AA/BB/BB` |
| Fletching table | 1 | 2 flint, 4 planks | `AA/BB/BB` |
| Composter | 1 | 7 wooden slabs | `A.A/A.A/AAA` |
| Cauldron | 1 | 7 iron ingots | `A.A/A.A/AAA` |
| Lectern | 1 | 4 wooden slabs, 1 bookshelf | `AAA/.B./.A.` |
| Ender chest | 1 | 8 obsidian, 1 ender eye | `AAA/ABA/AAA` |
| Shulker box | 1 | 2 shulker shells, 1 chest | `A/B/A` |
| Jukebox | 1 | 8 planks, 1 diamond | `AAA/ABA/AAA` |
| Lodestone | 1 | 8 chiselled stone bricks, 1 netherite ingot | `AAA/ABA/AAA` |
| Respawn anchor | 1 | 6 crying obsidian, 3 glowstone | `AAA/BBB/AAA` |
| Beacon | 1 | 5 glass, 1 nether star, 3 obsidian | `AAA/ABA/CCC` |
| Conduit | 1 | 8 nautilus shells, 1 heart of the sea | `AAA/ABA/AAA` |

## Coloured glass and banners: 53

Glass that light shines through in colours, and cloth with patterns.

| What | Gives | Needs | Grid |
|---|---|---|---|
| Stained glass, 16 kinds: black, blue, brown, cyan, green, grey, light blue, light grey, lime, magenta, orange, pink, purple, red, white, yellow | 8 | 8 glass, 1 dye | `AAA/ABA/AAA` |
| Stained glass pane, 16 kinds: black, blue, brown, cyan, green, grey, light blue, light grey, lime, magenta, orange, pink, purple, red, white, yellow | 16 | 6 stained glass | `AAA/AAA` |
|  | 8 | 8 glass panes, 1 dye | `AAA/ABA/AAA` |
| Tinted glass | 2 | 4 amethyst shards, 1 glass | `.A./ABA/.A.` |
| Banner, 16 kinds: black, blue, brown, cyan, green, grey, light blue, light grey, lime, magenta, orange, pink, purple, red, white, yellow | 1 | 6 wool, 1 stick | `AAA/AAA/.B.` |
| Flower banner pattern | 1 | 1 paper, 1 oxeye daisy | any order |
| Creeper banner pattern | 1 | 1 paper, 1 creeper head | any order |
| Skull banner pattern | 1 | 1 paper, 1 wither skeleton skull | any order |
| Mojang banner pattern | 1 | 1 paper, 1 enchanted golden apple | any order |

## Copper that ages: 26

In Java Edition copper turns green over time, and wax from honeycombs stops that.

| What | Gives | Needs | Grid |
|---|---|---|---|
| Waxed copper, 4 kinds: block of copper, exposed copper, oxidized copper, weathered copper | 1 | 1 of the material, 1 honeycomb | any order |
| Waxed cut copper | 4 | 4 waxed copper blocks | `AA/AA` |
|  | 1 | 1 of the material, 1 honeycomb | any order |
| Waxed exposed cut copper | 4 | 4 waxed exposed copper | `AA/AA` |
|  | 1 | 1 of the material, 1 honeycomb | any order |
| Waxed weathered cut copper | 4 | 4 waxed weathered copper | `AA/AA` |
|  | 1 | 1 of the material, 1 honeycomb | any order |
| Waxed oxidized cut copper | 4 | 4 waxed oxidized copper | `AA/AA` |
|  | 1 | 1 of the material, 1 honeycomb | any order |
| Waxed cut copper stairs | 4 | 6 waxed cut copper | `A../AA./AAA` |
|  | 1 | 1 of the material, 1 honeycomb | any order |
| Waxed exposed cut copper stairs | 4 | 6 waxed exposed cut copper | `A../AA./AAA` |
|  | 1 | 1 of the material, 1 honeycomb | any order |
| Waxed weathered cut copper stairs | 4 | 6 waxed weathered cut copper | `A../AA./AAA` |
|  | 1 | 1 of the material, 1 honeycomb | any order |
| Waxed oxidized cut copper stairs | 4 | 6 waxed oxidized cut copper | `A../AA./AAA` |
|  | 1 | 1 of the material, 1 honeycomb | any order |
| Waxed cut copper slab | 6 | 3 waxed cut copper | `AAA` |
|  | 1 | 1 of the material, 1 honeycomb | any order |
| Waxed exposed cut copper slab | 6 | 3 waxed exposed cut copper | `AAA` |
|  | 1 | 1 of the material, 1 honeycomb | any order |
| Waxed weathered cut copper slab | 6 | 3 waxed weathered cut copper | `AAA` |
|  | 1 | 1 of the material, 1 honeycomb | any order |
| Waxed oxidized cut copper slab | 6 | 3 waxed oxidized cut copper | `AAA` |
|  | 1 | 1 of the material, 1 honeycomb | any order |
| Exposed cut copper | 4 | 4 exposed copper | `AA/AA` |
| Weathered cut copper | 4 | 4 weathered copper | `AA/AA` |
| Oxidized cut copper | 4 | 4 oxidized copper | `AA/AA` |
| Exposed cut copper stairs | 4 | 6 exposed cut copper | `A../AA./AAA` |
| Weathered cut copper stairs | 4 | 6 weathered cut copper | `A../AA./AAA` |
| Oxidized cut copper stairs | 4 | 6 oxidized cut copper | `A../AA./AAA` |
| Exposed cut copper slab | 6 | 3 exposed cut copper | `AAA` |
| Weathered cut copper slab | 6 | 3 weathered cut copper | `AAA` |
| Oxidized cut copper slab | 6 | 3 oxidized cut copper | `AAA` |
| Lightning rod | 1 | 3 copper ingots | `A/A/A` |

## Farming, food and bees: 25

They wait for fields and seeds, breeding, fishing, rabbits and bees. Daniel decided on 2026-12-24 that farming can wait, because there is enough to eat.

| What | Gives | Needs | Grid |
|---|---|---|---|
| Bread | 1 | 3 wheat | `AAA` |
| Cake | 1 | 3 milk buckets, 2 sugar, 1 egg, 3 wheat | `AAA/BCB/DDD` |
| Cookie | 8 | 2 wheat, 1 cocoa | `ABA` |
| Pumpkin pie | 1 | 1 pumpkin, 1 sugar, 1 egg | any order |
| Sugar | 3 | 1 honey bottle | any order |
|  | 1 | 1 sugar cane | any order |
| Wheat | 9 | 1 hay block | any order |
| Hay block | 1 | 9 wheat | `AAA/AAA/AAA` |
| Melon seeds | 1 | 1 melon slice | any order |
| Pumpkin seeds | 4 | 1 pumpkin | any order |
| Beetroot soup | 1 | 1 bowl, 6 beetroot | any order |
| Rabbit stew | 1 | 1 baked potato, 1 cooked rabbit, 1 bowl, 1 carrot, 1 brown mushroom | any order |
|  | 1 | 1 baked potato, 1 cooked rabbit, 1 bowl, 1 carrot, 1 red mushroom | any order |
| Golden apple | 1 | 8 gold ingots, 1 apple | `AAA/ABA/AAA` |
| Golden carrot | 1 | 8 gold nuggets, 1 carrot | `AAA/ABA/AAA` |
| Glistering melon slice | 1 | 8 gold nuggets, 1 melon slice | `AAA/ABA/AAA` |
| Packed mud | 1 | 1 mud, 1 wheat | any order |
| Mud bricks | 4 | 4 packed mud | `AA/AA` |
| Fishing rod | 1 | 3 sticks, 2 string | `..A/.AB/A.B` |
| Lead | 2 | 4 string, 1 slime ball | `AA./AB./..A` |
| Honey block | 1 | 4 honey bottles | `AA/AA` |
| Honey bottle | 4 | 1 honey block, 4 glass bottles | any order |
| Honeycomb block | 1 | 4 honeycomb | `AA/AA` |
| Beehive | 1 | 6 planks, 3 honeycomb | `AAA/BBB/AAA` |
| Glass bottle | 3 | 3 glass | `A.A/.A.` |
| Leather horse armour | 1 | 7 leather | `A.A/AAA/A.A` |
| Turtle helmet | 1 | 5 scutes | `AAA/A.A` |

## Getting around: 26

Boats, carts and things that show the way.

| What | Gives | Needs | Grid |
|---|---|---|---|
| Chest boat, 7 kinds: acacia, birch, dark oak, jungle, mangrove, oak, spruce | 1 | 1 chest, 1 boat | any order |
| Boat, 7 kinds: acacia, birch, dark oak, jungle, mangrove, oak, spruce | 1 | 5 planks | `A.A/AAA` |
| Minecart | 1 | 5 iron ingots | `A.A/AAA` |
| Chest minecart | 1 | 1 chest, 1 minecart | any order |
| Rail | 16 | 6 iron ingots, 1 stick | `A.A/ABA/A.A` |
| Map | 1 | 8 paper, 1 compass | `AAA/ABA/AAA` |
| Compass | 1 | 4 iron ingots, 1 redstone dust | `.A./ABA/.A.` |
| Clock | 1 | 4 gold ingots, 1 redstone dust | `.A./ABA/.A.` |
| Recovery compass | 1 | 8 echo shards, 1 compass | `AAA/ABA/AAA` |
| Spyglass | 1 | 1 amethyst shard, 2 copper ingots | `.A./.B./.B.` |
| Carrot on a stick | 1 | 1 fishing rod, 1 carrot | `A./.B` |
| Warped fungus on a stick | 1 | 1 fishing rod, 1 warped fungus | `A./.B` |
| Writable book | 1 | 1 book, 1 ink sac, 1 feather | any order |
| Music disc 5 | 1 | 9 disc fragment 5 | `AAA/AAA/AAA` |

## Things from the Nether, the End and the sea: 14

They wait for creatures and places that do not exist yet: blazes, endermen, slimes, fortresses and monuments.

| What | Gives | Needs | Grid |
|---|---|---|---|
| Prismarine | 1 | 4 prismarine shards | `AA/AA` |
| Prismarine bricks | 1 | 9 prismarine shards | `AAA/AAA/AAA` |
| Dark prismarine | 1 | 8 prismarine shards, 1 dye | `AAA/ABA/AAA` |
| Sea lantern | 1 | 4 prismarine shards, 5 prismarine crystals | `ABA/BBB/ABA` |
| Red nether bricks | 1 | 2 nether bricks, 2 nether wart | `AB/BA` |
| Netherite ingot | 1 | 4 netherite scrap, 4 gold ingots | any order |
|  | 9 | 1 netherite block | any order |
| Netherite block | 1 | 9 netherite ingots | `AAA/AAA/AAA` |
| Ender eye | 1 | 1 ender pearl, 1 blaze powder | any order |
| End crystal | 1 | 7 glass, 1 ender eye, 1 ghast tear | `AAA/ABA/ACA` |
| Slime block | 1 | 9 slime balls | `AAA/AAA/AAA` |
| Slime ball | 9 | 1 slime block | any order |
| Crossbow | 1 | 3 sticks, 1 iron ingot, 2 string, 1 tripwire hook | `ABA/CDC/.A.` |
| Spectral arrow | 2 | 4 glowstone dust, 1 arrow | `.A./ABA/.A.` |
| Firework rocket | 3 | 1 gunpowder, 1 paper | any order |

## Redstone, after 1.0: 48

Everything that switches, moves or measures. The design leaves automation for later than version 1.0.

| What | Gives | Needs | Grid |
|---|---|---|---|
| Button, 2 kinds: polished blackstone, stone | 1 | 1 of the material | any order |
| Button, 9 kinds: acacia, birch, crimson, dark oak, jungle, mangrove, oak, spruce, warped | 1 | 1 planks | any order |
| Pressure plate, 2 kinds: polished blackstone, stone | 1 | 2 of the material | `AA` |
| Light weighted pressure plate | 1 | 2 gold ingots | `AA` |
| Heavy weighted pressure plate | 1 | 2 iron ingots | `AA` |
| Pressure plate, 9 kinds: acacia, birch, crimson, dark oak, jungle, mangrove, oak, spruce, warped | 1 | 2 planks | `AA` |
| Lever | 1 | 1 stick, 1 cobblestone | `A/B` |
| Redstone torch | 1 | 1 redstone dust, 1 stick | `A/B` |
| Repeater | 1 | 2 redstone torches, 1 redstone dust, 3 stone | `ABA/CCC` |
| Comparator | 1 | 3 redstone torches, 1 quartz, 3 stone | `.A./ABA/CCC` |
| Observer | 1 | 6 cobblestone, 2 redstone dust, 1 quartz | `AAA/BBC/AAA` |
| Piston | 1 | 3 planks, 4 cobblestone, 1 iron ingot, 1 redstone dust | `AAA/BCB/BDB` |
| Sticky piston | 1 | 1 slime ball, 1 piston | `A/B` |
| Dispenser | 1 | 7 cobblestone, 1 bow, 1 redstone dust | `AAA/ABA/ACA` |
| Dropper | 1 | 7 cobblestone, 1 redstone dust | `AAA/A.A/ABA` |
| Hopper | 1 | 5 iron ingots, 1 chest | `A.A/ABA/.A.` |
| Hopper minecart | 1 | 1 hopper, 1 minecart | any order |
| Furnace minecart | 1 | 1 furnace, 1 minecart | any order |
| TNT minecart | 1 | 1 tnt, 1 minecart | any order |
| Daylight detector | 1 | 3 glass, 3 quartz, 3 wooden slabs | `AAA/BBB/CCC` |
| Redstone lamp | 1 | 4 redstone dust, 1 glowstone | `.A./ABA/.A.` |
| Note block | 1 | 8 planks, 1 redstone dust | `AAA/ABA/AAA` |
| Target | 1 | 4 redstone dust, 1 hay block | `.A./ABA/.A.` |
| Trapped chest | 1 | 1 chest, 1 tripwire hook | any order |
| Tripwire hook | 2 | 1 iron ingot, 1 stick, 1 planks | `A/B/C` |
| Powered rail | 6 | 6 gold ingots, 1 stick, 1 redstone dust | `A.A/ABA/ACA` |
| Detector rail | 6 | 6 iron ingots, 1 stone pressure plate, 1 redstone dust | `A.A/ABA/ACA` |
| Activator rail | 6 | 6 iron ingots, 2 sticks, 1 redstone torch | `ABA/ACA/ABA` |
| Iron door | 3 | 6 iron ingots | `AA/AA/AA` |
| Iron trapdoor | 1 | 4 iron ingots | `AA/AA` |

## Enchanting and brewing, after 1.0: 5

The design leaves these for later than version 1.0 as well.

| What | Gives | Needs | Grid |
|---|---|---|---|
| Enchanting table | 1 | 1 book, 2 diamonds, 4 obsidian | `.A./BCB/CCC` |
| Brewing stand | 1 | 1 blaze rod, 3 cobblestone | `.A./BBB` |
|  | 1 | 1 blaze rod, 3 blackstone | `.A./BBB` |
|  | 1 | 1 blaze rod, 3 cobbled deepslate | `.A./BBB` |
| Blaze powder | 2 | 1 blaze rod | any order |
| Magma cream | 1 | 1 blaze powder, 1 slime ball | any order |
| Fermented spider eye | 1 | 1 spider eye, 1 brown mushroom, 1 sugar | any order |

## Other ways to something that is there already: 24

Cairn has these things, and makes them in another way or finds them. Only the ways named here are missing.

| What | Gives | Needs | Grid |
|---|---|---|---|
| Planks, 9 kinds: acacia, birch, crimson, dark oak, jungle, mangrove, oak, spruce, warped | 4 | 1 stripped log | any order |
| Wood without its bark, 9 kinds: stripped acacia wood, stripped birch wood, stripped crimson hyphae, stripped dark oak wood, stripped jungle wood, stripped mangrove wood, stripped oak wood, stripped spruce wood, stripped warped hyphae | 3 | 4 stripped logs | `AA/AA` |
| Copper ingot | 9 | 1 waxed copper block | any order |
| Leather | 1 | 4 rabbit hides | `AA/AA` |
| Magma | 1 | 4 magma cream | `AA/AA` |
| Crimson wart | 1 | 9 nether wart | `AAA/AAA/AAA` |
| Red dye | 1 | 1 beetroot | any order |
| Black dye | 1 | 1 ink sac | any order |
|  | 1 | 1 wither rose | any order |

## What is not on this list

Some things are made in other ways, which Cairn lacks as well: baked potatoes, cooked fish and rabbit,
glazed terracotta in 16 colours, cracked deepslate, nether and blackstone bricks and netherite scrap in a
furnace, everything at a stonecutter, netherite tools and armour at a smithing table, and patterns at a
loom. In Java Edition a crafting grid can also dye leather armour, copy maps, books and banners, fill
firework stars, tip arrows and mix strange stews. Joining two worn tools into a better one works in Cairn.
