# Spec

Written 2026-11-30, with the first three stages built. Brought up to date 2026-12-01, with M5 built. The game is called Agar, since 2026-11-30; it was Moss in a jar. `../BRIEF.md` says what the pet is and why. `decisions.md` says what is settled. This file says how the cartridge works and what to build next. Figures marked measured come from the build of that date.

## Stages

| Stage | What | State |
| --- | --- | --- |
| M0 | The picture: jar, glass, light, moss, cursor, two lines of words | Built and checked |
| M1 | LIFE moss grows on the cartridge: births in light, fading in the dark, the lid, spores, mood | Built and checked |
| M2 | Care: the strip of tools, water, trim, warmth, the lid from the strip | Built and checked. No face for the mood yet, only the word |
| M3 | Two kinds on screen: a second plane of cells. A row's first line shows the first kind, its second line both, so the second kind is half a cell high | Built and checked on the test card (decision 25) |
| M4 | Moss and mites on the cartridge: `sims/mites_model.py` is the rule, `src/rooms/mites.inc` the engine, with every tool | Built and checked. About 1.3 generations a second left alone, against Life's 4 |
| M5 | The shelf: choose a culture off a shelf and pour it into the jar, a short scene, then watch. Experiment settings: length and time lapse | Built and checked. Half the rows is not built: open item M |
| M6 | Breed and battle in the browser: `sims/arena.html`, with its rules in `sims/arena_model.js`. Lamps and tools added the same day | Built and checked, 2026-12-01. Not played yet |
| M7 | The arena on the cartridge, two strains, with the lamps and the tools (decisions 41 to 44) | Under way. The engine is built and checked, 2026-12-01: a match between two wild strains, from the third bottle on the shelf. Its length and time lapse, A's lamp and the cursor, the tools, the console's play, and the words and the end of a match, 2026-12-02. Every step of the plan is built |
| M8 | The lab on the cartridge: wild samples, the shelf, crossing, codes. One player: against the console, or against your own (decision 59) | Built and checked, 2026-12-06: the lab's rule book, its room, picture and words, WILD, MATE and the bench, POUR, CODE, GO and the way back. Not played yet |
| M9 | Sound, a title, the manual | The landing page and the browser player were built early, on 2026-12-01, with version 0.5 |

On 2026-12-01 Michael chose breed and battle (`decisions.md`, 34 and 35), which replaced red against blue, rock, paper, scissors and the creature challenges as stages. Before that, Michael agreed this order on 2026-11-30: a bench of cultures, then mad science. The moss jar's own extras, kinds of Life and spore codes, wait. `sims/lab.html` is where each culture's rules are tried first.

## The arena on the cartridge (M7)

`sims/arena_cart.py` is the rule book: the prototype's rule worked eight cells at a time, with every chance read from a table, as `sims/mites_model.py` does for moss and mites. `sims/test_arena_cart.py` checks it, cell by cell against a plain reading of the rule. Over 120 pairs of wild strains it gives the same side the win as the browser's rules in 81 of the 92 pairs both decide.

| Part | Plan |
| --- | --- |
| The room | Room 3, a room of its own, reached from a bottle on the shelf. It draws with the jar's kernel, as the shelf does, so it keeps the jar's first 22 bytes of zero page (`jbank` to `crow`) and lays its own over the rest |
| The strains | A fills a cell and B is half a cell high, in the one colour (decision 25). Until the lab is on the cartridge (M8), both are wild strains drawn when the bottle is poured: one for the player, one for the console |
| The lamps | The background colour, row by row (`JAR_BK`): A's lamp, B's, and a third colour where they overlap |
| The engine | A slice of its own: the code and the 11 chance tables of 128 bytes, 1,408 bytes. Reads the bank on the screen, writes the other, as moss and mites does |
| The cursor | The ball, as the jar's. One person plays; a second cursor waits on open item S |
| The tools | FEED, CUT and SHAKE as jobs between generations, as the care's water and trimming are |

Steps: the engine and the sowing, held to the rule book generation by generation (done); its speed, a length and time lapse (done); the lamps and the cursor (done); the tools (done); the console's play (done); the words and the end of a match (done).

