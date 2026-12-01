"""The moss on the cartridge against the rule book, generation by generation.

    python3 tests/test_engine.py            the checks
    python3 tests/test_engine.py --long     ten times as many generations

The cartridge runs in the cycle-exact 6507. Each time it finishes a drop of
water, a cut or the lid, the rule book is given the same, and the two jars on
the screen are compared. Each time it shows a new generation, the rule book is
given the same light and takes one step, and the two are compared again: every
cell, the changes in the history, the mood, the spores and the place in the
noise.
"""
import os
import random
import sys

import jarcart as jc
import moss_model as mm
from labtest import Lab, report
from test_jar import picture, ready

E_BEGIN = 0
BITS = {"R": 0x80, "L": 0x40, "D": 0x20, "U": 0x10}


class Cart:
    """The cartridge, with a watch on the engine and the care."""

    def __init__(self):
        self.lab = Lab(os.path.join(jc.BUILD, "agar.bin"), os.path.join(jc.BUILD, "agar.sym"))
        self.events, self.used, self.longest = [], None, {}
        m, sym = self.lab.m, self.lab.sym
        step = m.step
        began = []

        def watched():
            where = m.e3slice if m.e3bank is None else None
            if where == sym["SL_ENGINE"]:
                if m.pc == sym["EngineUnit"]:
                    began.append((("engine", m.ram[sym["estage"] & 0x7F]), m.clk, m.sp))
                elif m.pc == sym["EScore"]:
                    self.used = (self.z("elight"), self.z("elid"))
                elif m.pc == sym["EShown"]:
                    rows, *_, rows2 = picture(self.lab, self.z("jbank"))
                    hist = [self.z("ehist", i) for i in range(8)]
                    n = 8 if self.z("ehpos") & 0x80 else self.z("ehpos")
                    self.events.append(("generation", dict(
                        rows=rows, rows2=rows2, history=sum(hist[:n]), mood=mm.MOODS[self.z("emood")],
                        spores=int(f"{self.z('espores'):02x}"), noise=self.z("enoise"),
                        light=self.used[0], lid=self.used[1], frame=self.lab.n)))
            elif where == sym["SL_CARE"]:
                if m.pc == sym["CareUnit"]:
                    began.append((("care", self.z("cjob")), m.clk, m.sp))
                elif m.pc == sym["CEnd"]:
                    job = self.z("cjob")
                    at = ((self.z("ec"), self.z("ec", 1)) if job == sym["JOB_WATER"]
                          else (self.z("curx"), self.z("cury")))
                    self.events.append(("care", dict(
                        job=("", "water", "trim", "lid")[job], at=at, lid=self.z("elid"),
                        rows=picture(self.lab, self.z("jbank"))[0], rows2=picture(self.lab, self.z("jbank"))[4],
                        water_noise=self.z("cwn"))))
            step()
            if began and m.sp > began[-1][2]:
                what, clk, _ = began.pop()
                self.longest[what] = max(self.longest.get(what, 0), m.clk - clk)

        m.step = watched
        ready(self.lab)

    def z(self, name, i=0):
        return self.lab.z(name, i)

    def poke(self, name, v):
        self.lab.m.ram[self.lab.sym[name] & 0x7F] = v

    def sow(self, rows, light):
        """Put these cells in the jar on the screen and start the engine over,
        with the light there and the cursor in the middle of it."""
        bank = self.z("jbank")
        ram = self.lab.m.e3ram[bank]
        for y in range(mm.BASE):
            for c in range(6):
                ram[c * 64 + y + 1] = ram[0x240 + c * 64 + y + 1] = (rows[y] >> (8 * (5 - c))) & 255   # both planes
        for name, v in (("estage", E_BEGIN), ("emood", mm.MOODS.index("CONTENT")), ("ehpos", 0),
                        ("enoise", 0), ("espores", 0), ("light", light), ("cury", light + 16)):
            self.poke(name, v)
        self.events.clear()


