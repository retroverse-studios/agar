"""The lab on the cartridge against sims/lab_cart.py.

    python3 tests/test_lab.py

The cartridge runs in the cycle-exact 6507, and the third bottle on the
shelf is poured with no match asked for: the lab. Its picture is held to a
model of the tubes made here, both planes, cell for cell, and its words to
the rule book's names and codes. Each wild sample is held to the rule
book's wild(), and each cross to its cross(), child for child, from the
dice as the cartridge has them when it acts. Children are kept from the
bench. Then the lab is left and opened again, to see the shelf kept in
bank 3, and a full shelf written into bank 3 by the test is opened, for
the codes of strains bred many times, and crossed a dozen times.
"""
import os
import sys

import jarcart as jc
import arena_cart as ac
import lab_cart as lc
from labtest import Lab, report
from test_jar import picture, read_line

ARENA_BOTTLE = 2
ROWS = 62


def slot_strain(b0, b1, gen):
    """A slot's three bytes as the rule book's strain; None if empty."""
    if not b0:
        return None
    return {"kind": b0 >> 7, "t": [(b0 >> 3) & 7, b0 & 7, (b1 >> 3) & 7, b1 & 7], "gen": gen}


def slot_bytes(s):
    t = s["t"]
    return [s["kind"] << 7 | t[0] << 3 | t[1], t[2] << 3 | t[3], s["gen"]]


