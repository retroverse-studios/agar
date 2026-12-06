"""The arena on the cartridge against sims/arena_cart.py.

    python3 tests/test_arena.py             the checks
    python3 tests/test_arena.py --long      four times as many generations

The cartridge runs in the cycle-exact 6507, and the third bottle on the
shelf is poured, with a match asked for as the lab asks: two wild strains. The strains and the seed
are read from the cartridge, the rule book plays the same match, and the
sown jar and then every generation are compared, both planes, cell for cell.
Three matches are watched; in a fourth the stick and fire move A's lamp,
and in a fifth a bot uses each tool. A sixth is in time lapse, for 100
generations, and is followed to its end.
"""
import os
import sys

import jarcart as jc
import arena_cart as ac
from labtest import Lab, report
from test_jar import picture, read_line, PLANE2

ARENA_BOTTLE = 2
TOOL_NAMES = {1: "feed", 2: "cut", 3: "shake"}


def packed(c):
    """A player's charges as the cartridge keeps them in a byte."""
    return c["feed"] | c["cut"] << 3 | c["shake"] << 5


def strain(b0, b1):
    return {"kind": b0 >> 7, "t": [(b0 >> 3) & 7, b0 & 7, (b1 >> 3) & 7, b1 & 7], "gen": 0}


def ask_match(lab, a=(0, 0), b=(0, 0)):
    """A match asked for, as the lab's GO will ask: room 3 to start one, with
    these strains, two bytes each as the arena keeps them; 0 0 a wild one."""
    sym = lab.sym
    lab.m.ram[sym["aroom"] & 0x7F] = sym["SL_ARENA"]
    ram = lab.m.e3ram[sym["RAM_LAB"]]
    for c, v in enumerate(a + b):
        ram[c * 64 + sym["LAB_FIGHT"]] = v


class Cart:
    def __init__(self, start_frames=0, length=0, lapse=False, wipe_b_at=None):
        self.lab = Lab(os.path.join(jc.BUILD, "agar.bin"), os.path.join(jc.BUILD, "agar.sym"))
        self.events, self.longest = [], {}
        m, sym = self.lab.m, self.lab.sym
        step, began = m.step, []
        engine = (sym["SL_ARENGINE"], sym["SL_ARJOBS"], sym["SL_ARTOOLS"])
        row = [None]                            # when ARow began, until its first byte is done

        def planes():
            rows, *_, rows2 = picture(self.lab, self.z("jbank"))
            return rows, [b & ~a for a, b in zip(rows, rows2)]

        def watched():
            where = m.e3slice if m.e3bank is None else None
            if where in engine and m.pc == 0xF000:
                stage = self.z("astage")
                if stage in (sym["AS_BEGIN"], sym["AS_TOOL"]) and not any(k == "sown" for k, _ in self.events):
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
                shown = sum(k == "generation" for k, _ in self.events)
                if wipe_b_at is not None and shown == wipe_b_at:   # B gone from the jar on the screen
                    ram = m.e3ram[self.z("jbank")]
                    for i in range(6 * 64):
                        ram[PLANE2 + i] = ram[i]
                a, b = planes()
                self.events.append(("generation", dict(a=a, b=b, frame=self.lab.n, noise=self.z("anoise"),
                                                       charges=[self.z("acharge"), self.z("acharge", 1)])))
            elif where == sym["SL_ARTOOLS"] and m.pc == sym["AUsed"]:
                a, b = planes()
                tool = self.z("atool")
                s = 1 if tool & 0x40 else 0
                self.events.append(("used", dict(a=a, b=b, s=s, tool=TOOL_NAMES[(tool >> (2 if s else 4)) & 3],
                                                 x=self.z("hA"), y=self.z("hA", 1))))
            elif where == sym["SL_ARTOOLS"] and m.pc == sym["AAiDone"]:
                tool = self.z("atool")
                chose = TOOL_NAMES[(tool >> 2) & 3] if tool & 0x40 else None
                self.events.append(("console", dict(lamp=self.z("lampb"), tool=chose,
                                                    x=self.z("hA"), y=self.z("hA", 1))))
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
        ask_match(lab)
        lab.press(fire=True)
        for _ in range(600):
            if lab.z("room") in (sym["ROOM_ARENA"], sym["ROOM_LAPSE"]) and not lab.z("clearing") \
                    and lab.z("jbank") in (1, 2):
                break
            lab.frame()

    def z(self, name, i=0):
        return self.lab.z(name, i)


