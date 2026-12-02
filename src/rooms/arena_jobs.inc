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
; By stage: AS_BEGIN, AS_SET, AS_ROW, AS_OUT, AS_WAIT, AS_SEED, AS_STOP,
; AS_COUNT. The row is arena_engine.inc's; the stages between generations,
; from AS_TOOL, are arena_tools.inc's.
AJobLo  .byte <(ABegin-1), <(ASetup-1), <(AStop-1), <(AOut-1), <(AWait-1), <(ASeed-1), <(AStop-1), <(ACount-1)
AJobHi  .byte >(ABegin-1), >(ASetup-1), >(AStop-1), >(AOut-1), >(AWait-1), >(ASeed-1), >(AStop-1), >(ACount-1)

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
.next   jsr AFront              ; the front, as the console reads it
        inc ay
        lda ay
        cmp #CELL_ROWS
        bcc .more
        lda #AS_TOOL            ; the console plays before the first generation
        sta astage
.more   sec
        rts

; A generation begins: A's lamp where the player has it now, empty sums,
; rows 0 and 1.
        SUBROUTINE
ABegin  TIME_LEFT ABEGIN_TICKS
        bcs .go
        rts
.go     lda light
        sta alamp
        lda #$FF                ; the front, found again as the rows are worked
        sta aai
        lda #0
        sta aai+1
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
        lda #AS_SET
        sta astage
        sec
        rts

; Row ay's place in the front: A's last row (aai+1), and B's first (aai,
; $FF until there is one), from the new row in hA and hB, or the sown one in
; jr. The console plays from these between generations (arena_tools.inc).
        SUBROUTINE
AFront  lda astage
        cmp #AS_SEED
        beq .sown
        ldx #5                  ; A in the new row?
        lda #0
.a      ora hA,x
        dex
        bpl .a
        cmp #0
        beq .b
        lda ay
        sta aai+1
.b      lda aai                 ; and B, until its first row is found
        bpl .out
        ldx #5
        lda #0
.c      ora hB,x
        dex
        bpl .c
        cmp #0
        beq .out
        lda ay
        sta aai
.out    rts
.sown   ldx #5                  ; sown: above A_SPLIT A's, from it B's
        lda #0
.s      ora jr,x
        dex
        bpl .s
        cmp #0
        beq .out
        ldx ay
        cpx #A_SPLIT
        bcs .sb
        stx aai+1
        rts
.sb     ldx aai
        bpl .out
        ldx ay
        stx aai
        rts

; The row at index Y of the bank on the screen into nA and nB.
        SUBROUTINE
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

; For row ay, the job before it: its mask (amidx) and its place in the
; tables (adi), each for byte 5, nothing written yet (lagA, lagB), and A's and
; B's spread, two levels more in their own lamp's light.
        SUBROUTINE
ASetup  TIME_LEFT ASET_TICKS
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
        lda #0
        sta lagA
        sta lagB
        lda astrA               ; A's spread
        ldy alamp
        jsr ASpread
        sta pSprA
        sty pSprA+1
        lda astrB               ; B's
        ldy lampb
        jsr ASpread
        sta pSprB
        sty pSprB+1
        lda #AS_ROW
        sta astage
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

; A strain's first byte, and Y its lamp's top row -> A, Y: its spread table.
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
.plain  lda ASprLo,x
        ldy ASprHi,x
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
        jsr AFront              ; the front, from the new row
        ldx #12                 ; the next row becomes this one
.mv     lda nA,x
        sta hA,x
        dex
        bpl .mv
        lda #AS_SET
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
; when a strain has nothing left, or at its length.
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
        lda egen                ; every 50 generations a FEED more, every 100
        cmp #$50                ; a CUT, for both players
        beq .feed
        cmp #0
        bne .counted
        ldx #1
.cut    lda acharge,x
        and #AC_CUT
        cmp #AC_CUT             ; 3 at most
        beq .cn
        lda acharge,x
        clc
        adc #1 << 3
        sta acharge,x
.cn     dex
        bpl .cut
