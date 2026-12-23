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
- **Worlds are saved.** The user chose this on 2026-12-22. Play leads to a list of worlds with
  names, seeds, backups and deleting. Everything the player does reaches one SQLite file
  within about a second. As in Java Edition the file keeps every column that was ever loaded,
  about 9 MB per square kilometre, so the generator may still change: land that was seen stays
  as it was. **Every such change needs `GENERATOR_VERSION` + 1.** See
  [ARCHITECTURE.md, section 9](../ARCHITECTURE.md#9-persistence-and-recovery).
- **Travel** on the pause screen takes the player to the nearest place of any biome and to
  the other two worlds. Pressing Space twice starts flight. Both are there to look at the
  world and stand in for portals and maps until those exist.
- **Water** can be swum in and is where it lies: it fills a hole dug next to it, but it
  does not flow.
- **The laptop runs it well.** On 2026-12-22, before saving, it averaged 113 fps in normal
  play at 12 chunks, and the user found 16 chunks quite smooth too. Two single frames were
  late, by 16 and 4 ms: one when the route of the check turns by 75° at once, one after an
  edit in a forest. Probably a mesh costs most when it is first drawn. If a quick turn ever
  stutters in play, draw every new region once when it arrives.
- **Mouse:** the user found that movement is sometimes not registered and now thinks it is
  the touchpad: Windows ignores it for a moment after every key press. The last build also
  patches a matching bug of Godot 4.7.2. Look into it again when the user does.

## Next: light

Day and night, caves that are really dark, and light from torches, lava, glowstone and other
blocks that shine. The shade of a face is worked out when its mesh is built, so `cell_shade`
in `core/block_mesh.h` is the place for it. Sunlight and lamplight need separate values, so
that the sun can set without building every mesh again. The time of day belongs into the
player's state in the file. Creatures and beds will need to ask how light a place is.

## After that

This order was sent to the user on 2026-12-22. They had guessed that structures come first and
can still move them up.

1. **Crafting and tools:** cracks on the block, particles, drops that pop out and fly to the
   player (the user asked that these not be forgotten), the 27 further slots, crafting grids,
   furnaces, chests, tools that wear out.
2. **Survival:** health, hunger, falling, beds, dying and coming back.
3. **Creatures:** farm animals and the monsters of the night.
4. **Structures and portals:** villages, mineshafts, strongholds, temples, monuments, Nether
   fortresses and bastions, End cities and ancient cities. They come after crafting because
   they are built from crafted blocks and full of chests, and villages need villagers. New
   structures will appear in land the player has not seen yet.
5. **A living world:** water and lava that flow, sand that falls, weather, farming, leaves that
   wither once their trunk is gone.
6. **The finish for 1.0:** sounds, a creative mode, settings and keys.

Small things the generator still lacks: powder snow and springs.

## Waiting for the user

- How the new world looks and feels, and which biomes need work.
- Whether biomes should be larger. Rivers and mountains have about Java Edition's size, but
  climate zones are less than half as wide, so that the finite world holds all of them and
  a walk passes several. The periods in `climate_at()` set this.
- Multiplayer stays after 1.0. A Mac version has only been discussed.

In Codex, the project's default model for this work is GPT-6.1 Sol Max.