class Bot:
    """Plays the stick and fire from a plan: ("tool", k) takes tool k from the
    strip, ("at", x, y) brings the cursor there, ("fire",) presses fire,
    ("lit",) notes whether the cursor shows at its cell, ("used",) waits for
    the use. A push every other frame, so each is a new one."""

    def __init__(self, lab, plan):
        self.lab, self.plan, self.i, self.lit = lab, plan, 0, []

    def play(self, f):
        lab = self.lab
        if self.i >= len(self.plan) or f % 2:
            return "", False
        step = self.plan[self.i]
        tool = lab.z("atool")
        hand, strip, waiting = tool & 3, tool & 0x80, tool & 0x30
        kind = step[0]
        if kind == "tool":
            if hand == step[1]:
                if strip:
                    return "U", False
                self.i += 1
                return "", False
            return ("R" if strip else "D"), False
        if kind == "at":
            x, y = lab.z("curx"), lab.z("cury")
            if (x, y) == step[1:]:
                self.i += 1
                return "", False
            return (("R" if x < step[1] else "L" if x > step[1] else "")
                    + ("D" if y < step[2] else "U" if y > step[2] else "")), False
        if kind == "fire":
            self.i += 1
            return "", True
        if kind == "lit":
            if waiting:
                ent = picture(lab, lab.z("jbank"))[3]
                self.lit.append([y for y, v in enumerate(ent) if v] == [lab.z("cury")])
            if len(self.lit) >= 4 or not waiting:
                self.i += 1
            return "", False
        if not waiting:                         # "used"
            self.i += 1
        return "", False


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
            if kind == "used":
                if got["s"] == 0:               # the player's: the rule book does it now
                    done = model.use(0, got["tool"], got["x"], got["y"])
                    seen.setdefault("used", []).append((got["tool"], got["x"], got["y"]))
                else:                           # the console's: done in its play, below
                    done = True
                    seen.setdefault("console", []).append((model.step_no, got["tool"], got["x"], got["y"]))
                wrong = compare(got, model) if done else "the rule book has no charge for it"
                if wrong:
                    who = "the console's " if got["s"] else ""
                    return f"{who}{got['tool']} at {got['x']},{got['y']} after generation {model.step_no}: " + wrong, seen
                continue
            if kind == "console":
                before = len(model.log)
                model.console_play(1, length)
                want = model.log[before:]
                want = (want[0][2], want[0][3], want[0][4]) if want else None
                have = (got["tool"], got["x"], got["y"]) if got["tool"] else None
                if have and have[0] == "shake":
                    have = ("shake", 0, 0)
                if model.lamps[1] != got["lamp"] or have != want:
                    return (f"the console's play after generation {model.step_no}: lamp {got['lamp']} and {have}, "
                            f"the rule book's lamp {model.lamps[1]} and {want}"), seen
                continue
            if kind == "begin":
                if model.lamps is None:
                    return "no lamps in the match", seen
                if got["lamps"][1] != model.lamps[1]:
                    return f"B's lamp {got['lamps'][1]} as generation {model.step_no + 1} begins, the rule book's {model.lamps[1]}", seen
                model.lamps[0] = got["lamps"][0]
                if not seen["lamps"] or seen["lamps"][-1][0] != got["lamps"][0]:
                    seen["lamps"].append(got["lamps"])
                continue
            model.step()
            wrong = compare(got, model)
            if wrong:
                return f"generation {model.step_no}: " + wrong, seen
            if got["noise"] != model.noise:
                return f"generation {model.step_no}: the noise is {got['noise']}, the rule book's {model.noise}", seen
            if model.charges and got["charges"] != [packed(c) for c in model.charges]:
                return (f"generation {model.step_no}: the charges are {[hex(c) for c in got['charges']]}, "
                        f"the rule book's {model.charges}"), seen
            seen["frames"].append(got["frame"])
            seen["counts"].append(model.counts())
            over, winner, why = ac.verdict(model, length or 10 ** 9)
            if over:
                seen["over"] = (model.step_no, why)
                seen["verdict"] = (winner, why, model.counts())
                return None, seen
            if gens and len(seen["frames"]) >= gens:
                return None, seen
    return f"only {len(seen['frames'])} generations in {limit} frames", seen


def pace(seen):
    f = seen["frames"]
    return f"{60 * (len(f) - 1) / (f[-1] - f[0]):.2f} a second" if len(f) > 1 else "?"


