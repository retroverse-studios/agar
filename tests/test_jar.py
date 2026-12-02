"""The jar cartridge in the cycle-exact 6507.

    python3 tests/test_jar.py

Frames are 262 lines; nothing reads or writes where it should not; the
picture's RAM holds what the rule book says; every write the kernel makes
lands on the cycle the picture needs; and the stick and fire do what the rule
book's do, frame for frame: the cursor, the strip of tools, the light, the
warmth, the lid, the watering can, and the same drops and cuts in the same
places. The moss itself is tests/test_engine.py's.
"""
import os
import random

import jarcart as jc
import make_font
import make_tables
import moss_model as mm
from labtest import Lab, report

GRP0, GRP1, ENABL, COLUBK, PF2 = 0x1B, 0x1C, 0x1F, 0x09, 0x0F
PLANE2 = 0x240


def ready(lab, culture=0):
    """Run to a jar ready to play, past the pour. From the shelf, choosing
    bottle `culture`, if the cartridge has a shelf and is on it; after RESET,
    the jar beginning again. -> frames it took."""
    n = 0
    jar = lab.sym.get("ROOM_JAR", 0)

    def until(cond, what, limit=600):
        nonlocal n
        for _ in range(limit):
            if cond():
                return
            lab.frame()
            n += 1
        raise SystemExit(what)

    def made():                             # jbank: 0 before the room starts, $80 while making
        return not lab.z("clearing") and lab.z("jbank") in (1, 2)

    if jar and lab.z("room") == jar:        # RESET: wait for the jar to begin again
        until(lambda: lab.z("clearing") or not made() or lab.z("pour"), "the jar never began again", 30)
    elif jar:
        until(lambda: lab.z("room") == 0 and made(), "the shelf was never made")
        for stick, fire in [("R", False)] * culture + [("", True)]:
            for k in range(6):
                lab.frame(stick if k < 3 else "", fire and k < 3)
                n += 1
        until(lambda: lab.z("room") == jar, "fire on the shelf never started a jar")
    until(lambda: lab.z("room") == jar and made() and not lab.z("pour"), "the jar was never made")
    return n


def picture(lab, bank):
    """-> (rows of cells, background, glass, cursor, rows of the second plane),
    each by jar row."""
    ram = lab.m.e3ram[bank]
    rows = [sum(ram[c * 64 + y + 1] << (8 * (5 - c)) for c in range(6)) for y in range(mm.BASE)]
    rows2 = [sum(ram[PLANE2 + c * 64 + y + 1] << (8 * (5 - c)) for c in range(6)) for y in range(mm.BASE)]
    return (rows,
            [ram[jc.RAM_BK + y + 1] for y in range(mm.BASE + 1)],
            [ram[jc.RAM_PF2 + y + 1] for y in range(mm.BASE + 1)],
            [ram[jc.RAM_ENT + y + 1] for y in range(mm.BASE + 1)],
            rows2)


def expected_tables(lab, light, lid_open):
    col = {"sky": lab.sym["SKY_COL"], "lit": lab.sym["LIT_COL"], "dark": lab.sym["DARK_COL"]}
    return ([col[jc.bk_class(y, light)] for y in range(mm.BASE + 1)],
            [jc.pf2(y, lid_open) for y in range(mm.BASE + 1)])


def kernel_writes(lab):
    """The TIA writes of the jar's loop in one frame, line by line."""
    lo, hi = lab.sym["JarLine1"], lab.sym["JarBr"]
    log = []
    lab.m.on_tia = lambda line, landing, r, v, pc: log.append((line, landing, r)) if lo <= pc < hi else None
    lab.frame()
    lab.m.on_tia = None
    lines = {}
    for line, landing, r in log:
        lines.setdefault(line, []).append((landing, r))
    return [lines[k] for k in sorted(lines)], sorted(lines)


