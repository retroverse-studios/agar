; The lab's variables, laid over the arena's (arena_zp.inc), from `tool` to
; the byte before `culture`: the lab and a match share room 3 and never run
; at once. Kept from the jar's, as the arena keeps them: jbank, jlast, jr and
; jp; held and lastjoy. The shelf itself is kept in RAM bank 3 (RAM_LAB), and
; copied here while the lab is open.

lstage  ds 1            ; LS_LOAD, LS_MAKE, LS_OPEN
lrow    ds 1            ; the next row of the picture to draw; $FF none
lend    ds 1            ; and the last
lcur    ds 1            ; the cursor: tubes 0 to 5, the bench 6 to 8
ltool   ds 1            ; the tool in hand, LT_WILD and so on; LT_STRIP: in the strip
lpa     ds 1            ; the first parent marked: its tube + 1; 0 none
lpb     ds 1            ; the second, while they are crossed
lgo     ds 1            ; the first fighter chosen: its tube + 1; 0 none
ldirty  ds 1            ; words to draw: LD_T1 and so on
lsamples ds 1           ; wild samples left
ldice   ds 1            ; the dice, never 0
lact    ds 1            ; an action asked for, done by the lab's own job: LA_NONE and so on
; Nine slots, three bytes each: the strain's two as the arena keeps them,
; then how many times it was bred. Tubes 0 to 5, then the bench. A first
; byte of 0: empty.
lslots  ds 3 * 9
lbuf    ds 24           ; a line of words on its way to the screen, a byte a column
LAB_END

; While the first line is built, its code is worked out in the kit's
; scratch, which DrawStr leaves alone until it is called. The dice keep Y
; and a part of a roll in two more bytes of it.
lcrc    = mw            ; the code's check
lacc    = mw+1          ; the character being gathered, a bit at a time
lcnt    = mb            ; bits still to come in it
lpos    = r0            ; its column
lry     = pSL           ; LRoll's: Y kept
lrt     = pSH           ; and the low four bits' steps

; A code being typed (CODE), in bytes of the jar's that the lab has no other
; use for and a match sets afresh: five characters, 0 to 31 in the alphabet,
; and the one the stick is on, 1 to 5; 0 none.
lcode   = curx          ; curx, cury, curat, light and lshown
lcpos   = cjob
