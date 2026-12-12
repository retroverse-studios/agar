# Agar

Living patterns for the Atari 2600, in the spirit of a mad scientist's bench. Cultures grow by rules like Conway's Game of Life. Feed them, trim them, give them light, and see what lives. Agar is the jelly that lab cultures grow on. Until 2026-11-30 this was called Moss in a jar, and the first culture is still a moss in a jar.

![The cartridge](docs/img/cartridge-jar.png)

**Status, 2026-12-01:** an early cartridge and a Python version. The cartridge starts on a shelf of two cultures: a moss that follows Life's rule and sends out spores, and moss with mites that eat it. Choose a bottle and it is poured into a jar. The player has water, trimming, the light, warmth and the lid, and can run an experiment for a set number of generations, or in time lapse. Other kinds of moss and spore codes are in the Python version only. The cartridge has been played in Stella, in the browser and on a real Atari 2600 from a Harmony cartridge.

The game it is heading for is breed and battle: breed a strain from wild samples, then send it into an arena against the console, a friend, or three friends. That is a prototype in the browser so far, `sims/arena.html`.

![The shelf](docs/img/shelf.png) ![The pour](docs/img/pour.png)

Play it in the browser, or download the ROM, at <https://agar.retroverse.studio>.

`BRIEF.md` has the design, `docs/01-spec.md` how the cartridge works and what is next, `docs/decisions.md` what is settled and open.

## The cartridge

Needs dasm, Python 3, and Stella to play.

```
make            build/agar.bin, 32K, cartridge type 3E
make run        play it in Stella
make test       every check
```

On the shelf:

| Control | What it does | Key in Stella |
| --- | --- | --- |
| Left and right | Pick up another bottle | Arrows |
| Fire or RESET | Pour it into a jar | Space, or F2 (Fn+F2 on a Mac laptop) |
| Down | To the settings. Left and right choose one, fire changes it, up goes back | Arrows, Space |

The settings are how long the experiment runs (for ever, 250, 500 or 1000 generations) and whether to watch it or run it in time lapse. In time lapse the jar goes dark and the console spends the picture's time on the sums: Life runs about 12 generations a second instead of 4, and moss and mites about 3 instead of 1.2. Hold fire to look. The tools are off in time lapse. When a run reaches its length the jar stops and the line under it says so.

In the jar:

| Control | What it does | Key in Stella |
| --- | --- | --- |
| Stick | Move the cursor | Arrows |
| Fire | Use the tool in hand | Space |
| Down past the floor | Into the strip of tools. Left and right choose, up goes back | Arrows |
| RESET | Pour a new jar of the same culture, with the same settings | F2 |
| SELECT | Back to the shelf | F1 |

| Tool | What fire does |
| --- | --- |
| H2O | A drop of water at the cursor. It only takes near living moss. The can holds 4 |
| CUT | Trims a small square |
| SUN | Brings the light to the cursor. Held, the light follows |
| HOT | One step warmer, 1 to 3 and round |
| LID | Puts the lid on, or takes it off |

## The Python version

Needs Python 3 and the Tk that comes with it.

```
cd sims
python3 play.py          # arrows and space; 1 to 6 pick a tool; Q quits
python3 test_model.py    # the checks
python3 keeper.py        # can each kind of moss be kept alive
```

## Breed and battle

`sims/arena.html` opens in any browser, with nothing to install. In the lab, take wild samples, cross two to get three offspring, and keep the best. Each strain is a cell or a mite with four traits, spread, bite, armour and life, that always add up to 12, and a five character code that brings it back. In the arena, one player's two strains, one player against the console, or two players fight it out. Each player has a cursor, a lamp that makes their strain spread faster where it shines, and three tools: FEED, CUT and SHAKE. Four players can also try it, with no tools. The rules are in `sims/arena_model.js` and `node sims/test_arena.js` checks them.

## The culture lab

`sims/lab.html` opens in any browser, with nothing to install. It is where ideas are tried before they go near the cartridge: six creature challenges, and a free lab with Life's family, moss and mites, rock, paper, scissors, and red against blue. Its settings show which speed-ups would cost what on the console. `docs/manual-cellular-automata.md` is a draft of the manual's section on the ideas behind it.

## What is here

| Folder | What |
| --- | --- |
| `src/` | The 6507 assembly |
| `kit/` | A copy of the lab kit the cartridge is built on: see `kit/KIT.md` |
| `sims/` | The Python version, the rule book the cartridge is tested against. Also the culture lab and the breed and battle prototype, both pages for a browser |
| `tests/` | The cartridge against the rule book |
| `tools/` | The table maker and the screenshot taker |
| `docs/` | The spec, the decisions and the pictures |
| `index.html` | The landing page, agar.retroverse.studio, served by GitHub Pages from `main` |
| `play/` | The browser player: Stellerator, from 6502.ts, release 1.1.2 |
| `downloads/` | The ROMs the page offers. A new one is a copy of `build/agar.bin`, named by its version |

## Licence

Code and ROM under the MIT licence (`LICENSE`). The brief, documents and pictures under CC BY-NC-SA 4.0 (`LICENSE-DOCS`).

The code, the tools that check it and the documents were written with generative AI under Michael Borck's direction. [`AI-USE.md`](AI-USE.md) has the full account.

A RetroVerse Studios project.
