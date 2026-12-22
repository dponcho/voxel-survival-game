# Next task

Updated 2026-12-21 on branch `playable-world`.

## Where things stand

- **M1 is decided.** The engine is good enough, with 32³ render regions and one
  terrain worker. [M1_RESULT.md](M1_RESULT.md) has the evidence and its limits.
- **Explore is playable.** Generated hills and caves can be walked end to end, holding
  the button keeps mining, and terrain never stops updating. The world is still
  temporary.
- **Performance check** in the main menu measures the real game in two minutes.
- **Not known yet:** how fast the generated terrain runs on the HD 620 laptop, and how
  walking and mining feel with a real mouse. The player's first run answers both. If
  the check does not pass, fix that before adding anything.

## Next: keep the world

**Result:** leaving and coming back continues the same world, with every changed block,
the carried blocks and the player where they were.

**Scope:** one world. Explore continues it, and a separate button starts a new one after
asking. Use the SQLite store in [ARCHITECTURE.md, section 9](../ARCHITECTURE.md#9-persistence-and-recovery),
limited to what exists now: seed, generator version, changed blocks (`EditStore`),
carried blocks, position and view. Voxel Tools already compiles SQLite 3.51.0 into the
engine, from its `thirdparty/sqlite` folder. Use that copy.

**Done when:**

- A mined block and the block added to the player's hands are always saved together.
  Ending the program at any moment loses at most two seconds and never duplicates or
  loses a block.
- Saving happens away from the frame, at least once a second while something changes.
  Leaving waits for it and says so if it fails.
- A full disk, a read-only folder and a damaged file each give a plain message and leave
  the last good copy alone. A file from a newer version is refused, not rewritten.
- The performance check still passes with saving on.

**Watch out for:** the first saved world freezes generator version 1. After that, any
change to what `world_gen.h` builds needs a new version number, and old worlds keep the
old code. Changed blocks are stored as differences from the generated world, so opening
them with another generator would scramble them.

## After that

1. Trees and deposits, the first structures that cross chunk borders. They make generator
   version 2.
2. Darkness in caves, sunlight and lamps.
3. The first survival slice in M4: tools, crafting, hunger and one creature.

## Waiting for the user

- Walking speed is still 3 m/s. Java Edition walks at 4.317 m/s.
- Multiplayer stays after 1.0. A Mac version has only been discussed.

In Codex, the project's default model for this work is GPT-6.1 Sol Max.
