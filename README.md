# Agar

Living patterns for the Atari 2600, in the spirit of a mad scientist's bench. Cultures grow by rules like Conway's Game of Life. Feed them, trim them, give them light, and see what lives. Agar is the jelly that lab cultures grow on. Until 2026-11-30 this was called Moss in a jar, and the first culture is still a moss in a jar.

![The cartridge](docs/img/cartridge-jar.png)

**Status, 2026-11-30:** an early cartridge and a Python version. The cartridge has two cultures: a moss that follows Life's rule and sends out spores, and moss with mites that eat it. The player has water, trimming, the light, warmth and the lid. Other kinds of moss and spore codes are in the Python version only. The cartridge has run in emulators with no window and has not been played in Stella or on a console.

`BRIEF.md` has the design, `docs/01-spec.md` how the cartridge works and what is next, `docs/decisions.md` what is settled and open.

## The cartridge

Needs dasm, Python 3, and Stella to play.

```
make            build/agar.bin, 32K, cartridge type 3E
make run        play it in Stella
make test       every check
```

| Control | What it does | Key in Stella |
| --- | --- | --- |
| Stick | Move the cursor | Arrows |
| Fire | Use the tool in hand | Space |
| Down past the floor | Into the strip of tools. Left and right choose, up goes back | Arrows |
| RESET | A new jar | F2, with Fn on a Mac laptop |
| Left difficulty at A, then RESET | A jar of moss and mites, until the shelf is built | F6 for A, F5 for B, in Stella's default keys (check yours) |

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

## The culture lab

`sims/lab.html` opens in any browser, with nothing to install. It is where ideas are tried before they go near the cartridge: six creature challenges, and a free lab with Life's family, moss and mites, rock, paper, scissors, and red against blue. Its settings show which speed-ups would cost what on the console. `docs/manual-cellular-automata.md` is a draft of the manual's section on the ideas behind it.

## What is here

| Folder | What |
| --- | --- |
| `src/` | The 6507 assembly |
| `kit/` | A copy of the lab kit the cartridge is built on: see `kit/KIT.md` |
| `sims/` | The Python version. It is the rule book the cartridge is tested against |
| `tests/` | The cartridge against the rule book |
| `tools/` | The table maker and the screenshot taker |
| `docs/` | The spec, the decisions and the pictures |

## Licence

Code and ROM under the MIT licence (`LICENSE`). The brief, documents and pictures under CC BY-NC-SA 4.0 (`LICENSE-DOCS`).

The code, the tools that check it and the documents were written with generative AI under Michael Borck's direction.

A RetroVerse Studios project.
