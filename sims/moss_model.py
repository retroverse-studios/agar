"""Agar, moss in a jar: the rules.

    python3 sims/moss_model.py          what a fresh jar of each kind does

No window and no floats. The jar moves a frame at a time, 60 a second, so
the cartridge can be checked against it later, frame by frame.

The jar is 48 cells across and 64 down, drawn without flicker. Every row of
cells is a whole number, column 0 in the top bit, the way the cartridge will
hold it in bytes. A generation is worked out on whole rows at once, the way
the cartridge will do it eight cells to a byte.

    rows 0-3     open air above the mouth. A cell that reaches row 0 has
                 left the jar: rows 0-3 are cleared and a spore is counted
    row 4        where the lid sits when it is on
    rows 4-9     the neck, MOUTH cells wide
    rows 10-13   the shoulders
    rows 14-61   the body, the full width
    rows 62-63   the glass floor

Light is a band of LIGHT_H rows that the player moves. The open air is
always lit. A cell can be born only in light. A live cell in the dark lives
by the rule as usual, but each generation it also dies with odds of one in
2 ** DARK_K. So the moss grows toward the light and fades away from it.

Everything here is a proposal for the Python version to test.
"""

FPS = 60
H = 64
AIR = 4                 # rows 0-3 are open air
BODY_TOP = 14
BASE = 62               # rows 62 and 63 are the glass floor
SCREEN_W = 160          # the console's screen, in colour clocks
MOUTH = 24              # the neck's width in cells
LIGHT_H = 32            # the light's height in rows
DARK_K = 7              # in the dark a cell dies with odds 1 in 2**DARK_K a generation
WATER_MAX = 4           # drops in the can
WATER_REFILL = 90       # frames for the can to gain a drop
WARM_FRAMES = (60, 30, 15)      # warmth 1 to 3: frames a generation takes at least. The
                                # cartridge cannot go faster than about 4 a second
WARM_START = 2                  # a new jar is at warmth 3
HISTORY = 8             # health is the cells changed over this many generations
CHANGED_MAX = 255       # and a generation counts no more than this: the cartridge keeps a byte
ASLEEP_BELOW = 12       # cells changed a generation, on average, below which it sleeps
BOILING_ABOVE = 120     # and above which it boils
TOOLS = ("WATER", "TRIM", "LIGHT", "WARM", "LID", "CODE")
MOODS = ("DEAD", "ASLEEP", "CONTENT", "BOILING")

# Cycles to work out one busy row, from the lab's measured Life engine
# (4,200 cycles for a row of 12 bytes), halved for a row of 6 bytes, and the
# cycles a frame leaves for work. Other rules cost about a third more, from
# B3/S23's second engine. These are estimates until the cartridge exists.
ROW_CYCLES = {48: 2300, 96: 4200}
OTHER_RULE_COST = 135   # per cent
FRAME_CYCLES = 7000

# Kinds of moss: rules from the Life family, as (born on, survives on).
# The candidates; sims/keeper.py says which of them can be kept.
RULES = {
    "LIFE":      ({3}, {2, 3}),
    "HIGHLIFE":  ({3, 6}, {2, 3}),
    "DRYLIFE":   ({3, 7}, {2, 3}),
    "PEDLIFE":   ({3, 8}, {2, 3}),
    "MOVE":      ({3, 6, 8}, {2, 4, 5}),
    "2X2":       ({3, 6}, {1, 2, 5}),
    "MAZE":      ({3}, {1, 2, 3, 4, 5}),
    "MAZECTRIC": ({3}, {1, 2, 3, 4}),
    "CORAL":     ({3}, {4, 5, 6, 7, 8}),
    "DAYNIGHT":  ({3, 6, 7, 8}, {3, 4, 6, 7, 8}),
    "AMOEBA":    ({3, 5, 7}, {1, 3, 5, 8}),
    "LONGLIFE":  ({3, 4, 5}, {5}),
}
KINDS = list(RULES)

# The R-pentomino in a 6 by 6 patch, the spore every new jar starts from.
R_PENTOMINO = ("......",
               "..##..",
               ".##...",
               "..#...",
               "......",
               "......")