class LabCart:
    def __init__(self, before=None):
        """From the switch on to the lab, open. before(lab): run on the shelf,
        before the bottle is poured."""
        self.lab = Lab(os.path.join(jc.BUILD, "agar.bin"), os.path.join(jc.BUILD, "agar.sym"))
        self.acts, self.longest = [], {}
        lab, m, sym = self.lab, self.lab.m, self.lab.sym
        step, began, enc = m.step, [], [0]
        jobs = {(sym["SL_LAB"], sym["LAct"]): "act", (sym["SL_LAB"], sym["LCells"]): "row",
                (sym["SL_LAB"], sym["LMakeRow"]): "make", (sym["SL_LABWORDS"], sym["LLine1"]): "build",
                (sym["SL_LABWORDS"], sym["DrawStr"]): "text", (sym["SL_LABWORDS"], sym["LDecode"]): "decode",
                (sym["SL_LABWORDS"], sym["LMatch"]): "match", (sym["SL_LABWORDS"], sym["LGo"]): "go"}

        def watched():
            where = m.e3slice if m.e3bank is None else None
            job = jobs.get((where, m.pc))
            if where == sym["SL_LABWORDS"] and m.pc == sym["LEncode"]:
                enc[0] = m.clk                  # a code written again: from here to LMatch's end
            if job:
                if job == "act":
                    self.acts.append(dict(act=self.z("lact"), cur=self.z("lcur"), dice=self.z("ldice"),
                                          samples=self.z("lsamples"), pa=self.z("lpa"), pb=self.z("lpb"),
                                          slots=self.slots()))
                    if self.z("lact") & 0x80:
                        job = "breed"
                began.append((job, m.clk, m.sp))
            step()
            if began and m.sp > began[-1][2]:
                job, clk, _ = began.pop()
                if job == "match":
                    job, clk = "check2", enc[0]
                self.longest[job] = max(self.longest.get(job, 0), m.clk - clk)

        m.step = watched
        self.to_shelf()
        if before:
            before(lab)
        self.pour()

    def to_shelf(self):
        lab = self.lab
        for _ in range(600):
            if lab.z("room") == 0 and not lab.z("clearing") and lab.z("jbank") in (1, 2):
                break
            lab.frame()

    def pour(self):
        lab, sym = self.lab, self.lab.sym
        while lab.z("curx") != ARENA_BOTTLE:
            lab.press("R" if lab.z("curx") < ARENA_BOTTLE else "L")
        lab.press(fire=True)
        self.settle()

    def settle(self, limit=600):
        lab, sym = self.lab, self.lab.sym
        for _ in range(limit):
            if (lab.z("room") == sym["ROOM_ARENA"] and not lab.z("clearing") and lab.z("aroom") == sym["SL_LAB"]
                    and lab.z("lstage") == sym["LS_OPEN"]
                    and lab.z("lact") == 0 and lab.z("lrow") == 0xFF and not lab.z("ldirty") & sym["LD_ALL"]):
                return True
            lab.frame()
        return False

    def z(self, name, i=0):
        return self.lab.z(name, i)

    def match(self):
        """After a GO that asks for a match: the match started, -> its two
        strains as the arena keeps them, A's without its lamps bit."""
        lab, sym = self.lab, self.lab.sym
        for _ in range(60):
            if lab.z("aroom") == sym["SL_ARENA"] and not lab.z("clearing") and lab.z("jbank") in (1, 2):
                break
            lab.frame()
        lab.frames(10)
        return [lab.z("astrA"), lab.z("astrA", 1) & ~0x40 & 0xFF, lab.z("astrB"), lab.z("astrB", 1)]

    def home(self):
        """The match ended, as the arena ends one, then fire: back to the lab."""
        lab, sym = self.lab, self.lab.sym
        lab.m.ram[sym["lab"] & 0x7F] |= sym["LAB_DONE"]
        lab.frames(4)
        lab.press(fire=True)
        return self.settle()

    def tool(self, k):
        """Tool k in hand, from the strip, and back up to the same tube."""
        lab = self.lab
        was = lab.z("lcur")
        while not lab.z("ltool") & 0x80:
            lab.press("D")
        while lab.z("ltool") & 7 != k:
            lab.press("R" if lab.z("ltool") & 7 < k else "L")
        lab.press("U")
        self.settle()
        self.to(was)

    def to(self, slot):
        """The cursor to a tube, 0 to 5, or a child, 6 to 8."""
        lab = self.lab
        if (slot < 6) != (lab.z("lcur") < 6):
            lab.press("U" if slot < 6 else "D")
        while lab.z("lcur") != slot:
            here = lab.z("lcur")
            lab.press("R" if here < slot else "L")
            if lab.z("lcur") == here:
                break
        self.settle()

    def fire(self):
        n = len(self.acts)
        self.lab.press(fire=True)
        self.settle()
        return self.acts[n:]

    def type(self, code):
        """A code typed, from the place the stick is on, then fire."""
        lab = self.lab
        assert lab.z("lcpos"), "no code being typed"
        while lab.z("lcpos") > 1:
            lab.press("L")
        for i, ch in enumerate(code):
            want = lc.ALPHABET.index(ch)
            while lab.z("lcode", i) != want:
                up = (want - lab.z("lcode", i)) % 32
                lab.press("U" if up <= 16 else "D")
            if i < 4:
                lab.press("R")
        lab.press(fire=True)
        self.settle()

    def cross(self, a, b):
        """MATE on tube a, then on tube b: -> (the bench as the rule book
        breeds it from the dice the cartridge had, the bench the cartridge has,
        the rule book's mutations)."""
        self.to(a)
        self.fire()
        self.to(b)
        acts = self.fire()
        first = [x for x in acts if x["act"] == self.lab.sym["LA_BREED"]]
        if not first:
            return None, self.slots()[6:], []
        x = first[0]
        d = lc.Dice(x["dice"])
        pa, pb = x["slots"][x["pa"] - 1], x["slots"][x["pb"] - 1]
        kids = [lc.cross(pa, pb, d) for _ in range(lc.OFFSPRING)]
        return [k for k, _ in kids], self.slots()[6:], [m for _, m in kids]

    def slots(self):
        return [slot_strain(self.z("lslots", 3 * k), self.z("lslots", 3 * k + 1), self.z("lslots", 3 * k + 2))
                for k in range(9)]

    def bank3(self):
        """The slots, the samples and the dice as bank 3 keeps them."""
        sym = self.lab.sym
        ram = self.lab.m.e3ram[sym["RAM_LAB"]]

        def row(r):
            return [ram[c * 64 + r] for c in range(6)]
        return ([slot_strain(*row(sym["LAB_SLOT"] + k)[:3]) for k in range(9)], row(sym["LAB_STATE"]))