def follow(cart, model, gens, play, seed, limit=200000):
    """Run until the cartridge has shown `gens` generations. play(rnd, cart)
    gives the next stick and fire, and may move the cursor or change the tool.
    -> (what went wrong or None, seen)."""
    rnd = random.Random(seed)
    done, taken, hold, until = 0, 0, ("", False), 0
    seen = {"moods": set(), "spores": 0, "lids": set(), "lights": set(), "cells": 0, "frames": [],
            "water": 0, "trim": 0, "lid": 0, "watered": 0, "cut": 0}
    for f in range(limit):
        if f >= until:
            hold = play(rnd, cart)
            until = f + rnd.randrange(1, 90)
        cart.lab.frame(*hold)
        while taken < len(cart.events):
            kind, got = cart.events[taken]
            taken += 1
            if kind == "care":
                before = model.population()
                if got["job"] == "water":
                    model.drops = 1             # the can is the controls' business
                    model.water_at(*got["at"])
                    seen["watered"] += model.population() - before
                elif got["job"] == "trim":
                    model.trim_at(*got["at"])
                    seen["cut"] += before - model.population()
                else:
                    model.set_lid(not got["lid"])
                seen[got["job"]] += 1
                want = dict(rows=model.rows[:mm.BASE], water_noise=model.water_noise)
                what = f"after {got['job']} {seen[got['job']]} at {got['at']}"
            else:
                if bool(got["lid"]) == model.lid_open:
                    return f"generation {done + 1}: lived with the lid {got['lid']}, which no care set", seen
                model.light = got["light"]
                model.step()
                want = dict(rows=model.rows[:mm.BASE], history=sum(model.history), mood=model.mood(),
                            spores=min(99, model.spores), noise=model.noise)
                what = f"generation {done + 1}"
            assert not any(model.rows[mm.BASE:]), "the rule book put a cell in the floor"
            want["rows2"] = want["rows"]                # one kind: the second plane is the first
            for key, value in want.items():
                if got[key] != value:
                    if key == "rows":
                        bad = [y for y in range(mm.BASE) if got[key][y] != value[y]]
                        return (f"{what}: rows {bad[:6]}: {got[key][bad[0]]:012x} for {value[bad[0]]:012x}", seen)
                    return f"{what}: {key} {got[key]} for {value}", seen
            if kind == "generation":
                seen["moods"].add(want["mood"])
                seen["spores"] = want["spores"]
                seen["lids"].add(model.lid_open)
                seen["lights"].add(model.light)
                seen["cells"] = max(seen["cells"], model.population())
                seen["frames"].append(got["frame"])
                done += 1
                if done >= gens:
                    return None, seen
    return f"only {done} of {gens} generations in {limit} frames", seen


def soup(seed, density, top=0, bottom=mm.BASE):
    rnd = random.Random(seed)
    mask = mm.jar_mask(48, True)
    return [sum(1 << b for b in range(48) if rnd.random() < density) & mask[y] if top <= y < bottom else 0
            for y in range(mm.H)]


def gliders():
    j = mm.Jar()
    j.rows = [0] * mm.H
    for x, y in ((28, 8), (30, 20), (27, 31), (34, 42)):
        for dx, dy in ((0, 0), (1, 0), (2, 0), (0, 1), (1, 2)):      # heading up and to the left
            j.put(x + dx, y + dy)
    return j.rows


def still(rnd, cart):
    return "", False


def wander(rnd, cart):
    """The stick and fire at random, with whatever tool is in hand."""
    return rnd.choice(("", "U", "D", "L", "R")), rnd.random() < 0.3


def gardener(tools, often=0.6):
    """Takes up one of `tools`, puts the cursor by a live cell, and mostly
    holds fire, sometimes while moving."""
    def play(rnd, cart):
        if cart.z("cjob"):                      # never change the tool under a job
            return "", False
        cart.poke("tool", rnd.choice(tools))
        rows = picture(cart.lab, cart.z("jbank"))[0]
        live = [(x, y) for y, r in enumerate(rows) if r for x in range(48) if r >> (47 - x) & 1]
        if live:
            x, y = rnd.choice(live)
            cart.poke("curx", max(0, min(47, x + rnd.randrange(-3, 4))))
            cart.poke("cury", max(0, min(61, y + rnd.randrange(-3, 4))))
        return rnd.choice(("", "", "", "L", "R", "U")), rnd.random() < often
    return play


WATER, TRIM, LIGHT, WARM, LID = range(5)