# ---------------------------------------------------------------- randomness

def lfsr(s):
    """The lab's 16-bit shift register, one step."""
    carry = s & 1
    s >>= 1
    return s ^ 0xB400 if carry else s


def _noise_table():
    """256 bytes for the cartridge's ROM: each is eight steps of the shift
    register. Everything random in the jar comes from here."""
    s, out = 0xACE1, []
    for _ in range(256):
        for _ in range(8):
            s = lfsr(s)
        out.append(s & 0xFF)
    return out


NOISE = _noise_table()


_DARK = {}


def dark_table(k):
    """256 bytes for the cartridge's ROM: which cells fade this generation.
    Each of the eight bits is set in exactly 256 >> k of the bytes. A byte of
    a row reads one entry, and the place it reads from visits all 256 in any
    256 generations, so every cell in the dark dies exactly once in 2 ** k
    generations on average, whatever its column.

    The first version ORed k bytes of NOISE together. Those bytes are not
    independent, and half of all cells could never die."""
    if k not in _DARK:
        table = [0] * 256
        s = 0x1D0F
        for bit in range(8):
            left = 256 >> k
            while left:
                for _ in range(16):
                    s = lfsr(s)
                i = s & 0xFF
                if not table[i] & (1 << bit):
                    table[i] |= 1 << bit
                    left -= 1
        _DARK[k] = table
    return _DARK[k]


# ---------------------------------------------------------------- the jar's shape

def span(W, lo, hi):
    """A row with columns lo to hi-1 lit."""
    if hi <= lo:
        return 0
    return ((1 << (hi - lo)) - 1) << (W - hi)


def jar_mask(W, lid_open):
    """Which cells of each row are inside the jar, as a list of H rows."""
    full, half, m = W // 2, W // 2, MOUTH // 2
    mouth = span(W, full - m, full + m)
    rows = [0] * H
    for y in range(H):
        if y < AIR:
            rows[y] = mouth if lid_open else 0
        elif y == AIR:
            rows[y] = mouth if lid_open else 0
        elif y < 10:
            rows[y] = mouth
        elif y < BODY_TOP:
            h = m + (half - m) * (y - 9) // 4
            h -= h % 4
            rows[y] = span(W, full - h, full + h)
        elif y < BASE:
            rows[y] = span(W, 0, W)
    return rows


