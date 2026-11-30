"""The picture for the documents: the cartridge in the atari-2600 skill's
emulator, two frames in a row laid together, which is what the eye sees of
the flickering words under the jar.

    python3 tools/shot.py [frame] [output.png]
"""
import os
import subprocess
import sys
import tempfile

from PIL import Image, ImageChops

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CHECK = os.environ.get("ATARI_CHECK", os.path.expanduser("~/.claude/skills/atari-2600/scripts/check.mjs"))


def main():
    frame = int(sys.argv[1]) if len(sys.argv) > 1 else 2400
    out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, "docs", "img", "cartridge-jar.png")
    with tempfile.TemporaryDirectory() as folder:
        shots = []
        for n in (frame, frame + 1):
            png = os.path.join(folder, f"{n}.png")
            subprocess.run(["node", CHECK, os.path.join(ROOT, "build", "agar.bin"), "--cart", "3E",
                            "--frames", str(n), "--png", png], check=True, capture_output=True, cwd=folder)
            shots.append(Image.open(png).convert("RGB"))
    ImageChops.lighter(*shots).save(out)
    print(out)


if __name__ == "__main__":
    main()
