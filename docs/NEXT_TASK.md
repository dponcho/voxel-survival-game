# Next task

Updated 2026-12-22 on branch `playable-world`.

## Where things stand

- **The world is generated the way Java Edition does it** since version 3 of the
  generator: slow fields for temperature, humidity, distance from the sea, erosion and
  rivers decide the shape of the land and its biome. The user asked for all biomes up to
  Java 1.19, for the Nether and for the End, starting with those that were in the game by 1.8.
- **47 of the 52 overworld biomes are built:** everything known by 1.8, the ocean kinds of
  1.13 and the mountain biomes of 1.18. The Nether has the Nether wastes, and the End its
  main island with the pillars and the small islands far out.
- **Caves and ravines** open to the surface every 50 to 100 blocks. Next to water they stay
  closed, because water does not flow yet.
- **Travel** on the pause screen takes the player to the nearest place of any biome and to
  the other two worlds. Pressing Space twice starts flight. Both are there to look at the
  world and stand in for portals and maps until those exist.
- **Water** can be swum in and is where it lies: it fills a hole dug next to it, but it
  does not flow.
- **The laptop has not run any of this yet.** The old hills passed the performance check
  there at six chunks, and 24 chunks was good enough to play. A dense forest or jungle now
  draws about three times as much at the same distance.
- **Mouse:** the user found that movement is sometimes not registered and now thinks it is
  the touchpad: Windows ignores it for a moment after every key press. The last build also
  patches a matching bug of Godot 4.7.2. Look into it again when the user does.

## The rest of the biomes

**Result:** every biome in the travel list can be chosen.

They already have their numbers in `core/biomes.h` and, on the surface, their climate.
`built_biome()` puts the nearest finished one in their place until they are ready.

| Biome | Since | Needs |
| --- | --- | --- |
| Bamboo jungle | 1.14 | Bamboo as a block; podzol is there |
| Soul sand valley, crimson forest, warped forest, basalt deltas | 1.16 | A choice of biome in `nether_biome()`, about a dozen blocks, huge fungi |
| End midlands, highlands, barrens and small islands | 1.9 | Chorus plants. The islands themselves are there |
| Lush caves, dripstone caves | 1.18 | Caves wide enough to hold them, and biomes chosen by depth as well |
| Mangrove swamp | 1.19 | Mangroves with roots, mud |
| Deep dark | 1.19 | The same as the other cave biomes, and sculk |

**Done when:** each can be reached from the list, has a native test for what makes it
special, and the performance check still passes on the laptop.

## After that

1. What else the generator of Java Edition makes: ores, wide caves, kelp and coral, villages
   and the other structures.
2. **Saving.** The user chose to wait until generation is close to Java's, because the first
   saved world freezes the generator it was made with. The plan is unchanged: one SQLite
   store as in [ARCHITECTURE.md, section 9](../ARCHITECTURE.md#9-persistence-and-recovery),
   starting with seed, generator version, changed blocks, carried blocks and position, in
   all three worlds.
3. Sunlight and lamps, then darkness in caves. The shade of a face is worked out when its
   mesh is built, so `cell_shade` in `core/block_mesh.h` is the place for it.
4. Leaves that wither once their trunk is gone, as in Java Edition.
5. The first survival slice in M4: tools, crafting, hunger and one creature. Cracks on the
   block, particles and drops that pop out and fly to the player come with it. The user
   asked that these not be forgotten.

## Waiting for the user

- How the new world looks and feels, and which biomes need work.
- The performance check on the laptop, at six chunks and at the distance the user likes.
- Whether biomes should be larger. Rivers and mountains have about Java Edition's size, but
  climate zones are less than half as wide, so that the finite world holds all of them and
  a walk passes several. The periods in `climate_at()` set this.
- Multiplayer stays after 1.0. A Mac version has only been discussed.

In Codex, the project's default model for this work is GPT-6.1 Sol Max.