def card_checks(results, ok):
    lab = Lab(os.path.join(jc.BUILD, "agar-card.bin"), os.path.join(jc.BUILD, "agar-card.sym"))
    rnd = random.Random(5)
    for bank in (1, 2):                      # a real cartridge's RAM starts as noise
        lab.m.e3ram[bank][:] = bytes(rnd.randrange(256) for _ in range(1024))
    n = ready(lab)
    ok(n < 40, f"the picture is made {n + 1} frames after the room starts")
    moss, card = jc.card_planes()
    bk, glass = expected_tables(lab, 22, True)
    for bank in (1, 2):
        rows, got_bk, got_glass, ent, rows2 = picture(lab, bank)
        ok(rows == moss and rows2 == card, f"bank {bank}: both planes of the 62 rows are the test card's, moss and mites")
        ok(got_bk == bk, f"bank {bank}: sky, light and dark are where the rule book has them")
        ok(got_glass == glass, f"bank {bank}: the glass is the rule book's, a PF2 byte a row")
        ok(sum(1 for v in ent if v) <= 1, f"bank {bank}: at most one row shows the cursor")
    lab.frames(3)
    lines, numbers = kernel_writes(lab)
    tail = [(44, GRP1), (47, GRP0), (50, GRP1), (53, GRP0), (63, GRP0), (70, GRP1)]
    one = [(7, GRP0), (14, ENABL)] + tail
    two = [(7, GRP0), (14, COLUBK), (21, PF2)] + tail
    shape = [[w for w in line if w[1] != 0x02] for line in lines]       # WSYNC aside
    ok(len(shape) == 124 and numbers == list(range(numbers[0], numbers[0] + 124)),
       f"the kernel's loop draws {len(shape)} scanlines, one after another")
    wrong = [i for i, line in enumerate(shape) if line != (one if i % 2 == 0 else two)]
    ok(shape and not wrong, "every write of every line lands on its cycle" + (f"; NOT on lines {wrong[:5]}: {shape[wrong[0]]}" if wrong else ""))
    lab.finish(results)


def choose(lab, tool):
    """From inside the jar, push down into the strip and along to a tool."""
    for n in range(80):
        if lab.z("tool") & 0x80:
            break
        lab.press("D")
    while lab.z("tool") & 7 != tool:
        lab.press("R")


def lid_checks(results, ok):
    lab = Lab(os.path.join(jc.BUILD, "agar-card.bin"), os.path.join(jc.BUILD, "agar-card.sym"))
    ready(lab)
    choose(lab, mm.TOOLS.index("LID"))
    lab.press("U")
    lab.press(fire=True)
    lab.frames(10)
    (moss, card), shut = jc.card_planes(), mm.jar_mask(48, False)
    got = picture(lab, lab.z("jbank"))
    ok(got[0] == [r & m for r, m in zip(moss, shut)] and got[4] == [r & m for r, m in zip(card, shut)],
       "the lid goes on, and the air and the lid's row are emptied, in both planes")
    for bank in (1, 2):
        ok(picture(lab, bank)[2] == [jc.pf2(y, False) for y in range(mm.BASE + 1)], f"bank {bank}: the lid is drawn")
    lab.press(fire=True)
    lab.frames(10)
    for bank in (1, 2):
        ok(picture(lab, bank)[2] == [jc.pf2(y, True) for y in range(mm.BASE + 1)], f"bank {bank}: and comes off again")
    lab.finish(results)


class Recorder(mm.Jar):
    """The rule book's controls, noting every drop, cut and lid."""

    def __init__(self):
        super().__init__()
        self.calls = []

    def water_at(self, x, y):
        done = super().water_at(x, y)
        if done:
            self.calls.append(("water", x, y))
        return done

    def trim_at(self, x, y):
        self.calls.append(("trim", x, y))
        super().trim_at(x, y)

    def set_lid(self, open_):
        self.calls.append(("lid", int(not open_)))
        super().set_lid(open_)


def watch_care(lab):
    """-> the list the cartridge's care jobs are noted in as each ends."""
    calls = []
    m, sym = lab.m, lab.sym
    step = m.step

    def watched():
        if m.pc == sym["CEnd"] and m.e3bank is None and m.e3slice == sym["SL_CARE"]:
            job = lab.z("cjob")
            if job == sym["JOB_WATER"]:
                calls.append(("water", lab.z("ec"), lab.z("ec", 1)))
            elif job == sym["JOB_TRIM"]:
                calls.append(("trim", lab.z("curx"), lab.z("cury")))
            else:
                calls.append(("lid", lab.z("elid")))
        step()

    m.step = watched
    return calls


