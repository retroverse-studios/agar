"""The arena on the cartridge against sims/arena_cart.py.

    python3 tests/test_arena.py             the checks
    python3 tests/test_arena.py --long      four times as many generations

The cartridge runs in the cycle-exact 6507, and the third bottle on the
shelf is poured: a match between two wild strains. The strains and the seed
are read from the cartridge, the rule book plays the same match, and the
sown jar and then every generation are compared, both planes, cell for cell.
Three matches are watched; in a fourth the stick and fire move A's lamp. A
fifth is in time lapse, for 100 generations, and is followed to its end.
"""
import os
import sys

import jarcart as jc
import arena_cart as ac
from labtest import Lab, report
from test_jar import picture, read_line

ARENA_BOTTLE = 2


def strain(b0, b1):
    return {"kind": b0 >> 7, "t": [(b0 >> 3) & 7, b0 & 7, (b1 >> 3) & 7, b1 & 7], "gen": 0}


class Cart:
    def __init__(self, start_frames=0, length=0, lapse=False):
        self.lab = Lab(os.path.join(jc.BUILD, "agar.bin"), os.path.join(jc.BUILD, "agar.sym"))
        self.events, self.longest = [], {}
        m, sym = self.lab.m, self.lab.sym
        step, began = m.step, []
        engine = (sym["SL_ARENGINE"], sym["SL_ARJOBS"])
        row = [None]                            # when ARow began, until its first byte is done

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
                                                     lamps=bool(self.z("astrA", 1) & 0x40),
                                                     strains=[strain(self.z("astrA"), self.z("astrA", 1)),
                                                              strain(self.z("astrB"), self.z("astrB", 1))])))
                if stage == sym["AS_BEGIN"]:        # the lamps this generation will have
                    self.events.append(("begin", dict(lamps=[self.z("light"), self.z("lampb")])))
                began.append((stage, m.clk, m.sp))
                if where == sym["SL_ARENGINE"]:
                    row[0] = m.clk
            elif where == sym["SL_ARENGINE"] and m.pc == sym["AByte"]:
                began.append(("byte", m.clk, m.sp))
            elif where == sym["SL_ARJOBS"] and m.pc == sym["AShown"]:
                a, b = planes()
                self.events.append(("generation", dict(a=a, b=b, frame=self.lab.n, noise=self.z("anoise"))))
            step()
            if began and m.sp > began[-1][2]:
                stage, clk, _ = began.pop()
                self.longest[stage] = max(self.longest.get(stage, 0), m.clk - clk)
                if stage == "byte" and row[0] is not None:
                    self.longest["row"] = max(self.longest.get("row", 0), m.clk - row[0])
                    row[0] = None

        m.step = watched
        lab = self.lab
        for _ in range(start_frames):        # a different frame count, so different dice
            lab.frame()
        for _ in range(600):
            if lab.z("room") == 0 and not lab.z("clearing") and lab.z("jbank") in (1, 2):
                break
            lab.frame()
        if length or lapse:                     # the settings, on the line below the bottles
            lab.press("D")
            for _ in range(length):
                lab.press(fire=True)
            if lapse:
                lab.press("R")
                lab.press(fire=True)
            lab.press("U")
        for _ in range(ARENA_BOTTLE):
            lab.press("R")
        lab.press(fire=True)
        for _ in range(600):
            if lab.z("room") in (sym["ROOM_ARENA"], sym["ROOM_LAPSE"]) and not lab.z("clearing") \
                    and lab.z("jbank") in (1, 2):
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


