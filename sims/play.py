"""Moss in a jar: play it.

    python3 play.py                  a new jar of LIFE moss
    python3 play.py --kind MAZE      another kind (see moss_model.KINDS)
    python3 play.py --code XXXX...   grow a jar from a spore's code
    python3 play.py --wide           the 96 wide jar, to compare

Keys
    arrows         the joystick
    space          fire: use the tool
    1 to 6         jump to a tool: water, trim, light, warm, lid, code
    C              show the jar's code, and print it here
    K              type a code in and grow it
    N              a new jar of the same kind
    [ and ]        a new jar of the kind before or after
    F              hold to run eight times as fast
    P              pause
    Q or Esc       quit

On the cartridge the stick does everything: push down past the floor of the
jar into the strip of tools, left and right to choose, up to go back.

The window is the console's whole screen, 160 colour clocks across. A cell
is one clock wide and two lines tall, near enough square on a television.
The glass would be playfield, the light a change of background colour, the
moss the 48 pixel sprite picture. The panel under the screen is for
playtesting and would not be on the cartridge.

It needs only Python and the Tk that comes with it.
"""

import argparse
import glob
import os
import sys


def _find_tcl():
    """In a virtual environment made by uv, Tk looks for its own files in the
    wrong folder. Point it at the Python it came from."""
    for var, pattern, marker in (("TCL_LIBRARY", "tcl8*", "init.tcl"), ("TK_LIBRARY", "tk8*", "tk.tcl")):
        if var in os.environ:
            continue
        for folder in sorted(glob.glob(os.path.join(sys.base_prefix, "lib", pattern))):
            if os.path.exists(os.path.join(folder, marker)):
                os.environ[var] = folder
                break


_find_tcl()
import tkinter as tk  # noqa: E402
from tkinter import simpledialog  # noqa: E402

import moss_model as mm  # noqa: E402
from moss_model import AIR, BASE, FPS, H, KINDS, TOOLS, Jar, decode  # noqa: E402

SCREEN_W = 160
TEXT_ROWS = 16
SKY = "#1c2c4c"
DARK = "#0c100c"
LIT = "#2c3418"
GLASS = "#7c9cb0"
MOSS = "#7cd05c"
CURSOR = "#ffffff"
TEXT = "#d0d0d0"
ICONS = {"WATER": "WAT", "TRIM": "TRM", "LIGHT": "LIT", "WARM": "WRM", "LID": "LID", "CODE": "COD"}
FACES = {"DEAD": "x_x", "ASLEEP": "-_-", "CONTENT": "^_^", "BOILING": "@_@"}


