# Next task

Updated 2026-12-22 on branch `playable-world`.

## Where things stand

- **M1 is decided.** The engine is good enough, with 32³ render regions and one
  terrain worker. [M1_RESULT.md](M1_RESULT.md) has the evidence and its limits.
- **The laptop runs the generated hills well.** The performance check passed there on
  2026-12-22 at six chunks. At 24 chunks it did not pass, but the user found it just as
  smooth and good enough to play.
- **Trees** stand in the hills since then. They make a view about half as heavy again at
  six chunks and a quarter heavier at 24. The laptop has not been measured with them.
- **Building** works as in Java Edition: Shift leans out over an edge, and the right
  button places for as long as it is held.
- **Mouse:** the user found that movement is sometimes not registered. Godot 4.7.2 has a
  matching bug on Windows, and this build patches it. Whether that cures it is not known
  until the user has played. If it does not, ask whether they use the touchpad: Windows
  ignores it for a moment after every key press.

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
worlds keep the old code. Changed blocks are stored as differences from the generated
world, so opening them with another generator would scramble them.

## After that

1. Deposits, then darkness in caves, sunlight and lamps.
2. Leaves that wither once their trunk is gone, as in Java Edition.
3. The first survival slice in M4: tools, crafting, hunger and one creature. Cracks on the
   block, particles and drops that pop out and fly to the player come with it. The user
   asked that these not be forgotten.

## Waiting for the user

- Whether the mouse now always responds, and how bridging feels.
- The performance check on the laptop with trees, at six chunks and at the distance the
  user likes to play.
- Multiplayer stays after 1.0. A Mac version has only been discussed.

In Codex, the project's default model for this work is GPT-6.1 Sol Max.
