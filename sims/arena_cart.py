"""Breed and battle as the cartridge will play it: the rule book for stage M7.

    python3 sims/arena_cart.py              a match between two wild strains
    python3 sims/arena_cart.py --compare    against the browser prototype's rules

sims/arena_model.js is the prototype: it rolls fresh dice for every cell and
every question. The console cannot. This file has the same rule worked the
way the console will work it, eight cells at a time, a byte, with every chance
read from a table, as sims/mites_model.py does. The cartridge is to be held
to this file generation by generation.

The rule, for two strains A and B, one cell:

    empty       A may take it if A is beside it, and A is a cell strain or
                B is beside it too (a mite takes empty space only next to
                prey). The same for B. If both may, a coin picks one. The
                one picked takes it with its spread's chance, two levels
                more inside its own lamp's light.
    A           if B is beside it, B attacks: it falls with the chance
                ATTACK[B's bite - A's armour + 4]. If it falls and B is a
                mite, it becomes B, or else it is left empty. If it does not
                fall, it dies of age with AGE[A's life].

Every chance is a fraction over 128 or less. Each lives in a table of 128
bytes in which each bit is set in exactly 128 x the fraction of them: eleven
tables, 1,408 bytes, with the engine in one 2K slice. A byte of a row reads
its tables at (noise + 6 x row + byte) & 127, the spread and the coin there,
the attack 43 further on and age 85 further on, so the three questions about
one cell are not asked of the same bits. The noise moves on by 97 a
generation.

On screen strain A fills a cell and strain B is half a cell high, as moss and
mites are (decision 25). The jar is the moss's jar with the lid on. A starts
in the rows above row 35, B below: the neck makes the top narrower, and
row 35 shares the jar out about evenly, 1,272 cells to 1,296.
"""

import random
import sys

import moss_model as mm
from moss_model import H

W, ROWS = 48, 62                # rows 0 to 61 hold cells
FULL = (1 << W) - 1
MASK = mm.jar_mask(W, False)[:ROWS]
SPLIT = 35                      # A starts above this row, B from it down
N = 128                         # a chance table's length
OFF_ATTACK, OFF_AGE = 43, 85
NOISE_STEP = 97

MIN, MAX, BUDGET = 1, 5, 12
TRAITS = ("SPR", "BIT", "ARM", "LIF")
CELL, MITE = 0, 1
KIND_NAMES = ("CELL", "MITE")

# The chances, as eighths of sixteenths: numerators over 128.
SPREAD = (8, 16, 24, 32, 48, 64, 80)            # levels 1 to 5, and two more for the lamp's boost
ATTACK = (1, 2, 4, 8, 16, 24, 32, 48, 64)       # by bite - armour + 4
AGE = (48, 32, 16, 8, 4)                        # by life
LAMP_H, LAMP_BOOST = 20, 2
FRACTIONS = sorted(set(SPREAD) | set(ATTACK) | set(AGE))       # ten tables; a home is sown 1 in 8 from two

TOOLS = {"feed": (3, 50, 5), "cut": (2, 100, 3), "shake": (1, 0, 1)}   # start, one more every, most


def chance_table(seed, num):
    """N bytes, each bit set in exactly num of them: a chance of num / N."""
    r, t = random.Random(seed), [0] * N
    for bit in range(8):
        for i in r.sample(range(N), num):
            t[i] |= 1 << bit
    return t


