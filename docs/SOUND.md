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

## Listening pass, 2026-12-27

The review covered the 181 effects at `850c749`. Of 455 QOA files, 132 changed across 55 effects.
The other 323 match byte for byte. Names, variant counts, rates and loop lengths stayed the same.
The files grew by 23,904 bytes in total. Synthesis runs only when making the files.

| Listen for | What changed |
| --- | --- |
| Mining and building | Stone chips used to sound like drops at half speed. Cracks and sliding grit now follow the blow. Netherrack crunches dry, timber splits and glass scatters. |
| Chests, doors and gates | A latch moves before a hinge turns. An uneven creak follows, then the panel or lid hits its stop. |
| Combat and gear | The bowstring loses tension, the arrow vibrates after impact and a shield rings at the rim. A broken tool sheds its head. Iron and gold armour now have buckles. |
| Creatures | Cows, sheep, hens and villagers vary their breath and timing. Ender walkers keep their original voice. Silverfish chirr in short runs. A dying blaze now follows the full falling pitch curve. |
| Water and lava | Swims, splashes, gulps and buckets have more rushing water and fewer isolated chirps. A slow heave, a tearing crust and a low thud distinguish lava. |
| Surroundings | Explosions, smoulders, cave rock and the basalt deltas share dry rubble. Four of eight cave takes changed. Portal travel ends in a distinct impact. |

For the next listening test, mine stone for a while, open a chest near villagers, then fire a bow
and block a shot. Check that the three combat sounds remain distinct with other voices playing.
The offline checks cannot settle fatigue or the spatial mix on a player's speakers.

## Reviewing sounds

Compare the same variant at the same gain before and after a change. Try mining strokes every
0.2 seconds at quarter volume and half speed, then break the block at full volume and 0.8 speed.
Let a loop wrap at least once. Check the encoded files with `python3 tools/sound/sound.py check`.

These tools also helped with the first set of sounds. None ships with the game.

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

For voices, compare the ordinary call, the hurt sound and the death sound together. Villagers
and ender walkers share the mouth and nose filters in `villagers.py`. The pulse and breath of
the reversed whisper are set separately in `strangers.py` so a change to one voice can leave
the other alone. The glassy hum of a city guard and its sharper attack cue are intentional.