def control_checks(results, ok, frames=24000):
    lab = Lab(os.path.join(jc.BUILD, "agar.bin"), os.path.join(jc.BUILD, "agar.sym"))
    calls = watch_care(lab)
    ready(lab)
    mm.TOOLS = mm.TOOLS[:lab.sym["TOOLS"]]          # no codes on the cartridge yet
    model = Recorder()
    rnd = random.Random(7)
    stick, fire, until = "", False, 0
    wrong = []
    bits = {"R": 0x80, "L": 0x40, "D": 0x20, "U": 0x10}
    seen = {"light": set(), "tool": set(), "warm": set(), "lid": set(), "strip": set(), "drops": set()}
    for f in range(frames):
        if f >= until:                      # hold something for a while, then change
            stick = rnd.choice(("", "", "", "U", "U", "D", "D", "D", "L", "R", "R", "UL", "UR", "DL", "DR"))
            fire = rnd.random() < 0.35
            until = f + rnd.randrange(1, 50)
        lab.frame(stick, fire)
        model.frame(sum(bits[k] for k in stick), fire)
        tool = lab.z("tool")
        got = dict(cursor=(lab.z("curx"), lab.z("cury")), strip=bool(tool & 0x80), tool=tool & 7,
                   light=lab.z("light"), warm=lab.z("warm"), drops=lab.z("drops"))
        want = dict(cursor=tuple(model.cursor), strip=model.in_strip, tool=model.tool,
                    light=model.light, warm=model.warm, drops=model.drops)
        if got != want:
            wrong.append((f, {k: (got[k], want[k]) for k in got if got[k] != want[k]}))
            break
        for k in ("light", "tool", "warm", "strip", "drops"):
            seen[k].add(want[k])
        seen["lid"].add(model.lid_open)
    ok(not wrong, f"{frames:,} frames of the stick and fire: cursor, strip, tool, light, warmth and watering can "
       "as the rule book, frame for frame" + (f"; NOT at frame {wrong[0]}" if wrong else ""))
    lab.frames(90)
    for f in range(90):
        model.frame(0, False)
    counts = {k: sum(c[0] == k for c in calls) for k in ("water", "trim", "lid")}
    first = next((i for i, (a, b) in enumerate(zip(calls, model.calls)) if a != b), None)
    ok(calls == model.calls, f"the same drops, cuts and lids in the same order and places: {counts}"
       + ("" if calls == model.calls else f"; NOT from {first}: {calls[first:][:3] if first is not None else len(calls)}"
                                           f" for {model.calls[first:][:3] if first is not None else len(model.calls)}"))
    ok(len(seen["tool"]) == 5 and len(seen["warm"]) == 3 and len(seen["lid"]) == 2 and len(seen["strip"]) == 2
       and 0 in seen["drops"] and min(counts.values()) > 3,
       f"which used every tool, all three temperatures, the lid both ways and an empty can ({len(seen['light'])} places of the light)")

    lab.frames(90)                          # let go: the picture catches up
    bk, glass = expected_tables(lab, lab.z("light"), not lab.z("elid"))
    for bank in (1, 2):
        rows, got_bk, got_glass, ent, rows2 = picture(lab, bank)
        ok(got_bk == bk and got_glass == glass, f"bank {bank}: after all that, the light and the lid are drawn right")
        ok(rows2 == rows, f"bank {bank}: with one kind of moss, the second plane is the first")
        shown = [y for y, v in enumerate(ent) if v]
        ok(shown in ([], [lab.z("cury")]) and all(ent[y] == 2 for y in shown),
           f"bank {bank}: the cursor is on its own row or off ({shown})")
    if lab.z("tool") & 0x80:
        lab.press("U")
    seen = set()
    for f in range(32):
        lab.frame()
        seen.add(tuple(y for y, v in enumerate(picture(lab, 1)[3]) if v))
    ok(seen == {(), (lab.z("cury"),)}, "the cursor blinks")
    choose(lab, 0)
    lab.frames(32)
    hidden = {tuple(y for y, v in enumerate(picture(lab, b)[3]) if v) for b in (1, 2)}
    ok(hidden == {()}, "and is not in the jar while it is in the strip")

    words = [read_line(lab, row) for row in (64, 72)]
    mood = f"{mm.MOODS[lab.z('emood')]:8s}"
    ok(words[0] == f"{mood}H2O {lab.z('drops')} HOT {lab.z('warm') + 1} S {lab.z('espores'):02x}"
       and words[1] == ">H2O CUT SUN HOT LID    ", f"the words say so: {words}")

    lab.press(reset=True)
    ready(lab)
    new = mm.Jar()
    got = (lab.z("curx"), lab.z("cury"), lab.z("light"), lab.z("espores"), lab.z("tool"), lab.z("drops"), lab.z("elid"))
    rows = picture(lab, lab.z("jbank"))[0]
    ok(got == (new.cursor[0], new.cursor[1], new.light, 0, 0, new.drops, 0) and rows == new.rows[:mm.BASE],
       "RESET starts a new jar: the spore, the cursor, the tool and the light as at first")
    lab.finish(results)