TABLE = {num: chance_table(100 + num, num) for num in FRACTIONS}
COIN = chance_table(99, N // 2)


def row_of(table, at):
    """Six bytes of a table from place `at`, the left byte first, as one row."""
    v = 0
    for b in range(6):
        v = (v << 8) | table[(at + b) % N]
    return v


def spread(v):
    """Each cell and its neighbours either side in the row."""
    return (v | (v >> 1) | (v << 1)) & FULL


def valid(s):
    return (s["kind"] in (CELL, MITE) and len(s["t"]) == 4 and sum(s["t"]) == BUDGET
            and all(MIN <= v <= MAX for v in s["t"]))


class Arena:
    """A match. `a` and `b` are the two strains' cells, a row each, bit 47 the left cell."""

    def __init__(self, strains, seed, tools=False):
        assert len(strains) == 2 and all(valid(s) for s in strains)
        self.strains = strains
        self.seed = seed & 255
        self.noise = self.seed
        self.step_no = 0
        self.a, self.b = [0] * ROWS, [0] * ROWS
        for y in range(ROWS):
            # 1 in 2 and 1 in 4, from different tables: 1 in 8, with no pattern in the rows
            at = self.seed + 6 * y
            v = row_of(TABLE[64], at) & row_of(TABLE[32], at + 50) & MASK[y]
            if y < SPLIT:
                self.a[y] = v
            else:
                self.b[y] = v
        self.lamps = [0, ROWS - LAMP_H] if tools else None
        self.charges = [{k: TOOLS[k][0] for k in TOOLS} for _ in strains] if tools else None
        self.uses = 0
        self.log = []
        self.history = [self.counts()]

    def counts(self):
        return [sum(v.bit_count() for v in self.a), sum(v.bit_count() for v in self.b)]

    def lit(self, s, y):
        return self.lamps is None or self.lamps[s] <= y < self.lamps[s] + LAMP_H

    def spread_row(self, s, y, at):
        level = self.strains[s]["t"][0] - 1
        if self.lamps is not None and self.lit(s, y):
            level += LAMP_BOOST
        return row_of(TABLE[SPREAD[level]], at)

    def step(self):
        A, B = self.strains
        a, b = self.a, self.b
        sa = [spread(v) for v in a] + [0]          # index -1 is the empty row past the floor
        sb = [spread(v) for v in b] + [0]
        atk_ba = ATTACK[B["t"][1] - A["t"][2] + 4]  # B attacking A
        atk_ab = ATTACK[A["t"][1] - B["t"][2] + 4]
        na, nb = [0] * ROWS, [0] * ROWS
        for y in range(ROWS):
            near_a = sa[y - 1] | sa[y] | sa[y + 1]
            near_b = sb[y - 1] | sb[y] | sb[y + 1]
            at = self.noise + 6 * y
            empty = ~(a[y] | b[y]) & MASK[y]
            cand_a = near_a & (FULL if A["kind"] == CELL else near_b)
            cand_b = near_b & (FULL if B["kind"] == CELL else near_a)
            coin = row_of(COIN, at)
            try_a = cand_a & (~cand_b | coin)
            try_b = cand_b & (~cand_a | ~coin)
            new_a = empty & try_a & self.spread_row(0, y, at)
            new_b = empty & try_b & self.spread_row(1, y, at)
            fall_a = a[y] & near_b & row_of(TABLE[atk_ba], at + OFF_ATTACK)
            fall_b = b[y] & near_a & row_of(TABLE[atk_ab], at + OFF_ATTACK)
            keep_a = a[y] & ~fall_a & ~row_of(TABLE[AGE[A["t"][3] - 1]], at + OFF_AGE)
            keep_b = b[y] & ~fall_b & ~row_of(TABLE[AGE[B["t"][3] - 1]], at + OFF_AGE)
            na[y] = (keep_a | new_a | (fall_b if A["kind"] == MITE else 0)) & FULL
            nb[y] = (keep_b | new_b | (fall_a if B["kind"] == MITE else 0)) & FULL
        self.a, self.b = na, nb
        self.step_no += 1
        self.noise = (self.noise + NOISE_STEP) & 255
        if self.charges:
            for c in self.charges:
                for k in ("feed", "cut"):
                    start, every, most = TOOLS[k]
                    if self.step_no % every == 0:
                        c[k] = min(most, c[k] + 1)
        self.history.append(self.counts())

    # ---- the tools: at once, between two generations. A player can use one between two
    # generations on the cartridge, and its dice are at the noise + 31 x (1 + the player).
    def set_lamp(self, s, y):
        if self.lamps is None:
            return False
        self.lamps[s] = max(0, min(ROWS - LAMP_H, y - LAMP_H // 2))
        return True

    def planes(self, s):
        return (self.a, self.b) if s == 0 else (self.b, self.a)

    def use(self, s, tool, x=0, y=0):
        if tool == "lamp":
            return self.set_lamp(s, y)
        if not self.charges or not self.charges[s][tool]:
            return False
        mine, theirs = self.planes(s)
        at = (self.noise + 31 * (1 + s)) & 255          # a use's dice: the noise, and whose it is
        if tool == "feed":
            # About half the empty cells in a 5 by 5 square that have the strain within two cells.
            before = list(mine)
            sq = sum(1 << (W - 1 - xx) for xx in range(max(0, x - 2), min(W, x + 3)))
            for yy in range(max(0, y - 2), min(ROWS, y + 3)):
                near = 0
                for dy in range(-2, 3):
                    if 0 <= yy + dy < ROWS:
                        near |= before[yy + dy]
                near = (near | (near >> 1) | (near >> 2) | (near << 1) | (near << 2)) & FULL
                mine[yy] |= sq & near & ~(before[yy] | theirs[yy]) & MASK[yy] & row_of(COIN, at + 6 * yy)
        elif tool == "cut":
            sq = sum(1 << (W - 1 - xx) for xx in range(max(0, x - 1), min(W, x + 2)))
            for yy in range(max(0, y - 1), min(ROWS, y + 2)):
                self.a[yy] &= ~sq & FULL
                self.b[yy] &= ~sq & FULL
        elif tool == "shake":
            # Each band of 8 columns, a byte, slides 0 to 3 rows up or down. What leaves the jar is lost.
            for plane in (self.a, self.b):
                old = list(plane)
                for band in range(6):
                    d = TABLE[64][(at + band) % N] % 7 - 3
                    bits = 0xFF << (8 * (5 - band))
                    for yy in range(ROWS):
                        src = yy - d
                        v = old[src] & bits if 0 <= src < ROWS else 0
                        plane[yy] = (plane[yy] & ~bits) | (v & MASK[yy])
        self.charges[s][tool] -= 1
        self.uses += 1
        self.log.append((self.step_no, s, tool, x, y))
        self.history[-1] = self.counts()
        return True

    # ---- the console's play: as sims/arena_model.js's consolePlay
    def console_play(self, s, length):
        if self.lamps is None:
            return
        mine, theirs = self.planes(s)
        own = [v.bit_count() for v in mine]
        foe = [v.bit_count() for v in theirs]

        def near(arr, y):
            return sum(arr[y + d] for d in range(-2, 3) if 0 <= y + d < ROWS)

        best, best_y = -1, -1
        for y in range(ROWS):
            v = min(near(own, y), near(foe, y))
            if v > best:
                best, best_y = v, y
        if best <= 0:
            n = sum(own)
            best_y = round(sum(c * y for y, c in enumerate(own)) / n) if n else -1
        if best_y >= 0:
            self.set_lamp(s, best_y)
        if (self.step_no + 4 * s) % 8:
            return
        c = self.charges[s]
        if c["shake"] and self.step_no > length / 3 and sum(own) < 0.6 * sum(foe):
            self.use(s, "shake")
            return
        bit = lambda plane, x, y: 0 <= x < W and 0 <= y < ROWS and (plane[y] >> (W - 1 - x)) & 1
        if c["cut"]:
            top, where = 0, None
            for y in range(1, ROWS - 1):
                for x in range(1, W - 1):
                    them = sum(bit(theirs, x + dx, y + dy) for dy in (-1, 0, 1) for dx in (-1, 0, 1))
                    if them > top and any(bit(mine, x + dx, y + dy) for dy in range(-2, 3) for dx in range(-2, 3)):
                        top, where = them, (x, y)
            if top >= 6:
                self.use(s, "cut", *where)
                return
        if c["feed"]:
            top, where = 0, None
            for y in range(self.lamps[s] + 2, self.lamps[s] + LAMP_H - 2, 2):
                for x in range(2, W - 2, 2):
                    empty = us = 0
                    for dy in range(-2, 3):
                        for dx in range(-2, 3):
                            if bit(mine, x + dx, y + dy):
                                us += 1
                            elif not bit(theirs, x + dx, y + dy) and (MASK[y + dy] >> (W - 1 - x - dx)) & 1:
                                empty += 1
                    if us and empty > top:
                        top, where = empty, (x, y)
            if top >= 12:
                self.use(s, "feed", *where)


def verdict(arena, length):
    c = arena.history[-1]
    alive = [i for i, v in enumerate(c) if v]
    if len(alive) == 1:
        return True, alive[0], "last one standing"
    if not alive:
        return True, -1, "nothing left alive"
    if arena.step_no < length:
        return False, None, ""
    if c[0] == c[1]:
        return True, -1, "a tie"
    return True, 0 if c[0] > c[1] else 1, "most cells at the end"


def run(strains, seed, length=300, tools=False, console=()):
    arena = Arena(strains, seed, tools)
    while True:
        for s in console:
            arena.console_play(s, length)
        over, winner, why = verdict(arena, length)
        if over:
            return winner, why, arena
        arena.step()


def wild(r):
    t = [1, 1, 1, 1]
    while sum(t) < BUDGET:
        k = r.choice([i for i in range(4) if t[i] < MAX])
        t[k] += 1
    return {"kind": MITE if r.random() < 1 / 3 else CELL, "t": t, "gen": 0}


def compare(pairs=120, seeds=4, length=300):
    """Does a strain that wins in the prototype win here? Runs the browser's rules in Node."""
    import json
    import os
    import subprocess
    r = random.Random(3)
    ps = [[wild(r), wild(r)] for _ in range(pairs)]
    here = []
    for p in ps:
        w = 0
        for k in range(seeds):
            sw = p if k % 2 == 0 else [p[1], p[0]]
            win, _, _ = run(sw, 17 * k + 5, length)
            if win >= 0:
                w += 1 if (win == 0) == (k % 2 == 0) else -1
        here.append(w)
    js = """
const A = require(process.argv[1]); const ps = JSON.parse(process.argv[2]); const seeds = +process.argv[3], len = +process.argv[4];
console.log(JSON.stringify(ps.map(p => { let w = 0; for (let k = 0; k < seeds; k++) {
  const sw = k % 2 ? [p[1], p[0]] : p, r = A.run(sw.map(s => ({ kind: s.kind, t: s.t, gen: 0 })), 1000 + 17 * k, len);
  if (r.winner >= 0) w += (r.winner === 0) === !(k % 2) ? 1 : -1; } return w; })));"""
    model = os.path.join(os.path.dirname(os.path.abspath(__file__)), "arena_model.js")
    there = json.loads(subprocess.run(["node", "-e", js, model, json.dumps(ps), str(seeds), str(length)],
                                      capture_output=True, text=True, check=True).stdout)
    decided = [(h, t) for h, t in zip(here, there) if h and t]
    agree = sum(1 for h, t in decided if (h > 0) == (t > 0))
    print(f"{pairs} pairs of wild strains, {seeds} matches each way round in each set of rules")
    print(f"pairs both sets of rules give to one side: {len(decided)}; the same side: {agree}")
    cm = [0, 0]
    for p, h in zip(ps, here):
        if p[0]["kind"] != p[1]["kind"] and h:
            cm[(h > 0) == (p[0]["kind"] == MITE)] += 1
    print(f"cell against mite, here: cells ahead in {cm[0]} pairs, mites in {cm[1]}")


if __name__ == "__main__":
    if "--compare" in sys.argv:
        compare()
    else:
        r = random.Random()
        p = [wild(r), wild(r)]
        win, why, arena = run(p, r.randrange(256), 300)
        for s, name in zip(p, "AB"):
            print(name, KIND_NAMES[s["kind"]], " ".join(f"{t}{v}" for t, v in zip(TRAITS, s["t"])))
        print("every 50 generations:", arena.history[::50] + [arena.history[-1]])
        print("winner:", "draw" if win < 0 else "AB"[win], "-", why, "at", arena.step_no)
