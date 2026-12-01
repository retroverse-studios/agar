// Checks for the breeding lab and arena rules in arena_model.js. Run: node sims/test_arena.js
"use strict";
const A = require("./arena_model.js");

let failed = 0, passed = 0;
function check(name, ok, detail) {
  if (ok) { passed++; return; }
  failed++; console.log("FAIL:", name, detail === undefined ? "" : detail);
}

// Every strain the rules allow: two kinds, four traits of 1 to 5 adding to 12, 16 generations.
const all = [];
for (const kind of [A.CELL, A.MITE]) for (let a = 1; a <= 5; a++) for (let b = 1; b <= 5; b++) for (let c = 1; c <= 5; c++) {
  const d = A.BUDGET - a - b - c;
  if (d >= A.MIN && d <= A.MAX) for (let gen = 0; gen < 16; gen++) all.push({ kind, t: [a, b, c, d], gen });
}
check("170 strains of 16 generations", all.length === 170 * 16, all.length);

// Codes.
let roundTrip = 0, refused = 0, tried = 0;
const seen = new Set();
for (const s of all) {
  const code = A.encode(s), back = A.decode(code);
  seen.add(code);
  if (back && back.kind === s.kind && back.gen === s.gen && back.t.join() === s.t.join()) roundTrip++;
  for (let p = 0; p < 5; p++) for (const ch of A.ALPHABET) {
    if (ch === code[p]) continue;
    tried++;
    if (A.decode(code.slice(0, p) + ch + code.slice(p + 1)) === null) refused++;
  }
}
check("every code comes back as it went in", roundTrip === all.length, roundTrip);
check("no two strains share a code", seen.size === all.length, seen.size);
check("every code with one character changed is refused", refused === tried, `${refused} of ${tried}`);
check("lower case and spaces are accepted", A.decode(A.encode(all[99]).toLowerCase().replace(/^(..)/, "$1 ")) !== null);
check("a code of the wrong length is refused", A.decode("ABCD") === null && A.decode("ABCDEF") === null);
check("I, O, 0 and 1 are not in the alphabet", !/[IO01]/.test(A.ALPHABET) && A.ALPHABET.length === 32);
let random = 0, passing = 0;
const rnd = A.mulberry32(1);
for (let i = 0; i < 200000; i++) {
  let c = ""; for (let k = 0; k < 5; k++) c += A.ALPHABET[Math.floor(rnd() * 32)];
  random++; if (A.decode(c)) passing++;
}
check("few random strings pass", passing / random < 1 / 1000, `${passing} of ${random}`);

// Wild samples and crosses.
let wildOk = 0, mites = 0;
for (let i = 0; i < 10000; i++) { const w = A.wild(rnd); if (A.valid(w)) wildOk++; if (w.kind === A.MITE) mites++; }
check("wild samples are legal strains", wildOk === 10000, wildOk);
check("about one wild sample in three is a mite", mites > 3000 && mites < 3700, mites);

let crossOk = 0, fromParents = 0, mutated = 0, flips = 0;
for (let i = 0; i < 20000; i++) {
  const a = A.wild(rnd), b = A.wild(rnd), rate = [0, 1 / 16, 1 / 8, 1 / 4][i % 4], c = A.cross(a, b, rate, rnd);
  if (A.valid(c) && c.gen === Math.max(a.gen, b.gen) + 1) crossOk++;
  if (rate === 0 && c.mutated.length === 0 && (c.kind === a.kind || c.kind === b.kind)) fromParents++;
  if (rate === 1 / 4) { mutated += c.mutated.filter(m => m !== "KIND").length; flips += c.mutated.includes("KIND"); }
}
check("crosses are legal strains, a generation on", crossOk === 20000, crossOk);
check("at no mutation, nothing mutates", fromParents === 5000, fromParents);
// At 1 in 4 a trait mutates about once a cross (a few fail at the limits), and the kind flips 1 in 8.
check("at 1 in 4, about one trait mutates a cross", mutated > 4000 && mutated < 5200, mutated);
check("at 1 in 4, the kind flips about 1 cross in 8", flips > 500 && flips < 760, flips);
const p = { kind: A.CELL, t: [3, 3, 3, 3], gen: 4 };
check("two copies of one parent breed true at no mutation", A.cross(p, p, 0, rnd).t.join() === "3,3,3,3");
check("the generation stops at 15", A.cross({ ...p, gen: 15 }, p, 0, rnd).gen === 15);