def checks(scale):
    results = []

    def ok(cond, text):
        results.append((bool(cond), text))

    longest = {}

    def case(name, rows, gens, play, seed, want=lambda s: True, light=22, warm=None, lapse=False):
        cart = Cart()
        if lapse:
            cart.poke("lab", 0x80)
        model = mm.Jar()
        if rows is not None:
            cart.sow(rows, light)
            model.rows = list(rows[:mm.H])
        if warm is not None:
            cart.poke("warm", warm)
        wrong, seen = follow(cart, model, gens * scale, play, seed)
        f = seen["frames"]
        pace = f"{60 * (len(f) - 1) / (f[-1] - f[0]):.1f} a second" if len(f) > 1 else "?"
        care = ", ".join(f"{seen[k]} {n}" for k, n in (("water", "drops"), ("trim", "cuts"), ("lid", "lids")) if seen[k])
        ok(not wrong and want(seen),
           f"{name}: " + (wrong if wrong else f"{len(f)} generations the same, {pace}, up to {seen['cells']} cells, "
                          f"{seen['spores']} spores, {'/'.join(sorted(seen['moods']))}"
                          + (f", {care}" if care else "")
                          + (f", {seen['watered']} cells watered in" if seen["watered"] else "")
                          + (f", {seen['cut']} cut" if seen["cut"] else "")))
        for k, v in cart.longest.items():
            longest[k] = max(longest.get(k, 0), v)
        cart.lab.finish(results)
        ok(not cart.lab.m.timer_overruns, f"{name}: no work ran past the end of its time {cart.lab.m.timer_overruns[:3]}")

    case("the spore a new jar starts from, left alone", None, 250, still, 1)
    case("the spore, with the stick and fire at random", None, 250, wander, 2)
    case("watered", None, 250, gardener([WATER]), 11, lambda s: s["water"] > 20 and s["watered"] > 20)
    case("a soup, trimmed", soup(12, 0.25), 150, gardener([TRIM]), 12, lambda s: s["trim"] > 100 and s["cut"] > 100)
    case("a soup with the lid worked", soup(13, 0.3, 0, 30), 150, gardener([LID, LIGHT]), 13,
         lambda s: s["lid"] > 5 and len(s["lids"]) == 2)
    case("every tool", soup(14, 0.12), 300, gardener([WATER, TRIM, LIGHT, LID, WATER]), 14,
         lambda s: min(s["water"], s["trim"], s["lid"]) > 0 and len(s["lights"]) > 3)
    case("drops at the walls, the mouth and the floor", soup(15, 0.5), 120,
         lambda rnd, cart: (cart.poke("curx", rnd.choice((0, 1, 2, 11, 12, 35, 36, 45, 46, 47))),
                            cart.poke("cury", rnd.choice((0, 1, 2, 4, 5, 10, 59, 60, 61))),
                            cart.poke("tool", rnd.choice((WATER, TRIM))) if not cart.z("cjob") else None,
                            ("", rnd.random() < 0.6))[3], 15, lambda s: s["water"] > 5 and s["trim"] > 20)
    case("four gliders, the light at the mouth", gliders(), 150, still, 3, lambda s: s["spores"] >= 1, light=4)
    case("a thick soup", soup(4, 0.35), 120, wander, 4, lambda s: "BOILING" in s["moods"])
    case("a soup in the dark under a high light", soup(5, 0.3, 40), 200, still, 5, light=4)
    case("noise in the air and the neck", soup(6, 0.5, 0, 14), 120, wander, 6, lambda s: s["spores"] >= 1)
    case("a jar full to the glass", soup(8, 1.0), 40, wander, 8)
    case("a checked jar, the busiest a row can be", [(0x555555555555 if y & 2 else 0xCCCCCCCCCCCC) & mm.jar_mask(48, True)[y]
                                                     for y in range(mm.H)], 40, still, 9)
    case("an empty jar", [0] * mm.H, 30, wander, 7, lambda s: s["moods"] == {"DEAD"})
    case("the spore in time lapse", None, 400, still, 30, lapse=True,
         want=lambda s: 60 * (len(s["frames"]) - 1) / (s["frames"][-1] - s["frames"][0]) > 10)
    case("a thick soup in time lapse", soup(4, 0.35), 150, still, 31, lapse=True)
    for w, per_second in enumerate((1.0, 2.0, 4.0)):
        case(f"the spore at warmth {w + 1}", None, 40, still, 20 + w, warm=w,
             want=lambda s: abs(60 * (len(s["frames"]) - 1) / (s["frames"][-1] - s["frames"][0]) - per_second) < 0.15)

    engine = ("begin", "row", "score", "air", "wait")
    care = ("", "water", "trim", "lid")
    jobs = []
    for (who, k), v in sorted(longest.items()):
        name = engine[k] if who == "engine" else care[k]
        limit = cart_limit("ROW_TICKS" if name == "row" else "ENGINE_TICKS" if who == "engine" else "CARE_TICKS")
        jobs.append((v <= limit, f"{name} {v}/{limit}"))
    ok(all(good for good, _ in jobs) and len(jobs) == 8,
       "the longest jobs of the engine and the care, in cycles, and their limits: " + ", ".join(t for _, t in jobs))
    return results


def cart_limit(name):
    """The most a job may take: what the ticks it waits for promise, less one
    tick and less another for the call into the job's slice."""
    from labtest import vcs
    return (vcs.symbols(os.path.join(jc.BUILD, "agar.sym"))[name] - 2) * 64


if __name__ == "__main__":
    report(checks(10 if "--long" in sys.argv else 1))
