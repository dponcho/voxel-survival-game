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

An agent cannot listen. Two things helped: spectrograms beside those of real things, and a free
classifier of sounds (YAMNet) that says what it takes a sound for, best on a whole scene that was
recorded in the game. Neither says whether something is pleasant. That is for the user to say.
