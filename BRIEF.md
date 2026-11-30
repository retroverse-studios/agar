# Moss in a jar, a brief

A pet for the Atari 2600 that is a living pattern, not a cartoon animal. A jar stands on the screen. In it grows a moss that follows rules like Conway's Game of Life. The player gives it light and water, trims it, and tries to keep it lively without letting it choke or die. The folder name is a working title.

**Status, 2026-11-30:** this brief and a Python version in `sims/`, playable, with checks and an experiment. No spec, no cartridge code. The Python version is not balanced yet: see "What the Python version found".

**Earlier, 2026-11-29:** the brief only.

The idea came from `../atari-game-ideas.md`. Moss is the lichen engineer from the Selvage, the world of `../atari-quadrant`. The pet needs none of that story to make sense.

![The Python version: the jar, its glass, a band of light, and moss growing in it](docs/img/python-jar.png)

## What is settled

| Choice | Reason |
| --- | --- |
| Saving through a SaveKey or AtariVox, and a code the player can type in | Michael's choice, 2026-11-29. See "Keeping the moss" |
| A 3E cartridge, no ARM chip | The same rules as the other new games |
| **The jar is 48 cells across and 64 down, drawn every frame, with no flicker** | Michael chose it on 2026-11-30 from three: 96 by 64 with flicker, 48 by 64 solid, and B3/S23's 40 by 38. It replaces the lab kit's 96 by 80 picture. See "The picture" |
| **The glass, the light and the moss in colours of their own** | Comes with the solid picture: the glass in the playfield, the light as the background's colour row by row, the moss in the players |
| **Cells are born only in light; a cell in the dark fades** | Michael took the recommendation, 2026-11-30. It costs a mask and some noise a row, eight cells at a time |
| **Spores leave through the mouth only, and the lid can close it** | The same. In a closed jar a glider just hits the glass |
| **Health is how many cells changed in a generation** | The same |

Everything else here is a proposal.

## The picture

The 2600 draws about 48 pixels of sprite across one line. The lab kit gets 96 by drawing half the columns one frame and the other half the next, so the picture flickers at 30 Hz. Emulators that blend frames, such as Stellerator and Stella's phosphor mode, hide most of that. A real television does not.

So the jar is 48 cells wide and drawn whole each frame. A cell is one colour clock wide and two lines tall, near enough square on a television, so the jar stands about three wide to four high, which is a jar's shape. The 96 by 64 picture is wider than it is tall: more like a fish tank.

Half as many cells also means about half the work for a generation.

The space either side is not wasted. The glass is drawn in the playfield, in blocks of four clocks, in its own colour. The light is the background's colour, changed row by row: sky above the mouth, a lighter band where the lamp is, dark below. The moss is the sprites.

**The cost.** The lab kit's own picture cannot do this. A kernel that draws 48 solid pixels from cartridge RAM must sit in the fixed slice, because only that slice can see RAM. That means either a change to the kit, which Still Life shares, or a frame of this cartridge's own, as B3/S23 has. Whether glass and a light band fit in a line beside the 48 pixel draw is my estimate, not a measurement. A small test ROM should come before the spec.

`sims/play.py --wide` shows the 96 wide jar, to compare.

## How it could work

Left alone, Life settles. A busy pattern burns down to a few still shapes and blinkers, and then little changes. That gives the pet its nature without any extra rules. A moss left alone goes dormant. Care wakes it up. Too much care and it overgrows.

The jar, from the top:

| Rows | What |
| --- | --- |
| 0 to 3 | Open air above the mouth, always lit. A cell that reaches row 0 has left |
| 4 | Where the lid sits when it is on |
| 4 to 9 | The neck, 24 cells wide |
| 10 to 13 | The shoulders |
| 14 to 61 | The body, the full 48 |
| 62 and 63 | The glass floor |

The care:

- **Water** drops cells into the 5 by 5 square under the cursor, about half of them, but only where a live cell is within two. An empty jar cannot be watered back to life. The can holds 4 drops and gains one every second and a half.
- **Light** is a band 32 rows tall that the player moves up and down. A cell can be born only in light. In the dark a live cell follows the rule as usual, and also dies with odds of 1 in 128 each generation. So the moss grows toward the light and fades away from it.
- **Trimming** clears the 3 by 3 square under the cursor.
- **Warmth** sets how fast the generations run: at most 2, 4, 7.5 or 15 a second. A crowded jar runs slower than that, because the console has only so much time.
- **The lid** closes the mouth. Nothing leaves, and nothing is lost.

