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
; AS_TOOL, AS_FEED, AS_BACK, AS_SHAKE, AS_CUT. The row is the other slice's.
AJobLo  .byte <(ABegin-1), <(ASetup-1), <(AStop-1), <(AOut-1), <(AWait-1), <(ASeed-1), <(AStop-1)
        .byte <(ATool-1), <(AFeed-1), <(ABack-1), <(AShake-1), <(ACut-1)
AJobHi  .byte >(ABegin-1), >(ASetup-1), >(AStop-1), >(AOut-1), >(AWait-1), >(ASeed-1), >(AStop-1)
        .byte >(ATool-1), >(AFeed-1), >(ABack-1), >(AShake-1), >(ACut-1)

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

; A generation begins: A's lamp where the player has it now, empty sums,
; rows 0 and 1.
        SUBROUTINE
ABegin  TIME_LEFT ABEGIN_TICKS
        bcs .go
        rts
.go     lda light
        sta alamp
        lda #0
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
        lda #AD_LABEL|AD_GENSW|AD_GENH|AD_GENL
        sta adirty              ; over the strip, which is not drawn again
        lda #AS_STOP
        sta astage
        clc
        rts
.on     lda #AS_TOOL            ; a tool, if one waits, then the next
        sta astage
        sec
        rts
AEndLo  .byte $00, $00, $00     ; the lengths in decimal: 100, 200, 300
AEndHi  .byte $01, $02, $03


;---------------------------------------------------------------- the tools
; Between two generations: the player's use, if fire asked for one (AT_PEND
; in atool), at the cursor, which stays where it was until then.
; sims/arena_cart.py's use() is the rule: CUT clears a square of 3 in both
; strains; FEED gives A about half the empty cells of a square of 5 that have
; A within two cells; SHAKE slides each band of 8 columns 0 to 3 rows up or
; down. A use's dice are at the noise + 31.
;
; CUT is done at once. FEED works a row a job into the bank not on the
; screen, from the bank on it, so that every row sees A as it was, then
; copies its rows back. SHAKE works the whole jar a row a job into the other
; bank, and then shows it.
        SUBROUTINE
ATool   lda atool
        and #AT_PEND
        bne .use
        lda #AS_BEGIN           ; nothing waits
        sta astage
        sec
        rts
.use    TIME_LEFT ATOOL_TICKS
        bcs .go
        rts
