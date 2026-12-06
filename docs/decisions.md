# Decisions

Settled choices and open questions. Add to this file as things are decided. Start a session by reading it, then `01-spec.md`.

## Settled by Michael

| No. | Choice | When | Reason |
| --- | --- | --- | --- |
| 1 | Withdrawn by 34. Was: saving through a SaveKey or AtariVox, and a code the player can type in | 2026-11-29 | See the brief, "Keeping the moss" |
| 2 | A 3E cartridge, no ARM chip | 2026-11-30 | The same rules as the other new games |
| 3 | The jar is 48 cells across and 64 down, drawn every frame, with no flicker | 2026-11-30 | Chosen from three pictures |
| 4 | The glass, the light and the moss in colours of their own | 2026-11-30 | Comes with the solid picture |
| 5 | Cells are born only in light. A cell in the dark fades | 2026-11-30 | The recommendation, taken |
| 6 | Spores leave through the mouth only, and the lid can close it | 2026-11-30 | The same |
| 7 | Health is how many cells changed in a generation | 2026-11-30 | The same |
| 24 | The game is called Agar | 2026-11-30 | Michael's choice from a list. Moss in a jar described one culture; the game had become an experiment with several. Agar is the jelly lab cultures grow on. Agar.io, a well-known web game, has a similar name. The repository and the local folder were renamed to `agar`. Confirmed on 2026-12-01 |
| 34 | Agar is a bench of experiments, not a pet. An experiment is simple, fun, and over in 15 to 20 minutes. No SaveKey. A strain can be written down as a code of five characters and typed in again | 2026-12-01 | Michael: the pet idea has been done often, and keeping a pet between sessions does not suit a console that forgets everything when switched off. The first version of this decision said no codes either. Michael changed it the same day: a code makes a bred strain worth keeping and giving away. This settles open item I's aging and dying, and makes D and H moot |
| 35 | Breed and battle. Every strain starts as a wild sample in the lab, and there are no ready-made ones. A cross takes each trait from one parent or the other at random, and each trait may then mutate. Strains fight on their own in an arena. Four ways to play: one player breeding both strains, one against the console with a strain of random traits, two players, and four | 2026-12-01 | Michael: like Robot Wars. Watching a match matters when the strain in it is yours. It differs from B3/S23's Red v Blue, where the players place the cells. Replaces stages M6 to M8 as planned on 2026-11-30 |
| 59 | M8 is for one player: against the console's wild strain, or two strains of your own, the console playing the second. Two players wait for a second cursor (open item S) | 2026-12-02 | Michael. A second cursor needs kernel time that may not be there |
| 60 | The lab draws its tubes in the jar's picture: six on a shelf and three children on a bench, each a byte of the row, with the four traits as bars. The first line is the tube under the cursor, the second a strip of tools: WILD, MATE, POUR, CODE, GO | 2026-12-02 | Michael chose tubes in the jar over words alone |

## Made while building

These were made on 2026-11-30 to get a cartridge working. None has been put to Michael yet. Any of them can be changed.