def shelf_checks(results, ok):
    """The shelf: its picture, choosing a bottle, the settings, and the pour."""
    lab = Lab(os.path.join(jc.BUILD, "agar.bin"), os.path.join(jc.BUILD, "agar.sym"))
    sym = lab.sym
    for n in range(60):
        lab.frame()
        if lab.z("room") == 0 and not lab.z("clearing") and lab.z("jbank") in (1, 2):
            break
    ok(n < 40, f"the console starts on the shelf, drawn {n + 1} frames in")
    lab.frames(10)

    def drawn(pick):
        one, two = make_tables.shelf_rows(pick)
        bk = make_tables.shelf_bk(sym["WALL_COL"], sym["PLANK_COL"])
        return all(picture(lab, bank)[0] == one and picture(lab, bank)[4] == two
                   and picture(lab, bank)[1] == bk for bank in (1, 2))

    words = [read_line(lab, row) for row in (64, 72)]
    ok(drawn(0) and lab.z("lab") == 0, "the first bottle is in hand, in both banks and both planes, and the settings are plain")
    ok(words == ["       LIFE MOSS        ", " FOREVER     WATCH      "], f"the words: {words}")
    lab.press("R")
    lab.frames(10)
    words = [read_line(lab, row) for row in (64, 72)]
    ok(drawn(1) and words[0] == "     MOSS AND MITES     ", f"right lifts the second bottle: {words[0]}")
    lab.press("R")
    lab.frames(10)
    words = [read_line(lab, row) for row in (64, 72)]
    ok(drawn(2) and words[0] == "       THE ARENA        ", f"right again lifts the third: {words[0]}")
    lab.press("R")
    lab.frames(10)
    ok(drawn(2), "and no further")
    lab.press("L")
    lab.frames(10)
    ok(drawn(1), "left goes back to the second")

    seen = []
    lab.press("D")
    for k in range(5):
        lab.press(fire=True)
        lab.frames(6)
        seen.append((lab.z("lab") & 3, read_line(lab, 72)))
    lab.press("R")
    lab.press(fire=True)
    lab.frames(6)
    line = read_line(lab, 72)
    ok([s[0] for s in seen] == [1, 2, 3, 0, 1] and [s[1][:12] for s in seen]
       == [">250 GENS   ", ">500 GENS   ", ">1000 GENS  ", ">FOREVER    ", ">250 GENS   "],
       f"down, then fire: the length, round: {[s[1][:12] for s in seen]}")
    ok(lab.z("lab") == 0x81 and line == " 250 GENS   >TIME LAPSE ", f"right, then fire: time lapse: {line}")
    lab.press("U")
    lab.frames(6)
    ok(read_line(lab, 72) == " 250 GENS    TIME LAPSE ", "up takes the mark away")

    lab.press(fire=True)
    for n in range(300):
        lab.frame()
        if lab.z("room") == 1 and lab.z("jbank") in (1, 2) and not lab.z("clearing"):
            break
    pour = []
    while lab.z("pour"):
        pour.append((lab.z("pour"), lab.z("ey")))
        lab.frame()
        if len(pour) > 400:
            break
    stages = sorted(set(p for p, _ in pour))
    ok(stages == [1, 2, 3, 4] and 100 < len(pour) < 200,
       f"fire pours the bottle into a jar: the stream, the agar, the stream stopping, the agar setting, {len(pour)} frames")
    ok(lab.z("culture") == 1 and lab.z("estage") == sym["M_SEED"] and lab.z("lab") == 0x81,
       "a jar of moss and mites, which its engine then sows, with the settings kept")
    lab.press(select=True)
    for n in range(60):
        lab.frame()
        if lab.z("room") == 0 and not lab.z("clearing") and lab.z("jbank") in (1, 2):
            break
    lab.frames(10)
    ok(drawn(1) and lab.z("lab") == 0x81, "SELECT goes back to the shelf, the same bottle in hand and the settings kept")
    lab.press("R")
    lab.frames(10)
    arena = read_line(lab, 72)
    lab.press("L")
    lab.frames(10)
    back = read_line(lab, 72)
    ok(arena == " 100 GENS    TIME LAPSE " and back == " 250 GENS    TIME LAPSE ",
       f"the arena's lengths are its own, the same setting: {arena!r}, then back {back!r}")
    lab.finish(results)


