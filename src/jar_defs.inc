; The jar's constants.
;
; The jar's picture is 48 cells by 62 rows, a bit a cell, in RAM banks 1 and
; 2. One bank is on the screen while the other is free, so a generation can
; be built unseen and shown all at once. Each bank holds, as 64-byte tables,
; indexed by the jar's row plus 1:
;       six columns of cells, left to right, bit 7 the left cell: what a row's
;       first scanline shows, the first kind (moss)
;       the background's colour for the row (the sky and the light)
;       PF2 for the row (the glass)
;       ENABL for the row (the cursor)
;       six columns again: what its second scanline shows, the first kind and
;       the second (moss and mites). So the first kind is a whole cell and the
;       second half of one. With one kind, the two planes are the same
; Both banks hold the same background, glass and cursor. The write port is
; $400 above. Every table starts on a multiple of 64, so no index crosses a page.
;
; Rows 62 and 63 are the glass floor. No cell is ever there, and the kernel
; spends their four scanlines handing the screen back to the kit.

RAM_JAR_A       = 1
RAM_JAR_B       = 2
NOT_READY       = $80           ; jbank while the picture is being made

JAR_COL0        = $F000
JAR_COL1        = $F040
JAR_COL2        = $F080
JAR_COL3        = $F0C0
JAR_COL4        = $F100
JAR_COL5        = $F140
JAR_BK          = $F180
JAR_PF2         = $F1C0
JAR_ENT         = $F200
JAR2_COL0       = $F240
JAR2_COL1       = $F280
JAR2_COL2       = $F2C0
JAR2_COL3       = $F300
JAR2_COL4       = $F340
JAR2_COL5       = $F380