| No. | Choice | Reason |
| --- | --- | --- |
| 8 | The lab kit is used unchanged. The jar's kernel and RAM routines are in `src/cart_fixed.inc` | The brief's open question 8. It fits, with 85 bytes of the fixed slice left |
| 9 | The jar takes the kit's menu's place | A pet has no menu. The console starts in the jar |
| 10 | The light changes one scanline below its row, and the glass one scanline above | A line has no time to change both on the row's first line. The jar widens going down, so early glass can never cover a cell |
| 11 | The cursor is the ball, in the glass's colour, drawn over the moss | The ball has no colour of its own. Under the moss it vanished on a live cell |
| 12 | The floor is three scanlines tall, and rows 62 and 63 hold no cells | Those four lines hand the screen back to the kit |
| 13 | A generation is built in one RAM bank while the other is shown | The jar changes all at once, and the kernel pays nothing for it |
| 14 | The light and the lid take hold when a generation begins | The cartridge needs several frames for a generation |
| 15 | The cartridge is compared with the rule book generation by generation, not frame by frame | The model cannot know how many frames the cartridge will take |
| 16 | Which cells fade in the dark comes from a table of its own | A bug fix. See below |
| 17 | Water counts only the cells that were there before the drop | A bug fix. See below |
| 18 | A generation counts at most 255 changed cells | The history is a byte a generation. Boiling starts at 120, so the cap rarely matters |
| 19 | Replaced by the strip of tools. RESET still starts a new jar | |
| 20 | Three warmths, 1, 2 and 4 generations a second, and a new jar at the fastest. The model has the same | The cartridge cannot go faster. Michael agreed to build it so on 2026-11-30 |
| 21 | Care changes the jar at once and the generation under way begins again | Care is seen at once, and still falls between two generations |
| 22 | The tools are H2O, CUT, SUN, HOT and LID on screen | Five cells of four characters fit the line |
| 23 | `make test` runs the engine comparison | It was left out of the first Makefile, and run by hand |
| 26 | Moss and mites asks only "is any neighbour moss, or a mite?", with chances from tables of 256 bytes | Cheap for the console. The model and the cartridge read the tables at the same places, so they agree cell for cell |
| 27 | The two cultures share 48 bytes of zero page, and `culture` takes a byte of the stack's room | Zero page was full. The deepest the stack goes is now $F6, one byte clear of `culture`; the tests check it |
| 28 | Moss and mites works a row in three jobs, and runs about 1.3 generations a second | One job a row overran its time. Time lapse (M5) is the way to more speed |
| 29 | The shelf is room 0, in the kit's menu's place, and draws with the jar's kernel. SELECT goes back to it. RESET in the jar pours the same culture again | The kit sends SELECT to room 0 already. The jar's kernel can draw anything 48 cells wide |
| 30 | The shelf's settings, the generation count and the pour use the high bytes of the kit's multiply pointers | KIT.md says a room must never use them. They hold the multiply's table addresses, and Agar never multiplies. They also outlast a room change, which carries the settings from the shelf to the jar. The kit's start leaves a value there no count can be, so the shelf knows the console has just been switched on |
| 31 | A new jar begins with the pour, about 140 frames with the controls off: a stream, the agar rising, and the culture sown as it sets | Michael asked for a small scene. The stream and the agar are cells in the agar's colour, so they stay inside the glass |
| 32 | Time lapse is the jar room with a second kernel, room 2, that runs the engine instead of drawing. The jar switches between rooms 1 and 2 itself. No tools in time lapse; fire held looks | The jar's kernel has 3 cycles to spare on its first line, too few to choose between two kernels. The kit picks the kernel by room, at no cost to the jar's timing |
| 33 | A run is for ever, 250, 500 or 1,000 generations. At the end the jar stops and the tools are off until RESET or SELECT. The count shows in time lapse and at the end | A length makes an experiment of it. The strip of tools needs the line while watching |
| 36 | A strain is a kind, cell or mite, and four traits of 1 to 5 that always add up to 12: spread, bite, armour and life. Cells grow into empty space and kill what they beat. Mites grow only by eating, and what they beat becomes a mite. The tables are in `sims/arena_model.js` | Chosen from eight sets of tables, each played with all 170 strains against random others. With these, no trait level is worth much more than another, cells and mites win about as often, and the best strains win about 4 matches in 5, each beaten by 20 to 35 others. With gentler ageing, life was worth nothing, since a strain regrew its own dead |
| 37 | A code is 17 bits of strain, then a CRC-8 of them, as five characters from the same 32 as the spore codes. Every code with one character changed is refused, and about 1 random string in 12,000 passes | Bits for the kind, the traits and how many times it was bred. The check is worked in the order the code is written, so a mistyped character is always caught. The first try did not, and 0.6% of mistypes got through |
| 39 | The cartridge's arena is for one or two players, not four. The browser prototype keeps four for now | 2026-12-01 | Michael. The jar draws one colour a line and two kinds already share it (decision 25), so four strains on screen had no answer. Was open item O |
| 41 | In a match each player has a cursor, a lamp and three tools: FEED, CUT and SHAKE. No lid and no tipping in the arena. The console plays its strain with the same tools | 2026-12-01 | Michael agreed to the set. The lid has nothing to keep in or out in the arena. Tipping out the top rows hurts both sides alike, so it is not a choice. Was open item P |
| 40 | Life moss and moss and mites stay on the shelf as experiments of their own, beside breed and battle | 2026-12-01 | Michael. Was open item Q |
| 42 | A lamp lights a band of 20 rows, and in it its strain spreads two levels faster. It does not stop the strain growing in the dark | First built so a strain could only grow in its own light, as the moss does. Then the best play was to leave the lamp over home and never fight: the console's lamp, sent to the front, lost 48 of 60 matches to a lamp left alone. With the boost, a lamp sent to the front wins 50 of 60 |
| 43 | With tools, two strains start top and bottom, and the lamps start over their homes | The lamp is a band of rows, so the front has to run across the jar for the lamps to pull against each other |
| 44 | FEED: 3 charges, 1 more every 50 generations, 5 at most. Half the empty cells in a 5 by 5 square near the strain become it. CUT: 2 charges, 1 more every 100, 3 at most, clears a 3 by 3 square. SHAKE: 1 a match, each band of 8 columns slides 0 to 3 rows up or down | Tools should count for less than the strain, or breeding stops mattering. Measured with the console playing: between equal strains, lamp and tools beat lamp alone 38 of 60. A strain that won 4 of 4 without tools still won 61 of 72 with both sides playing, and 57 of 72 when only the weaker side played. A band of 8 columns is a byte on the console, so a shake is a copy of bytes |
| 45 | The cartridge's arena rule (`sims/arena_cart.py`): chances in 11 tables of 128 bytes, read at (noise + 6 x row + byte) & 127 for the spread and the coin, 43 on for the attack and 85 on for age. A starts above row 35 and B from it, each home sown 1 in 8 from two tables | The tables and the engine fit one 2K slice. Three places in the table keep a cell's three questions apart. The jar's neck makes the top narrower, and row 35 shares it out 1,272 cells to 1,296. Sowing from one table seven bytes a row on left diagonal streaks |
| 46 | The arena is room 3, with its start and work in the jar's slice calling its own slices. It draws with the jar's kernel | `JarCall` comes back to the jar's slice, and the fixed slice had no room for one that comes back anywhere else. The room table's row for it, 7 bytes, came from the fixed slice by sharing the end of `JarGet`, `JarGetB` and `JarPut` (`JarBack`), counting from one jar bank to the next in `JarPoke`, and a shorter wait in `JarFloor` that still leaves HMCLR 25 cycles after HMOVE |
| 47 | The arena's engine is two slices: half a row and the tables in one, the rest in the other, with a job that sets the pointers before each half row | The 11 tables are 1,408 bytes, and with them and the whole engine one slice was 465 bytes over |
| 48 | The arena works a row as one job that sets the row up, then a job that works out bytes for as long as the time lasts, then the row out. The attacks' and age's tables are pointed at again each time the bytes' job is called, and the spread's once a row | Was 47's two half rows, each with its pointers set first, 433 cycles a time. A half row wanted 39 ticks free, so most spells ended with time left that nothing could use. A byte wants 11. Watching went from 0.65 generations a second to 0.97, measured |
| 49 | The arena has the shelf's two settings. Its lengths are to the last, 100, 200 and 300 generations, on the same setting as the jar's; at a length the strain with the most cells wins. Time lapse is the jar's: the picture off, no tools, fire held to look, and LAPSING and the count on the second line, then DONE AT | 2026-12-02. Michael asked for speed and length as settings, to let the player decide. 2.86 generations a second in time lapse, measured, so 300 generations take under 2 minutes, against about 5 watching |
| 50 | In the arena the stick moves the cursor, and fire held brings A's lamp to it, its band centred on the cursor's row, as the prototype's LAMP does. The picture slides the lamp a row at a time, as the jar's light. The engine takes the lamp from where the player had it when the generation began | The rule book moves lamps between generations; a lamp moved in the middle of one would light half its rows. The latch is the byte that was `atmp`, which was only ever scratch and is now the kit's `tlen` |
| 51 | The lamps are background colour across the whole row, as the jar's light: A's blue ($84), B's green ($C4), teal where both shine ($A4), black where none does, and the sky above the mouth | First guesses, to be judged on a television. The kernel has no time to colour inside the glass only |
| 52 | On the cartridge a use of FEED, CUT or SHAKE waits for the end of the generation, at the cursor, which stays there, lit, until then: at most about a second watching. One use waits at a time. The strip of tools is the second line, as the jar's: LAMP, FEED and CUT with their charges, and SHAKE, dashes once it is spent | The rule book uses tools between generations, and a cut in the middle of one would cut half old rows and half new. Keeping the cursor still keeps the place without a byte to hold it |
| 53 | A use's dice are at the noise + 31 x (1 + the player), not + 31 x the uses so far | No byte was left to count the uses. A player can use only one tool between two generations, so the two places never meet |
| 54 | FEED works a row a job into the bank not on the screen, reading the bank on it, then copies its rows back. SHAKE writes the whole shaken jar into the other bank and shows it | The rule book's FEED reads the strain as it was before the feed, and its SHAKE moves bands from rows that have not moved yet. The other bank is free between generations, so neither needs a copy in zero page |
| 55 | No job may run past its time. When one does, the timer can run out while the kit is reading it, and the frame never ends | Found when a FEED row of 2,300 cycles ran in 36 ticks: the kit's wait for the timer read 0, then waited for a flag already cleared. A real console would hang the same way. The tests measure every job against its ticks |
| 56 | The cartridge's console plays from the front: B's lamp halfway between B's first row and A's last, and every 8 generations perhaps one tool, SHAKE when squeezed into its last 17 rows after a third of the match, else CUT just above A's last row, else FEED at B's first row, each at the leftmost cell of that row. `sims/arena_cart.py`'s console_play() is now this; the browser keeps its own | The prototype's console searched every 3 by 3 square for CUT and counted every row for its lamp: far too slow for the 6507. The front costs a few cycles a row as the engine writes rows out. Over 40 random pairs, 200 generations, B won 34 with the console playing against 27 left alone |
| 57 | Between two generations: the player's tool, the console's play, B's lamp painted, the console's tool. The tools and the console are slice 11 | Each sees the jar as the one before left it, as the rule book does them in that order. The jobs' slice had 203 bytes left |
| 58 | The arena's first line names the strains while a match is on, CELL 3243  VS  MITE 4233. At the end the first line says who won and why and the second both strains' cells, counted once by a job at the end | Counting every generation would cost about 5% of the engine's time and four bytes of zero page that are not there. The verdict at a length needs the counts only once |
| 61 | The lab's dice are the eight-bit shift register stepped eight times a roll, with the frame counter mixed in at each action | Stepped once a roll, two wild samples in a row were nearly alike 24% of the time, and a bench had twins 21%; with true dice 18% and 16%; stepped eight times, 14% and 16% |
| 62 | The lab keeps its shelf in RAM bank 3, and shares room 3 and its zero page with the arena | Bank 3 outlasts a room starting again, and the jar's row routines already read and write any bank six bytes at a time. The room table is in the full fixed slice |
| 63 | Room 3's start and work go to the slice in `aroom`, the pour's byte, which the shelf clears: 0 opens the lab, the arena's slice starts a match. The arena takes its strains from bank 3, a 0 there a wild strain | Eight bytes in the jar's slice, which had 30. The pour is never under way in room 3. RESET in a match starts the same one again, and the tests can ask for a wild match as GO will ask for one |
| 64 | The lab's words are slice 13, called from the jar's slice by the arena engine's loop: when the lab's work returns carry set, the loop calls the slice for its stage, and the lab's open stage is 16, after the engine's | Slice 12 was 284 bytes short with MATE. A call from one slice to another needs the fixed slice, which is full; this costs the jar's slice one byte |
| 65 | The lab's dice roll from two tables of 16 bytes: eight steps of the shift register are linear, so a roll of a byte is the roll of its low four bits eor the roll of its high four | A cross takes up to 26 rolls. Stepped one at a time a roll took about 127 cycles, from the tables about 50. `tools/make_tables.py` makes them from `sims/lab_cart.py` and checks every byte |
| 66 | A cross on the cartridge is six jobs, two a child; the child waits in its bench slot between them. Fire does nothing while one is under way | One cross could take over 3,000 cycles, more than any part of a frame has |
| 67 | A code being typed is kept in six of the jar's bytes the lab does not use: its five characters in `curx` to `lshown`, the place in `cjob` | The lab's own bytes were 2 short. A match sets those five afresh, and the jar and the shelf clear all six |
| 68 | A code typed is checked by reading its strain, then writing that strain's code again and comparing the two, in two jobs in slice 13. A code whose fields cannot be a strain is refused at once | The writing is the first line's own, so no second CRC is needed. Read and written in one job it would take about 2,600 cycles |
| 69 | POUR empties a tube at once, with nothing to confirm it | The code on the first line can bring a strain back, and a second step would cost slice 12 bytes it does not have. To be tried in play |
| 70 | GO is done by the lab's words' slice, 13, once the rows are drawn: the lab's slice only leaves the action waiting | Slice 12 had 67 bytes, and GO's work, about 100. Ten bytes in slice 12 route it and take the mark when its tube is poured |
| 71 | The wild sample after a match is given when fire goes back to the lab, up to 9 a shelf. A match left with SELECT, or started again with RESET, gives none | The arena's slice had room for it, and a match must end to earn the sample. Nine keeps the count one character on the first line |
| 38 | In the prototype: 4 wild samples each to start and 1 more after every match, a shelf of 6 tubes, 3 offspring a cross, mutation at 1 in 16, 8 or 4, and the kind flipping at half that. The arena is 48 by 60 cells, all in light, each strain starting in its own half or quarter, 15% full. A match ends when one strain is left, or at its length with the most cells winning | First guesses, to be tuned by playing. Wild samples are limited, or sampling until a good one turns up would replace breeding |
| 25 | Two kinds share one colour: the first kind fills both lines of a cell, the second only the lower line | The kernel has no time to change colour between lines. Flicker would shimmer on a television. Stripes in two colours need the kernel rewritten, and may not fit. Both are drawn in `img/two-kinds.png` |

