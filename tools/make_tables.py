"""Make the cartridge's tables from the rule book, so there is one source.

    python3 tools/make_tables.py OUTPUT_FOLDER

jar_tables.inc  the glass, a PF2 byte a row. The jar is symmetrical and sits
                in the middle of the screen, so a reflected playfield draws
                all of it from PF2 alone (screen blocks 12 to 19, and their
                mirror images 20 to 27). This script stops if that is ever
                not true.
engine_tables.inc  the jar's masks, the mood's limits, which cells stay in
                the dark, and a count of the bits in a byte
care_tables.inc the masks again, and the noise that water falls by
card.inc        a test card: a moss of noise filling the jar, for checking
                the picture dot for dot
shelf_tables.inc  the shelf: its bottles, the title and the names
"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "sims"))
sys.dont_write_bytecode = True
import moss_model as mm  # noqa: E402

W = 48
PICTURE_ROWS = mm.BASE + 1          # rows 0 to 62 are held in RAM


def pf2(y, lid_open):
    blocks = mm.glass(W, y, lid_open)
    assert sorted(39 - b for b in blocks) == blocks, f"row {y}: the glass is not symmetrical"
    assert all(12 <= b <= 27 for b in blocks), f"row {y}: glass outside PF2 and its mirror image"
    return sum(1 << (b - 12) for b in blocks if b < 20)


def drawn(y, lid_open):
    """The PF2 byte the picture's table holds for row y.

    The kernel writes it on the row's second scanline, where it stays for the
    first scanline of the next row. So row y holds the glass of the row
    below. The jar only widens going down, so glass that comes a line early
    can never cover a cell; a line late, it would, at the shoulders. The
    last row of cells keeps its own glass, since the floor under it would
    cover its cells (the kernel draws the floor by itself)."""
    return pf2(y if y >= mm.BASE - 1 else y + 1, lid_open)


def card_rows():
    """The test card: noise, masked by the jar. -> a list of 62 row values."""
    mask = mm.jar_mask(W, True)
    rows = []
    for y in range(mm.BASE):
        v = 0
        for b in range(W // 8):
            v = (v << 8) | mm.NOISE[(y * 6 + b * 41 + 11) & 255]
        rows.append(v & mask[y])
    return rows


def row_bytes(v):
    return [(v >> (8 * (5 - b))) & 255 for b in range(W // 8)]


def mask_tables(prefix):
    """The jar's masks, by row, under names beginning with `prefix`: the
    engine and the care each need them in their own slice."""
    open_ = mm.jar_mask(W, True)
    shut = mm.jar_mask(W, False)
    assert [y for y in range(mm.H) if open_[y] != shut[y]] == list(range(mm.AIR + 1)), "the lid's rows"
    assert all(shut[y] == 0 for y in range(mm.AIR + 1)), "the lid empties its rows"
    assert open_[mm.BASE] == open_[mm.BASE + 1] == 0, "no cells in the floor"
    masks = [0]                         # the first is empty: row -1, and the rows under the lid
    for y in range(mm.BASE):
        if open_[y] not in masks:
            masks.append(open_[y])
    at = [0] + [6 * masks.index(open_[y]) + 5 for y in range(mm.BASE)]
    at[0] = 5
    return (f"\n; By row + 1: the place in {prefix}Masks of the row's last byte, the lid off.\n{prefix}MaskAt\n"
            + byte_lines(at) + f"\n; The jar's masks, six bytes each.\n{prefix}Masks\n"
            + byte_lines([b for m in masks for b in row_bytes(m)]))


def care_tables():
    """The care's ROM tables, as the text of care_tables.inc."""
    return ("; Made by tools/make_tables.py from sims/moss_model.py. Do not edit.\n" + mask_tables("C")
            + "\n; The rule book's noise, which says where water falls.\n        ALIGN 256\nNoise\n"
            + byte_lines(mm.NOISE))