JAR_W           = 48
JAR_ROWS        = 63            ; rows 0 to 62 are held in the tables
CELL_ROWS       = 62            ; rows 0 to 61 can hold a cell
X_LEFT          = 56            ; the jar's left edge on the screen, in colour clocks
POS_P0          = X_LEFT        ; PosObject's argument for the left sprite
POS_BALL        = X_LEFT + 1    ; and for the ball over column 0 (the kit's offset)

SKY_COL         = $90           ; above the mouth
LIT_COL         = $E2           ; the band of light
DARK_COL        = $00           ; no light
GLASS_COL       = $9A           ; the glass, and so the cursor: the ball takes its colour
MOSS_COL        = CELL_COL      ; the kit's green
; The playfield reflected, and drawn over the sprites so that the ball (the
; cursor) shows on a live cell. The glass never shares a spot with a cell.
; The ball is 1 clock wide.
JAR_CTRLPF      = $05

AGAR_COL        = $2A           ; the agar a pour fills the jar with
WALL_COL        = $02           ; the shelf: the wall behind it
PLANK_COL       = $F4           ; and its plank
SHELF_INK       = $9C           ; the bottles: glass, so pale blue

START_X         = 24            ; where the cursor starts: sims/moss_model.py
START_Y         = 38
START_LIGHT     = 22
KEY_WAIT        = 12            ; frames a stick is held before it repeats
KEY_EVERY       = 3             ; and the frames between repeats
UNIT_TICKS      = 14            ; timer ticks the longest small job needs
WORD_TICKS      = 24            ; and the longest piece of the words, eight characters
CARE_TICKS      = 24            ; and the longest job of the care, a row of a drop of water
ENGINE_TICKS    = 15            ; and the longest job of the engine but one (emptying the air)
ROW_TICKS       = 40            ; that one: a row with cells near it, with room to spare
MBEGIN_TICKS    = 25            ; moss and mites: a generation begun, measured at 1,354 cycles
MROW1_TICKS     = 21            ; the first half of a row, 1,150
MROW2_TICKS     = 21            ; the second half, about as long as the first
MOUT_TICKS      = 18            ; the row written out and the next fetched, 985

; The rooms. The shelf takes the kit's menu's place, room 0, so SELECT goes
; back to it. The test card has no shelf.
    IFCONST TESTCARD
ROOM_JAR        = 0
    ELSE
ROOM_SHELF      = 0
ROOM_JAR        = 1
ROOM_LAPSE      = 2             ; the jar, with time lapse's kernel
ROOM_ARENA      = 3             ; breed and battle
ARENA_BOTTLE    = 2             ; the shelf's bottle for it
    ENDIF

; The arena (arena.inc, arena_engine.inc).
A_INIT          = $80           ; ArenaEntry's A: start the room
A_CELL_COL      = $36           ; both strains' colour: A fills a cell, B half of one
A_DARK_COL      = $00           ; the jar where no lamp shines
A_LAMP_COL      = $84           ; A's lamp
B_LAMP_COL      = $C4           ; B's
AB_LAMP_COL     = $A4           ; both
A_START_X       = 24            ; the cursor starts over the middle of A's lamp
A_START_Y       = 10
AJOB_TICKS      = 6             ; the lamp a row on, or the cursor shown or hidden
AS_BEGIN        = 0             ; the engine's stages: a generation begins
AS_SET          = 1             ; a row's masks, place and spread tables
AS_ROW          = 2             ; the row, a byte at a time
AS_OUT          = 3             ; the row written out, the next fetched
AS_WAIT         = 4             ; the generation shown
AS_SEED         = 5             ; a new match sown, a row a job
AS_STOP         = 6             ; the match is over
AS_COUNT        = 7             ; the match over: both strains' cells counted, a row a job
AS_TOOL         = 8             ; between generations: a use of a tool begun, if one waits
AS_FEED         = 9             ; FEED, a row a job, into the bank not on the screen
AS_BACK         = 10            ; and back
AS_SHAKE        = 11            ; SHAKE, a row a job, into the other bank, then shown
AS_CUT          = 12            ; CUT, a row a job
AS_FEED2        = 13            ; FEED, the rest of a row: AS_FEED gathers the strain near it
AS_AI           = 14            ; the console's play: B's lamp and perhaps a tool
AS_PAINT        = 15            ; B's lamp in the picture where it has moved, a row a job
AENGINE_TICKS   = 7             ; the least any engine job asks for
ASOW_TICKS      = 26            ; timer ticks for a row sown
ABEGIN_TICKS    = 26            ; a generation begun
AROW_TICKS      = 15            ; the row's pointers and its first byte
ABYTE_TICKS     = 11            ; each byte after
ASET_TICKS      = 7             ; a row set up
AOUT_TICKS      = 21            ; the row out, its place in the front, and the next in
ATOOL_TICKS     = 19            ; a use begun: SHAKE's six slides the longest
AAI_TICKS       = 16            ; the console's play
APAINT_TICKS    = 4             ; a row of B's lamp painted
AFEED2_TICKS    = 31            ; the rest of a fed row: spread twice, the coin, out
ACUT_TICKS      = 15            ; a row cut
AFEED_TICKS     = 9             ; a row of the strain near a fed row
ABACK_TICKS     = 13            ; a fed row back
ASHAKE_TICKS    = 30            ; a row shaken
; The tools (atool, acharge in arena_zp.inc).
AT_LAMP         = 0             ; the tool in hand, atool's bits 0 and 1
AT_FEED         = 1
AT_CUT          = 2
AT_SHAKE        = 3
AT_STRIP        = $80           ; the cursor is in the strip of tools
AT_PEND         = $30           ; the player's tool waiting to be used, << 4; 0 none
AT_BTOOL        = $0C           ; the console's, B's, << 2, while it is used
AT_B            = $40           ; the use under way is B's
AC_FEED         = $07           ; a player's charges: FEED, 0 to 5,
AC_CUT          = $18           ; CUT, 0 to 3, << 3,
AC_SHAKE        = $20           ; and SHAKE, 0 or 1, << 5
AC_START        = 3 | 2 << 3 | 1 << 5
AMAKE_TICKS     = 20            ; a row of the picture made
LAPSE_TIM1      = 127           ; time lapse's kernel: timer ticks for its first 108 lines,
LAPSE_TIM2      = 18            ; and for the last 16. The kit's timer macros take 127 at most

; The lab (lab.inc, lab_zp.inc), room 3 when no match is asked for. Its shelf
; is kept in RAM bank 3, a record a row, read and written as the jar's rows
; are (JarGet, JarPut): six bytes at a row's index.
RAM_LAB         = 3
LAB_SLOT        = 1             ; bank 3's rows: the nine slots, tubes then bench, from here
LAB_STATE       = 10            ; LAB_MAGIC, the samples left, the dice
LAB_FIGHT       = 11            ; the match asked for: A's two bytes, B's; 0 0 a wild strain
LAB_MAGIC       = $A6           ; the bank holds a shelf
START_SAMPLES   = 4             ; wild samples to begin with: sims/lab_cart.py
MAX_SAMPLES     = 9             ; and at most, with one more after each match
LS_LOAD         = 0             ; lstage: the shelf to read from bank 3
LS_MAKE         = 1             ; the picture being made
LS_OPEN         = 16            ; the lab open: the words' stage, after the arena engine's 16
LT_WILD         = 0             ; the tools, in the strip's order: ltool's low bits
LT_MATE         = 1
LT_POUR         = 2
LT_CODE         = 3
LT_GO           = 4
LT_STRIP        = $80           ; the cursor is in the strip
LA_NONE         = 0             ; lact: the action asked for is the tool in hand + 1
LA_WILD         = 1
LA_MATE         = 2
LA_POUR         = 3
LA_CODE         = 4
LA_GO           = 5             ; done by the words' slice, 13, once the rows are drawn
LA_KEEP         = 6             ; fire on a child on the bench, whatever is in hand
LA_BREED        = $80           ; a cross under way: + 2 x the child + the half done
LD_T1           = $01           ; ldirty: the first line's halves,
LD_T2           = $02
LD_S1           = $04           ; the strip's,
LD_S2           = $08
LD_BUILT        = $10           ; and the first line is built in lbuf
LD_CHECK        = $20           ; a code typed, to be read
LD_CHECK2       = $40           ; and then written again, to compare
LD_WRONG        = $80           ; it is not a strain's: NOT RIGHT
LD_ALL          = LD_T1|LD_T2|LD_S1|LD_S2
LSHELF_Y        = 10            ; the shelf's tubes' top row
LBENCH_Y        = 36            ; the bench's
LTUBE_H         = 12            ; a tube: glass 11 rows, then its bottom
LCAPS           = 4             ; rows above a tube: lifted 2, a cap, a fighter's mark
LBENCH_AT       = 1             ; the bench's first child is the row's byte 1
LACT_TICKS      = 32            ; an action, or a part of a cross: measured up to 1,651
                                ; cycles; four mutations and the bench saved might take 1,800
LROW_TICKS      = 32            ; a row of tubes drawn, both banks and planes: six full, 1,825
LMAKE_TICKS     = 35            ; and with its wall or plank, 2,011
LBUILD_TICKS    = 33            ; the first line built, with the code, 1,906
LTEXT_TICKS     = 36            ; half a line, twelve characters
LCHECK_TICKS    = 33            ; a code typed, read or written again; GO

; The pour, a scene when a jar starts (pour, in jar_zp.inc).
P_FALL          = 1             ; a stream falls from the mouth to the floor
P_FILL          = 2             ; the agar rises from the floor to FILL_TOP
P_STOP          = 3             ; the stream stops, from the top
P_SOW           = 4             ; the agar sets, a row at a time from the top, and the culture is sown

; The shelf's settings (lab, in jar_zp.inc).
LAB_LENGTH      = $03           ; how many generations: forever, 250, 500, 1000;
                                ; the arena's: to the last, 100, 200, 300
LAB_LAPSE       = $80           ; time lapse: the picture off while the jar works
LAB_DONE        = $40           ; the jar has run its length, and stopped

; bits of the shelf's sdirty: the words to draw again
S_NAME          = $03           ; the name, two halves
S_LENGTH        = $04
S_LAPSE         = $08
SWORD_TICKS     = 36            ; the longest piece of the shelf's words, twelve characters
SROW_TICKS      = 20            ; a row of the shelf drawn, both banks and planes

; bits of the arena's adirty: the words to draw again
AD_GENH         = $01           ; the count, its high two digits
AD_GENL         = $02           ; and its low two
AD_LABEL        = $04           ; LAPSING or DONE AT
AD_GENSW        = $08           ; GENS
AD_CELL0        = $10           ; the strip's cells, LAMP to SHAKE: $10 to $80
AD_CELLS        = $F0
AD_END          = $F0           ; after the end, the same bits: the two lines' halves
ATEXT_TICKS     = 36            ; twelve characters drawn
ACOUNT_TICKS    = 18            ; a row's cells counted, and after the last the result and its line
AWORD_TICKS     = 26            ; the longest piece of the arena's words, eight characters

; The engine's stages: a generation, in jobs short enough for the picture-off time.
E_BEGIN         = 0             ; take up the light, and clear the engine's sums
E_ROW           = 1             ; a row of the next generation
E_SCORE         = 2             ; has anything left by the mouth?
E_AIR           = 3             ; a spore: empty the air
E_WAIT          = 4             ; when it is time: the score, the mood, and show it

; The tools, in the strip's order (sims/moss_model.py's TOOLS, without CODE yet).
TOOL_WATER      = 0
TOOL_TRIM       = 1
TOOL_LIGHT      = 2
TOOL_WARM       = 3
TOOL_LID        = 4
TOOLS           = 5
IN_STRIP        = $80           ; in `tool`: the cursor is down in the strip

; The care's jobs.
JOB_NONE        = 0
JOB_WATER       = 1
JOB_TRIM        = 2
JOB_LID         = 3
DROP_EVERY      = 20            ; fire held drops again after this many frames

; bits of edirty: the words to draw again
D_MOOD          = $01
D_SPORES        = $02
D_DROPS         = $04
D_WARM          = $08
D_GENH          = $10           ; on the second line, in time lapse or at the end: the
D_GENL          = $20           ; generations, the high two digits and the low two,
D_LABEL         = $40           ; the word before them,
D_GENSW         = $80           ; and the word after

MOOD_DEAD       = 0             ; as sims/moss_model.py's MOODS
MOOD_ASLEEP     = 1
MOOD_CONTENT    = 2
MOOD_BOILING    = 3

; bits of eflags
F_ABOVE         = $01           ; the row above has cells
F_HERE          = $02           ; the row being worked out has
F_BELOW         = $04           ; the row below has
F_SPORE         = $08           ; a spore has left, to be counted when the generation shows
F_ROW0          = $10           ; the new row 0 has: something has left
F_AIR           = $20           ; the new rows of open air have
F_BODY          = $40           ; the new rows under them have
F_LIT           = $80           ; the row being worked out is in the light