## Two bugs found in the first rule book

**Half the jar could not fade.** In the dark a live cell was to die with odds of 1 in 128 a generation. The code made those odds by combining seven bytes of the noise table. The seven were not independent of each other, and 1,392 of the 2,784 cell positions in rows 4 to 61 could never die. Four of every eight columns were safe in the dark for ever. The check that passed used a block with one cell in a column that could die. The model now has a table in which each bit is set in exactly 2 of 256 bytes, and a check that every cell position is due to die twice in 256 generations. It is also much cheaper for the cartridge, one lookup where there were seven.

**Water ran downhill.** A drop was to add cells only within two of a live cell. Cells added to one row of the drop then counted as live for the row below, so a drop could reach five rows from a single cell two rows above its top. The model now looks only at the cells there before the drop.

## Open

**A. Is it fun?** Only playing answers this. Nothing built so far changes that.

**B. Settled by decision 20.** A faster engine is still possible, at a cost in ROM and zero page.

**C. A settled jar can read as content.** In 40 jars left alone for 1,500 generations, 90% of living generations repeated the one or two before. 14% of those still read CONTENT, because three blinkers are enough to change 12 cells a generation. A moss that only blinks ages and could be called lively. Comparing each generation with the one two before would catch it, and the cartridge has that generation in its spare RAM bank.