def engine_tables():
    """The engine's ROM tables, as the text of engine_tables.inc."""
    spore = mm.Jar()
    rows = [y for y in range(mm.H) if spore.rows[y]]
    top = spore.cursor[1] - 3
    assert top <= rows[0] and rows[-1] < top + 6, "the spore is in its patch"
    words = ["; Made by tools/make_tables.py from sims/moss_model.py. Do not edit.\n"]
    words.append(f"AIR_ROWS        = {mm.AIR}\n")
    words.append(f"NOISE_STEP      = 97\n")
    words.append("\n; Frames a generation takes at least, by warmth.\nGenFrames\n" + byte_lines(mm.WARM_FRAMES))
    words.append(mask_tables(""))
    words.append("\n; Changes in a history of n generations (n from 1): asleep below, boiling above.\n")
    words.append("SleepBelow\n" + byte_lines([mm.ASLEEP_BELOW * n for n in range(mm.HISTORY + 1)]))
    words.append("BoilLo\n" + byte_lines([(mm.BOILING_ABOVE * n) & 255 for n in range(mm.HISTORY + 1)]))
    words.append("BoilHi\n" + byte_lines([(mm.BOILING_ABOVE * n) >> 8 for n in range(mm.HISTORY + 1)]))
    words.append("\n        ALIGN 256\n; Which cells of a dark row stay: the rule book's dark table, inverted.\nKeep\n")
    words.append(byte_lines([v ^ 255 for v in mm.dark_table(mm.DARK_K)]))
    words.append("\n; The bits set in each byte.\nPop\n" + byte_lines([bin(v).count("1") for v in range(256)]))
    return "".join(words)


def mites_tables():
    """Moss and mites' ROM tables, from sims/mites_model.py."""
    import mites_model as mt
    return ("; Made by tools/make_tables.py from sims/mites_model.py. Do not edit.\n"
            f"M_NOISE_STEP    = {mt.NOISE_STEP}\n"
            "\n; Frames a generation takes at least, by warmth.\nMGenFrames\n" + byte_lines(mm.WARM_FRAMES)
            + mask_tables("M")
            + "\n        ALIGN 256\n; Each bit set in 1 byte in 8: an empty cell beside moss grows.\nMGrow\n" + byte_lines(mt.GROW)
            + "\n; In 1 in 2: moss beside a mite is eaten.\nMEat\n" + byte_lines(mt.EAT)
            + "\n; Clear in 1 in 4: a mite dies.\nMKeep\n" + byte_lines(mt.KEEP)
            + "\n; The bits set in each byte.\nMPop\n" + byte_lines([bin(v).count("1") for v in range(256)]))


def spore_tables():
    j = mm.Jar()
    top = j.cursor[1] - 3
    return (f"SPORE_Y         = {top}\n\n; The spore a new jar starts from, six rows of six bytes.\nJarSpore\n"
            + byte_lines([b for y in range(top, top + 6) for b in row_bytes(j.rows[y])]))


# ---------------------------------------------------------------- the shelf
# The shelf room draws in the jar's picture: 48 cells by 62 rows, two planes.
# Bottles stand on a plank, each 16 cells wide, two bytes of a row. The one in
# hand is lifted. A bottle's first plane is its glass and its moss; the second
# adds the culture's second kind, half a cell high (decision 25).
SHELF_NAMES = ["LIFE MOSS", "MOSS AND MITES"]
SHELF_SLOTS = {1: [2], 2: [1, 3], 3: [0, 2, 4]}
BOTTLE = [
    "......####......",
    "......####......",
    ".....#....#.....",
    ".....#....#.....",
    ".....#....#.....",
    "....##....##....",
    "..###......###..",
    "..#..........#..",
    "..#..........#..",
] + ["..#..........#.."] * 12 + ["..############.."]
BOTTLE_H = len(BOTTLE)
FILLED_FROM = 9                     # the culture fills the body from this row of the bottle
REST_Y = 20                         # a bottle's top row, standing on the shelf
LIFT = 3                            # rows the one in hand is lifted
PLANK_Y = REST_Y + BOTTLE_H         # the plank: two rows of its own colour
TITLE_Y = 4
TITLE = {
    "A": ["01110", "10001", "10001", "11111", "10001", "10001", "10001"],
    "G": ["01110", "10001", "10000", "10111", "10001", "10001", "01111"],
    "R": ["11110", "10001", "10001", "11110", "10100", "10010", "10001"],
}
TITLE_H = 7


