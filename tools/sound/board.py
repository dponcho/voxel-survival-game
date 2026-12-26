"""Makes one page to listen to everything, with all sounds inside it as MP3: every browser can play that, phones too."""
import base64
import html
import json
import subprocess

import numpy as np

ROLL = 0.25  # Seconds of a loop that are repeated on both sides, because MP3 adds a little silence at the ends.

PAGE = """<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>The sounds of Cairn</title>
<style>
:root { color-scheme: light dark; --back: #f4f2ec; --card: #fff; --ink: #2a2824; --soft: #77726a; --line: #ddd8cc; --mark: #4d7a3a; --bad: #a8472f; --on: #fff; }
@media (prefers-color-scheme: dark) { :root { --back: #1b1c1a; --card: #272926; --ink: #ecebe6; --soft: #a09c92; --line: #3a3d38; --mark: #8dbb6e; --bad: #dd8a6f; --on: #16180f; } }
* { box-sizing: border-box; }
body { margin: 0; background: var(--back); color: var(--ink); font: 16px/1.4 system-ui, sans-serif; }
header { position: sticky; top: 0; z-index: 1; display: flex; flex-wrap: wrap; gap: 8px 16px; align-items: center; padding: 10px 16px; background: var(--back); border-bottom: 1px solid var(--line); }
h1 { margin: 0 auto 0 0; font-size: 18px; }
h2 { margin: 28px 0 10px; font-size: 15px; color: var(--soft); font-weight: 600; }
main { max-width: 1180px; margin: auto; padding: 0 16px 48px; }
.cards { display: grid; grid-template-columns: repeat(auto-fill, minmax(min(100%, 250px), 1fr)); gap: 10px; }
.card { display: flex; flex-wrap: wrap; align-content: flex-start; gap: 6px; padding: 8px; background: var(--card); border: 1px solid var(--line); border-radius: 10px; }
button { font: inherit; color: inherit; background: var(--back); border: 1px solid var(--line); border-radius: 7px; min-width: 40px; min-height: 40px; padding: 4px 10px; cursor: pointer; }
button:hover, button:focus-visible { border-color: var(--mark); outline: none; }
button.big { flex: 1 1 100%; min-height: 48px; font-weight: 600; text-align: left; }
button.on { background: var(--mark); border-color: var(--mark); color: var(--on); }
button.wrong { margin-left: auto; color: var(--soft); font-size: 14px; }
.card.wrong { border-color: var(--bad); }
.card.wrong button.wrong { background: var(--bad); border-color: var(--bad); color: var(--on); }
#list { flex: 1 1 100%; margin: 0; font-size: 14px; user-select: all; }
#list:empty { display: none; }
label { display: flex; gap: 8px; align-items: center; color: var(--soft); font-size: 14px; }
</style>
<header><h1>The sounds of Cairn</h1><label>Volume <input id="volume" type="range" min="0" max="1" step="0.01" value="0.6"></label><button id="stop">Stop all</button><button id="copy" disabled>Copy my list</button><p id="list"></p></header>
<main>@CARDS@</main>
<script>
const SOUNDS = @SOUNDS@, ROLL = @ROLL@;
let context, output;
const buffers = {}, playing = new Set(), last = {};
function ready() {
  if (!context) {
    context = new (window.AudioContext || window.webkitAudioContext)();
    output = context.createGain();
    output.connect(context.destination);
    output.gain.value = volume.value ** 2;
  }
  context.resume();
}
async function buffer(name, number) {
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
  return source;
}
function stop() { for (const source of playing) source.stop(); }
// Whoever listens marks what does not fit, and gets a list of it to send.
function mark(card) {
  card.classList.toggle("wrong");
  const names = [...document.querySelectorAll(".card.wrong")].map(card => card.dataset.name);
  list.textContent = names.length ? "Does not fit: " + names.join(", ") : "";
  copy.disabled = !names.length;
  copy.textContent = "Copy my list";
}
copy.onclick = async () => {
  try { await navigator.clipboard.writeText(list.textContent); copy.textContent = "Copied"; }
  catch { getSelection().selectAllChildren(list); }  // Then it can be copied by hand.
};
volume.oninput = () => { if (output) output.gain.value = volume.value ** 2; };
document.getElementById("stop").onclick = stop;
document.querySelector("main").onclick = async event => {
  const button = event.target.closest("button");
  if (!button) return;
  if (button.dataset.wrong) return mark(button.parentElement);
  ready();
  const name = button.parentElement.dataset.name;
  if (SOUNDS[name].loop && button.classList.contains("on")) return stop();
  if (button.dataset.steps) {
    for (let i = 0; i < SOUNDS[name].files.length; i++) await buffer(name, i);
    for (let i = 0; i < 9; i++) play(name, other(name), button, i * 0.39, 0.95 + 0.1 * Math.random(), 0.8 + 0.2 * Math.random());
  } else play(name, button.dataset.number ? +button.dataset.number : other(name), button);
};
</script></html>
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


def write_page(path, sounds):
    """`sounds` holds the recipe and the decoded variants of each name."""
    families, files = {}, {}
    for name, (recipe, variants) in sounds.items():
        files[name] = {"loop": recipe.loop, "files": [packed(x, rate, recipe.loop) for x, rate in variants]}
        buttons = [f'<button class="big">{html.escape(name.replace("_", " "))}</button>']
        if len(variants) > 1:
            buttons += [f'<button data-number="{n}">{n + 1}</button>' for n in range(len(variants))]
        if name.endswith("_step"):
            buttons.append('<button data-steps="1">play as steps</button>')
        if recipe.loop:
            buttons[0] = buttons[0].replace("</button>", f" (repeats, {recipe.loop} s)</button>")
        buttons.append('<button class="wrong" data-wrong="1">does not fit</button>')
        families.setdefault(recipe.family, []).append(f'<div class="card" data-name="{html.escape(name)}">{"".join(buttons)}</div>')
    cards = "".join(f'<h2>{family.capitalize()}</h2><div class="cards">{"".join(some)}</div>' for family, some in families.items())
    page = PAGE.replace("@CARDS@", cards).replace("@ROLL@", str(ROLL)).replace("@SOUNDS@", json.dumps(files, separators=(",", ":")))
    path.write_text(page, encoding="utf-8")
    print(f"{path}: {len(files)} sounds, {path.stat().st_size / 1e6:.1f} MB")