**D. A code rarely grows back.** 29 jars were left to settle, then regrown from their own codes. One died, 28 had the same cells or fewer 300 generations later, and none grew. The busiest 6 by 6 patch of a settled jar is usually a still shape. The code may need to keep a patch from when the moss was last busy.

**E. Growth counts as spores.** Anything that reaches row 0 is a spore. MAZE under a player who lights the mouth scored 153 in 1,500 generations, and those are not gliders.

**F. Zero page is full.** The room uses all 86 bytes. Kinds of moss and codes need more. The history, 8 bytes, can move to cartridge RAM for about 25 bytes of the fixed slice.

**G. The words flicker and the jar does not.** The two lines under the jar are the kit's 96 dot picture, drawn half a frame at a time, in the moss's green. A solid line would hold 12 characters, which is the length of a code.

**H. The browser player and the SaveKey.** Does Stellerator imitate one? Not yet known.

**I.** From the brief: how many kinds of moss and whether two spores can be crossed, whether a moss ages and dies, and whether this is a cartridge of its own or a room in a cartridge of pastimes. B3/S23 has about 270 bytes free and cannot hold it. Still Life shares the kit and the cartridge type, with 57 bytes left in the fixed slice where the jar needs about 320. Michael likes having made games out of Life and may give them rule sets of their own. Nothing is decided.