.go     lda atool               ; (the timer's check took A)
        and #AT_PEND
        cmp #AT_SHAKE << 4
        bne .sq
        jmp AShakeSet
.sq     ldx #2                  ; FEED: the square of 5,
        ldy #AS_FEED
        cmp #AT_CUT << 4
        bne .feed
        dex                     ; CUT: of 3
        ldy #AS_CUT
.feed   sty astage
        jsr ASquare
        sec
        rts

; A square of X either side of the cursor, inside the jar's 48 by 62: its
; columns as a row in AA, its rows ay to amidx.
ASquare stx aspr
        lda #0
        ldy #5
.z      sta AA,y
        dey
        bpl .z
        lda cury
        sec
        sbc aspr
        bcs .top
        lda #0
.top    sta ay
        lda cury
        clc
        adc aspr
        cmp #CELL_ROWS
        bcc .bot
        lda #CELL_ROWS-1
.bot    sta amidx
        lda curx                ; the last column,
        clc
        adc aspr
        cmp #JAR_W
        bcc .last
        lda #JAR_W-1
.last   sta adi
        lda curx                ; and the first
        sec
        sbc aspr
        bcs .col
        lda #0
.col    pha
        lsr
        lsr
        lsr
        tay                     ; its byte
        pla
        pha
        and #7
        tax
        lda ABit,x              ; and its bit
        ora AA,y
        sta AA,y
        pla
        cmp adi
        bcs .done
        adc #1                  ; (carry is clear)
        jmp .col
.done   rts
ABit    .byte $80, $40, $20, $10, $08, $04, $02, $01

; CUT, row ay: both planes, less the square.
        SUBROUTINE
ACut    TIME_LEFT ACUT_TICKS
        bcs .go
        rts
.go     ldy ay
        iny
        lda jbank
        jsr JarGetB             ; A and B first: JarPut writes both planes
        ldx #5
.b      lda AA,x
        eor #$FF
        and jr,x
        sta hB,x
        dex
        bpl .b
        lda jbank
        jsr JarGet              ; (Y is kept)
        ldx #5
.a      lda AA,x
        eor #$FF
        and jr,x
        sta jr,x
        dex
        bpl .a
        lda jbank
        jsr JarPut
        ldx #5
.c      lda hB,x
        sta jr,x
        dex
        bpl .c
        lda jbank
        jsr JarPutB
        lda ay
        inc ay
        cmp amidx
        bcc .more
        jmp AUsed
.more   sec
        rts

; FEED, row ay: A within two rows (nA), spread two columns either way;
; where that meets the square and the jar's empty cells, the coin says
; which A takes. Into the bank not on the screen.
        SUBROUTINE
AFeed   TIME_LEFT AFEED_TICKS
        bcs .go
        rts
.go     ldx #5
        lda #0
.z      sta nA,x
        dex
        bpl .z
        lda ay
        sec
        sbc #2
        sta adi                 ; the row, from ay - 2
        lda #5
        sta akeepA              ; five of them
.k      lda adi
        cmp #CELL_ROWS          ; outside the jar: none (below 0 is 254 or 255)
        bcs .nk
        tay
        iny
        lda jbank
        jsr JarGet
        ldx #5
.o      lda jr,x
        ora nA,x
        sta nA,x
        dex
        bpl .o
.nk     inc adi
        dec akeepA
        bne .k
        ldx #5                  ; two columns either way: spread, and again
.s1     ASPREAD nA
        sta nB,x
        dex
        bpl .s1
        ldx #5
.s2     ASPREAD nB
        sta nA,x
        dex
        bpl .s2
        ldy ay                  ; this row: A and B (hB), and A (jr)
        iny
        lda jbank
        jsr JarGetB
        ldx #5
.ab     lda jr,x
        sta hB,x
        dex
        bpl .ab
        lda jbank
        jsr JarGet
        jsr AMaskOf
        sta akeepA              ; byte 5's mask
        lda ay                  ; and its coin: at + 6 x row + 5
        asl
        sta aspr
        asl
        clc
        adc aspr
        clc
        adc anoise
        clc
        adc #31+5
        sta adi
        ldx #5
.n      ldy akeepA
        lda ASMasks,y           ; inside the jar,
        and AA,x                ; the square,
        and nA,x                ; near A,
        sta aspr
        lda hB,x                ; empty,
        eor #$FF
        and aspr
        sta aspr
        lda adi
        and #127
        tay
        lda ATCoin,y            ; and the coin
        and aspr
        pha
        ora jr,x
        sta jr,x
        pla
        ora hB,x
        sta hB,x
        dec akeepA
        dec adi
        dex
        bpl .n
        ldy ay
        iny
        lda jbank
        eor #RAM_JAR_A^RAM_JAR_B
        jsr JarPut
        ldx #5
.c      lda hB,x
        sta jr,x
        dex
        bpl .c
        lda jbank
        eor #RAM_JAR_A^RAM_JAR_B
        jsr JarPutB
        lda ay
        inc ay
        cmp amidx
        bcc .more
        lda cury                ; done: back from the first row
        sec
        sbc #2
        bcs .top
        lda #0
.top    sta ay
        lda #AS_BACK
        sta astage
.more   sec
        rts

; FEED's rows back to the bank on the screen, a row a job.
        SUBROUTINE
ABack   TIME_LEFT ABACK_TICKS
        bcs .go
        rts
.go     ldy ay
        iny
        lda jbank
        eor #RAM_JAR_A^RAM_JAR_B
        jsr JarGetB
        ldx #5
.b      lda jr,x
        sta hB,x
        dex
        bpl .b
        lda jbank
        eor #RAM_JAR_A^RAM_JAR_B
        jsr JarGet
        lda jbank
        jsr JarPut
        ldx #5
.c      lda hB,x
        sta jr,x
        dex
        bpl .c
        lda jbank
        jsr JarPutB
        lda ay
        inc ay
        cmp amidx
        bcc .more
        jmp AUsed
.more   sec
        rts

; SHAKE begun: each band's slide, -3 to 3 rows, into AB.
        SUBROUTINE
AShakeSet
        lda anoise
        clc
        adc #31
        sta adi
        ldx #0
.d      lda adi
        and #127
        tay
        lda AS64,y              ; 1 in 2's table, mod 7, less 3
.m      cmp #7
        bcc .r
        sbc #7
        jmp .m
.r      sec
        sbc #3
        sta AB,x
        inc adi
        inx
        cpx #6
        bne .d
        lda #0
        sta ay
        lda #AS_SHAKE
        sta astage
        sec
        rts

; SHAKE, row ay: each band from the row its slide brings it from, both
; planes, inside the jar, into the other bank. After the last row that bank
; is shown.
        SUBROUTINE
AShake  TIME_LEFT ASHAKE_TICKS
        bcs .go
        rts
.go     jsr AMaskOf
        sec
        sbc #5
        sta akeepA              ; byte 0's mask
        ldx #0
.band   lda ay
        sec
        sbc AB,x                ; the row it comes from
        cmp #CELL_ROWS          ; outside the jar: nothing
        bcs .none
        tay
        iny
        lda jbank
        jsr JarGet              ; (X and Y are kept)
        lda jr,x
        sta hA,x
        lda jbank
        jsr JarGetB
        lda jr,x
        jmp .mask
.none   lda #0
        sta hA,x
.mask   ldy akeepA
        and ASMasks,y
        sta hB,x
        lda hA,x
        and ASMasks,y
        sta hA,x
        inc akeepA
        inx
        cpx #6
        bne .band
        ldx #5
.a      lda hA,x
        sta jr,x
        dex
        bpl .a
        ldy ay
        iny
        lda jbank
        eor #RAM_JAR_A^RAM_JAR_B
        jsr JarPut
        ldx #5
.b      lda hB,x
        sta jr,x
        dex
        bpl .b
        lda jbank
        eor #RAM_JAR_A^RAM_JAR_B
        jsr JarPutB
        inc ay
        lda ay
        cmp #CELL_ROWS
        bcc .more
        lda jbank               ; the shaken jar on the screen
        eor #RAM_JAR_A^RAM_JAR_B
        sta jbank
        jmp AUsed
.more   sec
        rts

; A use done: a charge less, its cell of the strip drawn again, and the
; next generation.
        SUBROUTINE
AUsed   lda atool               ; (the tests look at the jar here)
        lsr
        lsr
        lsr
        lsr
        and #3
        tax
        lda acharge
        sec
        sbc AChargeOne-1,x
        sta acharge
        lda AUsedCell-1,x
        ora adirty
        sta adirty
        lda atool
        and #$FF-AT_PEND
        sta atool
        lda #AS_BEGIN
        sta astage
        sec
        rts
AChargeOne .byte 1, 1 << 3, 1 << 5
AUsedCell  .byte AD_CELL0 << AT_FEED, AD_CELL0 << AT_CUT, AD_CELL0 << AT_SHAKE

        SUBROUTINE              ; (the kit's fixed slice follows, and starts without one)
        include "arena_jobs_tables.inc"
        IF AJob != $F000
            ECHO "AJob must be the slice's first byte: JarCall enters at $F000"
            ERR
        ENDIF