def lapse_checks(results, ok):
    """Time lapse and a length, chosen on the shelf: the count, the end, a look."""
    lab = Lab(os.path.join(jc.BUILD, "agar.bin"), os.path.join(jc.BUILD, "agar.sym"))
    m, sym = lab.m, lab.sym
    shown = [0]
    step = m.step

    def watched():
        if m.pc == sym["EShown"] and m.e3bank is None and m.e3slice == sym["SL_ENGINE"]:
            shown[0] += 1
        step()
    m.step = watched
    lab.frames(20)
    lab.press("D")
    lab.press(fire=True)                    # 250 generations
    lab.press("R")
    lab.press(fire=True)                    # time lapse
    lab.press("U")
    ready(lab)
    ok(lab.z("room") == 1 and read_line(lab, 72) == "LAPSING 0000 GENS       ",
       f"a jar in time lapse begins with the count: {read_line(lab, 72)}")
    rooms, frames = set(), 0
    while not lab.z("lab") & sym["LAB_DONE"] and frames < 3000:
        lab.frame()
        rooms.add(lab.z("room"))
        frames += 1
    count = int(f"{lab.z('egenh'):02x}{lab.z('egen'):02x}")
    ok(rooms == {sym["ROOM_LAPSE"]} and shown[0] == count == 250,
       f"time lapse's kernel works the jar: 250 generations in {frames} frames, "
       f"{60 * 250 / frames:.1f} a second, and the count is the engine's")
    lab.frames(10)
    still = (lab.z("jbank"), shown[0], lab.z("curx"), lab.z("tool"), lab.z("drops"))
    lab.press("R")
    lab.press("D")
    lab.press(fire=True)
    lab.frames(60)
    ok(lab.z("room") == 1 and (lab.z("jbank"), shown[0], lab.z("curx"), lab.z("tool"), lab.z("drops")) == still
       and read_line(lab, 72) == "DONE AT 0250 GENS       ",
       f"at the length the jar stops, on the screen again, and takes no care: {read_line(lab, 72)}")
    lab.press(reset=True)
    ready(lab)
    lab.frames(5)
    looks = []
    for k in range(12):
        lab.frame(fire=k >= 4)
        looks.append(lab.z("room"))
    ok(lab.z("lab") == 0x81 and looks[2:4] == [2, 2] and looks[5:] == [1] * 7,
       f"RESET runs it again with the same settings, and fire held looks at the jar: rooms {looks}")
    lab.finish(results)


def read_line(lab, row):
    """The 24 characters of a line of words, read from the kit's picture."""
    return lab.text(row, make_font.G)


def checks():
    results = []

    def ok(cond, text):
        results.append((bool(cond), text))

    card_checks(results, ok)
    shelf_checks(results, ok)
    lapse_checks(results, ok)
    lid_checks(results, ok)
    control_checks(results, ok)
    return results


if __name__ == "__main__":
    report(checks())
