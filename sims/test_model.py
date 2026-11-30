"""Agar, moss in a jar: the checks.

    python3 sims/test_model.py
"""

import random
import sys

from moss_model import (ALPHABET, AIR, BASE, CODE_LEN, DARK_K, FPS, H, KINDS, LIGHT_H, RULES,
                        WARM_FRAMES, WATER_MAX, Jar, dark_table, decode, encode, jar_mask, patch_from_text)


def reference_step(cells, born, survive, inside):
    """A plain count of neighbours, a cell at a time, walls all round."""
    counts = {}
    for (x, y) in cells:
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                if dx or dy:
                    counts[(x + dx, y + dy)] = counts.get((x + dx, y + dy), 0) + 1
    out = set()
    for k in set(counts) | cells:
        n = counts.get(k, 0)
        if k in inside and ((k in cells and n in survive) or (k not in cells and n in born)):
            out.add(k)
    return out


def inside_cells(W, lid_open=True):
    m = jar_mask(W, lid_open)
    return {(x, y) for y in range(H) for x in range(W) if (m[y] >> (W - 1 - x)) & 1}


def glider_up(j, x, y):
    """A glider heading up and to the left, its top left at x, y."""
    for dx, dy in ((0, 0), (1, 0), (2, 0), (0, 1), (1, 2)):
        j.put(x + dx, y + dy)


