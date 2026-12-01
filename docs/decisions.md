# Decisions

Settled choices and open questions. Add to this file as things are decided. Start a session by reading it, then `01-spec.md`.

## Settled by Michael

| No. | Choice | When | Reason |
| --- | --- | --- | --- |
| 1 | Saving through a SaveKey or AtariVox, and a code the player can type in | 2026-11-29 | See the brief, "Keeping the moss" |
| 2 | A 3E cartridge, no ARM chip | 2026-11-30 | The same rules as the other new games |
| 3 | The jar is 48 cells across and 64 down, drawn every frame, with no flicker | 2026-11-30 | Chosen from three pictures |
| 4 | The glass, the light and the moss in colours of their own | 2026-11-30 | Comes with the solid picture |
| 5 | Cells are born only in light. A cell in the dark fades | 2026-11-30 | The recommendation, taken |
| 6 | Spores leave through the mouth only, and the lid can close it | 2026-11-30 | The same |
| 7 | Health is how many cells changed in a generation | 2026-11-30 | The same |
| 24 | The game is called Agar | 2026-11-30 | Michael's choice from a list. Moss in a jar described one culture; the game had become an experiment with several. Agar is the jelly lab cultures grow on. Agar.io, a well-known web game, has a similar name. The repository was renamed to `agar` the same day. The local folder is still `moss-jar` |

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

**J. Is a jar the right thing?** Michael asked on 2026-11-30 whether a petri dish or something else would feel more like experimenting.

![Three vessels as the console would draw them](img/vessels.png)

A flask says experiment and keeps the mouth, the lid and the light. It has about a sixth less room and is a change of tables only. A petri dish loses the mouth, which is how spores score, and the light that climbs, has about 30% less room, and narrows toward the bottom, which the glass drawing does not allow for as it stands.
