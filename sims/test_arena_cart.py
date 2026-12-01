"""Checks for sims/arena_cart.py, the arena as the cartridge will play it.

    python3 sims/test_arena_cart.py
"""

import random

import arena_cart as ac

passed = failed = 0


def check(name, ok, detail=""):
    global passed, failed
    if ok:
        passed += 1
    else:
        failed += 1
        print("FAIL:", name, detail)


def cell(*t, kind=ac.CELL):
    return {"kind": kind, "t": list(t), "gen": 0}


# The tables.
for num, t in list(ac.TABLE.items()) + [(64, ac.COIN)]:
    check(f"each bit of the {num}/128 table is set {num} times",
          all(sum((v >> bit) & 1 for v in t) == num for bit in range(8)))
check("ten chance tables and a coin, 1,408 bytes", len(ac.TABLE) == 10 and ac.N * 11 == 1408)
check("every chance has its table", all(n in ac.TABLE for n in ac.SPREAD + ac.ATTACK + ac.AGE))

# The start.
a = ac.Arena([cell(3, 3, 3, 3), cell(3, 3, 3, 3, kind=ac.MITE)], 77)
check("A starts above row 35 and B from it", all(not a.a[y] for y in range(ac.SPLIT, ac.ROWS))
      and all(not a.b[y] for y in range(ac.SPLIT)))
check("nothing starts outside the jar", all(not (v & ~m) for p in (a.a, a.b) for v, m in zip(p, ac.MASK)))
check("each home starts about 1 in 8 full", all(120 < c < 200 for c in a.counts()), a.counts())
check("a different seed sows differently", ac.Arena(a.strains, 78).a != a.a)

# The rule, against a cell by cell reading of it.
r = random.Random(9)
for trial in range(6):
    p = [ac.wild(r), ac.wild(r)]
    m = ac.Arena(p, r.randrange(256), tools=trial % 2 == 1)
    if m.lamps:
        m.lamps = [r.randrange(0, 43), r.randrange(0, 43)]
    for _ in range(25):
        m.step()
    old_a, old_b, noise = list(m.a), list(m.b), m.noise
    m.step()
    bad = 0
    bit = lambda rows, x, y: 0 <= x < ac.W and 0 <= y < ac.ROWS and (rows[y] >> (ac.W - 1 - x)) & 1
    tbit = lambda table, at, x: (table[(at + x // 8) % ac.N] >> (7 - x % 8)) & 1
    for y in range(ac.ROWS):
        at = noise + 6 * y
        for x in range(ac.W):
            if not (ac.MASK[y] >> (ac.W - 1 - x)) & 1:
                continue
            near = [any(bit(rows, x + dx, y + dy) for dx in (-1, 0, 1) for dy in (-1, 0, 1) if dx or dy)
                    for rows in (old_a, old_b)]
            here = 1 if bit(old_a, x, y) else 2 if bit(old_b, x, y) else 0
            if here == 0:
                can = [near[s] and (p[s]["kind"] == ac.CELL or near[1 - s]) for s in (0, 1)]
                if can[0] and can[1]:
                    pick = 0 if tbit(ac.COIN, at, x) else 1
                elif can[0] or can[1]:
                    pick = 0 if can[0] else 1
                else:
                    pick = None
                want = 0
                if pick is not None:
                    lvl = p[pick]["t"][0] - 1 + (ac.LAMP_BOOST if m.lamps and m.lit(pick, y) else 0)
                    if tbit(ac.TABLE[ac.SPREAD[lvl]], at, x):
                        want = pick + 1
            else:
                s, o = here - 1, 2 - here
                want = here
                if near[o] and tbit(ac.TABLE[ac.ATTACK[p[o]["t"][1] - p[s]["t"][2] + 4]], at + ac.OFF_ATTACK, x):
                    want = o + 1 if p[o]["kind"] == ac.MITE else 0
                elif tbit(ac.TABLE[ac.AGE[p[s]["t"][3] - 1]], at + ac.OFF_AGE, x):
                    want = 0
            got = 1 if bit(m.a, x, y) else 2 if bit(m.b, x, y) else 0
            bad += got != want
    check(f"the rule, cell by cell, match {trial + 1}{' with lamps' if m.lamps else ''}", bad == 0, f"{bad} cells differ")

# A whole match.
p = [cell(3, 3, 3, 3), cell(2, 4, 3, 3, kind=ac.MITE)]
w1, _, m1 = ac.run(p, 40, 300, tools=True, console=(0, 1))
w2, _, m2 = ac.run(p, 40, 300, tools=True, console=(0, 1))
check("the same seed plays the same match", m1.a == m2.a and m1.b == m2.b and w1 == w2)
check("the two strains never share a cell", all(not (x & y) for x, y in zip(m1.a, m1.b)))
check("the console uses its tools", len(m1.log) > 3, len(m1.log))
check("no cell outside the jar after the tools", all(not (v & ~mk) for pl in (m1.a, m1.b) for v, mk in zip(pl, ac.MASK)))

t = ac.Arena(p, 41, tools=True)
t.use(1, "cut", 24, 30)
check("a cut clears its 3 by 3 square", all(not ((t.a[y] | t.b[y]) >> (ac.W - 1 - x)) & 1 for y in (29, 30, 31) for x in (23, 24, 25)))
fresh, fed = ac.Arena(p, 41).counts(), ac.Arena(p, 41, tools=True)
fed.use(0, "feed", 24, 20)
check("food adds to its own strain only", fed.counts()[0] > fresh[0] and fed.counts()[1] == fresh[1], fed.counts())
t3 = ac.Arena(p, 41, tools=True)
c0 = sum(t3.counts())
t3.use(0, "shake")
check("a shake loses cells only off the ends", sum(t3.counts()) <= c0 and t3.charges[0]["shake"] == 0)
check("one shake a match", not t3.use(0, "shake"))
check("the lamp stays in the jar", t3.set_lamp(0, -5) and t3.lamps[0] == 0 and t3.set_lamp(0, 99) and t3.lamps[0] == ac.ROWS - ac.LAMP_H)

print(f"{passed} passed, {failed} failed")
raise SystemExit(1 if failed else 0)
