// The rules for Agar's breeding lab and arena, the prototype of 2026-12-01.
// No window here: sims/arena.html draws it and sims/test_arena.js checks it.
// Every chance is a fraction with a power of two below it, as the console would use.
(function (root) {
"use strict";

const W = 48, H = 60, CELLS = W * H;
const TRAITS = ["SPR", "BIT", "ARM", "LIF"];
const TRAIT_NAMES = ["Spread", "Bite", "Armour", "Life"];
const MIN = 1, MAX = 5, BUDGET = 12;   // four traits of 1 to 5, always adding up to 12
const CELL = 0, MITE = 1;
const KIND_NAMES = ["CELL", "MITE"];

// Spread: the chance a strain takes an empty cell beside it in a generation.
const SPREAD = [1 / 16, 1 / 8, 3 / 16, 1 / 4, 3 / 8];
// A cell touching an enemy is attacked once a generation. The chance it falls is
// ATTACK[bite - armour + 4]. A cell kills what it beats; a mite eats it and breeds there.
const ATTACK = [1 / 128, 1 / 64, 1 / 32, 1 / 16, 1 / 8, 3 / 16, 1 / 4, 3 / 8, 1 / 2];
// Life: the chance a cell dies of age in a generation. Mites age MITE_AGE times as fast.
// Ageing is harsh on purpose: gentler, and Life was worth nothing, since a strain regrew its dead.
const AGE = [3 / 8, 1 / 4, 1 / 8, 1 / 16, 1 / 32];
const MITE_AGE = 1;
// How full each strain's home is at the start.
const DENSITY = 0.15;
// Chosen on 2026-12-01 from eight sets of tables, each run with all 170 strains against
// random others (docs/decisions.md, 36). With these no trait level is worth much more than
// another, cells and mites win about as often, and the best strains win about 4 in 5.
// The tables the arena reads, gathered so the balance checks can try others.
// With tools, what a strain's lamp does where it shines. "boost": the strain spreads LAMP_BOOST
// levels faster there, up to the end of BOOSTED. "gate": the strain can gain cells only there.
const LIGHT = "boost", LAMP_BOOST = 2;
const BOOSTED = [1 / 16, 1 / 8, 3 / 16, 1 / 4, 3 / 8, 1 / 2, 5 / 8];
const T = { SPREAD, ATTACK, AGE, MITE_AGE, DENSITY, LIGHT, LAMP_BOOST, BOOSTED };

// Luck: the same for the same seed, generation, cell and question, so a match can be replayed.
function luck(seed, step, i, k) {
  let h = seed ^ Math.imul(step + 1, 0x9E3779B1) ^ Math.imul(i + 7, 0x85EBCA6B) ^ Math.imul(k + 3, 0xC2B2AE35);
  h = Math.imul(h ^ (h >>> 16), 0x7FEB352D); h = Math.imul(h ^ (h >>> 15), 0x846CA68B);
  return ((h ^ (h >>> 16)) >>> 0) / 4294967296;
}
// The dice for the lab: wild samples, crosses and mutations.
function mulberry32(seed) {
  let a = seed >>> 0;
  return function () {
    a = (a + 0x6D2B79F5) >>> 0;
    let t = a;
    t = Math.imul(t ^ (t >>> 15), t | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

// ---- strains

const sum = t => t.reduce((a, b) => a + b, 0);
function valid(s) {
  return s && (s.kind === CELL || s.kind === MITE) && s.t.length === 4 &&
    s.t.every(v => Number.isInteger(v) && v >= MIN && v <= MAX) && sum(s.t) === BUDGET &&
    Number.isInteger(s.gen) && s.gen >= 0 && s.gen <= 15;
}
// Bring the traits back to the budget a point at a time, on random traits.
function repair(t, rnd) {
  while (sum(t) > BUDGET) { const k = t.map((v, i) => v > MIN ? i : -1).filter(i => i >= 0); t[k[Math.floor(rnd() * k.length)]]--; }
  while (sum(t) < BUDGET) { const k = t.map((v, i) => v < MAX ? i : -1).filter(i => i >= 0); t[k[Math.floor(rnd() * k.length)]]++; }
  return t;
}
// A wild sample: every trait at 1, then the rest of the budget a point at a time. One in three is a mite.
function wild(rnd) {
  return { kind: rnd() < 1 / 3 ? MITE : CELL, t: repair([MIN, MIN, MIN, MIN], rnd), gen: 0 };
}
// A mutation moves one point from one trait to another, so the budget holds.
function mutateTrait(t, k, rnd) {
  const up = rnd() < 0.5;
  const others = [0, 1, 2, 3].filter(j => j !== k && (up ? t[j] > MIN : t[j] < MAX));
  if ((up ? t[k] >= MAX : t[k] <= MIN) || !others.length) return false;
  const j = others[Math.floor(rnd() * others.length)];
  t[k] += up ? 1 : -1; t[j] += up ? -1 : 1;
  return true;
}
// A cross: each trait from one parent or the other, back to the budget, then each trait
// may mutate at `rate`, and the kind may flip at half of it.
function cross(a, b, rate, rnd) {
  const t = a.t.map((v, i) => rnd() < 0.5 ? v : b.t[i]);
  repair(t, rnd);
  const mutated = [];
  for (let k = 0; k < 4; k++) if (rnd() < rate && mutateTrait(t, k, rnd)) mutated.push(TRAITS[k]);
  let kind = rnd() < 0.5 ? a.kind : b.kind;
  if (rnd() < rate / 2) { kind = 1 - kind; mutated.push("KIND"); }
  return { kind, t, gen: Math.min(15, Math.max(a.gen, b.gen) + 1), mutated };
}

// ---- codes: 17 bits of strain then 8 of check, as five characters of 32.
// The check is a CRC-8 over the 17 bits in the order they are written, so any error within
// 8 bits in a row, and so any one character mistyped, is always caught.

const ALPHABET = "23456789ABCDEFGHJKLMNPQRSTUVWXYZ";
function crc8(value, nbits) {
  let c = 0;
  for (let i = nbits - 1; i >= 0; i--) {
    const top = ((c >> 7) ^ (value >> i)) & 1;
    c = (c << 1) & 0xFF;
    if (top) c ^= 0x07;
  }
  return c;
}
function encode(s) {
  let bits = s.kind;
  s.t.forEach((v, i) => { bits |= (v - MIN) << (1 + 3 * i); });
  bits |= s.gen << 13;
  const full = bits * 256 + crc8(bits, 17);
  let out = "";
  for (let i = 4; i >= 0; i--) out += ALPHABET[Math.floor(full / 2 ** (5 * i)) % 32];
  return out;
}
// A code back to a strain, or null if it is mistyped.
function decode(code) {
  const c = String(code).toUpperCase().replace(/[\s-]/g, "");
  if (c.length !== 5) return null;
  let full = 0;
  for (const ch of c) { const v = ALPHABET.indexOf(ch); if (v < 0) return null; full = full * 32 + v; }
  const bits = Math.floor(full / 256), check = full % 256;
  if (crc8(bits, 17) !== check) return null;
  const s = { kind: bits & 1, t: [0, 1, 2, 3].map(i => ((bits >> (1 + 3 * i)) & 7) + MIN), gen: bits >> 13 };
  return valid(s) ? s : null;
}

// ---- the arena

// Two strains start top and bottom, so their lamps pull against each other. Three take a third
// each across, four a quarter each. Each home starts DENSITY full.
function home(n, x, y) {
  if (n === 2) return y < H / 2 ? 0 : 1;
  if (n === 4) return (x < W / 2 ? 0 : 1) + (y < H / 2 ? 0 : 2);
  return Math.min(n - 1, Math.floor(x * n / W));
}
// With tools, each of the two strains has a lamp, a band of LAMP_H rows. A strain gains cells,
// by spreading or by eating, only inside its own lamp's light. Without tools the jar is all light.
const LAMP_H = 20;
// Charges: what each player starts with, a new one every so many generations, and the most held.
const TOOLS = { feed: { start: 3, every: 50, most: 5 }, cut: { start: 2, every: 100, most: 3 }, shake: { start: 1, every: 0, most: 1 } };
function createArena(strains, seed, opts) {
  const n = strains.length, g = new Uint8Array(CELLS), tools = !!(opts && opts.tools) && n === 2;
  for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
    const i = y * W + x;
    if (luck(seed, -1, i, 0) < T.DENSITY) g[i] = home(n, x, y) + 1;
  }
  const a = { strains, n, seed, step: 0, g, history: [], uses: 0, lamps: null, charges: null, log: [] };
  if (tools) {
    a.lamps = [0, H - LAMP_H];
    a.charges = strains.map(() => ({ feed: TOOLS.feed.start, cut: TOOLS.cut.start, shake: TOOLS.shake.start }));
  }
  a.history.push(counts(a));
  return a;
}
const lit = (a, s, y) => !a.lamps || (y >= a.lamps[s] && y < a.lamps[s] + LAMP_H);
function counts(a) {
  const c = new Array(a.n).fill(0);
  for (const v of a.g) if (v) c[v - 1]++;
  return c;
}
function step(a) {
  const old = a.g, next = new Uint8Array(CELLS), st = a.strains, n = a.n, seed = a.seed, gen = a.step;
  const pick = [0, 0, 0, 0], gate = !!a.lamps && T.LIGHT === "gate", boost = !!a.lamps && T.LIGHT === "boost";
  for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
    const i = y * W + x;
    let present = 0;
    for (let dy = -1; dy <= 1; dy++) {
      const yy = y + dy;
      if (yy < 0 || yy >= H) continue;
      for (let dx = -1; dx <= 1; dx++) {
        const xx = x + dx;
        if ((!dx && !dy) || xx < 0 || xx >= W) continue;
        present |= 1 << old[yy * W + xx];
      }
    }
    present &= ~1;
    const v = old[i];
    if (!v) {
      // Who can take this empty cell: a cell strain beside it, or a mite beside it with prey
      // beside it too. Under a gating light, only in its own light.
      let m = 0;
      for (let s = 1; s <= n; s++)
        if (present & (1 << s) && (st[s - 1].kind === CELL || present & ~(1 << s)) && (!gate || lit(a, s - 1, y))) pick[m++] = s;
      if (m) {
        const s = pick[Math.floor(luck(seed, gen, i, 3) * m)], spr = st[s - 1].t[0] - 1;
        const chance = boost && lit(a, s - 1, y) ? T.BOOSTED[Math.min(T.BOOSTED.length - 1, spr + T.LAMP_BOOST)] : T.SPREAD[spr];
        if (luck(seed, gen, i, 2) < chance) next[i] = s;
      }
      continue;
    }
    const me = st[v - 1];
    const enemies = present & ~(1 << v);
    if (enemies) {
      let m = 0;
      for (let s = 1; s <= n; s++) if (enemies & (1 << s)) pick[m++] = s;
      const e = pick[Math.floor(luck(seed, gen, i, 3) * m)], foe = st[e - 1];
      // Under a gating light, a mite out of its light still kills what it beats, but cannot breed there.
      if (luck(seed, gen, i, 4) < T.ATTACK[foe.t[1] - me.t[2] + 4]) { next[i] = foe.kind === MITE && (!gate || lit(a, e - 1, y)) ? e : 0; continue; }
    }
    const age = T.AGE[me.t[3] - 1] * (me.kind === MITE ? T.MITE_AGE : 1);
    next[i] = luck(seed, gen, i, 6) < age ? 0 : v;
  }
  a.g = next; a.step++;
  if (a.charges) for (const c of a.charges) for (const k of ["feed", "cut"])
    if (a.step % TOOLS[k].every === 0) c[k] = Math.min(TOOLS[k].most, c[k] + 1);
  a.history.push(counts(a));
}

// ---- the tools. Each acts at once, between two generations, and returns whether it did anything.

function setLamp(a, s, y) {
  if (!a.lamps) return false;
  a.lamps[s] = Math.max(0, Math.min(H - LAMP_H, Math.round(y - LAMP_H / 2)));
  return true;
}
function useTool(a, s, tool, x, y) {
  if (tool === "lamp") return setLamp(a, s, y);
  if (!a.charges || !a.charges[s][tool]) return false;
  const k = 1e6 + a.uses, before = a.g;
  if (tool === "feed") {
    // A drop of food: about half the empty cells in a 5 by 5 square that have the strain within
    // two cells of them, as they were before the drop, become the strain.
    const g = before.slice();
    for (let yy = y - 2; yy <= y + 2; yy++) for (let xx = x - 2; xx <= x + 2; xx++) {
      if (xx < 0 || xx >= W || yy < 0 || yy >= H || before[yy * W + xx]) continue;
      let near = false;
      for (let dy = -2; dy <= 2 && !near; dy++) for (let dx = -2; dx <= 2; dx++) {
        const nx = xx + dx, ny = yy + dy;
        if (nx >= 0 && nx < W && ny >= 0 && ny < H && before[ny * W + nx] === s + 1) { near = true; break; }
      }
      if (near && luck(a.seed, k, yy * W + xx, 5) < 0.5) g[yy * W + xx] = s + 1;
    }
    a.g = g;
  } else if (tool === "cut") {
    // A 3 by 3 square cut clean, whoever is in it.
    const g = before.slice();
    for (let yy = y - 1; yy <= y + 1; yy++) for (let xx = x - 1; xx <= x + 1; xx++)
      if (xx >= 0 && xx < W && yy >= 0 && yy < H) g[yy * W + xx] = 0;
    a.g = g;
  } else if (tool === "shake") {
    // The jar is jolted: each band of 8 columns, a byte on the console, slides up or down 0 to 3 rows.
    // What slides past the top or the floor is lost.
    const g = new Uint8Array(CELLS);
    for (let b = 0; b < W / 8; b++) {
      const d = Math.floor(luck(a.seed, k, b, 7) * 7) - 3;
      for (let yy = 0; yy < H; yy++) {
        const from = yy - d;
        if (from < 0 || from >= H) continue;
        for (let xx = b * 8; xx < b * 8 + 8; xx++) g[yy * W + xx] = before[from * W + xx];
      }
    }
    a.g = g;
  } else return false;
  a.charges[s][tool]--; a.uses++;
  a.log.push({ step: a.step, s, tool, x, y });
  a.history[a.history.length - 1] = counts(a);
  return true;
}

// ---- the console's play: the same tools, by simple rules.

function consolePlay(a, s, length) {
  if (!a.lamps) return;
  const me = s + 1, own = new Array(H).fill(0), foe = new Array(H).fill(0);
  for (let i = 0; i < CELLS; i++) { const v = a.g[i]; if (v === me) own[Math.floor(i / W)]++; else if (v) foe[Math.floor(i / W)]++; }
  const near = (arr, y) => { let t = 0; for (let d = -2; d <= 2; d++) if (y + d >= 0 && y + d < H) t += arr[y + d]; return t; };
  // The lamp goes where the two strains meet, or failing that, over its own cells.
  let best = -1, bestY = -1;
  for (let y = 0; y < H; y++) { const v = Math.min(near(own, y), near(foe, y)); if (v > best) { best = v; bestY = y; } }
  if (best <= 0) {
    let n = 0, sum = 0;
    for (let y = 0; y < H; y++) { n += own[y]; sum += own[y] * y; }
    if (n) bestY = Math.round(sum / n); else bestY = -1;
  }
  if (bestY >= 0) setLamp(a, s, bestY);
  if ((a.step + 4 * s) % 8) return;   // the rest is thought about every 8 generations
  const total = own.reduce((p, q) => p + q, 0), theirs = foe.reduce((p, q) => p + q, 0);
  const c = a.charges[s];
  if (c.shake && a.step > length / 3 && total < 0.6 * theirs) { useTool(a, s, "shake", 0, 0); return; }
  if (c.cut) {
    // Cut where most of the enemy is, beside its own cells.
    let top = 0, at = null;
    for (let y = 1; y < H - 1; y++) for (let x = 1; x < W - 1; x++) {
      let them = 0, us = 0;
      for (let dy = -2; dy <= 2; dy++) for (let dx = -2; dx <= 2; dx++) {
        const nx = x + dx, ny = y + dy;
        if (nx < 0 || nx >= W || ny < 0 || ny >= H) continue;
        const v = a.g[ny * W + nx];
        if (Math.abs(dx) <= 1 && Math.abs(dy) <= 1 && v && v !== me) them++;
        if (v === me) us++;
      }
      if (us && them > top) { top = them; at = [x, y]; }
    }
    if (top >= 6) { useTool(a, s, "cut", at[0], at[1]); return; }
  }
  if (c.feed) {
    // Feed where it would fill most, inside its own light.
    let top = 0, at = null;
    for (let y = a.lamps[s] + 2; y < a.lamps[s] + LAMP_H - 2; y += 2) for (let x = 2; x < W - 2; x += 2) {
      let empty = 0, us = 0;
      for (let dy = -2; dy <= 2; dy++) for (let dx = -2; dx <= 2; dx++) {
        const v = a.g[(y + dy) * W + x + dx];
        if (!v) empty++; else if (v === me) us++;
      }
      const score = us ? empty : 0;
      if (score > top) { top = score; at = [x, y]; }
    }
    if (top >= 12) useTool(a, s, "feed", at[0], at[1]);
  }
}

// Over when one strain or none is left, or at the length. The winner is a strain's index, or -1 for a draw.
function verdict(a, length) {
  const c = a.history[a.history.length - 1], alive = c.map((v, i) => v ? i : -1).filter(i => i >= 0);
  if (alive.length === 1) return { over: true, winner: alive[0], why: "last one standing" };
  if (!alive.length) return { over: true, winner: -1, why: "nothing left alive" };
  if (a.step < length) return { over: false };
  const top = Math.max(...c), best = c.map((v, i) => v === top ? i : -1).filter(i => i >= 0);
  return { over: true, winner: best.length === 1 ? best[0] : -1, why: best.length === 1 ? "most cells at the end" : "a tie" };
}
// A whole match. opts.tools gives lamps and tools; opts.console lists the strains the console plays.
function run(strains, seed, length, opts) {
  const a = createArena(strains, seed, opts), players = (opts && opts.console) || [];
  let v = verdict(a, length);
  while (!v.over) {
    for (const s of players) consolePlay(a, s, length);
    v = verdict(a, length);
    if (v.over && a.step) break;
    step(a); v = verdict(a, length);
  }
  return { ...v, arena: a };
}

const API = { T, W, H, CELLS, TRAITS, TRAIT_NAMES, MIN, MAX, BUDGET, CELL, MITE, KIND_NAMES, SPREAD, ATTACK, AGE, MITE_AGE, DENSITY,
  ALPHABET, LAMP_H, TOOLS, luck, mulberry32, valid, repair, wild, cross, encode, decode, createArena, counts, step, lit,
  setLamp, useTool, consolePlay, verdict, run };
if (typeof module !== "undefined" && module.exports) module.exports = API; else root.Arena = API;
})(this);
