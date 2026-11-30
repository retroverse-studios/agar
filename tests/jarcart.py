"""What the jar cartridge's tests share."""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
for folder in ("sims", "tools", os.path.join("kit", "tools")):
    sys.path.insert(0, os.path.join(ROOT, folder))
sys.dont_write_bytecode = True

import moss_model as mm  # noqa: E402
import make_tables  # noqa: E402

BUILD = os.path.join(ROOT, "build")
RAM_BK, RAM_PF2, RAM_ENT = 0x180, 0x1C0, 0x200


def colours(sym):
    """The jar's colours, from the build's symbol file."""
    return {name: sym[name] for name in ("SKY_COL", "LIT_COL", "DARK_COL")}


def bk_class(y, light):
    if y < mm.AIR:
        return "sky"
    return "lit" if light <= y < light + mm.LIGHT_H else "dark"


def card_planes():
    """The test card's two planes, as src/rooms/jar.inc makes them: the second
    is the card, the first only where the row 31 further on is lit too."""
    card = make_tables.card_rows()
    return [r & card[(y + 31) % len(card)] for y, r in enumerate(card)], card


def pf2(y, lid_open):
    """What the picture's table holds for row y."""
    return make_tables.drawn(y, lid_open)