def follow(cart, gens=None, length=0, limit=20000, play=None):
    """The cartridge's match against the rule book's: gens generations, or to
    the end of a match of this length (0: to the last). play(frame) gives the
    stick and fire for each frame. A's lamp is wherever the cartridge has it
    when a generation begins, as the rule book has the lamps moved between
    generations."""
    model, taken, seen = None, 0, {"frames": [], "counts": [], "over": None, "lamps": []}
    for f in range(limit):
        cart.lab.frame(*(play(f) if play else ("", False)))
        while taken < len(cart.events):
            kind, got = cart.events[taken]
            taken += 1
            if kind == "sown":
                model = ac.Arena(got["strains"], got["seed"], tools=got["lamps"])
                seen["strains"] = got["strains"]
                wrong = compare(got, model)
                if wrong:
                    return "the sown jar: " + wrong, seen
                continue
            if model is None:
                return "a generation before the jar was sown", seen
            if kind == "begin":
                if model.lamps is None:
                    return "no lamps in the match", seen
                model.lamps = list(got["lamps"])
                if not seen["lamps"] or seen["lamps"][-1] != got["lamps"]:
                    seen["lamps"].append(got["lamps"])
                continue
            model.step()
            wrong = compare(got, model)
            if wrong:
                return f"generation {model.step_no}: " + wrong, seen
            if got["noise"] != model.noise:
                return f"generation {model.step_no}: the noise is {got['noise']}, the rule book's {model.noise}", seen
            seen["frames"].append(got["frame"])
            seen["counts"].append(model.counts())
            over, winner, why = ac.verdict(model, length or 10 ** 9)
            if over:
                seen["over"] = (model.step_no, why)
                return None, seen
            if gens and len(seen["frames"]) >= gens:
                return None, seen
    return f"only {len(seen['frames'])} generations in {limit} frames", seen


def pace(seen):
    f = seen["frames"]
    return f"{60 * (len(f) - 1) / (f[-1] - f[0]):.2f} a second" if len(f) > 1 else "?"


def name_of(s):
    return f"{ac.KIND_NAMES[s['kind']]} " + " ".join(f"{t}{v}" for t, v in zip(ac.TRAITS, s["t"]))


