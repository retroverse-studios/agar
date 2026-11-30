"""Agar's second culture, moss and mites: the rules.

    python3 sims/mites_model.py         what a fresh jar does, left alone

The same jar, light, lid, tools and pace as sims/moss_model.py. The cells
are two kinds now, and nobody counts neighbours: each cell only asks
whether any of its eight neighbours is moss, or a mite. That is cheap for
the console, eight cells at a time.

    an empty cell     becomes moss with odds 1 in 8, if moss is beside it
                      and its row is lit
    moss              becomes a mite with odds 1 in 2, if a mite is beside it
    a mite            dies with odds 1 in 4

Every chance comes from a table of 256 bytes in which each bit is set in
exactly 256 / n of them, read at the same place the cartridge reads it:
the noise plus 6 times the row plus the byte. So the cartridge can be held
to this generation by generation.

On screen moss fills a cell and a mite is half a cell high (decision 25).
"""

import random

import moss_model as mm
from moss_model import AIR, BASE, H, LIGHT_H, NOISE, Jar

GROW_IN, EAT_IN, DIE_IN = 8, 2, 4
NOISE_STEP = 97
ROWS = BASE                 # rows 0 to 61 can hold a cell
FULL = (1 << 48) - 1


def chance_table(seed, one_in):
    """256 bytes for the cartridge: each bit set in exactly 256 // one_in of them."""
    r, t = random.Random(seed), [0] * 256
    for bit in range(8):
        for i in r.sample(range(256), 256 // one_in):
            t[i] |= 1 << bit
    return t


GROW = chance_table(1, GROW_IN)
EAT = chance_table(2, EAT_IN)
KEEP = [v ^ 255 for v in chance_table(3, DIE_IN)]


def row_of(table, start):
    """Six bytes of a table, the left byte from `start`, as one row."""
    v = 0
    for b in range(6):
        v = (v << 8) | table[(start + b) & 255]
    return v


def spread(v):
    """Each cell and its two neighbours in the row."""
    return (v | (v >> 1) | (v << 1)) & FULL


def seed_rows():
    """The jar a culture of moss and mites starts from: about a quarter moss
    and one cell in 64 a mite, with the lid off. -> (moss, mites)."""
    mask = mm.jar_mask(48, True)
    moss, mites = [0] * H, [0] * H
    for y in range(ROWS):
        m = x = 0
        for b in range(6):
            k = 6 * y + b
            mb = EAT[(1 + 7 * k) & 255] & EAT[(5 + 13 * k) & 255]
            xb = GROW[(11 + 3 * k) & 255] & GROW[(7 + 5 * k) & 255] & ~mb & 255
            m, x = (m << 8) | mb, (x << 8) | xb
        moss[y], mites[y] = m & mask[y], x & mask[y]
    return moss, mites


def percent(count):
    """Cells as a share of the jar, as the cartridge works it out:
    a quarter of the count, times 19, over 128. At most 99."""
    return min(99, ((count >> 2) * 19) >> 7)


class MitesJar(Jar):
    """A jar of moss and mites. `rows` is the moss, `mites` the mites."""

    culture = "MITES"

    def __init__(self, **kw):
        super().__init__(**kw)
        self.rows, self.mites = seed_rows()

    # ---- the rule
    def step(self):
        m, p = self.rows, self.mites
        sm = [spread(v) for v in m[:ROWS]] + [0]
        sp = [spread(v) for v in p[:ROWS]] + [0]
        nm, np_ = [0] * H, [0] * H
        for y in range(ROWS):
            near_m = sm[y] | sm[y - 1 if y else ROWS] | sm[y + 1]
            near_p = sp[y] | sp[y - 1 if y else ROWS] | sp[y + 1]
            at = self.noise + 6 * y
            mask = self.mask[y]
            lit = FULL if self.lit(y) else 0
            eaten = m[y] & near_p & row_of(EAT, at)
            np_[y] = eaten | (p[y] & row_of(KEEP, at))
            nm[y] = (m[y] ^ eaten) | (near_m & row_of(GROW, at) & ~(m[y] | p[y]) & mask & lit)
        self.rows, self.mites = nm, np_
        self.gen += 1
        self.noise = (self.noise + NOISE_STEP) & 255

    def _cost_frames(self):
        return 1

    def mood(self):
        return "CONTENT"

    # ---- what the status line shows
    def counts(self):
        return sum(v.bit_count() for v in self.rows), sum(v.bit_count() for v in self.mites)

    def percents(self):
        return tuple(percent(c) for c in self.counts())

    # ---- care
    def water_at(self, x, y):
        """As the moss jar's, but water only takes in an empty cell."""
        if self.drops <= 0:
            return False
        self.drops -= 1
        full = self.full
        before = list(self.rows)
        for yy, sp in self.cell_span(x, y, 2).items():
            near = 0
            for dy in range(-2, 3):
                if 0 <= yy + dy < H:
                    near |= before[yy + dy]
            near = near | (near >> 1) | (near >> 2) | ((near << 1) & full) | ((near << 2) & full)
            v = 0
            for b in range(self.W // 8):
                v = (v << 8) | NOISE[(self.water_noise + b) & 255]
            self.water_noise = (self.water_noise + 7) & 255
            self.rows[yy] |= sp & near & v & self.mask[yy] & ~(self.rows[yy] | self.mites[yy])
        return True

    def trim_at(self, x, y):
        for yy, sp in self.cell_span(x, y, 1).items():
            self.rows[yy] &= ~sp & self.full
            self.mites[yy] &= ~sp & self.full

    def set_lid(self, open_):
        super().set_lid(open_)
        self.mites = [r & m for r, m in zip(self.mites, self.mask)]

    def cells_of(self, rows):
        return {(x, y) for y in range(H) for x in range(self.W) if (rows[y] >> (self.W - 1 - x)) & 1}


if __name__ == "__main__":
    for seed_light in (False, True):
        j = MitesJar(all_lit=seed_light)
        out = []
        for g in range(1500):
            j.step()
            if g % 300 == 299:
                out.append(j.counts())
        print(f"{'light everywhere' if seed_light else 'the band of light'}: moss and mites every 300 generations {out}")
