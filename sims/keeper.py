"""Agar, moss in a jar: can each kind be kept?

    python3 sims/keeper.py                  every kind, 48 wide
    python3 sims/keeper.py --runs 100       more runs
    python3 sims/keeper.py --wide           96 wide, to compare
    python3 sims/keeper.py --kinds LIFE,MAZE

Each run starts from a random 6 by 6 spore, half its cells alive, and goes
for a fixed number of generations. Two players:

    nobody   never touches the jar
    keeper   after each generation: keeps the light on the middle of the
             moss, waters a live cell when it is asleep, trims one when it
             boils, and leaves the lid off

The brief asks for a thousand runs a kind. The default here is fewer, for
speed; --runs raises it.
"""

import argparse
import random
from multiprocessing import Pool

import moss_model
from moss_model import H, KINDS, MOODS, Jar, encode


def run(args):
    kind, seed, width, care, gens, dark, light, policy = args
    moss_model.DARK_K, moss_model.LIGHT_H = dark, light
    rnd = random.Random(seed)
    code = encode(kind, 0, 0, rnd.getrandbits(36) & rnd.getrandbits(36) | rnd.getrandbits(36) & rnd.getrandbits(36))
    j = Jar(code, width=width)
    moods = dict.fromkeys(MOODS, 0)
    frames = 0
    while j.gen < gens:
        g = j.gen
        j.frame()
        frames += 1
        if j.gen == g:
            continue
        mood = j.mood()
        moods[mood] += 1
        if mood == "DEAD":
            moods["DEAD"] += gens - j.gen
            break
        if care:
            if policy == "top":
                j.set_light(moss_model.AIR + light // 2)
            elif j.gen % 8 == 0:
                weight = [r.bit_count() for r in j.rows]
                total = sum(weight)
                j.set_light(sum(y * w for y, w in enumerate(weight)) // total)
            live = sorted(j.cells())
            if mood == "ASLEEP":
                if policy == "top":
                    lit = [c for c in live if j.lit(c[1])] or live
                    x, y = min(lit, key=lambda c: (c[1], rnd.random()))
                else:
                    x, y = rnd.choice(live)
                j.water_at(x, y)
            elif mood == "BOILING":
                x, y = rnd.choice(live)
                j.trim_at(x, y)
    return kind, care, moods, j.spores, j.lost, frames, j.population()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--runs", type=int, default=20)
    ap.add_argument("--gens", type=int, default=1000)
    ap.add_argument("--wide", action="store_true")
    ap.add_argument("--kinds", default=",".join(KINDS))
    ap.add_argument("--dark", type=int, default=moss_model.DARK_K, help="dark kills 1 in 2**DARK a generation")
    ap.add_argument("--light", type=int, default=moss_model.LIGHT_H, help="rows of light")
    ap.add_argument("--policy", default="centre", help="centre: light follows the moss. top: light kept at the neck")
    a = ap.parse_args()
    width = 96 if a.wide else 48
    kinds = [KINDS.index(k) for k in a.kinds.split(",")]
    jobs = [(k, 1000 * k + s, width, care, a.gens, a.dark, a.light, a.policy) for k in kinds for care in (False, True) for s in range(a.runs)]
    with Pool() as p:
        results = p.map(run, jobs, chunksize=1)

    print(f"dark 1 in {2 ** a.dark}, light {a.light} rows, keeper policy {a.policy}")
    print(f"{width} wide, {a.runs} runs of {a.gens} generations each. Shares are of all generations.\n")
    print(f"{'kind':10s} {'player':7s} {'alive':>6s} {'asleep':>7s} {'content':>8s} {'boiling':>8s} "
          f"{'spores':>7s} {'lost':>5s} {'gen/s':>6s} {'cells':>6s}")
    for k in kinds:
        for care in (False, True):
            rs = [r for r in results if r[0] == k and r[1] == care]
            n = len(rs)
            tot = {m: sum(r[2][m] for r in rs) for m in MOODS}
            allg = sum(tot.values())
            alive = sum(1 for r in rs if r[2]["DEAD"] == 0)
            frames = sum(r[5] for r in rs)
            played = allg - tot["DEAD"]
            gps = 60 * played / frames if frames else 0
            print(f"{KINDS[k]:10s} {'keeper' if care else 'nobody':7s} {100 * alive // n:5d}% "
                  f"{100 * tot['ASLEEP'] // allg:6d}% {100 * tot['CONTENT'] // allg:7d}% "
                  f"{100 * tot['BOILING'] // allg:7d}% {sum(r[3] for r in rs) / n:7.1f} "
                  f"{sum(r[4] for r in rs) / n:5.1f} {gps:6.1f} {sum(r[6] for r in rs) // n:6d}")
        print()


if __name__ == "__main__":
    main()
