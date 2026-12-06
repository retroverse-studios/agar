; The jar room's variables. They fill the room's 86 bytes, and `culture` takes
; one more, from the 12 the kit keeps for the stack: the deepest the stack
; goes is 8 bytes, and the tests check it never reaches the variables.
jbank   ds 1            ; the RAM bank on the screen; NOT_READY while the picture is being made
jrow    ds 1            ; the kernel: the row's index
jtmp    ds 1            ; the kernel: a byte on its way to the screen
jlast   ds 1            ; the kernel: the index of the last row of cells
curx    ds 1            ; the cursor: column 0-47
cury    ds 1            ; and row 0-61
curat   ds 1            ; the index whose ENABL byte is set; $FF none
light   ds 1            ; the light's top row, where it is wanted
lshown  ds 1            ; and where the picture has it
held    ds 1            ; frames the stick has not changed
lastjoy ds 1
jp      ds 2            ; a table's address in the write port, or two digits to draw

; The engine reads the byte before jr and the byte after it, and both must be
; empty while it works. They are the care's two counters, which are 0 whenever
; no care is under way, and the engine does not work while one is.
cjob    ds 1            ; the care under way: JOB_NONE and so on
jr      ds 6            ; a row of cells on its way to or from the RAM
crow    ds 1            ; the row of a drop of water the care has got to

; The care.
tool    ds 1            ; the tool in hand, TOOL_WATER and so on; bit 7: the cursor is in the strip
tshown  ds 1            ; the tool as the strip shows it
warm    ds 1            ; 0 to 2
drops   ds 1            ; drops in the can
refill  ds 1            ; frames towards the next
fheld   ds 1            ; frames fire has been held, counted round to DROP_EVERY
cwn     ds 1            ; the place in the noise water falls by

; The engine. Between its jobs, it and the care use as scratch the kit's t0,
; mb and the low bytes of pSL, pSH, pDL and pDH, and the kernel's jtmp and jrow.
estage  ds 1            ; E_BEGIN and so on
ey      ds 1            ; the row it has got to; while the picture is being made, how far that is
elight  ds 1            ; the light this generation lives by
elid    ds 1            ; the lid: 0 off, 1 on
ewait   ds 1            ; frames since the last generation was shown
eflags  ds 1
edi     ds 1            ; the place in Keep
enoise  ds 1
espores ds 1            ; spores released, in decimal. Moss and mites: the moss, per cent, in decimal
edirty  ds 1            ; words to draw again: D_MOOD and so on

; From here to the end, 48 bytes are the Life engine's, or with moss and mites
; that engine's instead (mites.inc): a jar runs one culture at a time.
ECULT
echg    ds 2            ; cells changed in this generation
emood   ds 1
ehpos   ds 1            ; the history: where the next count goes; bit 7 once it is full
ehist   ds 8            ; cells changed, the last eight generations, 255 at most
ea0     ds 6            ; the row above: each cell's count with its two neighbours, the ones
ea1     ds 6            ; and the twos
ec      ds 6            ; the row being worked out: its cells
em0     ds 6            ; its two neighbours' count, the ones
em1     ds 6            ; and the twos
eo      ds 6            ; the new row
ECULT_END
culture ds 1            ; 0 the moss jar (Life), 1 moss and mites

; Four bytes more, which the kit keeps for its multiply's pointers: their high
; bytes. Agar never multiplies (decision 29). They outlast a room, so the
; shelf's choices reach the jar.
lab     = pSL+1         ; the shelf's settings: LAB_LENGTH, LAB_LAPSE
egenh   = pSH+1         ; generations shown, in decimal, the high two digits. The
                        ; kit's start leaves $F0 or more here, which no count can be
egen    = pDL+1         ; and the low two
pour    = pDH+1         ; the pour under way, P_FALL and so on; 0 none
aroom   = pour          ; room 3: the slice working it, SL_LAB or SL_ARENA, a match;
                        ; 0, from the shelf, the lab. The jar's pour is not in room 3
