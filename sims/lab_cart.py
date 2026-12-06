"""The lab as the cartridge works it: the rule book for stage M8.

    python3 sims/lab_cart.py                a wild sample, a cross, and their codes

sims/arena_model.js is the prototype: it rolls its dice with a 32-bit
generator and real fractions. The console has an eight-bit shift register,
so this file has the same lab worked the way the console will work it, and
the cartridge is to be held to it.

    the dice        an eight-bit shift register, as the arena's ARandom: shift
                    right, and if a 1 fell out, eor $B8. Never 0. A roll steps
                    it eight times, a whole new byte: one step a roll left two
                    wild samples in a row alike a quarter of the time, against
                    under a fifth with true dice. Each time the player acts in
                    the lab, the frame counter is mixed in (eor), so the same
                    shelf does not always breed the same.
    a wild sample   every trait 1, then 8 points, each to a trait the dice
                    pick (two low bits), or the next with room. One in three
                    is a mite: the next roll under 85.
    a cross         each trait from one parent or the other (the low bit, 0
                    the first); back to 12 a point at a time on traits the
                    dice pick that have room; then each trait may mutate, 1 in
                    8 (three low bits 0): a point moves between it and another
                    trait, up or down as the dice say. The kind is one
                    parent's (a coin), and flips 1 in 16. Bred once more than
                    the more bred parent, 15 at most.
    a code          as the prototype's (decision 37): 17 bits of strain, then
                    a CRC-8 of them, as five characters of 32.
"""

import sys

import arena_cart as ac

MIN, MAX, BUDGET = ac.MIN, ac.MAX, ac.BUDGET
CELL, MITE = ac.CELL, ac.MITE
ALPHABET = "23456789ABCDEFGHJKLMNPQRSTUVWXYZ"
SHELF, BENCH, OFFSPRING = 6, 3, 3
START_SAMPLES = 4


class Dice:
    """The cartridge's dice: an eight-bit shift register, never 0."""

    def __init__(self, state):
        self.state = state & 255 or 1

    def mix(self, frame):
        self.state = (self.state ^ frame) & 255 or 1

    def roll(self):
        s = self.state
        for _ in range(8):
            out = s & 1
            s >>= 1
            if out:
                s ^= 0xB8
        self.state = s
        return s


def wild(d):
    """A wild sample, as AWild in src/rooms/arena.inc."""
    t = [MIN] * 4
    for _ in range(BUDGET - 4 * MIN):
        k = d.roll() & 3
        while t[k] >= MAX:
            k = (k + 1) & 3
        t[k] += 1
    kind = MITE if d.roll() < 85 else CELL
    return {"kind": kind, "t": t, "gen": 0}


def pick(d, t, ok):
    """A trait the dice pick for which ok(value) holds, or the next that does."""
    k = d.roll() & 3
    while not ok(t[k]):
        k = (k + 1) & 3
    return k


def cross(a, b, d):
    """A cross of two strains, as the cartridge's LCross. -> (strain, mutated)."""
    t = [a["t"][k] if (d.roll() & 1) == 0 else b["t"][k] for k in range(4)]
    while sum(t) > BUDGET:
        t[pick(d, t, lambda v: v > MIN)] -= 1
    while sum(t) < BUDGET:
        t[pick(d, t, lambda v: v < MAX)] += 1
    mutated = []
    for k in range(4):
        if d.roll() & 7:
            continue
        up = d.roll() & 1
        j = d.roll() & 3
        if up and t[k] >= MAX or not up and t[k] <= MIN:
            continue
        for step in range(4):
            jj = (j + step) & 3
            if jj != k and (t[jj] > MIN if up else t[jj] < MAX):
                t[k] += 1 if up else -1
                t[jj] -= 1 if up else -1
                mutated.append(ac.TRAITS[k])
                break
    kind = a["kind"] if (d.roll() & 1) == 0 else b["kind"]
    if (d.roll() & 15) == 0:
        kind = 1 - kind
        mutated.append("KIND")
    return {"kind": kind, "t": t, "gen": min(15, max(a["gen"], b["gen"]) + 1)}, mutated


def breed(a, b, d):
    """The bench: OFFSPRING crosses of the same two parents, one after another."""
    return [cross(a, b, d)[0] for _ in range(OFFSPRING)]


def crc8(value, nbits):
    """CRC-8, polynomial 7, over nbits of value, the first written first."""
    c = 0
    for i in range(nbits - 1, -1, -1):
        top = ((c >> 7) ^ (value >> i)) & 1
        c = (c << 1) & 0xFF
        if top:
            c ^= 0x07
    return c


def bits_of(s):
    v = s["kind"]
    for i, t in enumerate(s["t"]):
        v |= (t - MIN) << (1 + 3 * i)
    return v | s["gen"] << 13


def encode(s):
    full = bits_of(s) << 8 | crc8(bits_of(s), 17)
    return "".join(ALPHABET[(full >> (5 * i)) & 31] for i in range(4, -1, -1))


def decode(code):
    """A code back to a strain, or None if it is mistyped."""
    if len(code) != 5 or any(ch not in ALPHABET for ch in code):
        return None
    full = 0
    for ch in code:
        full = full << 5 | ALPHABET.index(ch)
    bits, check = full >> 8, full & 255
    if crc8(bits, 17) != check:
        return None
    s = {"kind": bits & 1, "t": [((bits >> (1 + 3 * i)) & 7) + MIN for i in range(4)], "gen": bits >> 13}
    return s if ac.valid(s) and s["gen"] <= 15 else None


def name(s):
    return f"{ac.KIND_NAMES[s['kind']]} " + "".join(str(v) for v in s["t"]) + f"  {encode(s)}  BRED {s['gen']}"


if __name__ == "__main__":
    d = Dice(int(sys.argv[1]) if len(sys.argv) > 1 else 0x5A)
    a, b = wild(d), wild(d)
    print("wild:", name(a))
    print("wild:", name(b))
    for c in breed(a, b, d):
        print("child:", name(c))
