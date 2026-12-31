# Next task

Updated 2026-12-30 for prototype 20 on `feature/living-world`.

## Where things stand

- **Prototype 20 adds snow accumulation and damaging lightning.** Natural drifts reach four layers,
  hand-built ones eight. Exposed rods divert bolts. The book gains 59 recipes, including TNT,
  seven boats, a spyglass, copper rods, coloured glass and a charcoal route to black dye.
  Save format 12 stores drifts, fuses and boats with the same generator. Check the first strike,
  low bridges, steering, the spyglass and a row of exploding TNT on the target laptop.

- **Prototype 19 adds a living world.** Ordinary fire can spread, unsupported leaves decay,
  and players can plant saplings or use bone meal. Four kinds of animals follow food and breed.
  Six village trades use emeralds with stock per villager. Showers and storms affect the light,
  fields, creatures and fire. Creative players can choose the weather under Travel.
  See [the play notes](../README.md#play). Save format 11 keeps the generator at 9.
  Playtest rain under roofs, crowded pens, large burning forests and trades on the laptop.

- **All 62 biomes of Java Edition 1.19 are in:** 52 in the overworld, three of them in caves,
  and five each in the Nether and the End. The user asked for them on 2026-12-22.
- **The world is generated the way Java Edition does it since 1.18:** slow fields for
  temperature, humidity, distance from the sea, erosion and rivers decide the shape of the
  land and its biome. This is version 9 of the generator. Version 7 brought villages and old places, 8
  strongholds and fortresses, and 9 End cities.
- **Underground** there are tunnels and ravines that open to the surface every 50 to 100
  blocks, wide halls with pillars and ponds, lava at the bottom, deepslate, geodes, ores and
  lumps of other rock. Next to water caves stay closed, so that nothing in new land has to
  run before the player touches it.
- **Ores lie as in Java Edition 1.19**, which the user asked for on 2026-12-26: the same number of
  veins, heights, sizes and biomes for every kind, the great veins of copper and iron, and the ores
  of the Nether. `test_ores.cpp` holds them to a simulation of Java Edition's rules. Only land that
  nobody has seen yet has them. See
  [ARCHITECTURE.md, section 5](../ARCHITECTURE.md#5-deterministic-generation).
- **Worlds are saved.** The user chose this on 2026-12-22. Play leads to a list of worlds with
  names, seeds, backups and deleting. Everything the player does reaches one SQLite file
  within about a second. As in Java Edition the file keeps every column that was ever loaded,
  about 16 MB per square kilometre, so the generator may still change: land that was seen stays
  as it was. **Every such change needs `GENERATOR_VERSION` + 1**, and `tools/ci/save_check.py` shows
  in half a minute whether old worlds stayed whole. See
  [ARCHITECTURE.md, section 9](../ARCHITECTURE.md#9-persistence-and-recovery).
- **A new world is for survival or creative**, and survival comes first on the page. Survival
  worlds have neither flight nor Travel, coordinates and hours; the user said on 2026-12-23
  that coordinates must not be part of survival. Creative worlds have all of it, to look at
  the world until there are portals, maps and beds, and a button on their pause screen that
  switches survival on and off. Worlds from before are creative, so nobody lost anything.
- **Survival is in**, by the rules of Java Edition 1.19 as the Minecraft wiki describes them.
  The user asked for it on 2026-12-24: falling, drowning, burning, cacti and everything else
  in the land that can hurt. So there are health, hunger, breath, fire and cold, seven kinds
  of food, and dying with everything falling out. The code is in `core/survival.h` and
  `survival.gd`; see [ARCHITECTURE.md, section 8](../ARCHITECTURE.md#8-collision-and-simulation).
  The table at the end of [JAVA_CORE_REFERENCE.md](JAVA_CORE_REFERENCE.md#implemented-so-far)
  says what every danger costs. On 2026-12-24 the user wrote that there is enough to eat.
- **There are creatures, and one fights as in Java Edition.** The user asked for animals,
  monsters and armour on 2026-12-24, and for blows that feel as much like Java Edition as
  possible, "with critical hits and all of that". Cows, pigs, sheep and hens come with new
  land; zombies, skeletons, spiders and Cairn's own smoulder come out of the dark. An arm has to
  recover after every blow, and there are critical hits, sweeps, blows out of a sprint, bows,
  shields, armour, the other hand, four difficulties, and beds to skip the night and come back
  to. The code is in `core/creatures.h` and the files named beside it in
  [ARCHITECTURE.md, section 8](../ARCHITECTURE.md#8-collision-and-simulation), `fight.gd` and
  `rest.gd`. The user played it on 2026-12-25 and finds it pretty solid. What it costs on the
  laptop is not known.
- **The user wants almost all recipes of Java Edition in the end** and asked for a list of
  those that are missing: [MISSING_RECIPES.md](MISSING_RECIPES.md), sorted by what they wait
  for. `tools/missing_recipes.py` makes it from the data of Java Edition 1.19 and also checks
  that Cairn has every recipe it has all the parts for. Run it again after adding recipes.
- **A separate agent is to polish the looks** of all blocks and creatures; the user asked for a guide
  for it on 2026-12-25: [ART.md](ART.md). It works on a branch of its own. Until that is merged, add
  new pictures, but leave the existing ones to it.
- **There are sounds**, which the user asked for on 2026-12-26: for every block, creature and thing the
  player does, for water, lava, fire, caves and the Nether, with sliders and captions under Options.
  When and how loud follows Java Edition; the sounds themselves are synthesised by `tools/sound`. They
  were judged by measuring and by models of what sounds mean, because the agent that made them cannot
  hear, so the user's ears decide. On 2026-12-26 the user turned down five of all 142, and on 2026-12-28 zombies
  that sound like a man, water that bubbles, and jagged eating. All of these are done anew. They also compared a
  second version of 55 sounds, from pull request 5, and liked only four of it, which are in. **Do not merge the rest of
  it.** [SOUND.md](SOUND.md) says how to change sounds. There is no music, and nobody has asked for any.
- **There are villages and old places** in the overworld since 2026-12-26: villages in five styles with
  people, gardens and workshops, temples, igloos, huts, wells, ships, ruined portals, mines and rooms with a
  cage. Where they are and what lies in their chests follows Java Edition; the buildings are our own. The
  code is in `core/structures.h` and the files named beside it in
  [ARCHITECTURE.md, section 5](../ARCHITECTURE.md#5-deterministic-generation). With them came fields and
  seeds, cave spiders, webs, lanterns and golden apples. The travel page of creative worlds leads to the
  nearest of each kind.
- **Strongholds and fortresses** followed on the same day, with blazes, charred skeletons, ender walkers and
  silverfish, pearls, eyes of ender, ender chests and nether wart. The code is in `core/strongholds.h` and
  `core/fortresses.h`. The creatures have the part and the numbers of Java Edition and looks of our own.
- **End cities** came last, on the evening of that day, with ships, city guards whose sparks let the player float,
  and eight gates to the outer islands. With them the user's request for structures and portals is done as far
  as the roadmap names them. The code is in `core/cities.h`, `Gate` in `core/portals.h`, and `watch()` in
  `core/creatures.h`.
- **Worlds go on without seams** from version 7 of the generator to 9, because every square knows which version
  has made it. See "Land of earlier versions" in [ARCHITECTURE.md, section 5](../ARCHITECTURE.md#5-deterministic-generation).
- **Portals lead to the Nether and back**, by Java Edition's rules, since 2026-12-26. The user asked for
  structures and portals on that day. The code is in `core/portals.h` and `portals.gd`. The way to the End
  leads through a stronghold. There is no dragon, because bosses come after 1.0, so the way back stands open.
  Travel stays on the pause screen of creative worlds.
- **Houses can be built** since 2026-12-26, because the structures need the same parts: stairs, slabs,
  fences, walls, doors, gates, trapdoors, ladders, bars, panes, chiselled and cracked stone, and logs
  that lie. The rules are in `core/building.h`, the shapes in `core/touch.h`. Iron doors wait for
  redstone, and there is no water in half blocks.
- **Water and lava run, sand and gravel fall**, by Java Edition's rules. The code is in
  `core/physics.h`.
- **There is light:** day and night, dark caves, torches, and everything that shines. See
  [ARCHITECTURE.md, section 7](../ARCHITECTURE.md#7-meshing-rendering-and-lighting). On
  2026-12-23 the user called it beautiful.
- **There is crafting:** 36 slots with stacks, drops that pop out and fly to the player,
  cracks and flying pieces, tools of five kinds that wear out and decide what a block leaves,
  the 2 × 2 and 3 × 3 grids with a recipe book and 515 recipes, furnaces, chests and buckets. See
  [ARCHITECTURE.md, section 8](../ARCHITECTURE.md#8-collision-and-simulation). The user asked
  for it on 2026-12-23 and played it on 2026-12-24. What still differs from Java Edition is at
  the end of [JAVA_CORE_REFERENCE.md](JAVA_CORE_REFERENCE.md#implemented-so-far).
- **Nothing vanishes from view any more.** Until 2026-12-23 everything drawn after the
  outline of a block was sometimes missing on the laptop. The outline was made of real lines,
  and it looks as if Intel's OpenGL driver for the HD 620 now and then stops drawing after
  those. **Never draw real lines (`PRIMITIVE_LINES`) in the world.** If something like it
  comes back, try the ANGLE renderer, which Godot itself prefers on this chip.
- **The laptop runs it well.** At 14 chunks it averaged 85 fps in normal play and 75 in fast
  travel with light on 2026-12-23, and 83 and 74 with crafting and survival a day later. 17 of
  4,954 frames were late, the slowest took 49 ms, and the check asked to be run once more. A run
  in between with 67 and 60 fps was in a maximised window with 1.8 times as many points to draw.
  In play the user noticed no difference and finds that everything runs smoothly. The numbers
  are in [PERFORMANCE.md](../PERFORMANCE.md#render-distance). If late frames bother anyone in
  play, draw every new region once when it arrives: a mesh probably costs most when it is first
  drawn.
- **Mouse:** the user found that movement is sometimes not registered and now thinks it is
  the touchpad: Windows ignores it for a moment after every key press. An earlier build
  also patches a matching bug of Godot 4.7.2. On 2026-12-25 they wrote that left clicks do not
  always respond while they move. Two things explain that: Windows holds back touchpads while
  keys are down (its setting "Touchpad sensitivity: Most sensitive" ends that), and a click that
  was over within one tick broke no grass, which then kept hiding the creature behind it. The
  second is fixed. On 2026-12-26 they wrote that attacking works much better now.

## Next

This order was sent to the user on 2026-12-22, and they have followed it so far. After creatures
they asked for ores, sounds and a living world.

1. **The finish for 1.0** includes settings and keys. Creative still needs a page with all blocks, blocks
   that do not run out, and instant mining.
2. **More places**, if the user wants them: monuments, bastions, outposts, mansions, ocean ruins, buried
   treasure and ancient cities.

Small things that are missing: springs, carts and rails in mines, traps in temples,
iron golems and cats. Boxes that keep what is in them, for the shells of city guards. Wings to glide with, which
lie in the ships of End cities in Java Edition. Squid for ink sacs, an alternative source of black dye. Monsters that wear or hold something,
slimes, and piglins, ghasts and whoever else lives in the Nether. Leather boots that walk on powder snow. A setting
for the sharpness of the 3D picture (`scaling_3d_scale`) would help whoever plays maximised on a
slow computer.

## Waiting for the user

- How the sounds are: which ones do not fit what they stand for, and which are too loud, too soft or
  annoying after an hour.
- Whether the nights are fair on Normal, and how the creatures look and move.
- One more performance check at 14 chunks in a window of the usual size. It would tell what
  creatures cost.
- How building with stairs, slabs, doors and fences feels compared with Java Edition.
- How villages and old places look, whether there are enough of them, and what villages cost on the laptop.
- How strongholds, fortresses and the End look and play, above all whether blazes and ender walkers are fair.
- How mining, crafting and the bag feel compared with Java Edition.
- How the new world looks and feels, and which biomes need work.
- Whether biomes should be larger. Rivers and mountains have about Java Edition's size, but
  climate zones are less than half as wide, so that the finite world holds all of them and
  a walk passes several. The periods in `climate_at()` set this.
- Multiplayer stays after 1.0. A Mac version has only been discussed.

In Codex, the project's default model for this work is GPT-6.1 Sol Max.
