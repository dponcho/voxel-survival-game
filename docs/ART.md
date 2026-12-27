# Guide for the art agent

**Your task:** redraw the pictures of blocks, things and creatures so that Cairn looks more beautiful and of one
piece. Nothing else about the game changes. This page replaces the reading list in AGENTS.md: read nothing else
first, build nothing, and leave the engine alone. All pictures are drawn by small Python scripts, and one command
shows you the result as the game would draw it: in two real screenshots 99 % of the pixels were the same or nearly so.

## Start

```
git fetch origin && git switch -c art/first-pass origin/playable-world    # origin/main once pull request 3 is merged
python3 -c "import PIL" || pip install pillow
```

Below, `art` stands for `python3 tools/art/art.py`.

| Command | Shows | Costs about |
| --- | --- | --- |
| `art find`, `art find rock.py`, `art find oak` | all files; what a file draws, with numbers; where a picture is drawn (file:line) and which blocks use it | 200–800 tokens |
| `art see rock.py` | every picture of a file, small | 300–700 |
| `art see stone cobble zombie STICK` | up to 12 names, flat and in space, **before and now**, with numbers | 400–1,000 |
| `art land forest --creatures cow,zombie [--night] [--before]` | real land, lit as in the game (`--wide 640` costs half; a wrong name lists all biomes) | 350–1,400 |
| `art land "forest,desert,snowy taiga,badlands,crimson forest,lush caves"` | several, small | 500 for six |
| `art check` | redraws all sheets, lists every picture that changed | 100–500 |

`see` and `land` write `.work/art/see.png`; open that. "Before" is the last commit; `--since playable-world` compares
with another one. `see`, `land` and `check` first redraw the sheets in `game/art`, icons included, so those are always up to
date. All take a few seconds, and the very first `see` or `land` ten more.

## The loop

1. `art see FILE.py`, then read that one file (75–280 lines). Decide on all its pictures together.
2. Change several, then `art see` those. Two or three rounds are enough; then go on.
3. When a file is done, look at one `art land` where it matters, run `art check` (did anything change that should not
   have?), and commit `tools/art` and `game/art` together, as Claude `<noreply@anthropic.com>`.

To save tokens: never open `game/art/*.png`, `art.py`, `preview.cpp`, `draw_blocks.py`, `draw_creatures.py` or a `brush.py`;
what you need from them is below. `flowers.py` and `draw_items.py` are long, so read only the maps you change
(`grep -n '"poppy"' tools/art/blocks/flowers.py`). Do not look at the same thing twice, and do not run the tests or build the
game for pictures.

## Where things are

- `tools/art/blocks/*.py`: 492 pictures in 20 files. `joinery.py` holds doors, trapdoors, ladders and bars,
  `carved.py` chiselled and cracked stone, `farm.py` crops, tilled soil and hay, `ruins.py` webs, cages and lanterns, `end.py` frames,
  rods, nether wart and ender chests.
  Stairs, slabs, fences and walls show the pictures of their material. `tools/art/creatures/*.py`: a file for each kind.
  Villagers are drawn in light greys, because `figures.h` dyes their cloth, skin and hair.
- `tools/art/draw_items.py`: things to carry, as maps of 16 × 16 letters (`"o"` rim, `"l" "m" "d"` light, middle, dark),
  tools in `TOOLS` × `MAKES`; the bow, the cracks and the player's arm. `harvest.py`: seeds, vegetables and what is
  baked from them. `ender.py`: rods, pearls, eyes and fire charges. `draw_gauges.py`: hearts and the player in the bag. `draw_liquids.py`: the films of water and lava,
  which are what one sees of them (needs numpy). The stars in the portal of the End are drawn by `game/art/portal.gdshader`.
- `native/sandbox_world/core/figures.h`: sizes and poses of the boxes that creatures are made of.
- `native/sandbox_world/core/biomes.h`: the colours of grass, leaves and water for each biome.

## Drawing blocks

A picture is a function with its name: `@draws def stone(p)`; `@draws_tall` draws 16 × 32 for the two halves of a
plant; `DRAWINGS.update(name=draw)` and loops share one function between several. Colours are `"rrggbb"`. x goes right
and y down, both 0–15, and what leaves on one side comes back on the other, so walls have no seams.

```
p.mottle(colours, large, small, grain)     blotches: wide ones, smaller ones, single pixels
p.fill(f)  p.fill(f, colours)              f(x, y) gives a colour, or a level 0–1 among the colours
p.put(x, y, c)  p.tone(x, y, factor)  p.line(x, y, dx, dy, colours)  p.stamp(x, y, rows, {letter: c})   "." is a gap
p.noise(across, down)                      gives f(x, y), -1 to 1; p.noise(3, 16) lies in streaks
p.stones(n)                                gives f(x, y) = (stone, dx, dy, gap): cells, place in the cell, way to the next
p.levels(n)  p.spots(n)  p.spread(a)  p.pick(list)  p.random()     chance; the name of the picture is the seed
p.settle(share)                            evens out blotches that would show as a grid: last, for anything wide
shade(c, f) shades(c, *f) mix(a, b, share) step(level, colours)    colours
plain(*c) cracks fringe curve strands rim(p, light, dark) onto(p, "other")     motifs; see brush.py if you use one
```

- **Grey for the biome:** `grey(0–1)` and `greys(...)` are multiplied by the colour of the biome. Only pictures that `find`
  marks GRASS, LEAVES or WATER may use them; there the lightest should reach 1, or the land turns dull.
- **Turned at random:** ground, rock, ores, leaves, clay and concrete come in all four directions, turf and deepslate tops
  too. Their light must not come from one side, and nothing in them may have an up. `any_way_up` in `block_mesh.h` lists them.
