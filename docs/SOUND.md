# Sounds

Everything that is heard is synthesised by `tools/sound` from oscillators, noise and filters. No
recording is in it, and nothing is taken from Minecraft or any other game. Keep it that way.

| Where | What |
| --- | --- |
| `tools/sound/*.py` | One file for each family with a function for each sound, and `bench.py` with what they share |
| `game/sound/*.qoa` | What comes out: mono, in the format [QOA](https://qoaformat.org), which the engine unpacks while it plays |
| `game/sound/sounds.json` | How many variants there are of each, how long they are, and which ones go round |
| `game/scripts/sounds.gd` | Plays them. `ABOUT` says how loud each is, how much its pitch varies, which slider it follows and what the captions call it |
| `game/scripts/ears.gd` | When something is played |
| `game/scripts/materials.gd` | Which of the 26 materials a block sounds like |

`python3 tools/sound/sound.py` does everything and needs numpy, scipy and Pillow:

- `make NAME ...` renders sounds, or all of them without a name, and writes the list.
- `see NAME ...` draws all variants as waveform and spectrogram into one picture.
- `check` holds every file to the rules below.
- `board FILE.html NAME ...` makes a page to listen to all of them, steps and digging as the game plays
  them. It opens with the sounds that are named, so name those that need a listener most. Whoever
  listens can mark what does not fit and copy the list. It needs ffmpeg.

## Rules

- All files are equally loud: -20 dB, K-weighted, in their loudest tenth of a second, and -26 on
  average for what goes round or comes from afar. **Change loudness in `ABOUT`, never in a file.**
- They begin at once, end in silence, and do not clip. What goes round has no seam.
- The variants of a name are the same thing done again: other grains and timing, and a pitch within
  6 %. What is heard thousands of times stays soft, dull and short, and nothing is shrill.
- The seed of a sound is its name and number, so changing one never changes another.
- A material needs `_step` (4) and `_dig` (3). Steps are played at 0.22 and digging at 1, with the
  numbers of Java Edition for pitch: 0.8 for a block that breaks or is put down, 0.5 for a stroke.

## Judging without ears

An agent cannot listen. Three things helped, and none of them goes into the game:

- **A model that links words and sounds** (LAION CLAP) says how well a sound fits a description, such as
  "a wooden chest creaking open" against "a crow cawing". On 75 real recordings it was right each time, and
  it agreed with every sound that Daniel turned down. Compare many descriptions, average over many seeds
  of a recipe, and listen to what fits second best too. A search over the settings of a recipe with it
  found the creak, the mud, the bucket and the lava.
- A free classifier of sounds (YAMNet), best on a whole scene that was recorded in the game.
- Spectrograms beside those of real things.

None of them says whether something is pleasant. That is for the user to say.

What he said so far: a creak needs ticks slow enough to count, about 18 in a second, not a buzz. Bubbles
make water of everything, so mud and what is large does without them. **Nothing drips or bubbles in the
Nether but lava**, and there it is thick and slow. Single clicks with an echo sound like drops, too.

On 2026-12-28 he compared these sounds with a second version of 55 of them and kept these, except for running
water, buckets of water and explosions, which he likes better the other way (they are in now). He also said:

- **Water swooshes and sloshes. No bubble in it may be heard by itself.** `flow` in `bench.py` is made for that:
  noise that is torn by eddies. `froth` and `spatter` are bubbles and drops, hundreds of them, and stay in the background.
  To measure it: single tones made up 23 to 77 % of the strokes, splashes and dives that he turned down, and 3 to 7 %
  of the running water and the buckets that he likes. In the new strokes, splashes and dives it is 2 % at most.
- **A zombie is no man who moans.** A living voice has one throat, holds its tone, and glides from one to the next.
  So the zombie has two, almost an octave apart and never in step, whose folds fail at every second beat.
- **Eating is soft and round, not jagged.** The peaks of the old one stood 3.4 times above its mean loudness from one
  hundredth of a second to the next. In plain noise it is 2.5, and in the new one 2.3.

Not judged yet: everything in `strangers.py` and `guards.py`, which came with the Nether's fortresses, the End and its cities. The model takes the
breath of a blaze for "Darth Vader breathing" and "a dragon breathing fire", the speech of an ender walker, which runs
backwards, for "a monster breathing heavily", its cry for "a scary creature screaming", and the last frame for "a portal
opening". Stone that is pushed over stone needs dry noise alone: with short tones in it the model hears bubbles.

Neither are the doors (`things.py`) and the voices of villagers (`villagers.py`), which hum and murmur
without words. The model puts "a person humming" first for them, but "a robot voice" is close behind, and
for the longest one it says "a zombie groaning". What helped: air that goes through one tone of the throat
after the other instead of all at once, and a little echo from the walls around.