def checks(scale):
    results = []

    def ok(cond, text):
        results.append((bool(cond), text))

    longest = {}

    def keep(cart):
        for k, v in cart.longest.items():
            longest[k] = max(longest.get(k, 0), v)
        cart.lab.finish(results)
        ok(not cart.lab.m.timer_overruns, f"{name}: no work ran past the end of its time {cart.lab.m.timer_overruns[:3]}")

    for n, start in enumerate((0, 37, 101)):
        name = f"match {n + 1}"
        cart = Cart(start)
        ok(cart.z("room") == cart.lab.sym["ROOM_ARENA"], f"{name}: the third bottle on the shelf opens the arena")
        try:
            wrong, seen = follow(cart, 30 * scale)
        except Exception as e:                  # a crash or a frame that never ends
            wrong, seen = f"stopped: {e}", {"frames": [], "counts": []}
        who = " against ".join(name_of(s) for s in seen.get("strains", []))
        ok("strains" in seen and all(ac.valid(s) for s in seen["strains"]), f"{name}: two legal wild strains, {who}")
        last = seen["counts"][-1] if seen["counts"] else "?"
        ok(not wrong, f"{name}: " + (wrong if wrong else
                                     f"{len(seen['frames'])} generations the same as the rule book, watching, "
                                     f"{pace(seen)}, cells at the end {last}"))
        keep(cart)

    name = "match 4"
    cart = Cart(71)
    lab, sym = cart.lab, cart.lab.sym
    start = (lab.z("curx"), lab.z("cury"), lab.z("light"), lab.z("lampb"))
    ok(start == (sym["A_START_X"], sym["A_START_Y"], 0, ac.ROWS - ac.LAMP_H),
       f"{name}: the cursor starts over A's lamp, at the top, and B's lamp at the bottom: {start}")
    tried = {}

    def play(f):
        if f == 60 or f == 210:
            tried[f] = (lab.z("curx"), lab.z("cury"))
        if f < 60:
            return "D", False                   # held: once, then a row every few frames
        if f < 70:
            return "", True                     # fire: the lamp to the cursor
        if 160 <= f < 200:
            return "UR", False
        if 200 <= f < 210:
            return "", f >= 204
        return "", False
    try:
        wrong, seen = follow(cart, 30 * scale, play=play)
    except Exception as e:
        wrong, seen = f"stopped: {e}", {"frames": [], "counts": [], "lamps": []}
    want = [max(0, min(ac.ROWS - ac.LAMP_H, y - ac.LAMP_H // 2)) for _, y in tried.values()]
    moved = [l[0] for l in seen["lamps"]]
    ok(len(tried) == 2 and tried[60][1] == sym["A_START_Y"] + 17 and tried[210][1] == tried[60][1] - 11
       and tried[210][0] == sym["A_START_X"] + 11 and moved == [0] + want,
       f"{name}: the stick moves the cursor, a push then a repeat, and fire held brings A's lamp to it: "
       f"cursor {list(tried.values())}, lamps {seen['lamps']}")
    ok(not wrong, f"{name}: " + (wrong if wrong else
                                 f"{len(seen['frames'])} generations the same as the rule book, with A's lamp moved twice"))
    lab.frames(30)
    lamp, cy = lab.z("lshown"), lab.z("cury")
    col = [sym["A_DARK_COL"], sym["A_LAMP_COL"], sym["B_LAMP_COL"], sym["AB_LAMP_COL"]]
    bk = [sym["SKY_COL"] if y < sym["LIGHT_MIN"] else
          col[(lamp <= y < lamp + ac.LAMP_H) + 2 * (lab.z("lampb") <= y < lab.z("lampb") + ac.LAMP_H)]
          for y in range(ac.ROWS + 1)]
    same = [picture(lab, bank)[1] == bk for bank in (1, 2)]
    ok(lamp == lab.z("light") and all(same), f"{name}: the picture's lamps have slid to it, in both banks, row {lamp}")
    blink = []
    for _ in range(32):
        lab.frame()
        ent = picture(lab, lab.z("jbank"))[3]
        blink.append(tuple(y for y, v in enumerate(ent) if v))
    ok(set(blink) == {(), (cy,)} and blink.count(()) in (15, 16, 17),
       f"{name}: the cursor shows at its cell eight frames in sixteen: {sorted(set(blink))}, hidden {blink.count(())} of 32")
    keep(cart)

    name = "match 5"
    cart = Cart(53, length=1, lapse=True)
    lab, sym = cart.lab, cart.lab.sym
    for _ in range(4):
        lab.frame()
    first = read_line(lab, 72)
    looks = []
    for k in range(12):
        lab.frame(fire=4 <= k < 8)
        looks.append(lab.z("room"))
    ok(first == "LAPSING 0000 GENS       " and looks[2:4] == [2, 2] and looks[5:8] == [3] * 3 and looks[-2:] == [2, 2],
       f"{name}, 100 generations in time lapse: it begins with the count, {first!r}, "
       f"and fire held looks at the jar: rooms {looks}")
    try:
        wrong, seen = follow(cart, length=100)
    except Exception as e:
        wrong, seen = f"stopped: {e}", {"frames": [], "counts": [], "over": None}
    who = " against ".join(name_of(s) for s in seen.get("strains", []))
    ok(not wrong and seen["over"], f"{name}: " + (wrong if wrong else
                                                  f"{who}, the same as the rule book to its end, {seen['over']}, "
                                                  f"{pace(seen)} in time lapse"))
    lab.frames(30)
    gens = int(f"{lab.z('egenh'):02x}{lab.z('egen'):02x}")
    line = read_line(lab, 72)
    stop = (lab.z("astage") == sym["AS_STOP"] and lab.z("lab") & sym["LAB_DONE"]
            and lab.z("room") == sym["ROOM_ARENA"])
    ok(stop and seen["over"] and gens == seen["over"][0] and line == f"DONE AT {gens:04d} GENS       ",
       f"{name}: at the end it stops, on the screen again: {line!r}")
    lab.press(reset=True)
    again = None
    for n in range(300):
        lab.frame()
        if lab.z("room") == sym["ROOM_LAPSE"] and read_line(lab, 72) == "LAPSING 0000 GENS       ":
            again = n
            break
    ok(again is not None and lab.z("lab") == 0x81 and lab.z("astage") != sym["AS_STOP"],
       f"{name}: RESET, a new match with the same settings, in time lapse again {again} frames on")
    keep(cart)

    names = {sym["AS_BEGIN"]: ("begin", "ABEGIN_TICKS"), sym["AS_SET"]: ("set", "ASET_TICKS"),
             "row": ("row's first byte", "AROW_TICKS"), "byte": ("each byte", "ABYTE_TICKS"),
             sym["AS_OUT"]: ("out", "AOUT_TICKS"), sym["AS_WAIT"]: ("wait", "AENGINE_TICKS"),
             sym["AS_SEED"]: ("sow", "ASOW_TICKS")}
    jobs = []
    for k, (name, ticks) in names.items():
        if k not in longest:
            continue
        limit = (sym[ticks] - 2) * 64
        jobs.append((longest[k] <= limit, f"{name} {longest[k]}/{limit}"))
    ok(all(g for g, _ in jobs) and len(jobs) == len(names),
       "the longest jobs, in cycles, and their limits: " + ", ".join(t for _, t in jobs))
    return results


if __name__ == "__main__":
    report(checks(4 if "--long" in sys.argv else 1))
