"""Checks for sims/lab_cart.py, the lab as the cartridge will work it.

    python3 sims/test_lab_cart.py
"""

import itertools
import json
import os
import shutil
import subprocess

import arena_cart as ac
import lab_cart as lc

passed = failed = 0


def check(name, ok, detail=""):
    global passed, failed
    if ok:
        passed += 1
    else:
        failed += 1
        print("FAIL:", name, detail)


# The dice.
d = lc.Dice(1)
seen = {d.roll() for _ in range(300)}
check("the dice go through all 255 numbers but 0", seen == set(range(1, 256)), len(seen))
check("mixing the frame in never leaves 0", lc.Dice(7).state and (lambda x: (x.mix(7), x.state)[1])(lc.Dice(7)) == 1)

# Wild samples.
d = lc.Dice(0x5A)
w = [lc.wild(d) for _ in range(3000)]
check("every wild sample is a legal strain", all(ac.valid(s) and s["gen"] == 0 for s in w))
mites = sum(s["kind"] == lc.MITE for s in w) / len(w)
check("about one wild sample in three is a mite", 0.28 < mites < 0.39, mites)
check("wild samples differ", len({(s["kind"], tuple(s["t"])) for s in w}) > 40)

# Crosses.
d = lc.Dice(0x33)
pairs = [(lc.wild(d), lc.wild(d)) for _ in range(400)]
kids = [(a, b) + lc.cross(a, b, d) for a, b in pairs for _ in range(3)]
check("every child is a legal strain", all(ac.valid(c) for _, _, c, _ in kids))
check("a child is bred once more than its parents", all(c["gen"] == 1 for _, _, c, _ in kids))
plain = [(a, b, c) for a, b, c, m in kids if not m]
check("without a mutation, a child's kind is a parent's",
      all(c["kind"] in (a["kind"], b["kind"]) for a, b, c in plain))
near = sum(all(c["t"][k] in (a["t"][k], b["t"][k]) for k in range(4)) for a, b, c in plain) / len(plain)
check("without a mutation, a child often has all four traits straight from its parents", near > 0.35, near)
muts = sum(len([x for x in m if x != "KIND"]) for *_, m in kids) / (4 * len(kids))
check("a trait mutates about 1 in 8", 0.08 < muts < 0.17, muts)
flips = sum("KIND" in m for *_, m in kids) / len(kids)
check("the kind flips about 1 in 16", 0.03 < flips < 0.10, flips)
a = {"kind": lc.CELL, "t": [3, 3, 3, 3], "gen": 15}
check("bred 15 times at most", lc.cross(a, a, lc.Dice(9))[0]["gen"] == 15)
check("a bench is three children", len(lc.breed(*pairs[0], lc.Dice(4))) == 3)
check("the same dice breed the same", lc.breed(*pairs[0], lc.Dice(4)) == lc.breed(*pairs[0], lc.Dice(4)))

# Codes.
every = [{"kind": k, "t": list(t), "gen": g} for k in (0, 1) for t in itertools.product(range(1, 6), repeat=4)
         if sum(t) == 12 for g in (0, 1, 7, 15)]
codes = [lc.encode(s) for s in every]
check("every strain's code reads back", all(lc.decode(c) == s for c, s in zip(codes, every)))
check("no two strains share a code", len(set(codes)) == len(codes))
bad = 0
for c in codes[::7]:
    for i, ch in itertools.product(range(5), lc.ALPHABET):
        if ch != c[i] and lc.decode(c[:i] + ch + c[i + 1:]) is not None:
            bad += 1
check("every code with one character changed is refused", bad == 0, bad)

# The same codes as the browser's, if Node is here.
node = shutil.which("node")
if node:
    here = os.path.dirname(os.path.abspath(__file__))
    script = ("const A = require('./arena_model.js'); const s = JSON.parse(process.argv[1]);"
              "console.log(JSON.stringify(s.map(x => A.encode(x))));")
    sample = every[::23]
    out = subprocess.run([node, "-e", script, json.dumps(sample)], capture_output=True, text=True, cwd=here)
    try:
        theirs = json.loads(out.stdout)
    except ValueError:
        theirs = None
    check("the codes are the browser's", theirs == [lc.encode(s) for s in sample], out.stderr[-200:])
else:
    print("SKIPPED: the browser's codes need Node")

print(f"{passed} passed, {failed} failed")
raise SystemExit(1 if failed else 0)