def glass(W, y, lid_open):
    """The glass on row y: the playfield blocks it lights. A block is four
    colour clocks wide, numbered 0 to 39 from the left of the screen. A
    block is glass if it touches the inside of the jar and holds none of it.
    With the lid on, that puts a bar across the neck."""
    x0 = (SCREEN_W - W) // 2
    mask = jar_mask(W, lid_open)

    def holds(yy, cx):
        if not (0 <= yy < H) or cx + 4 <= 0 or cx >= W:
            return False
        return bool(mask[yy] & span(W, max(0, cx), min(W, cx + 4)))

    if y < AIR:
        return []
    out = []
    for block in range(SCREEN_W // 4):
        cx = block * 4 - x0
        if y >= BASE:
            if -4 <= cx < W + 4:
                out.append(block)
        elif not holds(y, cx) and any(holds(yy, cx + dx) for yy in (y - 1, y, y + 1) for dx in (-4, 0, 4)):
            out.append(block)
    return out


def _eq_masks(W, counts):
    """For each count in counts, which bit planes must be set: a list of
    (count bits) for the adder's four planes."""
    return [tuple((k >> i) & 1 for i in range(4)) for k in sorted(counts)]


# ---------------------------------------------------------------- spore codes

ALPHABET = "23456789ABCDEFGHJKLMNPQRSTUVWXYZ"   # no 0, 1, I or O
CODE_LEN = 12


def crc8(value, nbits):
    """CRC-8, polynomial x^8 + x^2 + x + 1, over the top nbits of value,
    first bit first. It catches every error confined to 8 bits in a row,
    so every code with one character changed is refused."""
    c = 0
    for i in range(nbits - 1, -1, -1):
        bit = (value >> i) & 1
        top = (c >> 7) & 1
        c = (c << 1) & 0xFF
        if top ^ bit:
            c ^= 0x07
    return c


def encode(kind, age_units, spores, patch):
    """60 bits: kind 4, age 6, spores 6, the patch 36, the check 8."""
    v = (kind & 15)
    v = (v << 6) | min(age_units, 63)
    v = (v << 6) | min(spores, 63)
    v = (v << 36) | (patch & ((1 << 36) - 1))
    v = (v << 8) | crc8(v, 52)
    return "".join(ALPHABET[(v >> (5 * (CODE_LEN - 1 - i))) & 31] for i in range(CODE_LEN))


def decode(code):
    """The other way. -> dict, or None if the code is refused."""
    code = code.strip().upper().replace(" ", "")
    if len(code) != CODE_LEN or any(ch not in ALPHABET for ch in code):
        return None
    v = 0
    for ch in code:
        v = (v << 5) | ALPHABET.index(ch)
    data = v >> 8
    if crc8(data, 52) != v & 0xFF:
        return None
    kind = data >> 48
    if kind >= len(KINDS):
        return None
    return {"kind": kind,
            "age_units": (data >> 42) & 63,
            "spores": (data >> 36) & 63,
            "patch": data & ((1 << 36) - 1)}


def patch_from_text(lines):
    v = 0
    for line in lines:
        for ch in line:
            v = (v << 1) | (ch == "#")
    return v


# ---------------------------------------------------------------- the jar

class Jar:
    """One jar. Feed it frame(joy, fire) 60 times a second.

    joy uses the lab kit's bits: 0x80 right, 0x40 left, 0x20 down, 0x10 up.
    """

    def __init__(self, code=None, kind=0, width=48, all_lit=False):
        self.W = width
        self.full = (1 << width) - 1
        self.all_lit = all_lit          # for the checks: light everywhere, no fading
        if code is None:
            code = encode(kind, 0, 0, patch_from_text(R_PENTOMINO))
        d = decode(code)
        if d is None:
            raise ValueError(f"code refused: {code}")
        self.kind = d["kind"]
        self.set_rule(self.kind)
        self.rows = [0] * H
        self.lid_open = True
        self.mask = jar_mask(width, True)
        px, py = width // 2 - 3, 35
        for r in range(6):
            bits = (d["patch"] >> (6 * (5 - r))) & 63
            self.rows[py + r] = (bits << (width - px - 6)) & self.mask[py + r]
        self.light = py + 3 - LIGHT_H // 2
        self.age = d["age_units"] << 6
        self.spores = d["spores"]
        self.lost = 0
        self.gen = 0
        self.frames = 0
        self.wait = 0
        self.warm = WARM_START
        self.drops = WATER_MAX
        self.refill = 0
        self.history = []
        self.noise = 0
        self.water_noise = 0
        self.cursor = [width // 2, py + 3]
        self.tool = 0
        self.in_strip = False
        self.show_code = 0
        self.code_shown = ""
        self.last_joy = 0
        self.held = 0
        self.last_fire = False
        self.fire_held = 0
        self.cost = self._cost_frames()

    # ---- the rule

    def set_rule(self, kind):
        born, survive = RULES[KINDS[kind]]
        self.born = _eq_masks(self.W, born)
        self.survive = _eq_masks(self.W, survive)
        self.other_rule = KINDS[kind] != "LIFE"

    def lit(self, y):
        return self.all_lit or y < AIR or self.light <= y < self.light + LIGHT_H

    def keep(self, y):
        """Which cells of a dark row escape fading this generation: one byte
        of the dark table for each byte of the row."""
        nb = self.W // 8
        table = dark_table(DARK_K)
        v = 0
        for b in range(nb):
            v = (v << 8) | (~table[(self.noise + y * nb + b) & 255] & 0xFF)
        return v

    def step(self):
        """One generation."""
        W, full, old = self.W, self.full, self.rows
        new = [0] * H
        busy = 0
        for y in range(H):
            m = self.mask[y]
            A = old[y - 1] if y > 0 else 0
            C = old[y]
            B = old[y + 1] if y < H - 1 else 0
            if not m or not (A | B | C):
                continue
            busy += 1
            c = [0, 0, 0, 0]            # the neighbour count, as four bit planes
            for w in (A >> 1, A, (A << 1) & full, C >> 1, (C << 1) & full, B >> 1, B, (B << 1) & full):
                for i in range(4):
                    carry = c[i] & w
                    c[i] ^= w
                    w = carry
                    if not w:
                        break
            surv = 0
            for bits in self.survive:
                e = full
                for i in range(4):
                    e &= c[i] if bits[i] else ~c[i]
                surv |= e
            if self.lit(y):
                born = 0
                for bits in self.born:
                    e = full
                    for i in range(4):
                        e &= c[i] if bits[i] else ~c[i]
                    born |= e
                r = (C & surv) | (~C & born)
            else:
                r = C & surv & self.keep(y)
            new[y] = r & m
        mood = self.mood()
        if self.lid_open and new[0]:
            for y in range(AIR):
                new[y] = 0
            if mood == "CONTENT":
                self.spores += 1
            else:
                self.lost += 1
        changed = sum((a ^ b).bit_count() for a, b in zip(old, new))
        self.history = (self.history + [min(changed, CHANGED_MAX)])[-HISTORY:]
        self.rows = new
        self.gen += 1
        if mood == "CONTENT":
            self.age += 1
        self.noise = (self.noise + 97) & 255
        self.cost = self._cost_frames()

    def _cost_frames(self):
        """Frames the cartridge would need for the next generation, by the
        estimate at the top of this file."""
        busy = sum(1 for y in range(H) if self.mask[y] and
                   (self.rows[y] | (self.rows[y - 1] if y else 0) | (self.rows[y + 1] if y < H - 1 else 0)))
        cyc = busy * ROW_CYCLES[self.W]
        if self.other_rule:
            cyc = cyc * OTHER_RULE_COST // 100
        return max(1, -(-cyc // FRAME_CYCLES))

    # ---- health

    def population(self):
        return sum(r.bit_count() for r in self.rows)

    def mood(self):
        if not any(self.rows):
            return "DEAD"
        if not self.history:
            return "CONTENT"
        total, n = sum(self.history), len(self.history)
        if total < ASLEEP_BELOW * n:
            return "ASLEEP"
        if total > BOILING_ABOVE * n:
            return "BOILING"
        return "CONTENT"

    def changes(self):
        """Cells changed a generation, on average over the history."""
        return sum(self.history) // max(1, len(self.history))

    # ---- care

    def cell_span(self, x, y, r):
        """Rows y-r to y+r, columns x-r to x+r, as {row: bits}."""
        out = {}
        for yy in range(y - r, y + r + 1):
            if 0 <= yy < H:
                out[yy] = span(self.W, max(0, x - r), min(self.W, x + r + 1))
        return out

    def water_at(self, x, y):
        """A drop: about half the cells of the 5 by 5 square round x, y come
        alive, but only where a live cell is within two. An empty jar
        cannot be watered back to life."""
        if self.drops <= 0:
            return False
        self.drops -= 1
        full = self.full
        before = list(self.rows)        # the drop's own cells do not count as near
        for yy, sp in self.cell_span(x, y, 2).items():
            near = 0
            for dy in range(-2, 3):
                if 0 <= yy + dy < H:
                    near |= before[yy + dy]
            near = near | (near >> 1) | (near >> 2) | ((near << 1) & full) | ((near << 2) & full)
            v = 0
            for b in range(self.W // 8):
                v = (v << 8) | NOISE[(self.water_noise + b) & 255]
            self.water_noise = (self.water_noise + 7) & 255
            self.rows[yy] |= sp & near & v & self.mask[yy]
        return True

    def trim_at(self, x, y):
        """Clear the 3 by 3 square round x, y."""
        for yy, sp in self.cell_span(x, y, 1).items():
            self.rows[yy] &= ~sp & self.full

    def set_light(self, y):
        """Centre the light on row y."""
        self.light = max(AIR, min(BASE - LIGHT_H, y - LIGHT_H // 2))

    def set_lid(self, open_):
        self.lid_open = open_
        self.mask = jar_mask(self.W, open_)
        self.rows = [r & m for r, m in zip(self.rows, self.mask)]

    # ---- the spore

    def best_patch(self):
        """The 6 by 6 window with the most live cells, first from the top
        left on a tie. -> (patch bits, x, y)."""
        best = (-1, 0, 0, 0)
        for y in range(AIR, BASE - 5):
            for x in range(self.W - 5):
                bits, n = 0, 0
                for r in range(6):
                    row = (self.rows[y + r] >> (self.W - x - 6)) & 63
                    bits = (bits << 6) | row
                    n += row.bit_count()
                if n > best[0]:
                    best = (n, bits, x, y)
        return best[1], best[2], best[3]

    def code(self):
        patch, _, _ = self.best_patch()
        return encode(self.kind, self.age >> 6, self.spores, patch)

    # ---- one frame

    def frame(self, joy=0, fire=False):
        self.frames += 1
        new = joy & ~self.last_joy
        if joy and joy == self.last_joy:
            self.held += 1
        else:
            self.held = 0
        move = new or (joy and self.held >= 12 and self.held % 3 == 0)
        if move:
            self._move(joy)
        self.last_joy = joy

        press = fire and not self.last_fire
        self.fire_held = self.fire_held + 1 if fire else 0
        self.last_fire = fire
        if self.in_strip:
            if press and TOOLS[self.tool] == "CODE":
                self._show_code()
        elif fire:
            self._use(press)

        if self.show_code:
            self.show_code -= 1
        if self.drops < WATER_MAX:
            self.refill += 1
            if self.refill >= WATER_REFILL:
                self.refill = 0
                self.drops += 1
        self.wait += 1
        if self.wait >= max(WARM_FRAMES[self.warm], self.cost):
            self.wait = 0
            self.step()

    def _move(self, joy):
        x, y = self.cursor
        if self.in_strip:
            if joy & 0x80:
                self.tool = (self.tool + 1) % len(TOOLS)
            elif joy & 0x40:
                self.tool = (self.tool - 1) % len(TOOLS)
            elif joy & 0x10:
                self.in_strip = False
            return
        if joy & 0x80:
            x = min(self.W - 1, x + 1)
        if joy & 0x40:
            x = max(0, x - 1)
        if joy & 0x10:
            y = max(0, y - 1)
        if joy & 0x20:
            if y >= BASE - 1:
                self.in_strip = True
            y = min(BASE - 1, y + 1)
        self.cursor = [x, y]

    def _use(self, press):
        tool = TOOLS[self.tool]
        x, y = self.cursor
        if tool == "WATER" and (press or self.fire_held % 20 == 0):
            self.water_at(x, y)
        elif tool == "TRIM":
            self.trim_at(x, y)
        elif tool == "LIGHT":
            self.set_light(y)
        elif tool == "WARM" and press:
            self.warm = (self.warm + 1) % len(WARM_FRAMES)
        elif tool == "LID" and press:
            self.set_lid(not self.lid_open)
        elif tool == "CODE" and press:
            self._show_code()

    def _show_code(self):
        self.code_shown = self.code()
        self.show_code = FPS * 10

    # ---- for the checks and the window

    def cells(self):
        return {(x, y) for y in range(H) for x in range(self.W)
                if (self.rows[y] >> (self.W - 1 - x)) & 1}

    def put(self, x, y):
        self.rows[y] |= (1 << (self.W - 1 - x)) & self.mask[y]

    def gens_per_second_x10(self):
        return FPS * 10 // max(WARM_FRAMES[self.warm], self.cost)


if __name__ == "__main__":
    for k, name in enumerate(KINDS):
        j = Jar(kind=k)
        moods = {m: 0 for m in MOODS}
        for _ in range(FPS * 120):
            j.frame()
            if j.wait == 0:
                moods[j.mood()] += 1
        print(f"{name:10s} after two minutes untouched: gen {j.gen:4d}, {j.population():4d} cells, "
              f"{j.mood():7s}  asleep {moods['ASLEEP']:4d} content {moods['CONTENT']:4d} "
              f"boiling {moods['BOILING']:4d}  spores {j.spores} lost {j.lost}")
