# Handover, 2026-12-06

A note for whoever picks Agar up next, person or agent. It says where the work stands, how Michael likes it done, and the things in the code that are easy to break. The design is in `BRIEF.md`, how the cartridge works in `docs/01-spec.md`, and what is settled and open in `docs/decisions.md`. Read those three before changing anything.

## Where it stands

Agar is an Atari 2600 cartridge (3E bankswitching, 32K, NTSC) on a breed and battle theme. Cultures grow by Life-like rules in a jar; in the lab you breed strains from wild samples, then fight them in an arena against the console.

Milestones M0 to M8 are built and checked. `main` is pushed to `origin` (`retroverse-studios/agar`) at `a738bd7`, the tree is clean, and there are no other branches.

| | | |
| --- | --- | --- |
| M0 to M5 | The jar, Life moss, care tools, two kinds on screen, moss and mites, the shelf of bottles | Done |
| M6 | Breed and battle in the browser, `sims/arena.html` | Done, not played |
| M7 | The arena on the cartridge: lamps, FEED, CUT and SHAKE, the console playing B, the end of a match | Done |
| M8 | The lab on the cartridge: WILD, MATE and the bench, POUR, CODE, GO, and back to the lab after a match | Done 2026-12-06 |
| M9 | Sound, a title, the manual | Not started |

Nothing has been played in Stella or on a real console. Every check so far ran in the test emulators.

## What is left to call it finished

1. **M9.** A few sound effects (fire, a cross, a match won or lost, the pour); there is no sound code at all yet. A title, which could be as small as the name over the shelf. A one-page manual in `docs/` covering the shelf, the jar, the lab, the arena and codes.
2. **Release 1.0.** Copy `build/agar.bin` to `downloads/agar-v1.0.bin`. Change the four links to `agar-v0.5.bin` (three in `index.html`, one in `play/index.html`) and the "Version 0.5" text in `index.html`. Bring the README's status paragraph up to date: it still describes 2026-12-01 and has no lab or arena controls.
3. **Small things.** A thin line of the jar's glass floor shows under the lab's tubes and the shelf's bottles. In a match between two of your own strains, the end words say YOU WIN or CONSOLE WINS, where "you" is the first tube chosen; showing codes there did not fit. Only POUR clears a GO mark.

The "Open" section of `docs/decisions.md` lists the larger questions (two players, half the rows, balance, whether the console plays well enough). Most can only be answered by people playing, so they can wait until after 1.0.

## How Michael works

- **One step at a time.** Propose the next step, wait for a yes, build it, test it, report what was built and measured. Michael is the one who decides design questions; ask rather than guess on anything that changes how the game plays.
- **Commit or push only when asked.** Commit messages so far: a short plain title, a paragraph of what changed in plain words, and a `Co-Authored-By` line for the AI that wrote it.
- **The docs move with the code.** Each step updates the status table at the top of `docs/01-spec.md`, the milestone's section, and the table of free bytes per slice. Choices made while building go in `docs/decisions.md` as numbered rows ("Made while building"); the next free number is 72. Choices Michael makes go under "Settled by Michael".
- **The writing style** in docs and code comments is plain, complete sentences, no marketing, no dashes for punctuation. Comments in the assembly say what a routine does and why, in the same voice. Match it.
- **Report honestly**, with numbers: cycles measured against their budget, bytes free, which checks ran.

## Building and testing

Needs dasm, Python 3, Node (for one test) and Stella to play.

```
make            # build/agar.bin, and prints each slice's free bytes
make run        # opens it in Stella; or: stella -bs 3E build/agar.bin
make test       # everything, serially
```

`make test` takes well over 30 minutes run one after another. Run its parts side by side instead:

```
python3 kit/tools/vendor.py --check .
(cd sims && python3 test_model.py)
node sims/test_arena.js
(cd sims && python3 test_arena_cart.py)
(cd sims && python3 test_lab_cart.py)
python3 tests/test_jar.py
python3 tests/test_engine.py
python3 tests/test_mites.py
python3 tests/test_arena.py
python3 tests/test_lab.py        # about 80 seconds
python3 tests/test_picture.py
```

All passed at `a738bd7`. The cartridge tests run the ROM in a cycle-exact 6507 (`kit/tools/`) and hold it to the Python rule books in `sims/`: `lab_cart.py` for the lab, `arena_cart.py` for the arena, `moss_model.py` and `mites_model.py` for the jar. Each test also checks that every frame is 262 lines, no job runs past its time, and the stack stays clear of the variables.

`kit/` is a copy of the lab kit and is never edited here; `vendor.py --check` fails if it is. Generated tables come from `tools/make_tables.py` into `build/gen/`.

## Things that are easy to break

- **The fixed slice is full**, and slice 0 (the jar) has 21 bytes, slice 12 (the lab) 57. `make` prints the rest: slice 13 has 919, slice 14 is empty (2K). New work generally goes in a slice with room, entered by `JarCall`, which enters a slice at `$F000` and comes back to slice 0. A slice entered that way must start with its entry routine; each has an assembly check.
- **Stack depth.** Room code runs with the stack at `$F9` and may go at most two calls deep, and the second level must not push: `$F4` is the variable `culture`. Code uses tail `jmp`s to stay inside this. The tests report the lowest stack byte.
- **Time.** Every job checks `TIME_LEFT n` first (carry set if n timer ticks remain). The tests measure each job's longest run and require it to fit in (n - 2) x 64 cycles. A job over budget makes a frame longer than 262 lines.
- **Zero page is full.** Room 3 is either the lab or a match: the lab's variables (`src/rooms/lab_zp.inc`) lie over the arena's, and `aroom` (the byte `pour`) says which slice room 3 runs. The shelf clears it, which opens the lab; GO sets it to the arena's. Bank 3 of cartridge RAM keeps the lab's shelf, samples, dice and the fight GO asks for (rows in `src/jar_defs.inc`).
- **The lab's words** are slice 13, reached by a trick: when the lab's work returns carry set, the jar's slice calls the slice for stage `LS_OPEN` in `AStageSlice`, as it does for the arena engine's stages (decision 64). GO is done there too (decision 70).
- **dasm.** Local labels are scoped by `SUBROUTINE`, so two routines in one scope cannot share a label like `.b`. Branches out of range need `bxx`/`jmp` pairs.
- **The shell on this machine** has GNU sed, and the repo sits on an exFAT drive that makes `._` files beside everything; `.gitignore` covers them.
