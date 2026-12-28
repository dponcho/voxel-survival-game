"""Makes one page to listen to everything, with all sounds inside it as MP3: every browser can play that, phones too."""
import base64
import html
import json
import subprocess
import zlib

import numpy as np

ROLL = 0.25  # Seconds of a loop that are repeated on both sides, because MP3 adds a little silence at the ends.
BARS = 26  # In the small picture of a sound.

# What stands together on the page, and what each sound is there. The materials follow by themselves.
CARDS = {
    "Animals": {
        "Cow": "cow_say voice, cow_hurt hurt, cow_step steps",
        "Pig": "pig_say voice, pig_hurt hurt, pig_step steps",
        "Sheep": "sheep_say voice, sheep_step steps",
        "Chicken": "hen_say voice, hen_hurt hurt, hen_step steps, egg lays an egg",
    },
    "Monsters": {
        "Zombie": "zombie_say voice, zombie_hurt hurt, zombie_death dies, zombie_step steps",
        "Skeleton": "skeleton_say rattles, skeleton_hurt hurt, skeleton_death falls apart, skeleton_step steps",
        "Spider": "spider_say voice, spider_death dies, spider_step steps",
        "Villager": "villager_say voice, villager_hurt hurt, villager_death dies",
        "Smoulder": "smoulder_fuse about to burst, smoulder_hurt hurt, smoulder_death crumbles, explosion bursts",
        "Silverfish": "silverfish_say voice, silverfish_death dies, silverfish_step scuttles",
        "Ender walker": "walker_say voice, walker_stare you looked at it, walker_hurt hurt, walker_death dies, vanish is suddenly elsewhere",
        "Blaze": "blaze_say breathes, blaze_hurt hurt, blaze_death dies, fireball throws fire",
        "City guard": "guard_say voice, guard_open opens, guard_close shuts, guard_shoot sends out a spark, spark_hit the spark hits, spark_break you put it out, guard_hurt hurt, guard_death dies",
    },
    "You": {
        "Getting hurt": "hurt a blow, hurt_fire fire, hurt_water drowning, hurt_cold frost, hurt_thorn thorns, death death",
        "Falling": "fall_small a little, fall_big a lot",
        "Eating and drinking": "eat a bite, drink a gulp, burp full",
        "In the water": "swim a stroke, splash getting in, splash_big getting in from high up, dive head under, surface head out",
        "Fighting": "swing a miss, blow a blow, blow_weak too early, blow_crit critical, blow_sprint out of a sprint, blow_sweep a sweep",
        "Bow and shield": "bow the bow, arrow_hit an arrow hits, shield the shield, throw a throw",
        "Putting on armour": "wear_cloth leather, wear_iron iron, wear_gold gold, wear_diamond diamond",
        "Things": "pop picked up, tool_break a tool breaks",
    },
    "Around you": {
        "Chest": "chest_open opens, chest_close shuts, vault_open an ender chest opens, vault_close shuts",
        "Doors and gates": "door_open a door, door_close shuts, trapdoor_open a trapdoor, trapdoor_close shuts, gate_open a gate, gate_close shuts",
        "Buckets": "bucket_fill water in, bucket_empty water out, bucket_fill_lava lava in, bucket_empty_lava lava out, milk milk",
        "Sheep and bushes": "shears shears, dye dye, berries berries",
        "Water": "water runs, underwater from below",
        "Fire": "fire burns, fire_out goes out, furnace in a furnace",
        "Lava": "lava gurgles, lava_pop a bubble, fizz meets water",
        "Portals": "strike_flint flint and steel, portal_light lights up, portal hums, portal_pass takes you along",
        "The way into the End": "eye_throw an eye flies off, eye_break it bursts, frame_fill an eye in its frame, end_portal_open the last one opens the way",
        "Caves": "cave something stirs",
        "Screens": "click a button, page a page of the book",
    },
    "The Nether": {
        "Wastes": "nether_wastes all the time, nether_wastes_far now and then",
        "Crimson forest": "crimson_forest all the time, crimson_forest_far now and then",
        "Warped forest": "warped_forest all the time, warped_forest_far now and then",
        "Soul sand valley": "soul_valley all the time, soul_valley_far now and then",
        "Basalt deltas": "basalt_deltas all the time, basalt_deltas_far now and then",
    },
}