def checks():
    out = []

    def ok(cond, text):
        out.append((bool(cond), text))

    # The engine against the plain count, for every kind, both widths.
    rnd = random.Random(1)
    for W in (48, 96):
        inside = inside_cells(W)
        for k, name in enumerate(KINDS):
            j = Jar(kind=k, width=W, all_lit=True)
            j.rows = [0] * H
            for (x, y) in inside:
                if y >= AIR and rnd.random() < 0.3:
                    j.put(x, y)
            ref = j.cells()
            good = True
            born, survive = RULES[name]
            for g in range(40):
                ref = reference_step(ref, born, survive, inside)
                j.step()
                if j.lid_open and any(y == 0 for _, y in ref):
                    ref = {(x, y) for (x, y) in ref if y >= AIR}
                if j.cells() != ref:
                    good = False
                    break
            if not good or W == 48 or name == "LIFE":
                ok(good, f"{name} on {W} wide: 40 generations equal a plain count of neighbours")

    # A glider that reaches row 0 through the open mouth is one spore.
    j = Jar(all_lit=True)
    j.rows = [0] * H
    glider_up(j, 28, 12)
    j.history = [50] * 8
    for _ in range(100):
        j.step()
        j.history = [50] * 8
    ok(j.spores == 1 and not any(j.rows), f"a glider through the mouth leaves as one spore ({j.spores}), and the jar is empty after")

    # With the lid on it does not leave.
    j = Jar(all_lit=True)
    j.rows = [0] * H
    j.set_lid(False)
    glider_up(j, 28, 12)
    for _ in range(100):
        j.step()
    ok(j.spores == 0 and j.lost == 0 and any(j.rows), "with the lid on the glider stays in the jar")

    # A spore only counts while the moss is content.
    j = Jar(all_lit=True)
    j.rows = [0] * H
    glider_up(j, 28, 12)
    for _ in range(100):
        j.history = [500] * 8
        j.step()
    ok(j.spores == 0 and j.lost == 1, "a spore that leaves while the moss is boiling is lost, not scored")

    # Births only in light. A block in light lasts; in the dark it fades.
    j = Jar()
    j.rows = [0] * H
    j.light = AIR
    for x, y in ((20, 50), (21, 50), (20, 51), (21, 51)):
        j.put(x, y)
    alive_at = None
    for g in range(400):
        j.step()
        if not any(j.rows):
            alive_at = g
            break
    ok(alive_at is not None, f"a block in the dark fades, gone after {alive_at} generations "
                             f"(odds 1 in {2 ** DARK_K} a cell a generation)")
    j = Jar()
    j.rows = [0] * H
    j.set_light(50)
    for x, y in ((20, 50), (21, 50), (20, 51), (21, 51)):
        j.put(x, y)
    j.step()
    for _ in range(399):
        j.step()
    ok(j.population() == 4, "a block in the light lasts 400 generations")

    # Every cell in the dark can die, and at the odds the rule says.
    want = 256 >> DARK_K
    table = dark_table(DARK_K)
    per_bit = [sum((v >> b) & 1 for v in table) for b in range(8)]
    ok(per_bit == [want] * 8, f"the dark table has each bit set in {want} of its 256 bytes: {per_bit}")
    j = Jar()
    deaths = [[0] * j.W for _ in range(H)]
    for g in range(256):
        for y in range(H):
            gone = ~j.keep(y) & j.full
            for x in range(j.W):
                deaths[y][x] += (gone >> (j.W - 1 - x)) & 1
        j.noise = (j.noise + 97) & 255
    seen = sorted({n for row in deaths for n in row})
    ok(seen == [want], f"in 256 generations of dark every cell of the jar is due to die {want} times: {seen}")

    j = Jar()
    j.light = AIR
    n0 = j.population()
    most = max((j.step(), j.population())[1] for _ in range(200))
    ok(most <= n0, f"an R-pentomino in the dark never grows: {n0} cells, never more than {most}")

    # Water only near live cells.
    j = Jar()
    j.rows = [0] * H
    j.water_at(24, 40)
    ok(not any(j.rows) and j.drops == WATER_MAX - 1, "water in an empty jar makes nothing, and still uses a drop")
    j = Jar()
    n0 = j.population()
    j.water_at(24, 38)
    near = all(abs(x - 24) <= 2 and abs(y - 38) <= 2 for (x, y) in j.cells() - Jar().cells())
    ok(j.population() > n0 and near, f"water by the moss adds cells inside the 5 by 5 square ({n0} to {j.population()})")
    j = Jar()
    j.rows = [0] * H
    j.put(24, 36)
    j.water_at(24, 40)
    wet = sorted({y for _, y in j.cells()} - {36})
    ok(wet == [38], f"water reaches only rows with a live cell within two before the drop: row {wet}")
    j = Jar()
    for _ in range(10):
        j.water_at(24, 38)
    ok(j.drops == 0, "the can runs dry")
    for _ in range(90):
        j.frame()
    ok(j.drops == 1, "and gains a drop in a second and a half")

    # Trim clears 3 by 3.
    j = Jar()
    j.trim_at(24, 38)
    left = {(x, y) for (x, y) in Jar().cells() if not (abs(x - 24) <= 1 and abs(y - 38) <= 1)}
    ok(j.cells() == left, "trim clears the 3 by 3 square under the cursor")

    # Codes.
    rnd = random.Random(2)
    good = True
    for _ in range(2000):
        kind, age, sp, patch = rnd.randrange(len(KINDS)), rnd.randrange(64), rnd.randrange(64), rnd.getrandbits(36)
        d = decode(encode(kind, age, sp, patch))
        good &= d == {"kind": kind, "age_units": age, "spores": sp, "patch": patch}
    ok(good, "2,000 random codes come back as they went in")
    refused, tried = 0, 0
    for _ in range(50):
        code = encode(rnd.randrange(len(KINDS)), rnd.randrange(64), rnd.randrange(64), rnd.getrandbits(36))
        for i in range(CODE_LEN):
            for ch in ALPHABET:
                if ch != code[i]:
                    tried += 1
                    refused += decode(code[:i] + ch + code[i + 1:]) is None
    ok(refused == tried, f"every code with one character changed is refused: {refused} of {tried}")
    rand_ok = sum(decode("".join(rnd.choice(ALPHABET) for _ in range(CODE_LEN))) is not None for _ in range(20000))
    ok(rand_ok < 200, f"of 20,000 random strings, {rand_ok} pass the check (about 1 in 256 expected, less unknown kinds)")

    # A jar's code grows back the same kind, age, spores and patch.
    j = Jar(kind=KINDS.index("MAZE"))
    for _ in range(FPS * 30):
        j.frame()
    j.spores = 5
    j.age = 64 * 3 + 10
    code = j.code()
    patch, _, _ = j.best_patch()
    k = Jar(code)
    ok(k.kind == j.kind and k.spores == 5 and k.age == 64 * 3, f"a code ({code}) gives back the kind, the spores and the age in units of 64")
    ok(k.best_patch()[0] == patch and k.population() == bin(patch).count("1"), "and starts from the busiest 6 by 6 patch of the jar it came from")

    # The same inputs give the same jar.
    def run():
        j = Jar()
        r = random.Random(3)
        for f in range(FPS * 20):
            j.frame(r.choice((0, 0, 0x80, 0x40, 0x20, 0x10)), r.random() < 0.2)
        return j.rows, j.gen, j.spores
    ok(run() == run(), "the same presses give the same jar, frame for frame")

    # Warmth sets the pace when the CPU has time to spare.
    for w in range(len(WARM_FRAMES)):
        j = Jar()
        j.warm = w
        j.rows = [0] * H
        for x, y in ((20, 50), (21, 50), (20, 51), (21, 51)):
            j.put(x, y)
        j.set_light(50)
        for _ in range(FPS * 4):
            j.frame()
        expect = FPS * 4 // max(WARM_FRAMES[w], j.cost)
        ok(j.gen == expect, f"warmth {w + 1}: {j.gen} generations in 4 seconds, expected {expect}")

    # The cursor walks into the strip of tools and back.
    j = Jar()
    for _ in range(80):
        j.frame(0x20)
        j.frame(0)
    ok(j.in_strip, "pushing down past the floor puts the cursor in the strip of tools")
    j.frame(0x80)
    j.frame(0)
    ok(j.tool == 1, "right picks the next tool")
    j.frame(0x10)
    j.frame(0)
    ok(not j.in_strip and j.cursor[1] == BASE - 1, "up goes back into the jar")
    return out


if __name__ == "__main__":
    results = checks()
    for good, text in results:
        print(("ok    " if good else "FAIL  ") + text)
    bad = sum(not g for g, _ in results)
    print(f"\n{len(results) - bad} of {len(results)} pass")
    sys.exit(1 if bad else 0)