def title_rows():
    """AGAR in cells, in the middle of the picture: seven row values."""
    word = "AGAR"
    left = (W - (6 * len(word) - 1)) // 2
    rows = []
    for y in range(TITLE_H):
        v = 0
        for i, ch in enumerate(word):
            for x, c in enumerate(TITLE[ch][y]):
                if c == "1":
                    v |= 1 << (W - 1 - (left + 6 * i + x))
        rows.append(v)
    return rows


def bottle_planes(culture):
    """A bottle of the culture, 16 cells wide. -> (first plane, second plane), by row."""
    one, two = [], []
    for y, line in enumerate(BOTTLE):
        glass = int(line.replace(".", "0").replace("#", "1"), 2)
        moss = mites = 0
        if FILLED_FROM <= y < BOTTLE_H - 1:
            for x in range(4, 12):
                k = mm.NOISE[(y * 16 + x * 7 + 5 * culture) & 255]
                if culture == 0:
                    if k < 110:
                        moss |= 1 << (15 - x)
                elif k < 80:
                    moss |= 1 << (15 - x)
                elif k > 215:
                    mites |= 1 << (15 - x)
        one.append(glass | moss)
        two.append(glass | moss | mites)
    return one, two


def shelf_rows(pick, n=len(SHELF_NAMES)):
    """The shelf as the cartridge draws it, with bottle `pick` in hand.
    -> (first plane, second plane), 62 row values each."""
    title = title_rows()
    one, two = [0] * mm.BASE, [0] * mm.BASE
    for y in range(TITLE_H):
        one[TITLE_Y + y] = two[TITLE_Y + y] = title[y]
    for b, slot in enumerate(SHELF_SLOTS[n]):
        p1, p2 = bottle_planes(b)
        top = REST_Y - (LIFT if b == pick else 0)
        shift = 8 * (4 - slot)
        for i in range(BOTTLE_H):
            one[top + i] |= p1[i] << shift
            two[top + i] |= p2[i] << shift
    return one, two


def shelf_bk(wall, plank):
    """The wall and the plank: a colour a row, rows 0 to 62."""
    return [plank if PLANK_Y <= y < PLANK_Y + 2 else wall for y in range(PICTURE_ROWS)]


def shelf_tables():
    n = len(SHELF_NAMES)
    planes = [bottle_planes(c) for c in range(n)]
    left = [p[k][i] >> 8 for k in (0, 1) for p in planes for i in range(BOTTLE_H)]
    right = [p[k][i] & 255 for k in (0, 1) for p in planes for i in range(BOTTLE_H)]
    names = "".join(name.center(24) for name in SHELF_NAMES)
    assert len(names) == 24 * n, "a name longer than the line"
    return ("; Made by tools/make_tables.py. Do not edit.\n"
            f"SHELF_N         = {n}\n"
            f"BOTTLE_H        = {BOTTLE_H}\n"
            f"REST_Y          = {REST_Y}\n"
            f"LIFT            = {LIFT}\n"
            f"PLANK_Y         = {PLANK_Y}\n"
            f"TITLE_Y         = {TITLE_Y}\n"
            f"TITLE_H         = {TITLE_H}\n"
            f"SHELF_FIRST     = {REST_Y - LIFT}\n"
            f"SHELF_END       = {REST_Y + BOTTLE_H}\n"
            "\n; Each bottle's left byte in a row.\nShelfSlot\n" + byte_lines(SHELF_SLOTS[n])
            + "\n; Where each bottle's rows begin in the tables below.\nBottleAt\n"
            + byte_lines([b * BOTTLE_H for b in range(n)])
            + "\n; The bottles, the first plane's rows then the second's: left bytes, then right.\n"
            + "BottleL\n" + byte_lines(left) + "BottleR\n" + byte_lines(right)
            + "\n; AGAR, six bytes a row.\nTitle\n" + byte_lines([b for v in title_rows() for b in row_bytes(v)])
            + "\n; Each culture's name, 24 characters.\nShelfNames\n"
            + "".join(f'        .byte "{names[i:i + 24]}"\n' for i in range(0, len(names), 24)))


