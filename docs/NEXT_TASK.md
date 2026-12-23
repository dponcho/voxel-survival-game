# Next task

Updated 2026-12-23 on branch `playable-world`.

## Where things stand

- **All 62 biomes of Java Edition 1.19 are in:** 52 in the overworld, three of them in caves,
  and five each in the Nether and the End. The user asked for them on 2026-12-22.
- **The world is generated the way Java Edition does it since 1.18:** slow fields for
  temperature, humidity, distance from the sea, erosion and rivers decide the shape of the
  land and its biome. This is version 4 of the generator.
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
- **Travel** on the pause screen takes the player to the nearest place of any biome and to
  the other two worlds. Pressing Space twice starts flight. Both are there to look at the
  world and stand in for portals and maps until those exist.
- **Water and lava run, sand and gravel fall**, by Java Edition's rules. The user asked for
  this on 2026-12-23. The code is in `core/physics.h`.
- **There is light:** day and night, dark caves, torches, and everything that shines. It is
  worked out with the faces of a region and stored nowhere. See
  [ARCHITECTURE.md, section 7](../ARCHITECTURE.md#7-meshing-rendering-and-lighting). The user
  has not seen it yet.
- **Things vanished from view on the laptop.** In the user's video of 2026-12-23 this happened
  only while a block was outlined: everything drawn after the outline was missing. The
  outline was made of real lines, and it looks as if Intel's OpenGL driver for the HD 620
  sometimes stops drawing after those. Since then it is made of thin triangles and drawn last. This could not be reproduced
  in the cloud, so the user has to say whether it is gone. If not, try the ANGLE renderer,
  which Godot itself prefers on this chip.
- **The laptop runs it well.** On 2026-12-22, before saving, it averaged 113 fps in normal
  play at 12 chunks, and the user found 16 chunks quite smooth too. Two single frames were
  late, by 16 and 4 ms: one when the route of the check turns by 75° at once, one after an
  edit in a forest. Probably a mesh costs most when it is first drawn. If a quick turn ever
  stutters in play, draw every new region once when it arrives.
- **Mouse:** the user found that movement is sometimes not registered and now thinks it is
  the touchpad: Windows ignores it for a moment after every key press. The last build also
  patches a matching bug of Godot 4.7.2. Look into it again when the user does.

## Next: crafting and tools

The user asked on 2026-12-22 that the animations not be forgotten: cracks that spread over a
block, particles, and drops that pop out and fly to the player. With them come the 27 further
slots with stacks of 64, the 2 × 2 and 3 × 3 grids with a recipe book, planks and sticks,
tools that wear out and decide what a block drops and how fast, and then furnaces and chests.

- What a chest or furnace holds goes into the same handover as blocks and player, or items
  can be lost or doubled. It needs a place in the file, and `CairnSave::FORMAT` + 1.
- Dropped items have to survive leaving the world too, as falling blocks do.
- Torches are a stopgap until they can be crafted: everybody starts with 64 and coal ore
  gives four (`yield_count`, `_give_torches`). Take that away then, but leave the player what
  they have.
- Later, creatures and beds can ask `CairnWorld.get_light` how light a place is.

## After that

This order was sent to the user on 2026-12-22. They had guessed that structures come first and
can still move them up.

1. **Survival:** health, hunger, falling, beds, dying and coming back.
2. **Creatures:** farm animals and the monsters of the night.
3. **Structures and portals:** villages, mineshafts, strongholds, temples, monuments, Nether
   fortresses and bastions, End cities and ancient cities. They come after crafting because
   they are built from crafted blocks and full of chests, and villages need villagers. New
   structures will appear in land the player has not seen yet.
4. **A living world:** weather, farming, fire that spreads, leaves that wither once their trunk
   is gone.
5. **The finish for 1.0:** sounds, a creative mode, settings and keys.

Small things the generator still lacks: powder snow and springs.

## Waiting for the user

- Whether anything still vanishes from view.
- How day, night and caves look on the laptop's screen, and whether it is still fast enough.
  Its performance check has not been run since light came.
- How the new world looks and feels, and which biomes need work.
- Whether biomes should be larger. Rivers and mountains have about Java Edition's size, but
  climate zones are less than half as wide, so that the finite world holds all of them and
  a walk passes several. The periods in `climate_at()` set this.
- Multiplayer stays after 1.0. A Mac version has only been discussed.

In Codex, the project's default model for this work is GPT-6.1 Sol Max.