- **The game adds light:** tops are fully lit, north and south 83 %, east and west 69 %, undersides 55 %, corners darker.
  So paint only small light: an edge, a groove. Made things have it from the upper left.
- Pixels of plants are there or not; solid blocks have no holes. The command says if one breaks a rule.

## Drawing creatures

Each part is a box with six sides, and the function gets `b`: `b.name`, `b.top bottom right front left back`, `b.around`,
`b.all`. `b.fill(colours, size, squeeze, grain, sides)` mottles it without seams, `b.fades()` darkens its lower edge,
`b.fringe(depth)` lets it hang down in strands. For a side: `side.put(x, y, c)`, `side.tone(x, y, f)`, `side.cut(x, y)`,
`side.rows("kw.. kk..", {"k": "1c130e"}, x, y)`, `side.wide`, `side.high`. A colour `"*rrggbb"` in `rows` shines at night.

**Shapes** (`figures.h`): `CAIRN_PARTS` has width, height and depth in pixels, and a function for each kind sets its boxes:
`box(frame, PART, x, y, z)`, the middle in pixels, up is +y, the front is -z; `frame.moved(...)`, `.about_x(angle)`. Keep
the size of the whole creature, which decides what hits it. The preview shows changes at once, but the Windows build
takes an hour more. So do all of them in **one** commit at the end, and run this once:
`c++ -std=c++17 -O1 tests/native/test_creatures.cpp -o /tmp/t && /tmp/t`. The same goes for `biomes.h`.

## What must hold

- Names, order and number of blocks, things and biomes; everything the generator builds; scripts of the game.
- **Everything is our own.** Draw from the material itself. Never copy, trace or rebuild a picture from Minecraft or a
  texture pack, and do not look any up. Cairn's animals and monsters keep their own character: the shaggy cow with wide
  horns, the banded pig, the smoulder, which is a cairn with embers inside.
- Everybody must know at a glance what a block is: oak stays oak, and an ore says which one it is from 10 blocks away.
- 16 pixels to a block, no smooth gradients, no outlines around blocks.
- Better, not different: this is a finishing pass. What reads well already stays as it is.

## Direction

A hand-painted miniature: calm surfaces, clear shapes, warm light and cool shadows.

1. **Shape instead of noise.** `find` and `see` give two numbers, written here as contrast/noise. Pure chance has a noise of
   113 %, and above 90 % a picture is confetti. What reads well here lies at 30–85 %: planks 23/37, stone bricks 19/48, cobble
   25/79. Group pixels into clumps of 3 to 8 that follow the material: leaves in tufts, rock in planes with chipped edges,
   soil in crumbs. `p.stones(n)` is a good start for that; `p.mottle` with much `grain` is where the noise comes from.
2. **Contrast by area.** Wide ground, rock and leaves 6–16, so that they stay calm; built blocks 12–25; ores, flowers and
   lamps 25–50, because they are to be found. Below 5 a wall looks like plastic. The numbers are hints, your eyes decide.
3. **Four to six tones for a material**, and the hue moves with them: shadows towards blue or violet, lights towards yellow.
   Not one colour made darker and lighter.
4. **Look-alikes differ in two things**, such as hue and structure: see the list below.
5. **Families speak one language:** all planks have the same boards but their own grain; all ores the same way of sitting
   in the rock; all metal the same shine.
6. Judge from afar and in numbers of blocks. A picture that is fine alone but shows a grid or stripes in `land` is not done.

## What to do, by how much of the screen it fills

Seen on 2026-12-25 in twelve biomes; trust your own eyes where they differ.

1. **`leaves.py`**: spruce, acacia, birch, oak and azalea are confetti (noise 95–117 %), and all trees look alike up close.
   Tufts with dark gaps, a leaf shape of its own for each. The jungle looks neon in `land`: softer.
2. **`soil.py`**: turf (7/101), soil, podzol, moss and mycelium are noise, and turf shows slanting streaks from afar. Snow is
   nearly blank and could have soft drifts.
3. **`rock.py`**: stone (6/88) is a flat wash, yet most of what one mines; andesite, tuff, granite, deepslate tops and blackstone
   are noise, smooth basalt nothing at all. Calcite, diorite, snow, quartz and white concrete are hard to tell apart.
4. **`sand.py`**: the clays of the badlands are single colours (contrast 0–4); a trace of layers or of the fire. Gravel is the
   noisiest of all (115 %). Sand could have ripples.
5. **`wood.py`**: nine planks share one drawing down to the nails. Barks are good.
6. **`nether.py`**: crimson forest is dark red on dark red, warped forest teal on teal. Turf, rock, caps and stems need
   steps in brightness, so that one sees where the ground ends.
7. **Creatures**: the zombie and its shroud are equally grey-brown, so head and hands get lost; bodies are evenly mottled where
   lighter backs and darker bellies would give them form. Look at monsters with `--night`: eyes and outline must still read.
8. **`crafted.py`, `masonry.py`**: chests are plain boards, polished stones only their rock with a rim, and the torch is thin.
9. **Water** (`draw_liquids.py`): dark and very even from afar.
10. Last `plants.py`, `minerals.py`, `sculk.py`, `sea.py`, `flowers.py`, `fruit.py`, `dyed.py` and `draw_items.py`: mostly good.
    Touch what falls out of line with the rest.

## Handing over

Push your branch and open a **draft** pull request against `playable-world` that says in a few lines what changed and why. Its
checks build a game for Windows in about 30 minutes, or 90 with a changed header.
Do not merge, tag or touch other branches: that is Daniel's decision. If the sheets collide with another branch, keep
either side and run `art all`. Send Daniel a short, plain message with a link to the build and the before-and-after pictures
(`--out FILE.png`). He only downloads and plays; what he says about the look counts more than this page.