PAGE = """<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><title>The sounds of Cairn</title>
<meta name="claude:search" content="A soundboard with every sound of the voxel survival game Cairn: steps and digging on each material, animals, monsters, the player, water, fire, caves and the Nether. Tap a sound to hear it as in the game, mark what does not fit, and copy the list of what was marked. Cards with small waveforms in deep teal and gold.">
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
/* The colours are those of the game's own menus. */
:root { color-scheme: light dark; --bg: light-dark(#f7f3e5, #11252f); --card: light-dark(#fffdf6, #1a333f); --ink: light-dark(#11252f, #f7f3e5); --soft: light-dark(#4d646b, #b3ccd0); --line: light-dark(#d9d3bf, #2d4a56); --sun: #ffcf82; --bad: light-dark(#b0452a, #e07a5f); }
:root[data-theme=light] { color-scheme: light; } :root[data-theme=dark] { color-scheme: dark; }
* { box-sizing: border-box; min-width: 0; }
body { margin: 0; background: var(--bg); color: var(--ink); font: 16px/1.45 "Nunito Sans", "Segoe UI", system-ui, sans-serif; overflow-x: clip; }
button { font: inherit; color: inherit; background: none; border: 1px solid var(--line); border-radius: 8px; min-height: 44px; padding: 4px 12px; cursor: pointer; }
button:hover { border-color: currentColor; } button:focus-visible, input:focus-visible { outline: 3px solid var(--sun); outline-offset: 1px; }
@media (prefers-reduced-motion: reduce) { * { transition: none !important; } }
</style></head><body>
<style>
.top { background: #11252f; color: #f7f3e5; } .top > div, .bar > div, main { max-width: 1240px; margin: auto; padding: 0 16px; }
h1 { margin: 0; padding: 26px 0 6px; font-size: clamp(30px, 5vw, 42px); line-height: 1.05; }
.top p { margin: 0; padding-bottom: 22px; max-width: 66ch; color: #b3ccd0; }
.bar { position: sticky; top: 0; z-index: 1; background: #11252f; color: #f7f3e5; border-bottom: 3px solid var(--sun); --line: #35535f; }
.bar > div { display: flex; flex-wrap: wrap; gap: 8px; align-items: center; padding-block: 8px; }
.bar label { display: flex; gap: 8px; align-items: center; margin-left: auto; } .bar input { width: 120px; min-height: 44px; accent-color: var(--sun); }
.bar [aria-pressed=true], #copy:enabled { background: var(--sun); border-color: var(--sun); color: #11252f; font-weight: 700; }
.bar button:disabled { opacity: .5; cursor: default; }
#list { flex: 1 1 100%; margin: 0; max-height: 4.4em; overflow-y: auto; user-select: all; overflow-wrap: anywhere; } #list:empty { display: none; }
@media (max-width: 600px) { .bar label { margin-left: 0; } .bar label span { display: none; } .bar input { width: 96px; } }
</style>
<div class="top"><div><h1>The sounds of Cairn</h1><p>Tap a name to hear it as in the game, or a wave to hear that one alone. Mark what does not fit, then copy your list and send it to Claude.</p></div></div>
<div class="bar"><div><button id="few" aria-pressed="true">Check these first (@DOUBTS@)</button><button id="all" aria-pressed="false">All @COUNT@</button>
<label><span>Volume</span><input id="volume" aria-label="Volume" type="range" min="0" max="1" step="0.01" value="0.6"></label><button id="stop">Stop</button><button id="copy" disabled>Copy my list</button><p id="list"></p></div></div>
<style>
main { padding-bottom: 60px; } h2 { margin: 30px 0 12px; font-size: 22px; line-height: 1.1; }
.cards, .few { columns: 316px; column-gap: 12px; }
.card { break-inside: avoid; margin-bottom: 12px; background: var(--card); border: 1px solid var(--line); border-radius: 12px; padding: 12px; } h3 { margin: 0 0 8px; font-size: 17px; }
.row { display: grid; grid-template-columns: 1fr auto; gap: 6px; padding-top: 10px; } .row + .row { margin-top: 10px; border-top: 1px solid var(--line); }
.name { text-align: left; font-weight: 600; } .name::before { content: ""; display: inline-block; margin-right: 10px; border: solid transparent; border-width: 6px 0 6px 10px; border-left-color: currentColor; }
.wrong { color: var(--soft); font-size: 14px; } .waves { grid-column: 1 / -1; display: flex; flex-wrap: wrap; gap: 6px; }
.wave { padding: 0 5px; } .wave.loop { flex: 1; } svg { display: block; width: 54px; height: 30px; fill: none; stroke: var(--soft); stroke-width: 1.3; stroke-linecap: round; } .loop svg { width: 100%; }
.on { background: var(--sun); border-color: var(--sun); color: #11252f; } .on svg { stroke: #11252f; }
.marked .wrong { background: var(--bad); border-color: var(--bad); color: light-dark(#fff, #11252f); font-weight: 700; }
.few { padding-top: 16px; } .few > div, .few .cards { display: contents; } .few .sure, .few h2 { display: none; } .few .row { border-top: 0; margin-top: 0; }
</style>
<main class="few">@CARDS@</main>
<script>
{
const SOUNDS = @SOUNDS@, ROLL = @ROLL@;
const $ = id => document.getElementById(id), main = document.querySelector("main"), rows = [...document.querySelectorAll(".row")];
let context, output;
const buffers = {}, playing = new Set(), last = {};
function ready() {
  if (!context) {
    context = new (window.AudioContext || window.webkitAudioContext)();
    output = context.createGain();
    output.connect(context.destination);
    set_volume();
  }
  context.resume();
}
function set_volume() { if (output) output.gain.value = $("volume").value ** 2; }
function buffer(name, number) {
  const key = name + number;
  if (!buffers[key]) {
    const text = atob(SOUNDS[name].files[number]), bytes = Uint8Array.from(text, letter => letter.charCodeAt(0));
    buffers[key] = new Promise((done, failed) => context.decodeAudioData(bytes.buffer, done, failed));
  }
  return buffers[key];
}
function other(name) {  // Any variant but the last one.
  const count = SOUNDS[name].files.length;
  let number = Math.floor(Math.random() * count);
  if (count > 1 && number === last[name]) number = (number + 1) % count;
  return last[name] = number;
}
async function play(name, number, button, wait = 0, rate = 1, loud = 1) {
  const source = context.createBufferSource(), gain = context.createGain(), loop = SOUNDS[name].loop;
  source.buffer = await buffer(name, number);
  source.playbackRate.value = rate;
  gain.gain.value = loud;
  source.connect(gain).connect(output);
  if (loop) { source.loop = true; source.loopStart = ROLL; source.loopEnd = ROLL + loop; }
  source.start(context.currentTime + wait, loop ? ROLL : 0);
  playing.add(source);
  button.sounds = (button.sounds || 0) + 1;  // It stays lit until the last of them has ended.
  button.classList.add("on");
  source.onended = () => { playing.delete(source); if (!--button.sounds) button.classList.remove("on"); };
}
function stop() { for (const source of playing) source.stop(); }
// As the game plays it: somebody walks, somebody digs until the block breaks, or it is just heard once.
async function play_as_heard(name, button) {
  for (let n = 0; n < SOUNDS[name].files.length; n++) await buffer(name, n);
  const about = part => 1 + (Math.random() - Math.random()) * part;
  if (name.endsWith("_step")) for (let n = 0; n < 9; n++) play(name, other(name), button, n * 0.386, about(0.05));
  else if (name.endsWith("_dig")) for (let n = 0; n < 7; n++) play(name, other(name), button, n * 0.2, (n < 6 ? 0.5 : 0.8) * about(0.04), n < 6 ? 0.25 : 1);
  else play(name, other(name), button, 0, SOUNDS[name].loop ? 1 : about(0.08));
}
main.onclick = event => {
  const button = event.target.closest("button"), name = button?.closest(".row").dataset.name;
  if (!button) return;
  if (button.className === "wrong") return mark(name);
  ready();
  if (SOUNDS[name].loop && button.classList.contains("on")) return stop();
  if (button.dataset.number) play(name, +button.dataset.number, button, 0, name.endsWith("_dig") ? 0.8 : 1);
  else play_as_heard(name, button);
};
$("volume").oninput = set_volume;
$("stop").onclick = stop;
for (const which of ["few", "all"]) $(which).onclick = () => {
  main.className = which;
  for (const id of ["few", "all"]) $(id).setAttribute("aria-pressed", id === which);
};
// What does not fit. This browser remembers it until that sound has changed.
const KEY = "cairn-sounds-that-do-not-fit", as_it_is = name => name + " " + SOUNDS[name].stamp;
let marked = new Set();
try { const old = JSON.parse(localStorage.getItem(KEY) || "[]"); marked = new Set(Object.keys(SOUNDS).filter(name => old.includes(as_it_is(name)))); } catch {}
function mark(name) {
  marked.has(name) ? marked.delete(name) : marked.add(name);
  try { localStorage.setItem(KEY, JSON.stringify([...marked].map(as_it_is))); } catch {}
  show_marks();
}
function show_marks() {
  for (const row of rows) {
    row.classList.toggle("marked", marked.has(row.dataset.name));
    row.querySelector(".wrong").setAttribute("aria-pressed", marked.has(row.dataset.name));
  }
  $("list").textContent = marked.size ? "Does not fit: " + [...marked].join(", ") : "";
  $("copy").disabled = !marked.size;
  $("copy").textContent = "Copy my list";
}
$("copy").onclick = async () => {
  try { await navigator.clipboard.writeText($("list").textContent); $("copy").textContent = "Copied"; }
  catch { getSelection().selectAllChildren($("list")); $("copy").textContent = "Now press Ctrl+C"; }
};
show_marks();
}
</script></body></html>
"""