**Health** is how many cells changed in a generation, on average over the last eight. Under 12 and the moss is asleep. Over 120 and it is boiling. In between it is content. The cartridge can count changed cells with a table of 256 bytes, a few cycles a byte.

**Spores.** Life makes gliders, small shapes that walk across the grid. One that climbs through the neck and out of the mouth leaves as a spore. A spore that leaves while the moss is content scores. One that leaves while it is asleep or boiling is lost. Spores released is the score, and it is how a moss has young.

A glider moves by being born again a cell further on, so it cannot cross the dark. To score, the player has to light the way to the mouth.

**It answers in pictures.** In the story Moss never uses words. The strip under the jar shows the tools and a face for the mood.

**Voice.** Hey Stella could carry LIGHT, WATER, WARM and TRIM as spoken words. The joystick does everything first.

### The controls

The stick moves the cursor and fire uses the tool. Push down past the floor of the jar and the cursor goes into the strip of tools under it: left and right choose one, up goes back into the jar. The tools are WATER, TRIM, LIGHT (the band follows the cursor while fire is held), WARM (each press is one step warmer, and round), LID, and CODE (shows the spore's code).

### Kinds of moss

Life is one rule out of a family. Others in the family grow differently, and one of them, HighLife, has a pattern that copies itself.

**Correction to the first brief.** It said a second kind would cost a few bytes, through a table. Not with the lab's engine: that engine only asks whether a cell has 2 or 3 neighbours, which is Life and nothing else. Its own page lists other rules under "Not yet" for that reason. B3/S23's second engine does run other rules, at about a third more time a row, and each rule is a few lines of code. That engine is the one to start from.

## What the Python version found

`sims/keeper.py` runs each kind many times from a random 6 by 6 spore. Two players: nobody, and a simple keeper that keeps the light on the middle of the moss, waters when it is asleep, and trims when it boils. These numbers are from 24 to 50 runs of 1,500 to 2,000 generations, about six to eight minutes of play each. The brief asked for a thousand runs a kind, and `--runs` will do that once the rules stop moving.

1. **Left alone, a moss sleeps and almost never dies.** Life is asleep 70% of the time with nobody, and 83% of jars are still alive at the end. Whatever settles in the light stays there.
2. **The jars are sparse.** The Life family settles at 10 to 50 cells out of about 2,700. A person who waters more will see more, but the keeper never once made a jar boil. The boiling line, 120 changes a generation, needs a greedier player to test it.
3. **Spores are rare unless the player works for them.** With the light following the moss, Life released 0.2 spores in eight minutes. With the light kept up at the neck and water given near the top, 3.4 in six minutes, but some jars died, because the moss lower down starved in the dark. That is a real choice for the player: the score lives at the top, the moss's safety in the middle. It may be the game.
4. **The kinds differ a lot.**

| Kind | Rule | What it did |
| --- | --- | --- |
| LIFE | B3/S23 | Keepable. Sleeps when left |
| DRYLIFE | B37/S23 | Like Life, a little busier. Keepable |
| HIGHLIFE | B36/S23 | Dies more often under the keeper |
| PEDLIFE | B38/S23 | The same |
| 2X2 | B36/S125 | The easiest: kept alive 96 to 100% of the time, content 96%. Many spores, and more lost |
| MAZE, MAZECTRIC | B3/S12345, B3/S1234 | Never dies. Fills the jar with corridors and sleeps. With the light at the mouth it spills out of it all the time. Those are not gliders, just growth |
| CORAL | B3/S45678 | Grows big under the keeper, dies with nobody |
| MOVE, DAYNIGHT, LONGLIFE | B368/S245, B3678/S34678, B345/S5 | The keeper kills nearly all of them, and left alone they die or shrink to a few cells. Drop them, or give them a better keeper first |
| AMOEBA | B357/S1358 | Mostly dies under the keeper, and sleeps on a few cells when left |

So at least four kinds behave unlike each other and can be kept: LIFE, 2X2, MAZE and CORAL. None of the numbers settles the balance. They say what to try next.

## Keeping the moss

The 2600 forgets everything when it is switched off, and it has no clock. Nothing can grow while the console is off.

**The cartridge cannot save.** A 3E cartridge has RAM, and ordinary boards do not keep it without power.

**A SaveKey or AtariVox can.** Each is a small memory chip that plugs into the second joystick port and keeps its contents. Stella and Gopher2600 both imitate one and keep the data in a file on the computer. Stella's own save states also work, for anything, since they copy the whole machine.

Two things to check:

- **The browser player.** The sites here use Stellerator. My search found nothing on whether it imitates a SaveKey. If it does not, the code is the only way to keep a moss in the browser.
- **Room on the SaveKey.** Its memory is shared by every game that uses one, through a list AtariAge keeps. The spore is 8 bytes, which is little to ask for.

**A code.** A jar of 48 by 64 cells is 3,072 bits, far too many for a code. A code can hold a spore, which is everything that makes this moss itself:

| What | Bits |
| --- | --- |
| The busiest 6 by 6 patch of the jar, to regrow from | 36 |
| Which kind of moss | 4 |
| Its age, in units of 64 content generations, up to 63 | 6 |
| Spores released, up to 63 | 6 |
| A check, CRC-8, so a mistyped code is refused | 8 |

That is 60 bits, or 12 characters from a set of 32: the digits 2 to 9 and the capitals without I and O. Built and checked in the Python version: every code comes back as it went in, and every code with one character changed is refused, 18,600 of 18,600 tried. About 1 random string in 340 passes the check.

A moss grown back from a code is the same kind, the same age, and starts from the same patch. It is not the same jar cell for cell. The player is carrying a cutting. It also means a moss can be given away.

The SaveKey stores the same 60 bits.

**Still open:** a busy 6 by 6 patch is not always one that grows. The keeper's experiment should try regrowing every jar from its own code.

## The risk

A jar that looks after itself is a screen saver. A jar that dies whatever the player does is a chore. The game is in between, and nobody can tell that from numbers. Michael has to play the Python version for a few days.

## Machine

- A 3E cartridge. ROM in 2K slices, RAM in 1K banks, no processor in the cartridge. No ARM chip.
- The lab kit for its frame, controls, text and tests, if a 48 pixel picture can be added to it (see "The picture"). Read `../atari-lab-kit/KIT.md`.
- The grid needs walls, not wrapping edges, or no glider could ever leave. B3/S23 and Still Life both have walls.
- B3/S23's second engine for the kinds of moss other than Life, with births masked by the light and fading in the dark.
- The kit's two text lines under the picture hold the strip of tools and the code.

## How to prove it works

The Python model is the rule book. It moves a frame at a time and uses a table of 256 bytes of noise for everything random, as the cartridge will, so the two can be compared after every frame, cell for cell.

`sims/test_model.py` already checks the model itself, 37 checks:

- the engine against a plain count of neighbours, 40 generations, for every kind, 48 wide, and for Life 96 wide;
- a glider through the open mouth is one spore, and the lid stops it, and a spore while boiling is lost;
- a block fades in the dark and lasts in the light, and an R-pentomino in the dark never grows;
- water does nothing in an empty jar, stays in its square, and the can empties and refills;
- trim, the codes, a jar's code regrowing the jar, the same presses giving the same jar, warmth, and the cursor in the strip.

To come for the cartridge, as in the brief: the cartridge against the model frame by frame; every code it shows accepted back; each kind kept alive by the keeper, at a thousand runs.

## The Python version

```
cd sims
python3 play.py                  a jar of LIFE moss
python3 play.py --kind 2X2       another kind
python3 play.py --code XXXXXXXXXXXX
python3 play.py --wide           the 96 wide jar
python3 test_model.py            the checks
python3 keeper.py                can each kind be kept
python3 keeper.py --policy top --runs 100
```

Keys in `play.py`: arrows for the stick, space for fire, 1 to 6 for a tool, C for the code, K to type one in, N for a new jar, `[` and `]` for the kind, F held to run eight times as fast, P to pause, Q to quit.

| File | What it is |
| --- | --- |
| `moss_model.py` | The rules. No window, no floats. Every number to tune is at its top |
| `play.py` | The window and the keys. The panel under the screen is for playtesting |
| `test_model.py` | The checks |
| `keeper.py` | The experiment behind "What the Python version found" |

## Open questions

1. Is it fun? Only playing answers this.
2. Is a spore worth chasing, and is the light pulled between the mouth and the moss the game?
3. Where the boiling line goes, once a greedy player has been tried.
4. Does the browser player imitate a SaveKey?
5. How many kinds of moss, and can two spores be crossed to make a third?
6. Does a moss age and die, or last as long as it is kept?
7. Is this a cartridge of its own, or a room in a cartridge of pastimes?
8. Does the 48 pixel picture go into the lab kit, or does this cartridge draw its own frame?

## Next step

Michael plays the Python version. Then a test ROM for the 48 pixel jar with glass and light, then `docs/01-spec.md` and `docs/decisions.md`, in the shape `../atari-playtester` uses.

Writing here follows the plain-writing rules: no em dashes, plain words, sentence-case headings.