def model_picture(sym, slots, cur, pa=0, go=0):
    """The lab's picture as it should be: (first plane, second plane,
    background), by row; the planes as 48-bit rows, the left byte the high."""
    one, two = [0] * ROWS, [0] * ROWS
    shelf_y, bench_y, caps, at = sym["LSHELF_Y"], sym["LBENCH_Y"], sym["LCAPS"], sym["LBENCH_AT"]
    for y in range(ROWS):
        for x in range(6):
            if y < bench_y - caps:
                slot, top = x, shelf_y
            elif at <= x < at + 3:
                slot, top = 6 + x - at, bench_y
            else:
                continue
            if slot == cur:
                top -= 2
            rel, s = y - top, slots[slot]
            b1 = b2 = 0
            if 0 <= rel < 12 and (s or slot < 6):
                if rel == 11:
                    b1 = b2 = 0x7E                  # the bottom
                else:
                    b1 = b2 = 0x42                  # the glass
                    if s:                           # a bar of 2v rows, up from rel 10
                        bars = sum(0x20 >> k for k in range(4) if rel >= 11 - 2 * s["t"][k])
                        b2 |= bars
                        if s["kind"] == lc.CELL:
                            b1 |= bars
            elif rel == -1 and pa - 1 == slot:
                b1 = b2 = 0x3C
            elif rel == -2 and go - 1 == slot:
                b1 = b2 = 0x18
            one[y] |= b1 << 8 * (5 - x)
            two[y] |= b2 << 8 * (5 - x)
    planks = {shelf_y + 12, shelf_y + 13, bench_y + 12, bench_y + 13}
    bk = [sym["PLANK_COL"] if y in planks else sym["WALL_COL"] for y in range(ROWS + 1)]
    return one, two, bk


def first_line(s, samples):
    if s is None:
        return f"EMPTY: {samples} WILD LEFT".ljust(24)
    bred = "WILD   " if s["gen"] == 0 else f"BRED {s['gen']:2d}"
    return f"{ac.KIND_NAMES[s['kind']]} " + "".join(str(v) for v in s["t"]) + f"  {lc.encode(s)} {bred}"


def strip_line(tool, in_strip):
    cells = [" WILD", " MATE", " POUR", " CODE", " GO"]
    k = tool
    cells[k] = (">" if in_strip else "*") + cells[k][1:]
    return "".join(cells).ljust(24)