def end_words(verdict):
    """The two lines after the end, from the rule book's verdict."""
    winner, why, (a, b) = verdict
    first = {(0, "last one standing"): "YOU WIN: THE LAST LEFT", (0, "most cells at the end"): "YOU WIN: MOST CELLS",
             (1, "last one standing"): "CONSOLE WINS: LAST LEFT", (1, "most cells at the end"): "CONSOLE WINS: MOST CELLS",
             (-1, "nothing left alive"): "A DRAW: NOTHING LEFT", (-1, "a tie"): "A DRAW: THE SAME CELLS"}[winner, why]
    return first.ljust(24), f"YOU {a:04d}    CONSOLE {b:04d}"


def strains_line(strains):
    """The first line while a match is on: CELL 3243  VS  MITE 4233."""
    one = [f"{ac.KIND_NAMES[s['kind']]} " + "".join(str(t) for t in s["t"]) for s in strains]
    return f"{one[0]}  VS  {one[1]}"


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
    cart = Cart(89)
    lab, sym = cart.lab, cart.lab.sym
    lab.frames(10)
    first = read_line(lab, 72)
    top = read_line(lab, 64)
    mine = [strain(lab.z("astrA"), lab.z("astrA", 1)), strain(lab.z("astrB"), lab.z("astrB", 1))]
    ok(top == strains_line(mine), f"{name}: the first line names the two strains: {top!r}")
    plan = [("tool", 1), ("at", 24, 22), ("fire",), ("lit",), ("used",),
            ("tool", 2), ("at", 30, 45), ("fire",), ("used",),
            ("tool", 3), ("fire",), ("used",),
            ("tool", 3), ("fire",), ("used",),          # none left: nothing happens
            ("tool", 1), ("at", 20, 25), ("fire",), ("used",)]
    bot = Bot(lab, plan)
    try:
        wrong, seen = follow(cart, 40 * scale, play=bot.play)
    except Exception as e:
        wrong, seen = f"stopped: {e}", {"frames": [], "counts": [], "lamps": []}
    ok(first == " LAMP   FEED3 CUT 2 SHAKE" or first == "*LAMP  FEED3 CUT 2 SHAKE",
       f"{name}: the strip of tools on the second line, LAMP in hand: {first!r}")
    used = seen.get("used", [])
    ok(not wrong and bot.i == len(plan) and [u[0] for u in used] == ["feed", "cut", "shake", "feed"],
       f"{name}: " + (wrong if wrong else f"FEED, CUT, SHAKE and FEED again, the same as the rule book: {used}, "
                                          f"and a second SHAKE does nothing; {len(seen['frames'])} generations"))
    ok(bot.lit and all(bot.lit), f"{name}: while a use waits, the cursor stays lit at its cell: {bot.lit[:4]}")
    lab.frames(20)
    line = read_line(lab, 72)
    ok(line == " LAMP *FEED1 CUT 1 -----", f"{name}: the strip, FEED in hand and the charges left: {line!r}")
    keep(cart)

    name = "match 7"
    cart = Cart(29, wipe_b_at=6)
    lab, sym = cart.lab, cart.lab.sym
    for _ in range(1500):
        lab.frame()
        if lab.z("astage") == sym["AS_STOP"] and not lab.z("adirty"):
            break
    lab.frames(4)
    rows = picture(lab, lab.z("jbank"))[0]
    a = sum(v.bit_count() for v in rows)
    lines = (read_line(lab, 64), read_line(lab, 72))
    ok(lines == ("YOU WIN: THE LAST LEFT  ", f"YOU {a:04d}    CONSOLE 0000"),
       f"{name}: B wiped out, as the generation after it is shown: {lines}")
    keep(cart)

    name = "match 6"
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
    lab.frames(40)
    gens = int(f"{lab.z('egenh'):02x}{lab.z('egen'):02x}")
    lines = (read_line(lab, 64), read_line(lab, 72))
    stop = (lab.z("astage") == sym["AS_STOP"] and lab.z("lab") & sym["LAB_DONE"]
            and lab.z("room") == sym["ROOM_ARENA"])
    want = end_words(seen["verdict"]) if seen.get("verdict") else None
    ok(stop and seen["over"] and gens == seen["over"][0] and lines == want,
       f"{name}: at the end it stops, on the screen again, with who won and the cells, as the rule book: {lines}")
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
             sym["AS_SEED"]: ("sow", "ASOW_TICKS"), sym["AS_TOOL"]: ("a tool begun", "ATOOL_TICKS"),
             sym["AS_CUT"]: ("a row cut", "ACUT_TICKS"), sym["AS_FEED2"]: ("the rest of a fed row", "AFEED2_TICKS"),
             sym["AS_AI"]: ("the console's play", "AAI_TICKS"),
             sym["AS_BACK"]: ("fed rows back", "ABACK_TICKS"),
             sym["AS_SHAKE"]: ("a row shaken", "ASHAKE_TICKS")}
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
