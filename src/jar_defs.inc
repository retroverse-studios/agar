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