.feed   ldx #1
.fd     lda acharge,x
        and #AC_FEED
        cmp #5                  ; 5 at most
        bcs .fn
        inc acharge,x
.fn     dex
        bpl .fd
        lda adirty              ; the strip's numbers
        ora #AD_CELL0 << AT_FEED | AD_CELL0 << AT_CUT
        sta adirty
.counted
        bit lab                 ; in time lapse, the count on the screen
        bpl AShown
        lda adirty
        ora #AD_GENH|AD_GENL
        sta adirty
AShown  lda alive               ; (the tests look at the jar here)
        cmp #3
        bne .over
        lda lab
        and #LAB_LENGTH
        beq .on                 ; to the last
        tax
        lda egen
        cmp AEndLo-1,x
        bne .on
        lda egenh
        cmp AEndHi-1,x
        bne .on
.over   lda lab
        ora #LAB_DONE
        sta lab
        lda #0                  ; no words until the cells are counted
        sta adirty
        sta ay
        ldx #3
.z      sta acntA,x
        dex
        bpl .z
        lda #AS_COUNT
        sta astage
        sec
        rts
.on     lda #AS_TOOL            ; a tool, if one waits, then the next
        sta astage
        sec
        rts
AEndLo  .byte $00, $00, $00     ; the lengths in decimal: 100, 200, 300
AEndHi  .byte $01, $02, $03

; The match is over: both strains' cells counted, a row at a time while there
; is time. Then who won and why (aresult), as verdict() in sims/arena_cart.py:
; the last strain left, or with both left at the length, the more cells. And
; the second line, YOU 0812    CONSOLE 0644, for the words to draw.
        SUBROUTINE
ACount  TIME_LEFT ACOUNT_TICKS
        bcs .go
        rts
.go     ldy ay
        iny
        lda jbank
        jsr JarGet              ; A
        ldx #5
.a      lda jr,x
        sta AB,x
        ldy jr,x
        lda APop,y
        sed
        clc
        adc acntA
        sta acntA
        lda acntA+1
        adc #0
        sta acntA+1
        cld
        dex
        bpl .a
        ldy ay
        iny
        lda jbank
        jsr JarGetB             ; B: the second plane less A
        ldx #5
.b      lda AB,x
        eor #$FF
        and jr,x
        tay
        lda APop,y
        sed
        clc
        adc acntB
        sta acntB
        lda acntB+1
        adc #0
        sta acntB+1
        cld
        dex
        bpl .b
        inc ay
        lda ay
        cmp #CELL_ROWS
        bcc ACount
        ldy #0                  ; who won: A alone left,
        lda alive
        cmp #1
        beq .won
        ldy #2                  ; B alone,
        cmp #2
        beq .won
        ldy #4                  ; neither,
        cmp #0
        beq .won
        ldy #1                  ; or both, at the length: the more cells
        lda acntA+1
        cmp acntB+1
        bne .more
        lda acntA
        cmp acntB
        beq .same
.more   bcs .won
        ldy #3
        bne .won
.same   ldy #5
.won    sty aresult
        ldx #23                 ; the second line
.t      lda ALine2,x
        sta aline,x
        dex
        bpl .t
        lda acntA+1
        ldx #4
        jsr .digits
        lda acntA
        jsr .digits
        lda acntB+1
        ldx #20
        jsr .digits
        lda acntB
        jsr .digits
        lda #AD_END
        sta adirty
        lda #AS_STOP
        sta astage
        clc
        rts
.digits pha                     ; A in decimal, two characters at aline + X
        lsr
        lsr
        lsr
        lsr
        ora #"0"
        sta aline,x
        pla
        and #$0F
        ora #"0"
        sta aline+1,x
        inx
        inx
        rts
ALine2  .byte "YOU 0000    CONSOLE 0000"


        SUBROUTINE              ; (the kit's fixed slice follows, and starts without one)
        include "arena_jobs_tables.inc"
        IF AJob != $F000
            ECHO "AJob must be the slice's first byte: JarCall enters at $F000"
            ERR
        ENDIF