**K. The shelf.** Michael, 2026-11-30: choose cultures from a shelf, pour them into the jar, a small scene, then watch. Planned as stage M5.

**M. Half the rows.** Working out every other row each step was planned for M5 and is not built. It changes the rule, so the rule books would need it too, and time lapse already gives two to three times the speed.

**N. The shelf's look.** The bottles are drawn in the glass's colour, contents and all, since the sprites have one colour a frame. Whether the cultures read as different on a television is not known. The fixed slice is full, which limits what more the picture can do.

**L. Is half a cell high enough?** Decision 25 is readable in the emulator. Whether a dash of one line shows on a real television is not known.

**V. Mites gain from the tools.** All 170 strains against random others, top and bottom: without tools cells and mites win about as often, 353 to 355. With the console playing tools for both sides, mites win 428 to cells' 282. The lamp does not make spread too strong: the best spread level with tools is still the lowest. Tuning waits until people have played, since the console's play may be the cause.

**W. Zero page for the arena.** Settled: 65 bytes, laid over the jar's from `tool` to `culture`, with four of the table pointers in the kit's scratch. Nothing is left over for the tools and the console's play beyond the 5 bytes kept for them.

**X. The arena is slow.** Settled by 48 and 49: 0.97 generations a second watching and 2.86 in time lapse, measured, and a length to choose.

