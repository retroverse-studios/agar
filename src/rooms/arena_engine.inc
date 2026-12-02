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
; the lamps: the spread's pointers are set once a row (ASetup), and the
; attacks' and age's, which are in the kit's scratch, at each call here.
;
; On screen the first plane is A and the second A and B, as moss and mites.
; The engine keeps three rows: this one (hA, hB), the next (nA, nB), and the
; row above already spread (AA, AB). It writes the new row over this one a
; byte behind where it reads (lagA, lagB), so it needs no row of its own.

; The engine is two slices. This one works out a row, a byte at a time for as
; long as there is time, and holds the chance tables; arena_jobs.inc does the
; rest. The jar's slice calls whichever a stage needs (AEngine, jar.inc).
;
; From the jar's slice by JarCall: this must be the slice's first byte. Carry
; set if the row is done; clear if there was no time for more.
        SUBROUTINE
ARow    TIME_LEFT AROW_TICKS
        bcs .go
        rts
.go     jsr APointers
        lda ay                  ; the byte next: adi less the row's place,
        asl                     ; noise + 6 x the row
        sta aspr
        asl
        clc
        adc aspr
        clc
        adc anoise
        eor #$FF
        sec
        adc adi
        tax
.b      jsr AByte
        dex
        bmi .done
        TIME_LEFT ABYTE_TICKS
        bcs .b
        rts
.done   lda #AS_OUT
        sta astage
        sec
        rts

; The attacks' tables, by the attacker's bite less the armour, and age's, by
; life. They depend only on the strains, but the kit's scratch they are in
; lasts only while this slice has the time.
APointers
        lda astrA+1             ; B attacks A: B's bite - A's armour + 4
        lsr
        lsr
        lsr
        and #7
        sta aspr
        lda astrB
        and #7
        clc
        adc #4
        sec
        sbc aspr
        tax
        lda AAtkLo,x
        sta pAtkBA
        lda AAtkHi,x
        sta pAtkBA+1
        lda astrB+1             ; A attacks B
        lsr
        lsr
        lsr
        and #7
        sta aspr
        lda astrA
        and #7
        clc
        adc #4
        sec
        sbc aspr
        tax
        lda AAtkLo,x
        sta pAtkAB
        lda AAtkHi,x
        sta pAtkAB+1
        lda astrA+1             ; age, by life
        and #7
        tax
        lda AAgeLo-1,x
        sta pAgeA
        lda AAgeHi-1,x
        sta pAgeA+1
        lda astrB+1
        and #7
        tax
        lda AAgeLo-1,x
        sta pAgeB
        lda AAgeHi-1,x
        sta pAgeB+1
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
        tay
        ora anearA
        ora AA,x                ; and the row above
        sta anearA
        sty AA,x                ; this row, spread, for the next
        ASPREAD nB              ; B the same
        sta anearB
        ASPREAD hB
        tay
        ora anearB
        ora AB,x
        sta anearB
        sty AB,x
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
