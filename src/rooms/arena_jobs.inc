; The arena engine's other slice: everything but working out a row, which is
; arena_engine.inc's. Sowing a match, beginning a generation, pointing the
; pointers at the tables before each half row, writing a row out and fetching
; the next, and showing the generation.

; One job, from the jar's slice by JarCall: this must be the slice's first
; byte. Carry set if it did something and there may be more to do.
        SUBROUTINE
AJob    ldx astage
        lda AJobHi,x
        pha
        lda AJobLo,x
        pha
        rts
; By stage: AS_BEGIN, AS_SET1, AS_ROW, AS_SET2, AS_ROW2, AS_OUT, AS_WAIT, AS_SEED, AS_STOP.
; The rows are the other slice's.
AJobLo  .byte <(ABegin-1), <(ASetup-1), <(AStop-1), <(ASetup-1), <(AStop-1), <(AOut-1), <(AWait-1), <(ASeed-1), <(AStop-1)
AJobHi  .byte >(ABegin-1), >(ASetup-1), >(AStop-1), >(ASetup-1), >(AStop-1), >(AOut-1), >(AWait-1), >(ASeed-1), >(AStop-1)

AStop   clc
        rts

; Sow row ay of a new match, in both banks: a cell where two tables agree, 1
; in 2 and 1 in 4. Above row A_SPLIT it is A's, from it down B's.
        SUBROUTINE
ASeed   TIME_LEFT ASOW_TICKS
        bcs .go
        rts
.go     lda ay                  ; the place for byte 0: the seed + 6 x the row
        asl
        sta aspr
        asl
        clc
        adc aspr
        clc
        adc anoise
        sta adi
        jsr AMaskOf
        sec
        sbc #5
        sta amidx               ; byte 0's mask
        ldx #0
.b      lda adi
        and #127
        tay
        lda AS64,y
        sta aspr
        tya
        clc
        adc #A_SOW_SECOND
        and #127
        tay
        lda AS32,y
        and aspr
        ldy amidx
        and ASMasks,y
        sta jr,x
        inc adi
        inc amidx
        inx
        cpx #6
        bne .b
        ldy ay
        iny
        lda ay
        cmp #A_SPLIT
        bcs .lowB
        lda #RAM_JAR_A          ; A: both planes
        jsr JarPut
        ldy ay
        iny
        lda #RAM_JAR_B
        jsr JarPut
        jmp .next
.lowB   lda #RAM_JAR_A          ; B: the second plane only. The first is clear
        jsr JarPutB
        ldy ay
        iny
        lda #RAM_JAR_B
        jsr JarPutB
.next   inc ay
        lda ay
        cmp #CELL_ROWS
        bcc .more
        lda #AS_BEGIN
        sta astage
.more   sec
        rts

; A generation begins: empty sums, rows 0 and 1.
        SUBROUTINE
ABegin  TIME_LEFT ABEGIN_TICKS
        bcs .go
        rts
.go     lda #0
        ldx #AENG_END-ag0-1
.z      sta ag0,x
        dex
        bpl .z
        sta lagA
        sta lagB
        sta alive
        sta ay
        ldy #1                  ; row 0 into this row
        jsr AGet
        ldx #12
.mv     lda nA,x                ; nA, ag1, nB to hA, ag3, hB
        sta hA,x
        dex
        bpl .mv
        ldy #2                  ; row 1 into the next
        jsr AGet
        lda #AS_SET1
        sta astage
        sec
        rts

; The row at index Y of the bank on the screen into nA and nB.
AGet    sty aspr
        lda jbank
        jsr JarGet
        ldx #5
.a      lda jr,x
        sta nA,x
        dex
        bpl .a
        ldy aspr
        lda jbank
        jsr JarGetB
        ldx #5
.c      lda nA,x                ; the second plane is A and B
        eor #$FF
        and jr,x
        sta nB,x
        dex
        bpl .c
        rts

; For row ay, the job before each half of it: its mask (amidx) and its place
; in the tables (adi), each for byte 5, and the six pointers: A's and B's
; spread, two levels more in their own lamp's light; the attacks, by the
; attacker's bite less the armour; and age, by life. It waits for time enough
; for the half row too, which comes straight after, before anything can use
; the kit's scratch that four of the pointers are in.
        SUBROUTINE
ASetup  TIME_LEFT ASET_TICKS+AROW_TICKS
        bcs .go
        rts
