# Next task

Updated 2026-12-24 on branch `playable-world`.

## Where things stand

- **All 62 biomes of Java Edition 1.19 are in:** 52 in the overworld, three of them in caves,
  and five each in the Nether and the End. The user asked for them on 2026-12-22.
- **The world is generated the way Java Edition does it since 1.18:** slow fields for
  temperature, humidity, distance from the sea, erosion and rivers decide the shape of the
  land and its biome. This is version 5 of the generator, which added powder snow.
- **Underground** there are tunnels and ravines that open to the surface every 50 to 100
  blocks, wide halls with pillars and ponds, lava at the bottom, deepslate, geodes, eight
  ores and lumps of other rock. Next to water caves stay closed, so that nothing in new land
  has to run before the player touches it.
- **Worlds are saved.** The user chose this on 2026-12-22. Play leads to a list of worlds with
  names, seeds, backups and deleting. Everything the player does reaches one SQLite file
  within about a second. As in Java Edition the file keeps every column that was ever loaded,
  about 9 MB per square kilometre, so the generator may still change: land that was seen stays
  as it was. **Every such change needs `GENERATOR_VERSION` + 1.** See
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
  says what every danger costs. Difficulty is always Normal: nobody starves to death.
- **Water and lava run, sand and gravel fall**, by Java Edition's rules. The code is in
  `core/physics.h`.
- **There is light:** day and night, dark caves, torches, and everything that shines. See
  [ARCHITECTURE.md, section 7](../ARCHITECTURE.md#7-meshing-rendering-and-lighting). On
  2026-12-23 the user called it beautiful.
- **There is crafting:** 36 slots with stacks, drops that pop out and fly to the player,
  cracks and flying pieces, tools of five kinds that wear out and decide what a block leaves,
  the 2 × 2 and 3 × 3 grids with a recipe book, furnaces, chests and buckets. See
  [ARCHITECTURE.md, section 8](../ARCHITECTURE.md#8-collision-and-simulation). The user asked
  for it on 2026-12-23 and played it on 2026-12-24. What still differs from Java Edition is at
  the end of [JAVA_CORE_REFERENCE.md](JAVA_CORE_REFERENCE.md#implemented-so-far).
- **Nothing vanishes from view any more.** Until 2026-12-23 everything drawn after the
  outline of a block was sometimes missing on the laptop. The outline was made of real lines,
  and it looks as if Intel's OpenGL driver for the HD 620 now and then stops drawing after
  those. **Never draw real lines (`PRIMITIVE_LINES`) in the world.** If something like it
  comes back, try the ANGLE renderer, which Godot itself prefers on this chip.
- **The laptop runs it well.** At 14 chunks with light it averaged 85 fps in normal play and
  75 in fast travel on 2026-12-23. 25 of 5,078 frames were late, the slowest took 47.5 ms, and
  the check asked to be run once more. In play the user noticed no difference and finds that
  everything runs smoothly. With crafting, on 2026-12-24, it was 67 and 60 fps, but in a
  maximised window with 1.8 times as many points to draw, so nobody knows yet what crafting
  costs. The user wrote that the average is down to 60 fps and that they cannot tell the
  difference in play. The numbers are in
  [PERFORMANCE.md](../PERFORMANCE.md#render-distance). If late frames bother anyone in play,
  draw every new region once when it arrives: a mesh probably costs most when it is first
  drawn.
- **Mouse:** the user found that movement is sometimes not registered and now thinks it is
  the touchpad: Windows ignores it for a moment after every key press. The last build also
  patches a matching bug of Godot 4.7.2. Look into it again when the user does.

## Next: creatures

This order was sent to the user on 2026-12-22, and they have followed it so far.

1. **Creatures:** farm animals and the monsters of the night. Ask `CairnWorld.get_light` how
   light a place is. With sheep come wool and **beds**: a place to come back to and a way
   through the night. The user was told that beds wait for the sheep. Meat is the food that is
   missing most. With monsters come fighting, armour and the choice of a difficulty, for
   which `core/survival.h` has one place each (`hurt`, `STARVES_TO`).
2. **Structures and portals:** villages, mineshafts, strongholds, temples, monuments, Nether
   fortresses and bastions, End cities and ancient cities. They come late because they are
   built from crafted blocks and full of chests, and villages need villagers. New structures
   will appear in land the player has not seen yet.
3. **A living world:** weather, farming, fire that spreads, leaves that wither once their trunk
   is gone. If there turns out to be too little to eat, simple farming can come first.
4. **The finish for 1.0:** sounds, settings and keys. Creative still needs a page with all
   blocks, blocks that do not run out, and instant mining.

A **building set** can come at any time: stairs, slabs, walls, fences, doors, trapdoors,
ladders and signs. They need shapes that bump and light by halves of a block, and a state for
each block (`core/touch.h`, `core/light.h`). Logs that lie on their side belong to it.

Small things that are missing: springs, ladders, flint and steel, hay, and vines in caves that
bear new berries. A setting for the sharpness of the 3D picture (`scaling_3d_scale`) would help
whoever plays maximised on a slow computer.

## Waiting for the user

- How survival feels: whether there is enough to eat, whether the dangers are fair, and
  whether the way back after dying works out. Nothing of it has been played on the laptop.
- One more performance check at 14 chunks without maximising the window. It would tell what
  crafting and survival cost. `report.txt` now names the window.
- How mining, crafting and the bag feel compared with Java Edition.
- How the new world looks and feels, and which biomes need work.
- Whether biomes should be larger. Rivers and mountains have about Java Edition's size, but
  climate zones are less than half as wide, so that the finite world holds all of them and
  a walk passes several. The periods in `climate_at()` set this.
- Multiplayer stays after 1.0. A Mac version has only been discussed.

In Codex, the project's default model for this work is GPT-6.1 Sol Max.