def packed(x, rate, loop):
    """As MP3 in letters."""
    if loop:
        roll = int(ROLL * rate)
        x = np.concatenate([x[-roll:], x, x[:roll]])
    data = np.round(np.clip(x, -1, 1) * 32767).astype("<i2").tobytes()
    made = subprocess.run(["ffmpeg", "-loglevel", "error", "-f", "s16le", "-ar", str(rate), "-ac", "1", "-i", "-",
                           "-b:a", "80k" if rate > 30000 else "48k", "-f", "mp3", "-"], input=data, capture_output=True, check=True)
    return base64.b64encode(made.stdout).decode()


def drawn(x, bars):
    """The waveform as a few strokes."""
    peaks = np.array([np.abs(part).max() for part in np.array_split(x, bars)])
    high = np.maximum(np.round(13 * (peaks / peaks.max()) ** 0.7), 0.5)
    path = "".join(f"M{2 * n + 1} {15 - h:g}V{15 + h:g}" for n, h in enumerate(high))
    return f'<svg viewBox="0 0 {2 * bars} 30" preserveAspectRatio="none" aria-hidden="true"><path d="{path}"/></svg>'


def write_page(path, sounds, doubts):
    """`sounds` holds the recipe and the decoded variants of each name. The page begins with those in `doubts`."""
    cards = {part: {title: dict(entry.split(" ", 1) for entry in entries.split(", ")) for title, entries in some.items()} for part, some in CARDS.items()}
    known = {name for some in cards.values() for card in some.values() for name in card}
    materials, others = {}, {}
    for name in sounds:
        material, _, what = name.rpartition("_")
        if what in ("step", "dig") and name not in known:
            materials.setdefault(material.replace("_", " ").capitalize(), {})[name] = "steps" if what == "step" else "digging"
        elif name not in known:
            others.setdefault("Not in tools/sound/board.py yet", {})[name] = name
    files, page = {}, []
    for part, some in [*cards.items(), ("What you walk on and dig in", materials), ("Others", others)]:
        shown = []
        for title, card in some.items():
            rows = []
            for name, label in card.items():
                recipe, variants = sounds[name]
                files[name] = {"loop": recipe.loop, "files": [packed(x, rate, recipe.loop) for x, rate in variants]}
                files[name]["stamp"] = zlib.crc32("".join(files[name]["files"]).encode())  # Tells whether it has changed.
                waves = "".join(f'<button class="wave{" loop" if recipe.loop else ""}" data-number="{n}" aria-label="{n + 1} alone">{drawn(x, 100 if recipe.loop else BARS)}</button>' for n, (x, _) in enumerate(variants))
                label = html.escape(label[0].upper() + label[1:] + (" (repeats)" if recipe.loop else ""))
                rows.append(f'<div class="row{"" if name in doubts else " sure"}" data-name="{name}"><button class="name">{label}</button><button class="wrong">does not fit</button><div class="waves">{waves}</div></div>')
            shown.append((f'<section class="card@">\n<h3>{html.escape(title)}</h3>\n' + "\n".join(rows) + "\n</section>").replace("@", "" if doubts & card.keys() else " sure", 1))
        if shown:
            page.append(f'<div class="{"" if any(doubts & card.keys() for card in some.values()) else "sure"}"><h2>{part}</h2><div class="cards">\n' + "\n".join(shown) + "\n</div></div>")
    text = PAGE.replace("@DOUBTS@", str(len(doubts))).replace("@COUNT@", str(len(files))).replace("@CARDS@", "\n".join(page)).replace("@ROLL@", str(ROLL)).replace("@SOUNDS@", json.dumps(files, separators=(",", ":")))
    if not doubts:
        text = text.replace('<main class="few">', "<main>").replace('<button id="few" aria-pressed="true">', '<button id="few" hidden>').replace('<button id="all" aria-pressed="false">', '<button id="all" hidden>')
    path.write_text(text, encoding="utf-8")
    print(f"{path}: {len(files)} sounds, {path.stat().st_size / 1e6:.1f} MB")