def checks():
    results = []

    def ok(cond, text):
        results.append((bool(cond), text))

    cart = LabCart()
    lab, sym = cart.lab, cart.lab.sym

    def seen(name):
        """The picture in both banks against the model, and the two lines."""
        want = model_picture(sym, cart.slots(), cart.z("lcur"), cart.z("lpa"), cart.z("lgo"))
        bad = []
        for bank in (1, 2):
            rows, bk, pf2, ent, rows2 = picture(lab, bank)
            for y in range(ROWS):
                if rows[y] != want[0][y] or rows2[y] != want[1][y]:
                    bad.append(f"bank {bank} row {y}: {rows[y]:012x} {rows2[y]:012x} for "
                               f"{want[0][y]:012x} {want[1][y]:012x}")
            if bk[:ROWS + 1] != want[2] or any(pf2) or any(ent):
                bad.append(f"bank {bank}: the background, glass or cursor")
        ok(not bad, f"{name}: the picture, both planes and banks, as the model's" + (f"; NOT {bad[:3]}" if bad else ""))

    ok(lab.z("room") == sym["ROOM_ARENA"] and lab.z("aroom") == sym["SL_LAB"] and cart.settle(),
       "the third bottle, no match asked for, opens the lab")
    slots, state = cart.bank3()
    ok(cart.slots() == [None] * 9 and lab.z("lsamples") == lc.START_SAMPLES and lab.z("ldice")
       and slots == [None] * 9 and state[:3] == [sym["LAB_MAGIC"], lc.START_SAMPLES, lab.z("ldice")],
       f"a new shelf: nine empty slots, {lc.START_SAMPLES} wild samples, dice not 0, and bank 3 the same: {state}")
    seen("a new shelf")
    lines = read_line(lab, 64), read_line(lab, 72)
    ok(lines == (first_line(None, 4), strip_line(0, False)), f"a new shelf's words: {lines}")

    # WILD on each of the first four tubes, then once more with none left.
    got = []
    for k in range(5):
        before = len(cart.acts)
        lab.press(fire=True)
        cart.settle()
        if len(cart.acts) == before:
            got.append(None)
            continue
        act = cart.acts[before]
        want = lc.wild(lc.Dice(act["dice"])) if act["samples"] else None
        have = cart.slots()[act["cur"]]
        got.append((act["cur"], have == want, have))
        if k == 0:
            seen("one wild sample")
            lines = read_line(lab, 64), read_line(lab, 72)
            ok(lines == (first_line(have, 3), strip_line(0, False)),
               f"the first line names the tube under the cursor, with its code: {lines}")
        lab.press("R")
        cart.settle()
    ok([g[:2] if g else g for g in got] == [(0, True), (1, True), (2, True), (3, True), (4, True)]
       and got[4][2] is None and lab.z("lsamples") == 0,
       f"WILD: four wild samples, each the rule book's from the cartridge's dice, then none left: "
       f"{[lc.name(g[2]) if g and g[2] else None for g in got]}")
    seen("four wild samples, the cursor on the sixth tube")
    lab.press("L")
    cart.settle()
    ok(read_line(lab, 64) == first_line(None, 0), f"an empty tube, none left: {read_line(lab, 64)!r}")
    lab.press("L")
    cart.settle()
    before = cart.slots()
    lab.press(fire=True)
    cart.settle()
    ok(cart.slots() == before, "WILD on a full tube does nothing")
    seen("the cursor on the fourth tube")
    slots, state = cart.bank3()
    ok(slots == cart.slots() and state[:3] == [sym["LAB_MAGIC"], 0, lab.z("ldice")],
       "bank 3 keeps the shelf, the samples and the dice")

    # The strip.
    lab.press("D")
    cart.settle()
    a = read_line(lab, 72)
    lab.press("R")
    lab.press("R")
    cart.settle()
    b = read_line(lab, 72)
    for _ in range(4):
        lab.press("R")
    cart.settle()
    c = read_line(lab, 72)
    lab.press("U")
    cart.settle()
    d = read_line(lab, 72)
    for _ in range(4):
        lab.press("D")
        lab.press("L")
        lab.press("U")
    cart.settle()
    e = read_line(lab, 72)
    ok((a, b, c, d, e) == (strip_line(0, True), strip_line(2, True), strip_line(4, True), strip_line(4, False),
                           strip_line(0, False)),
       f"down to the strip, left and right choose, up goes back: {[a, b, c, d, e]}")
    lab.press(fire=True)
    cart.settle()

    # MATE: a cap on and off, a cross, children kept.
    cart.tool(1)
    cart.to(1)
    cart.fire()
    capped = cart.z("lpa")
    seen("MATE on a tube: its cap")
    cart.fire()
    ok(capped == 2 and cart.z("lpa") == 0, f"MATE marks the first parent and unmarks it: {capped}, {cart.z('lpa')}")
    parents = cart.slots()[2], cart.slots()[0]
    want, have, muts = cart.cross(2, 0)
    ok(want and have == want and cart.z("lcur") == 6 and cart.z("lpa") == 0 and cart.bank3()[0][6:] == have,
       f"MATE on two tubes: three children on the bench, the first marked the first parent, each the rule "
       f"book's from the cartridge's dice, saved to bank 3: {[lc.name(k) for k in have if k]}, mutated {muts}")
    seen("three children on the bench")
    ok(read_line(lab, 64) == first_line(have[0], 0), f"the first child's line: {read_line(lab, 64)!r}")
    cart.to(7)
    cart.fire()
    shelf = cart.slots()
    first = (shelf[4], shelf[6:], cart.z("lcur"))
    seen("a child kept")
    cart.fire()
    shelf = cart.slots()
    second = (shelf[5], shelf[6:], cart.z("lcur"))
    cart.fire()
    ok(first == (have[1], [have[0], have[2], None], 7) and second == (have[2], [have[0], None, None], 6)
       and cart.slots() == shelf and cart.bank3()[0] == shelf,
       "fire on a child keeps it in the first empty tube, the rest move up the bench; with the shelf full, "
       f"nothing: cursor {first[2]}, {second[2]}")
    want, have, muts = cart.cross(1, 3)
    ok(want and have == want, f"a second cross replaces the bench: {[lc.name(k) for k in have if k]}")
    seen("a second bench")

    # POUR, on a parent too; CODE.
    cart.to(0)
    cart.fire()                                 # tube 0 marked
    cart.tool(2)
    cart.fire()
    cart.to(4)
    cart.fire()
    shelf = cart.slots()
    ok(shelf[0] is None and shelf[4] is None and cart.z("lpa") == 0 and cart.bank3()[0] == shelf,
       "POUR empties a tube, and a parent's cap goes with it; bank 3 the same")
    seen("two tubes poured")
    cart.tool(3)
    cart.fire()
    lines = read_line(lab, 64), read_line(lab, 72)
    ok(cart.z("lcpos") == 1 and lines == ("CODE: 22222  FIRE: KEEP ", "      ^".ljust(24)),
       f"CODE on an empty tube: a code to type, the stick on its first character: {lines}")
    lab.press(fire=True)
    cart.settle()
    no = read_line(lab, 64)
    strain = {"kind": 1, "t": [2, 3, 5, 2], "gen": 7}
    code = lc.encode(strain)
    bad = code[:2] + lc.ALPHABET[(lc.ALPHABET.index(code[2]) + 5) % 32] + code[3:]
    assert lc.decode(bad) is None
    cart.type(bad)
    lines = read_line(lab, 64), read_line(lab, 72)
    ok(no == "CODE: 22222  NOT RIGHT  " and lines == (f"CODE: {bad}  NOT RIGHT  ", "          ^".ljust(24))
       and cart.slots()[4] is None and cart.z("lcpos") == 5,
       f"a code that is no strain's, and one with a character wrong: NOT RIGHT, and typing goes on: {[no, *lines]}")
    cart.type(code)
    ok(cart.slots()[4] == strain and cart.z("lcpos") == 0 and cart.bank3()[0][4] == strain
       and read_line(lab, 64) == first_line(strain, 0) and read_line(lab, 72) == strip_line(3, False),
       f"the code put right: {code} is in the tube, and bank 3: {read_line(lab, 64)!r}")
    seen("a strain from its code")
    cart.to(0)
    cart.fire()
    lab.press("U")
    lab.press("L")
    cart.settle()
    ok(cart.z("lcpos") == 0 and cart.slots()[0] is None and read_line(lab, 64) == first_line(None, 0),
       "left from the first character: no code, and the tube still empty")

    # Left and opened again: the shelf from bank 3.
    kept = cart.slots()
    lab.press(select=True)
    cart.to_shelf()
    cart.pour()
    ok(cart.slots() == kept and lab.z("lsamples") == 0 and lab.z("lcur") == 0,
       "SELECT, then the bottle again: the lab opens with its shelf and bench from bank 3")
    seen("the shelf again")
    lab.finish(results)
    ok(not lab.m.timer_overruns, f"no work ran past the end of its time {lab.m.timer_overruns[:3]}")
    longest = dict(cart.longest)

    # A shelf written into bank 3: full, with a bench, strains bred many times, and the codes.
    shelf = [{"kind": 0, "t": [5, 1, 3, 3], "gen": 12}, {"kind": 1, "t": [2, 4, 1, 5], "gen": 1},
             {"kind": 0, "t": [5, 5, 1, 1], "gen": 10}, {"kind": 1, "t": [3, 3, 3, 3], "gen": 15},
             {"kind": 0, "t": [4, 3, 4, 1], "gen": 0}, {"kind": 0, "t": [1, 5, 5, 1], "gen": 9},
             {"kind": 0, "t": [4, 4, 2, 2], "gen": 3}, {"kind": 1, "t": [2, 2, 4, 4], "gen": 3},
             {"kind": 0, "t": [3, 4, 3, 2], "gen": 3}]

    def write(lab):
        ram = lab.m.e3ram[lab.sym["RAM_LAB"]]
        for k, s in enumerate(shelf):
            for c, v in enumerate(slot_bytes(s) + [0, 0, 0] if s else [0] * 6):
                ram[c * 64 + lab.sym["LAB_SLOT"] + k] = v
        for c, v in enumerate([lab.sym["LAB_MAGIC"], 7, 0x5A, 0, 0, 0]):
            ram[c * 64 + lab.sym["LAB_STATE"]] = v

    cart = LabCart(write)
    lab = cart.lab
    ok(cart.slots() == shelf and lab.z("lsamples") == 7 and lab.z("ldice") == 0x5A,
       "a shelf in bank 3 is opened as it was written")
    seen("a written shelf, with a bench")
    names = []
    for k in range(6):
        names.append(read_line(lab, 64) == first_line(shelf[k], 7))
        lab.press("R")
        cart.settle()
    ok(all(names), f"each tube's line, with its code and times bred: {names}")
    lab.press("D")
    cart.settle()
    under = lab.z("lcur")
    seen("down to the bench")
    lab.press("L")
    lab.press("L")
    lab.press("L")
    cart.settle()
    first = lab.z("lcur"), read_line(lab, 64)
    lab.press("U")
    cart.settle()
    ok(under == 8 and first == (6, first_line(shelf[6], 7)) and lab.z("lcur") == 1,
       f"down from the last tube to the last child, left to the first, up to the tube over it: "
       f"{under}, {first}, {lab.z('lcur')}")
    cart.tool(1)
    bred, wrong, flips, muts = 0, [], 0, 0
    for a, b in ((0, 1), (3, 3), (3, 5), (2, 4), (5, 0), (1, 3), (4, 2), (0, 5), (2, 1), (3, 0), (5, 4), (1, 2)):
        if a == b:                          # the same tube twice: marked, then unmarked
            cart.to(a)
            cart.fire()
            cart.fire()
            if cart.z("lpa") or cart.z("lact"):
                wrong.append("the same tube twice")
            continue
        want, have, m = cart.cross(a, b)
        bred += 1
        if not want or have != want:
            wrong.append((a, b, have, want))
        flips += sum("KIND" in x for x in m)
        muts += sum(len([t for t in x if t != "KIND"]) for x in m)
    ok(not wrong, f"{bred} crosses, each the rule book's, child for child, with {muts} traits mutated and "
                  f"{flips} kinds flipped" + (f"; NOT {wrong[:2]}" if wrong else ""))
    seen("after the crosses")

    # GO: a mark, POUR taking it, then matches against the console and between
    # two of the shelf's, and back to the lab after each with a wild sample more.
    def fight_row():
        ram = lab.m.e3ram[sym["RAM_LAB"]]
        return [ram[c * 64 + sym["LAB_FIGHT"]] for c in range(4)]

    shelf = cart.slots()
    cart.tool(4)
    cart.to(1)
    cart.fire()
    marked = cart.z("lgo")
    ok(marked == 2 and lab.z("aroom") == sym["SL_LAB"] and cart.bank3()[1][2] == lab.z("ldice"),
       f"GO on a tube marks it as the first fighter, still in the lab: {marked}")
    seen("GO's mark")
    cart.tool(2)
    cart.fire()
    ok(cart.z("lgo") == 0 and cart.slots()[1] is None, "POUR on the marked tube takes its mark")
    seen("the marked tube poured")
    cart.tool(4)
    cart.to(3)
    cart.fire()
    cart.fire()
    row = fight_row()
    strains = cart.match()
    want = slot_bytes(shelf[3])[:2]
    ok(row == want + [0, 0] and strains[:2] == want and strains[2] and lab.z("aroom") == sym["SL_ARENA"],
       f"GO twice on a tube: a match against the console's wild strain, asked for in bank 3: {row}, {strains}")
    ok(cart.home() and lab.z("lsamples") == 8 and cart.slots() == shelf[:1] + [None] + shelf[2:]
       and cart.z("lgo") == 0,
       f"fire after the end: the lab again, its shelf kept and a wild sample more: {lab.z('lsamples')}")
    seen("back from a match")
    cart.tool(4)
    cart.to(0)
    cart.fire()
    cart.to(5)
    cart.fire()
    row = fight_row()
    strains = cart.match()
    want = slot_bytes(shelf[0])[:2] + slot_bytes(shelf[5])[:2]
    ok(row == want and strains == want, f"GO on two tubes: a match between them, the console playing the second: "
                                        f"{row}, {strains}")
    cart.home()
    samples = [lab.z("lsamples")]
    cart.tool(4)
    cart.to(2)
    cart.fire()
    cart.fire()
    cart.match()
    cart.home()
    samples.append(lab.z("lsamples"))
    ok(samples == [9, 9], f"a wild sample more after each match, up to {sym['MAX_SAMPLES']}: {samples}")
    lab.finish(results)
    ok(not lab.m.timer_overruns, f"no work ran past the end of its time {lab.m.timer_overruns[:3]}")
    for k, v in cart.longest.items():
        longest[k] = max(longest.get(k, 0), v)

    names = {"act": ("an action", "LACT_TICKS"), "breed": ("a part of a cross", "LACT_TICKS"),
             "row": ("a row of tubes", "LROW_TICKS"),
             "build": ("the first line built", "LBUILD_TICKS"), "text": ("half a line", "LTEXT_TICKS")}
    jobs = []
    for k, (name, ticks) in names.items():
        limit = (sym[ticks] - 2) * 64
        jobs.append((k in longest and longest[k] <= limit, f"{name} {longest.get(k)}/{limit}"))
    make = longest.get("row", 0) + longest.get("make", 0)
    jobs.append((longest.get("decode", 0) and longest["decode"] <= (sym["LCHECK_TICKS"] - 2) * 64,
                 f"a code read {longest.get('decode')}/{(sym['LCHECK_TICKS'] - 2) * 64}"))
    jobs.append((longest.get("check2") and longest["check2"] <= (sym["LCHECK_TICKS"] - 2) * 64,
                 f"and written again and compared {longest.get('check2')}/{(sym['LCHECK_TICKS'] - 2) * 64}"))
    jobs.append((longest.get("go") and longest["go"] <= (sym["LCHECK_TICKS"] - 2) * 64,
                 f"GO {longest.get('go')}/{(sym['LCHECK_TICKS'] - 2) * 64}"))
    jobs.append((make <= (sym["LMAKE_TICKS"] - 2) * 64, f"a row made {make}/{(sym['LMAKE_TICKS'] - 2) * 64}"))
    ok(all(g for g, _ in jobs), "the longest jobs, in cycles, and their limits: " + ", ".join(t for _, t in jobs))
    return results


if __name__ == "__main__":
    report(checks())