def fill_top():
    """The highest row a pour fills: from here down every row is the jar's full width."""
    mask = mm.jar_mask(W, True)
    full = (1 << W) - 1
    y = mm.BASE - 1
    while y > 0 and mask[y - 1] == full:
        y -= 1
    return y


def byte_lines(values):
    return "".join("        .byte " + ", ".join(f"${v:02X}" for v in values[i:i + 12]) + "\n"
                   for i in range(0, len(values), 12))


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    open_ = [drawn(y, True) for y in range(PICTURE_ROWS)]
    shut = [drawn(y, False) for y in range(PICTURE_ROWS)]
    differ = [y for y in range(PICTURE_ROWS) if open_[y] != shut[y]]
    assert len(differ) == 1, f"the lid changes rows {differ}, not one row"
    assert pf2(mm.BASE, True) == 0xFE, "the floor the kernel draws is not the rule book's"
    with open(os.path.join(out, "jar_tables.inc"), "w") as f:
        f.write("; Made by tools/make_tables.py from sims/moss_model.py. Do not edit.\n")
        f.write(f"LID_ROWS        = {mm.AIR + 1}\n")
        f.write(f"LID_AT          = {differ[0]}\n")
        f.write(f"LID_PF2         = ${shut[differ[0]]:02X}\n")
        f.write(f"LID_OPEN_PF2    = ${open_[differ[0]]:02X}\n")
        f.write(f"LIGHT_H         = {mm.LIGHT_H}\n")
        f.write(f"LIGHT_MIN       = {mm.AIR}\n")
        f.write(f"LIGHT_MAX       = {mm.BASE - mm.LIGHT_H}\n")
        f.write("\n; The glass with the lid off, as the picture's table holds it, rows 0 to 62.\n"
                "JarPF2\n" + byte_lines(open_))
        f.write("\n" + spore_tables())
        f.write(f"\nWARMS           = {len(mm.WARM_FRAMES)}\n")
        f.write(f"WARM_START      = {mm.WARM_START}\n")
        f.write(f"WATER_MAX       = {mm.WATER_MAX}\n")
        f.write(f"WATER_REFILL    = {mm.WATER_REFILL}\n")
        f.write(f"FILL_TOP        = {fill_top()}\n")
    with open(os.path.join(out, "shelf_tables.inc"), "w") as f:
        f.write(shelf_tables())
    with open(os.path.join(out, "care_tables.inc"), "w") as f:
        f.write(care_tables())
    with open(os.path.join(out, "mites_tables.inc"), "w") as f:
        f.write(mites_tables())
    with open(os.path.join(out, "engine_tables.inc"), "w") as f:
        f.write(engine_tables())
    rows = card_rows()
    with open(os.path.join(out, "card.inc"), "w") as f:
        f.write("; Made by tools/make_tables.py. Do not edit.\n")
        f.write("; The test card, six bytes a row, rows 0 to 61, the left byte first.\nCard\n")
        f.write(byte_lines([(r >> (8 * (5 - b))) & 255 for r in rows for b in range(6)]))


if __name__ == "__main__":
    main()
