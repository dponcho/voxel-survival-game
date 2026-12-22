# Next task

Updated 2026-12-22 on branch `playable-world`.

## Where things stand

- **M1 is decided.** The engine is good enough, with 32³ render regions and one
  terrain worker. [M1_RESULT.md](M1_RESULT.md) has the evidence and its limits.
- **The laptop runs the generated hills well.** The performance check passed there on
  2026-12-22 at six chunks. The user finds walking and mining smooth.
- **Walking** now has Java Edition's speed.
- **Render distance** is a setting from 4 to 24 chunks. How far the laptop can go is not
  known yet. The performance check at 10 or 12 chunks will tell.

## Decide first: trees or saving

The user says the fog makes the world seem empty. The render distance setting helps, and
trees would help more. Planting them before the first saved world also spares the old
code: saving freezes the generator, and trees change what it builds. The plan so far puts saving first. Ask the user which comes next.

## Trees

**Result:** woods on the hillsides, with trunks and leaves that can be mined and placed.

**Scope:** one kind of tree and two new blocks. A tree belongs to the column it stands in.
Each chunk works out every tree that reaches into it from the seed alone, so neighbouring
chunks always agree. Leaves can start as solid cubes, like Java Edition's Fast graphics.
This is generator version 2, with a new reference checksum.

**Done when:** no tree is cut off at a chunk border, whatever the order of loading; woods
leave room to walk; and the performance check still passes on the laptop at six chunks.

## Saving: keep the world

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

**Watch out for:** the first saved world freezes the generator version it was made with.
After that, any change to what `world_gen.h` builds needs a new version number, and old
worlds keep the old code. Changed blocks are stored as differences from the generated world, so opening
them with another generator would scramble them.

## After that

1. Deposits, then darkness in caves, sunlight and lamps.
2. The first survival slice in M4: tools, crafting, hunger and one creature. Cracks on the
   block, particles and drops that pop out and fly to the player come with it. The user
   asked that these not be forgotten.

## Waiting for the user

- Trees or saving first.
- The performance check at a longer render distance on the laptop.
- Multiplayer stays after 1.0. A Mac version has only been discussed.

In Codex, the project's default model for this work is GPT-6.1 Sol Max.
