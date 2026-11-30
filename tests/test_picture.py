"""The jar's picture, dot for dot.

    python3 tests/test_picture.py

The test card ROM runs in the atari-2600 skill's emulator (6502.ts, whose
TIA draws the screen), and the 160 by 128 dots of the jar in its screenshot
are compared with what the rule book says should be there. Set ATARI_CHECK
to the path of check.mjs if it is not in the usual place. Without it this
test says so and passes nothing.
"""
import os
import subprocess
import sys
import tempfile

import jarcart as jc
import moss_model as mm
from labtest import report

CHECK = os.environ.get("ATARI_CHECK", os.path.expanduser("~/.claude/skills/atari-2600/scripts/check.mjs"))
TOP = 16                                    # the screenshot's line of the jar's first scanline
RGB = {"sky": (0x00, 0x1C, 0x88), "lit": (0x50, 0x59, 0x16), "dark": (0, 0, 0),
       "glass": (0x65, 0xA0, 0xE1), "moss": (0x6F, 0xD2, 0x6F)}


def expected(planes, light, lid_open):
    """-> {(x, line): class} for the jar's 128 scanlines, less the cursor.

    The kernel writes the background and the glass on a row's second line, so
    the light sits one scanline below its row. The glass table is made for
    that (tools/make_tables.py, drawn). The floor is three lines. A cell is
    expected wherever the rule book has one, so glass over a cell fails."""
    out = {}
    for line in range(128):
        row = line // 2
        above = (line - 1) // 2
        if line == 0:
            back, glass = "sky", 0
        elif line <= 124:
            back, glass = jc.bk_class(above, light), jc.pf2(above, lid_open) if line < 124 else 0
        else:
            back, glass = "dark", 0
        if line in (124, 125, 126):
            glass = 0xFE
        for x in range(160):
            c = x - 56
            if line < 124 and 0 <= c < 48 and (planes[line % 2][row] >> (47 - c)) & 1:
                out[x, line] = "moss"
                continue
            block = min(x // 4, 39 - x // 4)
            if 12 <= block <= 19 and (glass >> (block - 12)) & 1:
                out[x, line] = "glass"
            else:
                out[x, line] = back
    return out


def shoot(folder, frames, *presses):
    png = os.path.join(folder, f"{frames}.png")
    cmd = ["node", CHECK, os.path.join(jc.BUILD, "agar-card.bin"), "--cart", "3E",
           "--frames", str(frames), "--png", png, "--watch", "curx,cury,light,elid,tool"]
    cmd[3:3] = []
    for p in presses:
        cmd += p.split()
    run = subprocess.run(cmd, capture_output=True, text=True, cwd=folder)
    if not os.path.exists(png):
        raise SystemExit(run.stdout + run.stderr)
    state = {}
    for line in run.stdout.splitlines():
        words = line.split()
        if len(words) >= 5 and words[0] == "frame" and words[-2] == "->":
            state[words[2]] = int(words[-1])
    return png, state


def compare(png, state, rows):
    from PIL import Image
    image = Image.open(png).convert("RGB")
    assert image.width % 160 == 0, f"the screenshot is {image.width} wide"
    wide, tall = image.width // 160, 2      # the checker draws a clock 4 wide and a line 2 tall
    lid_open = not state.get("elid", 0)
    mask = mm.jar_mask(48, lid_open)       # the lid empties the rows under it
    want = expected([[r & m for r, m in zip(plane, mask)] for plane in rows], state["light"], lid_open)
    in_strip = state.get("tool", 0) & 0x80
    cursor = set() if in_strip else {(56 + state["curx"], 2 * state["cury"] + n) for n in (0, 1)}
    wrong, lit = [], 0
    for (x, line), what in want.items():
        got = image.getpixel((x * wide, (TOP + line) * tall))
        if (x, line) in cursor and got == RGB["glass"] and what != "glass":
            lit += 1
            continue
        if got != RGB[what]:
            wrong.append((x, line, what, got))
    return wrong, lit


# Down past the floor into the strip, by frame 140.
STRIP = "--tap down@40-200"


def along(first, steps):
    """`steps` pushes to the right, twenty frames apart."""
    return " ".join(f"--tap right@{first + 20 * n}" for n in range(steps))


def checks():
    results = []
    rows = jc.card_planes()
    sun, lid = mm.TOOLS.index("LIGHT"), mm.TOOLS.index("LID")
    shots = [("as it starts", 200, (), True),
             ("with the light brought up to the cursor", 420,
              (STRIP, along(220, sun), "--tap up@260", "--tap up@290-370", "--tap fire@390-400"), True),
             ("with the lid on, the cursor down in the strip", 340,
              (STRIP, along(220, lid), "--tap fire@300"), False),
             ("with the cursor in the bottom right corner and the light low", 460,
              (STRIP, along(220, sun), "--tap up@260", "--tap right@290-420", "--tap fire@430-440"), True)]
    with tempfile.TemporaryDirectory() as folder:
        for name, first, presses, in_jar in shots:
            blinks = set()
            for frames in (first, first + 8):   # eight frames apart: the cursor on, and off
                png, state = shoot(folder, frames, *presses)
                wrong, lit = compare(png, state, rows)
                blinks.add(lit)
                results.append((not wrong, f"{name}, frame {frames}: all 20,480 dots of the jar are right, moss and mites"
                                + (f"; NOT: {len(wrong)} wrong, first {wrong[:3]}" if wrong else "")))
            where = f"light {state['light']}, cursor {state['curx']},{state['cury']}"
            results.append((blinks == ({0, 2} if in_jar else {0}),
                            f"{name} ({where}): " + ("the cursor is two lines at its cell, and blinks" if in_jar
                                                     else "no cursor in the jar") + f" {sorted(blinks)}"))
    return results


if __name__ == "__main__":
    if not os.path.exists(CHECK):
        print(f"SKIPPED: no emulator at {CHECK}. The picture is NOT checked.")
        sys.exit(0)
    report(checks())
