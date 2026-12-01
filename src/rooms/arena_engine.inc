; The arena: the next generation of two strains, worked out from the bank on
; the screen into the other, a job at a time, then shown all at once.
; sims/arena_cart.py is the rule, and tests/test_arena.py holds this to it
; generation by generation.
;
; As moss and mites (mites.inc), each cell asks only whether any of its eight
; neighbours is A, and whether any is B, eight cells a byte. Then, a byte at
; a time:
;
;       A falls         if B is beside it, with B's attack on it
;       A stays         if it did not fall, and does not die of age
;       an empty cell   A may take it if A is beside it, and A is a cell
;                       strain or B is beside it too; the same for B. If both
;                       may, the coin says which tries. The one that tries
;                       takes it with its spread's chance
;       a mite strain   breeds where the other strain fell to it
;
; Every chance is read from a table of 128 bytes in which each bit is set in
; n of them (arena_engine_tables.inc). Which table depends on the strains and
; the lamps, so each job points six pointers at the tables first (ASetup).
;
; On screen the first plane is A and the second A and B, as moss and mites.
; The engine keeps three rows: this one (hA, hB), the next (nA, nB), and the
; row above already spread (AA, AB). It writes the new row over this one a
; byte behind where it reads (lagA, lagB), so it needs no row of its own.

; The engine is two slices. This one works out half a row at a time, and
; holds the chance tables; arena_jobs.inc does the rest. The jar's slice
; calls whichever a stage needs (ArenaWork, jar.inc).
;
; Half a row, from the jar's slice by JarCall: this must be the slice's first
; byte. The job before it set the pointers, and asked for time enough for both.
; Carry set if it did something and there may be more to do.
        SUBROUTINE
ARow    TIME_LEFT AROW_TICKS
        bcs .go
        lda astage              ; (never, but if so the pointers may be stale:
        sec                     ; set them again first)
        sbc #1
        sta astage
        clc
        rts
.go     lda astage
        cmp #AS_ROW2
        beq .second
        lda #0                  ; bytes 5 to 3
        sta lagA
        sta lagB
        ldx #5
        jsr AByte
        ldx #4
        jsr AByte
        ldx #3
        jsr AByte
        lda #AS_SET2
        sta astage
        sec
        rts
.second lda amidx               ; bytes 2 to 0
        sec
        sbc #3
        sta amidx
        lda adi
        sec
        sbc #3
        sta adi
        ldx #2
        jsr AByte
        ldx #1
        jsr AByte
        ldx #0
        jsr AByte
        lda #AS_OUT
        sta astage
        sec
        rts

; The spread of row {1} at byte X: each cell, or a cell either side, is set.
        MAC ASPREAD
        lda {1}-1,x
        lsr
        lda {1},x
        ror
        sta aspr
        lda {1}+1,x
        asl
        lda {1},x
        rol
        ora aspr
        ora {1},x
        ENDM

; Byte X of row ay, its place in the tables adi and in the masks amidx.
        SUBROUTINE
AByte   ASPREAD nA              ; A beside each cell: the row below,
        sta anearA
        ASPREAD hA              ; this row,
        sta akeepA
        ora anearA
        ora AA,x                ; and the row above
        sta anearA
        lda akeepA
        sta AA,x                ; this row, spread, for the next
        ASPREAD nB              ; B the same
        sta anearB
        ASPREAD hB
        sta akeepA
        ora anearB
        ora AB,x
        sta anearB
        lda akeepA
        sta AB,x
        lda adi                 ; the attacks: 43 on in the tables
        clc
        adc #A_OFF_ATTACK
        and #127
        tay
        lda hA,x                ; A that B is beside, falling
        and anearB
        and (pAtkBA),y
        sta afallA
        lda hB,x                ; B that A is beside
        and anearA
        and (pAtkAB),y
        sta afallB
        tya                     ; age: 85 on
        clc
        adc #A_OFF_AGE-A_OFF_ATTACK
        and #127
        tay
        lda (pAgeA),y           ; A that stays: not fallen, not dead of age
        ora afallA
        eor #$FF
        and hA,x
        sta akeepA
        lda (pAgeB),y           ; B the same
        ora afallB
        eor #$FF
        and hB,x
        bit astrB               ; B a mite: it breeds where A fell
        bpl .kb
        ora afallA
.kb     sta afallA              ; afallA is B kept from here
        bit astrA               ; A a mite: where B fell
        bpl .ka
        lda akeepA
        ora afallB
        sta akeepA
.ka     lda #$FF                ; who may take an empty cell: A, if A is beside it
        bit astrA               ; and A is a cell strain, or B is beside it too
        bpl .ca
        lda anearB
.ca     and anearA
        pha
        lda #$FF                ; and B
        bit astrB
        bpl .cb
        lda anearA
.cb     and anearB
        sta anearB
        pla
        sta anearA
        lda adi                 ; the coin, at the place itself
        and #127
        tay
        lda ACoin,y
        sta aspr
        lda anearB              ; A tries where B may not, or the coin says A
        eor #$FF
        ora aspr
        and anearA
        pha
        lda aspr
        eor #$FF
        sta aspr
        lda anearA              ; B where A may not, or the coin says B
        eor #$FF
        ora aspr
        and anearB
        sta anearB
        pla
        sta anearA
        lda hA,x                ; the empty cells inside the jar
        ora hB,x
        eor #$FF
        ldy amidx
        and AMasks,y
        sta aspr
        lda adi
        and #127
        tay
        lda aspr                ; A spreads into those it tries
        and anearA
        and (pSprA),y
        ora akeepA
        pha                     ; A's new byte
        lda aspr
        and anearB
        and (pSprB),y
        ora afallA              ; B's new byte
        ldy lagB                ; the byte before, a byte behind
        sty hB+1,x
        sta lagB
        beq .nb
        lda #2
        ora alive
        sta alive
.nb     ldy lagA
        sty hA+1,x
        pla
        sta lagA
        beq .na
        lda #1
        ora alive
        sta alive
.na     dec amidx
        dec adi
        rts

        include "arena_rows_tables.inc"
        IF ARow != $F000
            ECHO "ARow must be the slice's first byte: JarCall enters at $F000"
            ERR
        ENDIF
