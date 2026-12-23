# Next task

Updated 2026-12-22 on branch `playable-world`.

## Where things stand

- **All 62 biomes of Java Edition 1.19 are in:** 52 in the overworld, three of them in caves,
  and five each in the Nether and the End. The user asked for them on 2026-12-22.
- **The world is generated the way Java Edition does it since 1.18:** slow fields for
  temperature, humidity, distance from the sea, erosion and rivers decide the shape of the
  land and its biome. This is version 3 of the generator.
- **Underground** there are tunnels and ravines that open to the surface every 50 to 100
  blocks, wide halls with pillars and ponds, lava at the bottom, deepslate, geodes, eight
  ores and lumps of other rock. Next to water caves stay closed, because water does not flow
  yet.
- **Travel** on the pause screen takes the player to the nearest place of any biome and to
  the other two worlds. Pressing Space twice starts flight. Both are there to look at the
  world and stand in for portals and maps until those exist.
- **Water** can be swum in and is where it lies: it fills a hole dug next to it, but it
  does not flow.
- **The laptop runs it well.** On 2026-12-22 it averaged 113 fps in normal play at 12
  chunks, and the user found 16 chunks quite smooth too. Two single frames were late, by 16
  and 4 ms: one when the route of the check turns by 75° at once, one after an edit in a
  forest. Probably a mesh costs most when it is first drawn. If a quick turn ever stutters
  in play, draw every new region once when it arrives.
- **Mouse:** the user found that movement is sometimes not registered and now thinks it is
  the touchpad: Windows ignores it for a moment after every key press. The last build also
  patches a matching bug of Godot 4.7.2. Look into it again when the user does.

## Next

The user decides which of these comes first.

1. **Saving.** The user wanted to wait until generation is close to Java's, because a saved
   world must not change when the generator does. Java Edition gets around that by saving
   every chunk that was ever generated, and not only what the player changed. Measured on
   this generator, that takes 1.7 KB for 16 × 16 blocks of the overworld from bottom to top,
   or 6.5 MB per square kilometre, with a palette per 16³ and zlib. Choose between the two
   before starting. The rest of the plan is unchanged: one SQLite store as
   in [ARCHITECTURE.md, section 9](../ARCHITECTURE.md#9-persistence-and-recovery), with
   seed, generator version, changed blocks, carried blocks and position in all three worlds.
2. **What the generator still lacks:** structures (villages, mineshafts, strongholds,
   temples, monuments, Nether fortresses and bastions, End cities and ancient cities), and
   small things such as powder snow and springs.

## After that

1. Sunlight and lamps, then real darkness in caves. The shade of a face is worked out when
   its mesh is built, so `cell_shade` in `core/block_mesh.h` is the place for it.
2. Leaves that wither once their trunk is gone, as in Java Edition, and water that flows.
3. The first survival slice in M4: tools, crafting, hunger and one creature. Cracks on the
   block, particles and drops that pop out and fly to the player come with it. The user
   asked that these not be forgotten.

## Waiting for the user

- How the new world looks and feels, and which biomes need work.
- Whether biomes should be larger. Rivers and mountains have about Java Edition's size, but
  climate zones are less than half as wide, so that the finite world holds all of them and
  a walk passes several. The periods in `climate_at()` set this.
- Multiplayer stays after 1.0. A Mac version has only been discussed.

In Codex, the project's default model for this work is GPT-6.1 Sol Max.