class App:
    def __init__(self, jar, scale):
        self.jar, self.s = jar, scale
        self.keys, self.paused = set(), False
        self.root = tk.Tk()
        self.root.title("Moss in a jar")
        self.root.configure(bg="black")
        self.cv = tk.Canvas(self.root, width=SCREEN_W * scale, height=(H + TEXT_ROWS) * scale,
                            bg="black", highlightthickness=0)
        self.cv.pack()
        self.panel = tk.Label(self.root, font=("Menlo", 12), fg=TEXT, bg="black", justify="left", anchor="w")
        self.panel.pack(fill="x", padx=8, pady=6)
        self.root.bind("<KeyPress>", self.down)
        self.root.bind("<KeyRelease>", lambda e: self.keys.discard(e.keysym.lower()))
        self.tick()

    def new(self, jar):
        self.jar = jar
        self.keys.clear()

    def down(self, e):
        k = e.keysym.lower()
        self.keys.add(k)
        j = self.jar
        if k in ("q", "escape"):
            self.root.destroy()
        elif k == "p":
            self.paused = not self.paused
        elif k in "123456" and len(k) == 1:
            j.tool, j.in_strip = int(k) - 1, False
        elif k == "c":
            j._show_code()
            print(f"{KINDS[j.kind]} gen {j.gen}: {j.code_shown}")
        elif k == "k":
            code = simpledialog.askstring("Grow a spore", "Code (12 characters):", parent=self.root)
            self.keys.clear()
            if code and decode(code):
                self.new(Jar(code, width=j.W))
            elif code:
                print(f"refused: {code}")
        elif k == "n":
            self.new(Jar(kind=j.kind, width=j.W))
        elif k in ("bracketleft", "bracketright"):
            step = 1 if k == "bracketright" else -1
            self.new(Jar(kind=(j.kind + step) % len(KINDS), width=j.W))

    def joy(self):
        k = self.keys
        return ((0x80 if "right" in k else 0) | (0x40 if "left" in k else 0) |
                (0x20 if "down" in k else 0) | (0x10 if "up" in k else 0))

    def tick(self):
        if not self.paused:
            for _ in range(8 if "f" in self.keys else 1):
                self.jar.frame(self.joy(), "space" in self.keys)
        self.draw()
        self.root.after(1000 // FPS, self.tick)

    def draw(self):
        cv, s, j = self.cv, self.s, self.jar
        cv.delete("all")
        x0 = (SCREEN_W - j.W) // 2

        def box(x, y, w, h, colour):
            cv.create_rectangle(x * s, y * s, (x + w) * s, (y + h) * s, fill=colour, outline=colour)

        box(0, H, SCREEN_W, TEXT_ROWS, "black")
        # the background, a colour a row: sky above the mouth, light, dark
        for y in range(H):
            box(0, y, SCREEN_W, 1, SKY if y < AIR else LIT if j.lit(y) else DARK)
        # the glass, in blocks of four clocks as the playfield draws it
        for y in range(AIR, H):
            for bx in range(SCREEN_W // 4):
                cx = bx * 4 - x0
                if y >= BASE or mm_block(j, y, cx):
                    continue
                if any(mm_block(j, yy, cx + dx) for yy in (y - 1, y, y + 1) for dx in (-4, 0, 4)):
                    box(bx * 4, y, 4, 1, GLASS)
            if y >= BASE:
                for bx in range(SCREEN_W // 4):
                    cx = bx * 4 - x0
                    if -4 <= cx < j.W + 4:
                        box(bx * 4, y, 4, 1, GLASS)
        # the moss
        for y in range(H):
            row = j.rows[y]
            x = 0
            while row and x < j.W:
                if (row >> (j.W - 1 - x)) & 1:
                    run = x
                    while x < j.W and (row >> (j.W - 1 - x)) & 1:
                        x += 1
                    box(x0 + run, y, x - run, 1, MOSS)
                else:
                    x += 1
        # the cursor, the ball, blinking
        if not j.in_strip and (j.frames // 8) % 2 == 0:
            box(x0 + j.cursor[0], j.cursor[1], 1, 1, CURSOR)

        # the two text lines
        strip = " ".join(f"[{ICONS[t]}]" if i == j.tool and j.in_strip else
                         f"<{ICONS[t]}>" if i == j.tool else f" {ICONS[t]} "
                         for i, t in enumerate(TOOLS))
        line1 = f"{strip}  {FACES[j.mood()]}"
        if j.show_code:
            line2 = f"SPORE {j.code_shown}"
        else:
            line2 = (f"SPORES {j.spores:02d}  W{j.warm + 1}  " + "o" * j.drops + "." * (mm.WATER_MAX - j.drops)
                     + ("  LID" if not j.lid_open else ""))
        font = ("Menlo", max(8, s * 3), "bold")
        cv.create_text(SCREEN_W * s // 2, (H + 4) * s, text=line1, fill=TEXT, font=font)
        cv.create_text(SCREEN_W * s // 2, (H + 12) * s, text=line2, fill=TEXT, font=font)

        self.panel.config(text=(
            f"{KINDS[j.kind]:10s} gen {j.gen:5d}   cells {j.population():4d}   changes {j.changes():4d}/gen   "
            f"{j.mood():7s}\n"
            f"spores {j.spores}  lost {j.lost}   age {j.age}   {j.gens_per_second_x10() / 10:.1f} gen/s "
            f"(the cartridge's, estimated)   tool {TOOLS[j.tool]}{'  PAUSED' if self.paused else ''}"))


def mm_block(j, y, cx):
    """Is any cell of the four columns from cx on row y inside the jar?"""
    if not (0 <= y < H) or cx + 4 <= 0 or cx >= j.W:
        return False
    lo, hi = max(0, cx), min(j.W, cx + 4)
    return bool(j.mask[y] & mm.span(j.W, lo, hi))


def snapshot(jar, path, scale=5):
    """Save the screen as a picture, through PostScript and ImageMagick."""
    import subprocess
    import tempfile
    app = App(jar, scale)
    app.paused = True
    app.draw()
    app.root.update()
    with tempfile.NamedTemporaryFile(suffix=".eps") as f:
        app.cv.postscript(file=f.name, colormode="color")
        subprocess.run(["magick", "-density", "100", f.name, path], check=True)
    app.root.destroy()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--kind", default="LIFE", choices=KINDS)
    ap.add_argument("--code")
    ap.add_argument("--wide", action="store_true")
    ap.add_argument("--scale", type=int, default=5)
    a = ap.parse_args()
    width = 96 if a.wide else 48
    jar = Jar(a.code, width=width) if a.code else Jar(kind=KINDS.index(a.kind), width=width)
    App(jar, a.scale).root.mainloop()


if __name__ == "__main__":
    main()
