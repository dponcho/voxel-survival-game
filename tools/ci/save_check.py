"""Tries to make the game lose something while it saves a world.

Ends it by force again and again, has another program hold on to its file, and damages
pieces of that file. game/scripts/save_tests.gd is the other half of this.
"""
import json
import os
from pathlib import Path
import queue
import random
import shutil
import sqlite3
import subprocess
import sys
import tempfile
import threading
import time

from build_support import ROOT, REPORTS, read_json, write_json

# Worlds that earlier versions of the game saved in this check, and what they contain.
FIXTURES = ROOT / "tests/fixtures"
# What the game says about its world that never changes in this check.
KEPT = ["land", "exhibit", "chest", "day", "torches", "sheep", "plates", "portals", "house", "finds", "treasures", "vault", "field", "people"]
# Health and hunger, as long as the player is alive and while they lie dead.
LIVES = ([13, 11], [0, 11])


class Game:
    """The game while it moves stones between the world, the ground, the bag and chests, dies now and then, and saves all the time.
    Sheep fall asleep and wake up meanwhile, a breastplate is put on and off, old chests are opened, and a portal stands there.
    Some of the stones are in the ender chest, which is saved with the player."""

    def __init__(self, command, data, log, *options):
        env = {**os.environ, "APPDATA": str(data), "LOCALAPPDATA": str(data), "HOME": str(data)}
        self.log = log
        self.said = queue.Queue()
        self.process = subprocess.Popen([*map(str, command), "--", "--save-check", *options], cwd=ROOT, env=env, text=True,
                                        encoding="utf-8", errors="replace", stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        self.listener = threading.Thread(target=self._listen, daemon=True)
        self.listener.start()

    def _listen(self):
        for line in self.process.stdout:
            self.log.write(line)
            if line.startswith("CAIRN_"):
                kind, value = line[6:].strip().split("=", 1)
                self.said.put((kind, json.loads(value)))
        self.said.put(("END", None))

    def hear(self, wanted, seconds):
        """The next thing of this kind that the game says."""
        deadline = time.monotonic() + seconds
        while True:
            try:
                kind, value = self.said.get(timeout=max(0.01, deadline - time.monotonic()))
            except queue.Empty:
                raise RuntimeError(f"The game did not say {wanted} within {seconds} seconds") from None
            if kind == wanted:
                return value
            if kind == "END":
                raise RuntimeError(f"The game ended before it said {wanted}")

    def check(self, saved):
        """What the game finds when it starts. All stones have to be there, and all moves known to be saved."""
        found = self.hear("SAVE", 120)
        if found.get("stones") != found.get("expected") or found["moves"] < saved or found["missing"] != 0:
            raise RuntimeError(f"The world is not whole. At least {saved} moves were saved, and the game found {found}")
        return found

    def play(self, seconds):
        """Lets it go on for a while, then ends it by force. Returns how many moves it knew were saved."""
        time.sleep(seconds)
        self.process.kill()
        self.process.wait()
        self.listener.join()
        saved = 0
        while not self.said.empty():
            kind, value = self.said.get()
            if kind == "SAVED":
                saved = value
        return saved

    def close(self):
        """Waits until it has closed its window and left the world by itself."""
        code = self.process.wait(60)
        self.listener.join()
        if code != 0:
            raise RuntimeError(f"The game ended with code {code}")


def examine(path):
    """Asks SQLite itself, with a copy, so that the game still has to clean up on its own."""
    with tempfile.TemporaryDirectory(prefix="cairn-copy-") as temp:
        for ending in ["", "-wal"]:
            if path.with_name(path.name + ending).exists():
                shutil.copy2(path.with_name(path.name + ending), Path(temp) / ("copy" + ending))
        copy = sqlite3.connect(Path(temp) / "copy")
        result = copy.execute("PRAGMA integrity_check").fetchone()[0]
        copy.close()
        if result != "ok":
            raise RuntimeError(f"The file is damaged: {result}")


def format_of(path):
    """The number of the file format, which later versions raise."""
    world = sqlite3.connect(path)
    number = world.execute("PRAGMA user_version").fetchone()[0]
    world.close()
    return number


def damage(path):
    """Spoils every piece of the first world without changes by the player, inside the compressed part."""
    world = sqlite3.connect(path)
    rows = world.execute("SELECT id, data FROM columns WHERE edited = 0 AND id >> 40 = 0").fetchall()
    for number, data in rows:
        spoiled = bytearray(data)
        spoiled[len(data) // 2] ^= 0xFF
        world.execute("UPDATE columns SET data = ? WHERE id = ?", (bytes(spoiled), number))
    world.commit()
    world.close()
    if len(rows) < 100:
        raise RuntimeError(f"Only {len(rows)} pieces to damage")


def save_check(command, name, kills=6):
    REPORTS.mkdir(exist_ok=True)
    print(f"Running {name}-saving", flush=True)
    with tempfile.TemporaryDirectory(prefix="cairn-save-", ignore_cleanup_errors=True) as temp, \
            (REPORTS / (name + "-saving.log")).open("w", encoding="utf-8") as log:
        data = Path(temp)
        saved = 0
        built = None  # What every start has to find as it was, besides the stones.
        for _ in range(kills):
            game = Game(command, data, log)
            found = game.check(saved)
            built = built or {key: found[key] for key in KEPT}
            if built["sheep"] != 12 or built["plates"] != 1 or built["portals"] != 1 or built["finds"] != 30 or built["treasures"] != 5:
                raise RuntimeError(f"There should be twelve sheep, a breastplate, a portal, thirty old chests and five others: {found}")
            if {key: found[key] for key in KEPT} != built or found["life"] not in LIVES:
                raise RuntimeError(f"Something has changed. Expected {built}, found {found}")
            saved = max(saved, game.play(random.uniform(0.2, 1.5)))
            path = next(data.rglob("world.cairn"))
            examine(path)
        if saved == 0:
            raise RuntimeError("Nothing was saved")

        # The player is told while another program holds on to the file. Afterwards all is well.
        game = Game(command, data, log)
        game.check(saved)
        other = sqlite3.connect(path, isolation_level=None, timeout=20)
        other.execute("BEGIN IMMEDIATE")
        trouble = game.hear("TROUBLE", 30)
        other.execute("ROLLBACK")
        other.close()
        if "Another program" not in trouble or game.hear("TROUBLE", 30) != "":
            raise RuntimeError(f"Unexpected trouble: {trouble}")
        saved = max(saved, game.play(1))
        examine(path)

        # Damaged pieces are built anew, once. What the player built elsewhere stays.
        Game(command, data, log, "--finish").close()
        for expected in [True, False]:
            if expected:
                damage(path)
            game = Game(command, data, log, "--finish")
            found = game.check(saved)
            game.close()
            if ("damaged" in found["message"]) != expected:
                raise RuntimeError(f"Expected damage: {expected}, but the player was told: {found['message']}")
        examine(path)
        if [item.name for item in path.parent.iterdir()] != [path.name]:
            raise RuntimeError(f"Something was left beside the world: {sorted(path.parent.iterdir())}")

        # Worlds of every earlier format open with everything their players saw and built.
        for fixture in sorted(FIXTURES.glob("*.cairn")):
            shutil.copy2(fixture, path)
            game = Game(command, data, log, "--finish")
            found = game.check(0)
            game.close()
            expected = read_json(fixture.with_suffix(".json"))
            if {key: found[key] for key in expected} != expected:
                raise RuntimeError(f"{fixture.name} has changed. Expected {expected}, found {found}")
            # An older game cannot open the world any more, so it was copied before.
            kept = [format_of(copy) for copy in path.parent.glob("backup *.cairn")]
            if format_of(path) != format_of(fixture) and kept != [format_of(fixture)]:
                raise RuntimeError(f"No backup of {fixture.name} was kept before it was brought up to date: {kept}")
            for copy in path.parent.glob("backup *.cairn"):
                copy.unlink()
    print(f"{name}: {saved} moves were saved and none was lost", flush=True)


def make_fixture(name, command):
    """Keeps a small world of this version of the game for all later ones: only the land below the stones."""
    with tempfile.TemporaryDirectory(prefix="cairn-save-") as temp, open(os.devnull, "w", encoding="utf-8") as log:
        data = Path(temp)
        game = Game(command, data, log)
        game.check(0)
        game.play(2)
        game = Game(command, data, log, "--finish")
        found = game.check(0)
        game.close()
        path = next(data.rglob("world.cairn"))
        world = sqlite3.connect(path)
        # The game sums up all of that land, and a later generator would build a missing piece in its own way. So a
        # piece in the middle that happens to hold no stone has to stay too.
        def place(number):
            return number >> 40, number >> 20 & 0xFFFFF, number & 0xFFFFF
        stones = list(zip(*(place(number) for number, in world.execute("SELECT id FROM columns WHERE edited != 0"))))
        for number, in world.execute("SELECT id FROM columns WHERE edited = 0").fetchall():
            if not all(min(where) <= at <= max(where) for at, where in zip(place(number), stones)):
                world.execute("DELETE FROM columns WHERE id = ?", (number,))
        world.commit()
        world.execute("VACUUM")
        world.close()
        FIXTURES.mkdir(exist_ok=True)
        shutil.copy2(path, FIXTURES / (name + ".cairn"))
        write_json(FIXTURES / (name + ".json"), {key: found[key] for key in ["stones", "moves", "life", *KEPT]})


if __name__ == "__main__":
    # save_check.py <times to end it by force> <command that starts the game>...
    # save_check.py fixture <name> <command that starts the game>...
    if sys.argv[1] == "fixture":
        make_fixture(sys.argv[2], sys.argv[3:])
    else:
        save_check(sys.argv[2:], "local", int(sys.argv[1]))
