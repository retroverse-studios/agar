"""Moss and mites on the cartridge against sims/mites_model.py.

    python3 tests/test_mites.py             the checks
    python3 tests/test_mites.py --long      five times as many generations

The cartridge runs in the cycle-exact 6507, and the second bottle on the
shelf is poured: a jar of moss and mites. The sown jar is compared with the
model's. Then after every drop, cut and lid, and after every generation, both
planes of the jar on the screen are compared with the model's moss and mites,
and so are the percentages the status line shows.
"""
import os
import random
import sys

import jarcart as jc
import mites_model as mt
import moss_model as mm
from labtest import Lab, report
from test_jar import picture, ready

WATER, TRIM, LIGHT, WARM, LID = range(5)


def bcd(v):
    return (v >> 4) * 10 + (v & 15)


class Cart:
    def __init__(self):
        self.lab = Lab(os.path.join(jc.BUILD, "agar.bin"), os.path.join(jc.BUILD, "agar.sym"))
        self.events, self.longest = [], {}
        m, sym = self.lab.m, self.lab.sym
        step, began, seeded = m.step, [], []

        def planes():
            rows, *_, rows2 = picture(self.lab, self.z("jbank"))
            return rows, [b & ~a for a, b in zip(rows, rows2)], rows2

        def watched():
            where = m.e3slice if m.e3bank is None else None
            if where == sym["SL_MITES"]:
                if m.pc == sym["MitesUnit"]:
                    stage = self.z("estage")
                    if stage == sym["M_BEGIN"] and not seeded:
                        seeded.append(1)
                        moss, mites, rows2 = planes()
                        self.events.append(("seed", dict(moss=moss, mites=mites, rows2=rows2)))
                    began.append((("mites", stage), m.clk, m.sp))
                elif m.pc == sym["MShown"]:
                    moss, mites, rows2 = planes()
                    self.events.append(("generation", dict(
                        moss=moss, mites=mites, rows2=rows2, pct=(bcd(self.z("espores")), bcd(self.z("eflags"))),
                        light=self.z("elight"), lid=self.z("elid"), noise=self.z("enoise"), frame=self.lab.n)))
            elif where == sym["SL_CARE"]:
                if m.pc == sym["CareUnit"]:
                    began.append((("care", self.z("cjob")), m.clk, m.sp))
                elif m.pc == sym["CEnd"]:
                    job = self.z("cjob")
                    at = ((self.z("ec"), self.z("ec", 1)) if job == sym["JOB_WATER"] else (self.z("curx"), self.z("cury")))
                    moss, mites, rows2 = planes()
                    self.events.append(("care", dict(job=("", "water", "trim", "lid")[job], at=at, lid=self.z("elid"),
                                                     moss=moss, mites=mites, rows2=rows2, water_noise=self.z("cwn"))))
            step()
            if began and m.sp > began[-1][2]:
                what, clk, _ = began.pop()
                self.longest[what] = max(self.longest.get(what, 0), m.clk - clk)

        m.step = watched
        ready(self.lab, culture=1)          # moss and mites, the second bottle
        for n in range(200):
            if self.z("estage") != sym["M_SEED"]:
                break
            self.frame("", False)

    def z(self, name, i=0):
        return self.lab.z(name, i)

    def poke(self, name, v):
        self.lab.m.ram[self.lab.sym[name] & 0x7F] = v

    def frame(self, stick, fire):
        lines = self.lab.run.frame(stick=stick, fire=fire)
        if lines != 262:
            self.lab.bad_frames.append((self.lab.n, lines))
        self.lab.n += 1


def compare(got, model, keys):
    want = dict(moss=model.rows[:mm.BASE], mites=model.mites[:mm.BASE])
    want["rows2"] = [a | b for a, b in zip(want["moss"], want["mites"])]
    for k in keys:
        if k in ("moss", "mites", "rows2"):
            bad = [y for y in range(mm.BASE) if got[k][y] != want[k][y]]
            if bad:
                return f"{k} rows {bad[:6]}: {got[k][bad[0]]:012x} for {want[k][bad[0]]:012x}"
    return None


def follow(cart, model, gens, play, seed, limit=120000):
    rnd = random.Random(seed)
    done, taken, hold, until = 0, 0, ("", False), 0
    seen = {"frames": [], "water": 0, "trim": 0, "lid": 0, "moss": 0, "mites": 0, "lights": set(), "least": [9999, 9999]}
    for f in range(limit):
        if f >= until:
            hold = play(rnd, cart)
            until = f + rnd.randrange(1, 90)
        cart.frame(*hold)
        while taken < len(cart.events):
            kind, got = cart.events[taken]
            taken += 1
            if kind == "seed":
                wrong = compare(got, model, ("moss", "mites", "rows2"))
                if wrong:
                    return "the sown jar: " + wrong, seen
                continue
            if kind == "care":
                if got["job"] == "water":
                    model.drops = 1
                    model.water_at(*got["at"])
                elif got["job"] == "trim":
                    model.trim_at(*got["at"])
                else:
                    model.set_lid(not got["lid"])
                seen[got["job"]] += 1
                wrong = compare(got, model, ("moss", "mites", "rows2"))
                if not wrong and got["water_noise"] != model.water_noise:
                    wrong = f"water noise {got['water_noise']} for {model.water_noise}"
                if wrong:
                    return f"after {got['job']} {seen[got['job']]} at {got['at']}: {wrong}", seen
                continue
            if bool(got["lid"]) == model.lid_open:
                return f"generation {done + 1}: lived with the lid {got['lid']}, which no care set", seen
            model.light = got["light"]
            model.step()
            wrong = compare(got, model, ("moss", "mites", "rows2"))
            if not wrong and got["pct"] != model.percents():
                wrong = f"percentages {got['pct']} for {model.percents()} (counts {model.counts()})"
            if not wrong and got["noise"] != model.noise:
                wrong = f"noise {got['noise']} for {model.noise}"
            if wrong:
                return f"generation {done + 1}: {wrong}", seen
            c = model.counts()
            seen["moss"], seen["mites"] = max(seen["moss"], c[0]), max(seen["mites"], c[1])
            seen["least"] = [min(seen["least"][0], c[0]), min(seen["least"][1], c[1])]
            seen["lights"].add(model.light)
            seen["frames"].append(got["frame"])
            done += 1
            if done >= gens:
                return None, seen
    return f"only {done} of {gens} generations in {limit} frames", seen