**S. Two cursors on the cartridge.** The cursor is the ball now. A second one might be a missile, which takes its colour from a sprite that is drawing cells. Not checked against the kernel's timing.

**T. Tools want watching speed.** The cartridge has no tools in time lapse, so a match with tools is watched: 100 generations is under 2 minutes, 300 about 5. The arena has both settings (49); which lengths people choose is for playing to say.

**U. The console's play is simple.** On the cartridge it is simpler still (decision 56): its lamp follows the front, and it cuts and feeds at the leftmost cell of the front's rows. A person may beat it easily. Playing will say whether it needs to be stronger, and the console has 378 bytes left in its slice.

**Y. A's lamp starts on the sky.** A's lamp starts at row 0, and rows 0 to 4 are above the lid, so it lights 15 rows of cells to B's 20. With neither side playing, B won 27 of 40 random pairs. Starting A's lamp at row 5 may even it; the rule book and the prototype would change with it.

**R. Balance under breeding.** The tables were balanced with random strains. Players who breed will find the strongest ones, which win about 4 in 5. Whether that leaves enough to discover is a question for playing.

**J. Is a jar the right thing?** Michael asked on 2026-11-30 whether a petri dish or something else would feel more like experimenting.

![Three vessels as the console would draw them](img/vessels.png)

A flask says experiment and keeps the mouth, the lid and the light. It has about a sixth less room and is a change of tables only. A petri dish loses the mouth, which is how spores score, and the light that climbs, has about 30% less room, and narrows toward the bottom, which the glass drawing does not allow for as it stands.