// The arena.
const cell = { kind: A.CELL, t: [3, 3, 3, 3], gen: 0 }, mite = { kind: A.MITE, t: [3, 3, 3, 3], gen: 0 };
const r1 = A.run([cell, mite], 5, 120), r2 = A.run([cell, mite], 5, 120);
check("the same seed plays the same match", r1.arena.g.join() === r2.arena.g.join() && r1.winner === r2.winner);
const start = A.createArena([cell, mite], 9);
check("two strains start top and bottom", start.g.every((v, i) => !v || v === (Math.floor(i / A.W) < A.H / 2 ? 1 : 2)));
const four = A.createArena([cell, mite, cell, mite], 9);
check("four strains start in a quarter each", four.g.every((v, i) => {
  const x = i % A.W, y = Math.floor(i / A.W);
  return !v || v === 1 + (x < A.W / 2 ? 0 : 1) + (y < A.H / 2 ? 0 : 2);
}));
check("four strains all start alive", four.history[0].every(c => c > 50), four.history[0]);

// A mite alone has nothing to eat: it never takes an empty cell, so it only shrinks.
const alone = A.createArena([mite], 3);
let shrinks = true;
for (let i = 0; i < 60; i++) { const before = alone.history[alone.history.length - 1][0]; A.step(alone); if (alone.history[alone.history.length - 1][0] > before) shrinks = false; }
check("a mite alone never grows", shrinks);
const grower = A.createArena([cell], 3);
for (let i = 0; i < 60; i++) A.step(grower);
check("a cell alone fills its jar", grower.history[60][0] > grower.history[0][0] * 3, grower.history[60][0]);

// Nothing changes colour except by the rules: an empty cell takes a neighbour's strain, a filled
// cell keeps its strain, empties, or becomes a mite strain beside it.
const a = A.createArena([cell, mite, { ...cell, t: [5, 1, 1, 5] }, { ...mite, t: [1, 5, 5, 1] }], 21);
let legal = true;
for (let g = 0; g < 80 && legal; g++) {
  const old = a.g.slice(); A.step(a);
  for (let i = 0; i < A.CELLS && legal; i++) {
    const v = a.g[i]; if (!v || v === old[i]) continue;
    const x = i % A.W, y = Math.floor(i / A.W);
    let near = false;
    for (let dy = -1; dy <= 1; dy++) for (let dx = -1; dx <= 1; dx++) {
      const xx = x + dx, yy = y + dy;
      if ((dx || dy) && xx >= 0 && xx < A.W && yy >= 0 && yy < A.H && old[yy * A.W + xx] === v) near = true;
    }
    if (!near || (old[i] && a.strains[v - 1].kind !== A.MITE)) legal = false;
  }
}
check("cells only change by the rules", legal);


// Lamps and tools.
const t = A.createArena([cell, mite], 31, { tools: true });
check("with tools the lamps start over the homes", t.lamps[0] === 0 && t.lamps[1] === A.H - A.LAMP_H);
check("without tools there are no lamps", A.createArena([cell, mite], 31).lamps === null);
check("four strains get no tools", A.createArena([cell, mite, cell, mite], 31, { tools: true }).lamps === null);
check("a lamp stays in the jar", A.setLamp(t, 0, -9) && t.lamps[0] === 0 && A.setLamp(t, 0, 999) && t.lamps[0] === A.H - A.LAMP_H);
let inLight = true;
A.T.LIGHT = "gate";
const lamped = A.createArena([cell, { ...cell, t: [5, 1, 1, 5] }], 32, { tools: true });
for (let gen = 0; gen < 120; gen++) {
  A.setLamp(lamped, 0, 10 + (gen % 40)); A.setLamp(lamped, 1, 50 - (gen % 30));
  const old = lamped.g.slice(), lamps = lamped.lamps.slice(); A.step(lamped);
  for (let i = 0; i < A.CELLS; i++) {
    const v = lamped.g[i], y = Math.floor(i / A.W);
    if (v && v !== old[i] && !(y >= lamps[v - 1] && y < lamps[v - 1] + A.LAMP_H)) inLight = false;
  }
}
check("a strain gains cells only in its own light", inLight);
A.T.LIGHT = "boost";
// Under the boosting light, the default, a strain still grows in the dark, and grows faster in its light.
const lightTest = A.createArena([cell, cell], 34, { tools: true });
A.setLamp(lightTest, 0, 30); A.setLamp(lightTest, 1, 0);   // the top strain lights the front, the bottom one lights nothing of its own
let grownDark = 0;
for (let gen = 0; gen < 60; gen++) {
  const old = lightTest.g.slice(); A.step(lightTest);
  for (let i = 0; i < A.CELLS; i++) if (lightTest.g[i] === 2 && !old[i]) grownDark++;
}
const lc = A.counts(lightTest);
check("under the boosting light, cells still grow in the dark", grownDark > 100, grownDark);
check("the strain that lights the front pulls ahead", lc[0] > lc[1] * 1.2, lc.join());

