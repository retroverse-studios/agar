"""The arena on the cartridge against sims/arena_cart.py.

    python3 tests/test_arena.py             the checks
    python3 tests/test_arena.py --long      four times as many generations

The cartridge runs in the cycle-exact 6507, and the third bottle on the
shelf is poured: a match between two wild strains. The strains and the seed
are read from the cartridge, the rule book plays the same match, and the
sown jar and then every generation are compared, both planes, cell for cell.
"""
import os
import sys

import jarcart as jc
import arena_cart as ac
from labtest import Lab, report
from test_jar import picture

ARENA_BOTTLE = 2


def strain(b0, b1):
    return {"kind": b0 >> 7, "t": [(b0 >> 3) & 7, b0 & 7, (b1 >> 3) & 7, b1 & 7], "gen": 0}


class Cart:
    def __init__(self, start_frames=0):
        self.lab = Lab(os.path.join(jc.BUILD, "agar.bin"), os.path.join(jc.BUILD, "agar.sym"))
        self.events, self.longest = [], {}
        m, sym = self.lab.m, self.lab.sym
        step, began = m.step, []
        engine = (sym["SL_ARENGINE"], sym["SL_ARJOBS"])

        def planes():
            rows, *_, rows2 = picture(self.lab, self.z("jbank"))
            return rows, [b & ~a for a, b in zip(rows, rows2)]

        def watched():
            where = m.e3slice if m.e3bank is None else None
            if where in engine and m.pc == 0xF000:
                stage = self.z("astage")
                if stage == sym["AS_BEGIN"] and not any(k == "sown" for k, _ in self.events):
                    a, b = planes()
                    self.events.append(("sown", dict(a=a, b=b, seed=self.z("anoise"),
                                                     strains=[strain(self.z("astrA"), self.z("astrA", 1)),
                                                              strain(self.z("astrB"), self.z("astrB", 1))])))
                began.append((stage, m.clk, m.sp))
            elif where == sym["SL_ARJOBS"] and m.pc == sym["AShown"]:
                a, b = planes()
                self.events.append(("generation", dict(a=a, b=b, frame=self.lab.n, noise=self.z("anoise"))))
            step()
            if began and m.sp > began[-1][2]:
                stage, clk, _ = began.pop()
                self.longest[stage] = max(self.longest.get(stage, 0), m.clk - clk)

        m.step = watched
        lab = self.lab
        for _ in range(start_frames):        # a different frame count, so different dice
            lab.frame()
        for _ in range(600):
            if lab.z("room") == 0 and not lab.z("clearing") and lab.z("jbank") in (1, 2):
                break
            lab.frame()
        for stick, fire in [("R", False)] * ARENA_BOTTLE + [("", True)]:
            for k in range(6):
                lab.frame(stick if k < 3 else "", fire and k < 3)
        for _ in range(600):
            if lab.z("room") == sym["ROOM_ARENA"] and not lab.z("clearing") and lab.z("jbank") in (1, 2):
                break
            lab.frame()

    def z(self, name, i=0):
        return self.lab.z(name, i)


def compare(got, model):
    for name, want in (("A", model.a), ("B", model.b)):
        have = got[name.lower()]
        bad = [y for y in range(ac.ROWS) if have[y] != want[y]]
        if bad:
            return f"strain {name}, rows {bad[:6]}: {have[bad[0]]:012x} for {want[bad[0]]:012x}"
    return None


def follow(cart, gens, limit=20000):
    model, taken, seen = None, 0, {"frames": [], "counts": []}
    for f in range(limit):
        cart.lab.frame()
        while taken < len(cart.events):
            kind, got = cart.events[taken]
            taken += 1
            if kind == "sown":
                model = ac.Arena(got["strains"], got["seed"])
                seen["strains"] = got["strains"]
                wrong = compare(got, model)
                if wrong:
                    return "the sown jar: " + wrong, seen
                continue
            if model is None:
                return "a generation before the jar was sown", seen
            model.step()
            wrong = compare(got, model)
            if wrong:
                return f"generation {model.step_no}: " + wrong, seen
            if got["noise"] != model.noise:
                return f"generation {model.step_no}: the noise is {got['noise']}, the rule book's {model.noise}", seen
            seen["frames"].append(got["frame"])
            seen["counts"].append(model.counts())
            if len(seen["frames"]) >= gens or not all(model.counts()):
                return None, seen
    return f"only {len(seen['frames'])} of {gens} generations in {limit} frames", seen


def name_of(s):
    return f"{ac.KIND_NAMES[s['kind']]} " + " ".join(f"{t}{v}" for t, v in zip(ac.TRAITS, s["t"]))


def checks(scale):
    results = []

    def ok(cond, text):
        results.append((bool(cond), text))

    longest = {}
    for n, start in enumerate((0, 37, 101)):
        cart = Cart(start)
        ok(cart.z("room") == cart.lab.sym["ROOM_ARENA"], f"match {n + 1}: the third bottle on the shelf opens the arena")
        try:
            wrong, seen = follow(cart, 30 * scale)
        except Exception as e:                  # a crash or a frame that never ends
            wrong, seen = f"stopped: {e}", {"frames": [], "counts": []}
        f = seen["frames"]
        pace = f"{60 * (len(f) - 1) / (f[-1] - f[0]):.2f} a second" if len(f) > 1 else "?"
        who = " against ".join(name_of(s) for s in seen.get("strains", []))
        ok("strains" in seen and all(ac.valid(s) for s in seen["strains"]), f"match {n + 1}: two legal wild strains, {who}")
        last = seen["counts"][-1] if seen["counts"] else "?"
        ok(not wrong, f"match {n + 1}: " + (wrong if wrong else f"{len(f)} generations the same as the rule book, {pace}, cells at the end {last}"))
        for k, v in cart.longest.items():
            longest[k] = max(longest.get(k, 0), v)
        cart.lab.finish(results)
        ok(not cart.lab.m.timer_overruns, f"match {n + 1}: no work ran past the end of its time {cart.lab.m.timer_overruns[:3]}")

    sym = cart.lab.sym
    names = {sym["AS_BEGIN"]: ("begin", "ABEGIN_TICKS"), sym["AS_SET1"]: ("set", "ASET_TICKS"),
             sym["AS_ROW"]: ("row", "AROW_TICKS"), sym["AS_SET2"]: ("set2", "ASET_TICKS"),
             sym["AS_ROW2"]: ("row2", "AROW_TICKS"), sym["AS_OUT"]: ("out", "AOUT_TICKS"),
             sym["AS_WAIT"]: ("wait", "AENGINE_TICKS"), sym["AS_SEED"]: ("sow", "ASOW_TICKS")}
    jobs = []
    for k, v in sorted(longest.items()):
        if k not in names:
            continue
        name, ticks = names[k]
        limit = (sym[ticks] - 2) * 64
        jobs.append((v <= limit, f"{name} {v}/{limit}"))
    ok(all(g for g, _ in jobs) and len(jobs) == 8, "the longest jobs, in cycles, and their limits: " + ", ".join(t for _, t in jobs))
    return results


if __name__ == "__main__":
    report(checks(4 if "--long" in sys.argv else 1))
