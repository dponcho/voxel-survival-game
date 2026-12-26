"""Reads the lists of blocks, things and parts of figures from native/sandbox_world/core, as
the compiler sees them. Needs a C++ compiler, which every environment with the tests has."""
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CORE = ROOT / "native/sandbox_world/core"


def read(header, table, columns):
    """The rows of a table, each a list of texts without quotes."""
    names = ", ".join(f"c{n}" for n in range(columns))
    source = f'#include "{CORE / header}"\n#define X({names}) ROW ' + " | ".join(f"c{n}" for n in range(columns)) + f" END\n{table}(X)\n"
    result = subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-E", "-P", "-x", "c++", "-"], input=source, capture_output=True, text=True)
    if result.returncode != 0:
        sys.exit(result.stderr)
    rows = []
    for row in re.findall(r"\bROW\b(.*?)\bEND\b", result.stdout, re.S):
        cells = [re.sub(r'"\s*"', "", " ".join(cell.split())) if '" "' in " ".join(cell.split()) else " ".join(cell.split()) for cell in row.split("|")]
        if len(cells) != columns:
            sys.exit(f"tools/art/lists.py cannot read this row of {header}: {row}")
        rows.append([cell.strip('"') for cell in cells])
    if not rows:
        sys.exit(f"Nothing found in {header}. Has the form of its table changed?")
    return rows


def blocks():
    """Name in code, name in the game, shape, tint, and the pictures for the top, the sides and the bottom."""
    return [row[:7] for row in read("blocks.h", "CAIRN_BLOCKS", 10)]


def things():
    """Name in code, name in the game, size of a stack, tool and what it is made of."""
    return read("items.h", "CAIRN_THINGS", 5)


def parts():
    """Name in code, width, height and depth in pixels."""
    return [(name, int(wide), int(high), int(deep)) for name, wide, high, deep in read("figures.h", "CAIRN_PARTS", 4)]