const f = A.createArena([cell, mite], 33, { tools: true });
const fBefore = f.g.slice(), fed = A.useTool(f, 0, "feed", 20, 10);
let feedOk = true, gained = 0;
for (let i = 0; i < A.CELLS; i++) {
  if (f.g[i] === fBefore[i]) continue;
  const x = i % A.W, y = Math.floor(i / A.W);
  if (fBefore[i] || f.g[i] !== 1 || Math.abs(x - 20) > 2 || Math.abs(y - 10) > 2) feedOk = false; else gained++;
}
check("food fills empty cells of its own strain, in its square", fed && feedOk && gained > 0, gained);
check("food uses a charge", f.charges[0].feed === A.TOOLS.feed.start - 1);
const cut = A.useTool(f, 1, "cut", 20, 10);
let clean = true;
for (let y = 9; y <= 11; y++) for (let x = 19; x <= 21; x++) if (f.g[y * A.W + x]) clean = false;
check("a cut clears its square", cut && clean);
const sBefore = f.g.slice(); A.useTool(f, 0, "shake", 0, 0);
let shakeOk = true;
for (let b = 0; b < A.W / 8; b++) {
  let found = false;
  for (let d = -3; d <= 3 && !found; d++) {
    let same = true;
    for (let y = 0; y < A.H && same; y++) for (let x = b * 8; x < b * 8 + 8; x++) {
      const from = y - d, want = from < 0 || from >= A.H ? 0 : sBefore[from * A.W + x];
      if (f.g[y * A.W + x] !== want) { same = false; break; }
    }
    if (same) found = true;
  }
  if (!found) shakeOk = false;
}
check("a shake slides each band of 8 columns up or down", shakeOk);
check("there is one shake a match", !A.useTool(f, 0, "shake", 0, 0) && f.charges[0].shake === 0);
for (let i = 0; i < 3; i++) A.useTool(f, 1, "cut", 5, 5);
check("no charge, no cut", f.charges[1].cut === 0 && !A.useTool(f, 1, "cut", 5, 5));
while (f.step < 100) A.step(f);
check("charges come back with time", f.charges[0].feed === A.TOOLS.feed.start - 1 + 2 && f.charges[1].cut === 1, JSON.stringify(f.charges));
check("the counts follow a tool at once", f.history[f.history.length - 1].join() === A.counts(f).join());

const c1 = A.run([cell, mite], 41, 300, { tools: true, console: [0, 1] });
const c2 = A.run([cell, mite], 41, 300, { tools: true, console: [0, 1] });
check("the console plays the same way twice", c1.arena.g.join() === c2.arena.g.join() && c1.arena.log.length === c2.arena.log.length);
check("the console uses its tools", c1.arena.log.length > 3, c1.arena.log.length);

const solo = A.run([cell, { ...mite, t: [1, 1, 5, 5] }], 8, 2000);
check("a match ends", solo.over && solo.arena.step <= 2000);
const v = A.verdict({ n: 2, step: 10, history: [[0, 5]] }, 300);
check("the last one standing wins", v.over && v.winner === 1);
check("nothing left is a draw", A.verdict({ n: 2, step: 10, history: [[0, 0]] }, 300).winner === -1);
check("a tie at the end is a draw", A.verdict({ n: 2, step: 300, history: [[7, 7]] }, 300).winner === -1);
check("most cells at the end wins", A.verdict({ n: 3, step: 300, history: [[7, 9, 2]] }, 300).winner === 1);

console.log(`${passed} passed, ${failed} failed`);
process.exit(failed ? 1 : 0);