.go     jsr AMaskOf
        sta amidx
        lda ay                  ; noise + 6 x row + 5
        asl
        sta aspr
        asl
        clc
        adc aspr
        clc
        adc anoise
        clc
        adc #5
        sta adi
        lda astrA               ; A's spread
        ldy light
        jsr ASpread
        sta pSprA
        stx pSprA+1
        lda astrB               ; B's
        ldy lampb
        jsr ASpread
        sta pSprB
        stx pSprB+1
        lda astrA+1             ; B attacks A: B's bite - A's armour + 4
        lsr
        lsr
        lsr
        and #7
        sta aspr
        lda astrB
        and #7
        jsr AAttack
        sta pAtkBA
        stx pAtkBA+1
        lda astrB+1             ; A attacks B
        lsr
        lsr
        lsr
        and #7
        sta aspr
        lda astrA
        and #7
        jsr AAttack
        sta pAtkAB
        stx pAtkAB+1
        lda astrA+1             ; age
        jsr AAge
        sta pAgeA
        stx pAgeA+1
        lda astrB+1
        jsr AAge
        sta pAgeB
        stx pAgeB+1
        inc astage              ; AS_ROW or AS_ROW2 next
        sec
        rts

; Row ay's place in the masks, for byte 5 -> A.
AMaskOf ldx ay
        cpx #A_FULL_FROM
        bcs .full
        inx
        lda AMaskAt,x
        rts
.full   lda #A_FULL_AT
        rts

; A strain's first byte, and Y its lamp's top row -> A, X: its spread table.
ASpread lsr
        lsr
        lsr
        and #7
        tax
        dex                     ; the level, 0 to 4
        bit astrA+1             ; lamps in this match?
        bvc .plain
        lda ay
        sty aspr
        sec
        sbc aspr
        cmp #A_LAMP_H
        bcs .plain
        inx                     ; in its own light
        inx
.plain  ldy ASprT,x
        jmp ATable

; A the attacker's bite, aspr the armour -> A, X: the attack's table.
AAttack sec
        sbc aspr
        clc
        adc #4
        tax
        ldy AAtkT,x
        jmp ATable

; A a strain's second byte -> A, X: its age's table.
AAge    and #7
        tax
        dex
        ldy AAgeT,x
ATable  lda ATabHi,y
        tax
        lda ATabLo,y
        rts

; The row written out to the bank not on the screen, and the next fetched.
        SUBROUTINE
AOut    TIME_LEFT AOUT_TICKS
        bcs .go
        rts
.go     lda lagA
        sta hA
        lda lagB
        sta hB
        ldx #5                  ; the new row, out: A in both planes,
.o      lda hA,x
        sta jr,x
        dex
        bpl .o
        ldy ay
        iny
        lda jbank
        eor #RAM_JAR_A^RAM_JAR_B
        jsr JarPut
        ldx #5                  ; then A and B in the second
.o2     lda hA,x
        ora hB,x
        sta jr,x
        dex
        bpl .o2
        ldy ay
        iny
        lda jbank
        eor #RAM_JAR_A^RAM_JAR_B
        jsr JarPutB
        ldx #12                 ; the next row becomes this one
.mv     lda nA,x
        sta hA,x
        dex
        bpl .mv
        lda #AS_SET1
        sta astage
        inc ay
        lda ay
        cmp #CELL_ROWS
        bcs .last
        cmp #CELL_ROWS-1
        bcs .floor              ; the next row is the floor: nothing to fetch
        adc #2                  ; (carry is clear) the row after it, by index
        tay
        jsr AGet
        sec
        rts
.floor  ldx #12
        lda #0
.f      sta nA,x
        dex
        bpl .f
        sec
        rts
.last   lda #AS_WAIT
        sta astage
        sec
        rts

; The generation is shown, counted, and the noise moves on. A match is over
; when a strain has nothing left.
        SUBROUTINE
AWait   lda anoise
        clc
        adc #A_NOISE_STEP
        sta anoise
        lda jbank
        eor #RAM_JAR_A^RAM_JAR_B
        sta jbank
        sed                     ; one more generation, in decimal
        lda egen
        clc
        adc #1
        sta egen
        lda egenh
        adc #0
        sta egenh
        cld
AShown  lda #AS_BEGIN           ; (the tests look at the jar here)
        ldx alive
        cpx #3
        beq .on
        lda #AS_STOP
.on     sta astage
        sec
        rts

        SUBROUTINE              ; (the kit's fixed slice follows, and starts without one)
        include "arena_jobs_tables.inc"
        IF AJob != $F000
            ECHO "AJob must be the slice's first byte: JarCall enters at $F000"
            ERR
        ENDIF