**As built.** The arena is room 3. Its start and work are a few bytes in the jar's slice (`ArenaInit`, `ArenaWork` in `jar.inc`), which call its own slices with `JarCall`, so that the call comes back to a slice that knows where to go next:

| Slice | What | Free, measured |
| --- | --- | --- |
| 8 | The room: a match begun, two wild strains drawn, the jar made, the stick, the cursor, A's lamp and the strip of tools, RESET and time lapse, the words, the TIA each frame (`arena.inc`) | 282 bytes |
| 9 | A row of the next generation, a byte at a time, and the 11 chance tables (`arena_engine.inc`) | 140 bytes |
| 10 | The engine's other jobs: sowing, a generation begun, a row set up, a row written out and its place in the front, the generation shown and the end of a match, the charges, and at the end the cells counted (`arena_jobs.inc`) | 542 bytes |
| 11 | Between generations: the tools, for either player, the console's play, and B's lamp painted (`arena_tools.inc`) | 378 bytes |

A row is three jobs: set up (its masks, its place in the tables, and the spread's pointers, by the lamps), the bytes, then out. The bytes' job works out byte after byte while there is time for one more, and is called again where it left off. The attacks' and age's pointers are pairs of the kit's scratch, which the kernel and the text use between frames, so the bytes' job sets them each time it is called (decision 48).

**Lamps and the cursor.** Every match has lamps (bit 6 of A's second byte). The stick moves the cursor, the ball, which shows eight frames in sixteen; held, it repeats as the jar's does. Fire held brings A's lamp to it: `light`, the band's top row, is the cursor's row less 10, kept between 0 and 42. The picture follows a row at a time (`lshown`), painting two rows of the background in both banks each step. The engine copies `light` to `alamp` when a generation begins and uses that, so a lamp moved in the middle of a generation counts from the next (decision 50). B's lamp stays over B's home until the console's play moves it. No cursor, and no lamp moving, in time lapse or after the end.

**Tools.** Down past the floor takes the cursor into the strip of tools on the second line: `*LAMP  FEED3 CUT 2 SHAKE`, the mark on the tool in hand, `>` while choosing. Left and right choose, up goes back. With FEED, CUT or SHAKE in hand, fire asks for a use (`AT_PEND` in `atool`) if there is a charge, and the cursor stays where it is, lit, until the generation ends. Then a stage between generations (`AS_TOOL`) does it, a row a job: CUT clears its rows of both planes; FEED works each row into the bank not on the screen and then copies them back; SHAKE writes every row into the other bank and then shows it (decisions 52 to 54). The charges are a byte a player (`acharge`): FEED in bits 0 to 2, CUT in 3 and 4, SHAKE in 5. Every 50 generations FEED gains one and every 100 CUT does, for both players, as the rule book.

**The console.** The console plays B (decision 56). As the engine writes each new row out it notes B's first row and A's last (`aai`, `aai+1`): the front. Between generations, after the player's tool, B's lamp goes halfway between them, and every 8 generations, when the count is 4 more than a multiple of 8, it may use one tool: SHAKE if B is squeezed into its last 17 rows and a third of the match is gone, else CUT just above A's last row at A's leftmost cell there, else FEED at B's first row at B's leftmost cell there. B's lamp is painted into the picture where it moved, a row at a time, and then B's tool is used by the same jobs as the player's. Between two generations, then: the player's tool, the console's play, B's lamp painted, the console's tool.

**Words and the end.** While a match is on, the first line names the two strains, `CELL 3243  VS  MITE 4233`, the traits spread, bite, armour and life; it is drawn as the jar is made. A match ends when a strain has nothing left, or at its length. Then a job counts both strains' cells, a row at a time, in decimal (`AS_COUNT`), and decides as the rule book's verdict(): the last strain left wins; with both left at the length, the more cells; else a draw. The first line says who won and why, `YOU WIN: MOST CELLS`, `CONSOLE WINS: LAST LEFT`, `A DRAW: NOTHING LEFT` and so on, and the second the cells, `YOU 0472    CONSOLE 0974`. The engine's rows are free while the jar is made and after the end, so they hold the line on its way to the screen and the counts (`aline`, `acntA`, `acntB`, `aresult`).

The room's own routines go at most two calls deep below `ArenaEntry`: one more and the stack reaches `culture`, at $F4. Time lapse's kernel writes the engine's loop out for the same reason.

**Settings.** The shelf's two settings serve the arena too (decision 49). The length is the same setting as the jar's, with the arena's own words when its bottle is in hand: to the last, 100, 200 or 300 generations. A match ends when a strain has nothing left or at the length, and then stops with `DONE AT 0100 GENS` on the second line. Time lapse is the jar's: the arena moves itself between rooms 3 and 2, room 2's work comes to the arena when its bottle was poured (`JarWork`), and time lapse's kernel runs the arena's engine in place of the picture. It writes the engine's loop out again there, since a call would take the stack down onto `culture`. Fire held looks; RESET is a new match with the same settings.

The arena's variables are 65 bytes, laid over the jar's from `tool` to the byte before `culture` (`arena_zp.inc`). The first 22 bytes of the jar's, which the kernel and the row routines use, stay where they are.

`tests/test_arena.py` pours the third bottle seven times, reads the strains and the seed from the cartridge, and holds both planes to `sims/arena_cart.py` after every generation. Three matches are watched; in the fourth the stick and fire move A's lamp twice, and the picture's lamps and the cursor's blinking are checked; in the fifth a bot takes FEED, CUT and SHAKE from the strip and uses them, each held to the rule book's use cell for cell, with the charges every generation; the sixth is in time lapse for 100 generations, followed to its end, with a look, the words, and RESET. In every match the console's play, B's lamp and its choice of tool, is held to the rule book's after every generation, and its uses cell for cell. The fifth checks the strains' line; the sixth's end words are held to the rule book's verdict and counts; in a seventh the test wipes B out of the jar's RAM to see the last strain left win. Measured: 0.95 generations a second watching, 2.49 in time lapse, with the console playing. A match of 300 generations takes about 5 minutes watching, under 2 in time lapse.

## The lab on the cartridge (M8)

`sims/lab_cart.py` is the rule book: the dice, a wild sample, a cross and the codes, as the cartridge works them. `sims/test_lab_cart.py` checks it: every strain's code reads back and matches the browser's, every code with a character changed is refused, children are legal, and a trait mutates about 1 in 8 and the kind flips about 1 in 16.

The dice are the arena's eight-bit shift register, stepped eight times a roll, with the frame counter mixed in each time the player acts. One step a roll left two wild samples in a row alike a quarter of the time; eight match true dice (decision 61).

| Part | Plan |
| --- | --- |
| The room | The arena's room, room 3, is the lab or a match. The arena bottle opens the lab; GO starts a match; after it, fire goes back to the lab. The fixed slice has no room for another room, and the two never run at once, so they share the room's zero page. The lab's code is slice 12 |
| The shelf | Six tubes and a bench of three children, kept in RAM bank 3, which outlasts the room starting again. A tube is three bytes: the strain's two, as the arena keeps them, and how many times it was bred. A row of the bank holds the samples left, the dice, and the fight asked for |
| The picture | Each tube is a byte of the jar's row, eight cells: glass at either side and the four traits as bars of 2 to 10 rows. A cell strain's bars are in both planes, a mite's in the second only, so mites look as they do in the arena. The tube under the cursor is lifted, parents wear a cap. The bench is a second row below |
| The words | The first line, the tube under the cursor: `CELL 3243  7KQ2M BRED  2`, `WILD` for a strain never bred, or `EMPTY: 4 WILD LEFT`. The second, a strip of tools as the jar's: `*WILD MATE POUR CODE GO` |
| The tools | WILD on an empty tube: a wild sample, while any are left. MATE on a tube marks it with a cap, or unmarks it; MATE on a second crosses them, the first marked as the rule book's `a`, and three children wait on the bench, replacing any there. Fire on a child, whatever is in hand, keeps it in the first empty tube, and the children after it move up the bench; with the shelf full, nothing. POUR empties a tube at once, and takes a parent's cap with it. CODE on an empty tube: type a code, starting at 22222, under it a `^` at the character the stick is on; up and down change it, held they repeat, left and right move, and left from the first gives up. Fire: if the code is a strain's, the strain is in the tube; if not, `NOT RIGHT`, and typing goes on. GO on a tube, then GO on it again: a match against the console's wild strain. GO on a tube, then on another: a match between your two, the console playing the second |
| After a match | Fire goes back to the lab, with one more wild sample, up to 9 (decisions 38 and 71). The end's words are the arena's: `YOU WIN` means A, the first fighter, so in a match between two of your own it names A, not a code |

Steps: the rule book; the lab's room, picture, words and WILD; MATE and the bench; POUR and CODE; GO and the way back. All done.

Room 3's work goes to the slice `aroom` names, the lab's or the arena's (decision 63). The shelf clears it, so the arena bottle opens the lab; a match asked for sets it to the arena's, and RESET in a match starts the same match again. The arena reads its two strains from bank 3's fight row, and a strain of 0 there is a wild one, which is how `tests/test_arena.py` asks for its matches. GO is done by slice 13, once the lab's rows are drawn: the first marks a tube, the second writes the fight row and starts room 3 again in the arena's slice (decision 70). After the end of a match, fire adds the wild sample in bank 3 and starts room 3 again in the lab's slice.

The lab's variables are 63 bytes, laid over the arena's, and a code being typed borrows six of the jar's that the lab has no use for (decision 67). Its words are slice 13: slice 12 had no room for MATE. The jar's slice calls slice 13 when the lab's work leaves carry set, as it calls the arena engine's slices: the lab's open stage, LS_OPEN, is 16, one past the engine's, with its slice in AStageSlice (decision 64). The dice roll from two tables of 16 (decision 65). A cross is six jobs, two a child, so none runs long. Its jobs, measured: a row of tubes 1,825 cycles with all six full, 2,011 with its wall while the picture is made, the first line built with its code 1,906, WILD 1,269, a part of a cross up to 1,651, a code typed read 820, and written again and compared 1,770 (decision 68). The picture is made in about half a second, and the cursor's tube lifts within eight frames.

`tests/test_lab.py` opens the lab from a switched-on console: a new shelf, saved to bank 3; four WILDs, each held to the rule book's wild() from the cartridge's dice, then a fifth with none left; WILD on a full tube; the strip; MATE's cap on and off; a cross, held child for child to the rule book's cross() from the cartridge's dice; two children kept, and a third with the shelf full; a second cross replacing the bench; POUR on a tube and on a parent; CODE: a code that can be no strain's, one with a character wrong, both refused, then put right and kept, and giving up; SELECT and back, to find the shelf and bench kept. Then it writes a full shelf with a bench into bank 3, bred up to 15 times, checks each tube's line and code against the rule book's encode() and the cursor between the shelf and the bench, and crosses a dozen pairs, each held to the rule book. Then GO: a tube marked, the mark poured away, GO twice on a tube for a match against a wild strain and GO on two tubes for a match between them, each read from bank 3's fight row and from the arena's own two strains, and after each match fire back to the lab, with the shelf kept and a wild sample more, up to 9. Every time, the picture in both banks and planes is held to a model of the tubes, row for row.

## The cartridge

3E, 32K, NTSC, documented opcodes only. Built on a copy of the lab kit in `kit/`, which is never edited here.

| Slice | What | Free, measured |
| --- | --- | --- |
| 0 | The jar room: controls, light, cursor, words, the pour, time lapse's kernel | 21 bytes |
| 1 | The kit's multiply tables, unused by the jar | 0 |
| 2 | The kit's help pages, none yet | 2K |
| 3 | The engine | 512 bytes |
| 4 | The care: water, trimming, the lid | 1K |
| 5 | Moss and mites | A few bytes, inside the gap before its tables |
| 6 | The test card, in that build only | |
| 7 | The shelf | 828 bytes |
| 8 to 11 | The arena: see "The arena on the cartridge" | |
| 12 | The lab (M8) | 57 bytes |
| 13 | The lab's words, reading a code, and GO | 919 bytes |
| 14 | Empty | 2K |
| 15 | The kit's fixed slice, with the jar's kernel and RAM routines | 0 bytes |

Zero page: the room uses all 86 of its bytes, `culture` takes one of the stack's (decision 27), and the shelf's settings, the generation count and the pour take the high bytes of the kit's multiply pointers (decision 30). The fixed slice is full. Anything more for it has to free bytes first.

## The shelf and the pour

The console starts on the shelf, room 0, in the kit's menu's place, so SELECT always comes back to it. The shelf draws in the jar's picture with the jar's kernel: the title, a plank, and a bottle for each culture, two bytes of a row wide. The one in hand is lifted three rows. `tools/make_tables.py` draws the bottles and the tests compare the picture with it. The line under the picture names the culture; the second line holds the settings.

Fire pours the bottle into a new jar, room 1. The pour is a scene of about 140 frames, a step a frame, while the controls wait: a stream falls from the mouth to the floor, the agar rises from the floor to row 13, the stream stops, and the agar sets a row at a time from the top. As it sets, the moss jar's spore is sown. Moss and mites' engine sows its jar after. The stream and the agar are cells, drawn in the agar's colour while the pour lasts.

## Time lapse and a length

Time lapse is room 2: the jar room again, with a kernel of its own. The jar moves itself between rooms 1 and 2 each frame, without the kit's room change, so it does not start again. Room 2's kernel leaves the picture black and runs the engine's jobs for the 124 lines the jar would have taken, timed in two spells because the kit's timer macros hold 127 ticks at most. There is no waiting between generations, no tools, and fire held shows the jar.

| Culture | Watching, warmest | Time lapse, measured |
| --- | --- | --- |
| Life, the new spore | 4 a second | 11.8 a second |
| Life, a thick soup | about 2.5 | 7.0 |
| Moss and mites | 1.2 | 3.2 |

The jar room counts the generations shown, in decimal, after each of the engine's jobs. Each one shown swaps the banks, so the bank on the screen and the count, odd or even, disagree until the count catches up. The engines are unchanged but for not waiting in time lapse. At the length the jar stops, the tools stop, and the second line says `DONE AT 0250 GENS`. The count is on the screen in time lapse and at the end; while watching, the strip of tools has the line.

RAM bank 0 is the kit's picture, which holds the two lines of words. Banks 1 and 2 hold the jar. Each is six columns of cells, then the background colour, the glass and the cursor's switch, each a 64 byte table indexed by row plus 1. `src/jar_defs.inc` has the addresses.

## The picture

128 scanlines of jar, two to a row, then the kit's 32 lines of words.

| Part | Drawn with |
| --- | --- |
| Cells | Both sprites, three copies each, as one 48 clock picture starting at clock 56 |
| Glass | PF2 alone, with the playfield reflected. The jar is symmetrical about the middle of the screen |
| Sky and light | The background colour, changed by the row |
| Cursor | The ball, one clock wide, blinking, drawn over the moss |

The brief asked whether the glass and the light fit in a line beside the 48 pixel draw. They do. A line reads six bytes from RAM and has 12 cycles to spare. The first line of a row sets the cursor and steps the row. The second sets the background and the glass. The sprite writes land on cycles 44, 47, 50 and 53.

Rows 62 and 63 have no cells. Their four lines draw the floor and put the sprites back where the kit wants them.

## A generation

The engine builds the next generation from the bank on screen into the other, then swaps them.

Its jobs run while the picture is off. A row with nothing near it takes a few hundred cycles. A busy row took up to 2,319 in the tests, and is started only with 40 timer ticks left. Within a row, a byte with nothing near it is skipped.

For each cell, the count of itself and its two neighbours in a row is 0 to 3, held as two bits across two bytes. Adding the counts of the row above, the row below and the two cells beside says whether there are 2 or 3 neighbours, eight cells at a time. That is enough for LIFE and nothing else. M3 needs a count to eight.

After the last row, a new cell in row 0 with the lid off is a spore, and the open air is emptied. Nothing more happens until it is time to show the generation: 60, 30 or 15 frames after the last, by warmth. Then, in one job, the spore is counted if the moss was content, the changed cells, 255 at most, go into a history of eight, the history gives the mood, the noise steps on by 97 and the picture swaps.

### Speed, measured with no wait between generations

| Jar | Generations a second |
| --- | --- |
| Empty | 13.4 |
| The new spore, its first 80 generations | 6.1 |
| 10% alive across the light, after 80 | 3.7 |
| A thick soup | 2.6 |

Warmth asks for 1, 2 or 4 a second. A new jar keeps all three. A thick soup manages about 2 and a half.

## Care

Care happens between two generations, as in the rule book. On the cartridge a generation takes several frames, so care changes the jar on screen at once and the engine begins its generation again. Nothing a generation does to the score or the history happens before it is shown, so beginning again costs only time. Trimming that cuts nothing does not restart it. Holding fire and dragging the trimmer slows growth, because each fresh cut starts the generation over.

| Care | How | Longest job, measured |
| --- | --- | --- |
| Water | Three jobs look at the nine rows round the drop, then three write the five rows of the square. A drop is done in two frames | 1,221 cycles |
| Trim | One job, three rows | 997 cycles |
| Lid | One job: empty rows 0 to 4, change the glass | 593 cycles |

## Controls

On the shelf:

| Control | What |
| --- | --- |
| Left, right | Another bottle |
| Fire, RESET | Pour it into a jar |
| Down | To the settings: left and right choose one, fire changes it, up goes back |

In the jar:

| Control | What |
| --- | --- |
| Stick | Move the cursor |
| Fire | Use the tool in hand. In time lapse, held, a look at the jar |
| Down past the floor | Into the strip of tools. Left and right choose, up goes back |
| RESET | A new jar of the same culture, with the same settings |
| SELECT | Back to the shelf |

| Tool | On screen | What fire does |
| --- | --- | --- |
| Water | H2O | A drop at the cursor, and another every 20 frames held. The can holds 4 and gains one every 90 frames |
| Trim | CUT | Clears 3 by 3 at the cursor, every frame held |
| Light | SUN | The band follows the cursor |
| Warmth | HOT | One step warmer: 1, 2, 3 and round. A new jar is at 3 |
| Lid | LID | On and off |

The first line under the jar is the mood, the drops in the can, the warmth and the spores. The second is the strip. `*` marks the tool in hand, `>` marks it while the cursor is in the strip.

## Proof

`make test` runs all of it.

| Check | What it holds |
| --- | --- |
| `sims/test_model.py` | The rule book: 39 checks |
| `tests/test_jar.py` | 262 line frames, no stray reads or writes, a clear stack, the tables in RAM, every kernel write on its cycle. The shelf's picture against the table maker's, choosing a bottle, the settings and their words, the pour's four steps, and SELECT back. A run of 250 generations in time lapse, counted as the engine shows them, its end, and a look with fire. 24,000 frames of random stick and fire: the cursor, strip, tools, light, warmth and can against the model each frame, and the same drops, cuts and lids in the same places. The words, and RESET |
| `tests/test_engine.py` | The cartridge's jar against the model after every drop, cut and lid, and after every generation: all cells, history, mood, spores, noise. Nineteen jars, with care applied in most of them, two of them in time lapse. The longest job of the engine and the care. `--long` runs ten times as many generations |
| `tests/test_mites.py` | The same for moss and mites: seven jars, one in time lapse |
| `tests/test_picture.py` | The emulator's screenshot against the model, all 20,480 dots of the jar, in four states |

The first three need no emulator beyond Python. The two cartridge ones use the kit's cycle exact 6507, which draws nothing. The picture check needs the atari-2600 skill's emulator and says SKIPPED without it. A test card build, `build/agar-card.bin`, fills the jar with noise that never grows, for that check.

Not yet checked: Stella, Gopher2600, the browser player, a real console. Nobody has played the cartridge.

## Still to prove

- Every code the cartridge shows is accepted back, once it shows codes.
- Each kind can be kept alive, at a thousand runs, once the rules stop moving.
- The picture on a real television: the colours, and whether a one clock cursor can be seen.