def still(rnd, cart):
    return "", False


def gardener(tools, often=0.6):
    def play(rnd, cart):
        if cart.z("cjob"):
            return "", False
        cart.poke("tool", rnd.choice(tools))
        cart.poke("curx", rnd.randrange(48))
        cart.poke("cury", rnd.randrange(4, 62))
        return rnd.choice(("", "", "", "L", "R", "U", "D")), rnd.random() < often
    return play


def checks(scale):
    results = []

    def ok(cond, text):
        results.append((bool(cond), text))

    longest = {}

    def case(name, gens, play, seed, want=lambda s: True, warm=None, lapse=False):
        cart = Cart()
        ok(cart.z("culture") == 1, f"{name}: the second bottle on the shelf gives moss and mites")
        if lapse:
            cart.poke("lab", 0x80)
        model = mt.MitesJar()
        model.light = cart.z("light")
        if warm is not None:
            cart.poke("warm", warm)
        try:
            wrong, seen = follow(cart, model, gens * scale, play, seed)
        except Exception as e:                  # a crash or a frame that never ends
            wrong, seen = f"stopped: {e}", {"frames": [], "water": 0, "trim": 0, "lid": 0, "moss": 0, "mites": 0,
                                           "lights": set(), "least": [0, 0]}
        f = seen["frames"]
        pace = f"{60 * (len(f) - 1) / (f[-1] - f[0]):.1f} a second" if len(f) > 1 else "?"
        care = ", ".join(f"{seen[k]} {n}" for k, n in (("water", "drops"), ("trim", "cuts"), ("lid", "lids")) if seen[k])
        ok(not wrong and want(seen), f"{name}: " + (wrong if wrong else
           f"{len(f)} generations the same, {pace}, moss {seen['least'][0]} to {seen['moss']}, mites {seen['least'][1]} to {seen['mites']}"
           + (f", {care}" if care else "")))
        for k, v in cart.longest.items():
            longest[k] = max(longest.get(k, 0), v)
        cart.lab.finish(results)
        ok(not cart.lab.m.timer_overruns, f"{name}: no work ran past the end of its time {cart.lab.m.timer_overruns[:3]}")

    case("left alone", 120, still, 1)
    case("watered", 80, gardener([WATER]), 2, lambda s: s["water"] > 10)
    case("trimmed", 80, gardener([TRIM]), 3, lambda s: s["trim"] > 50)
    case("the light moved and the lid worked", 80, gardener([LIGHT, LID, LIGHT]), 4, lambda s: s["lid"] > 2 and len(s["lights"]) > 3)
    case("every tool", 120, gardener([WATER, TRIM, LIGHT, LID, WATER]), 5,
         lambda s: min(s["water"], s["trim"], s["lid"]) > 0)
    case("at warmth 1", 15, still, 6, warm=0)
    case("in time lapse", 150, still, 7, lapse=True,
         want=lambda s: 60 * (len(s["frames"]) - 1) / (s["frames"][-1] - s["frames"][0]) > 2.8)

    stages = {0: "begin", 1: "row", 2: "wait", 3: "sow", 4: "row2", 5: "out"}
    jobs = []
    sym = Lab(os.path.join(jc.BUILD, "agar.bin"), os.path.join(jc.BUILD, "agar.sym")).sym
    for (who, k), v in sorted(longest.items()):
        name = stages[k] if who == "mites" else ("", "water", "trim", "lid")[k]
        ticks = ({"row": sym["MROW1_TICKS"], "row2": sym["MROW2_TICKS"], "out": sym["MOUT_TICKS"], "begin": sym["MBEGIN_TICKS"], "sow": sym["MBEGIN_TICKS"]}.get(name, sym["ENGINE_TICKS"])
                 if who == "mites" else sym["CARE_TICKS"])
        limit = (ticks - 2) * 64
        jobs.append((v <= limit, f"{name} {v}/{limit}"))
    ok(all(g for g, _ in jobs) and len(jobs) == 9, "the longest jobs, in cycles, and their limits: " + ", ".join(t for _, t in jobs))
    return results


if __name__ == "__main__":
    report(checks(5 if "--long" in sys.argv else 1))
