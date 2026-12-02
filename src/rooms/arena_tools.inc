; The arena between two generations: the player's tool, the console's play,
; and the console's tool, each a job at a time, from AS_TOOL to AS_PAINT.
; sims/arena_cart.py's use() and console_play() are the rule, and
; tests/test_arena.py holds this to them.
;
;       AS_TOOL         the player's use, if fire asked for one (AT_PEND in
;                       atool), at the cursor, which has waited there. Or,
;                       after the console's play, the console's (AT_B)
;       AS_CUT          CUT, a row a job: a square of 3 cleared, both strains
;       AS_FEED         FEED, a row: the strain within two rows of it,
;       AS_FEED2        then the rest: the square of 5's empty cells near the
;                       strain that the coin gives it, into the bank not on
;                       the screen, so that every row sees the strain as it was
;       AS_BACK         FEED's rows back to the bank on the screen
;       AS_SHAKE        SHAKE, a row a job: each band of 8 columns from the row
;                       its slide brings it from, into the other bank, which
;                       is then shown
;       AS_AI           the console's play: B's lamp, and every 8 generations
;                       perhaps a tool
;       AS_PAINT        B's lamp in the picture, where it has moved
;
; A use's dice are at the noise + 31 x (1 + the player). The engine's rows
; are free between generations: the target is in hA and hA+1, FEED's strain
; near the row in nA, the square in AA, SHAKE's slides in AB.

tgx     = hA            ; where a use goes: the column,
tgy     = hA+1          ; and the row
ameet   = hA+2          ; the console's play: the row where the strains meet
apaint  = hA+3          ; B's lamp: the rows to paint, from here
apend   = hA+4          ; to here

; One job, from the jar's slice by JarCall: this must be the slice's first
; byte. Carry set if it did something and there may be more to do.
        SUBROUTINE
ATJob   lda astage
        sec
        sbc #AS_TOOL
        tax
        lda ATJobHi,x
        pha
        lda ATJobLo,x
        pha
        rts
; By stage: AS_TOOL, AS_FEED, AS_BACK, AS_SHAKE, AS_CUT, AS_FEED2, AS_AI, AS_PAINT.
ATJobLo .byte <(ATool-1), <(AFeed-1), <(ABack-1), <(AShake-1), <(ACut-1), <(AFeed2-1), <(AAi-1), <(APaintB-1)
ATJobHi .byte >(ATool-1), >(AFeed-1), >(ABack-1), >(AShake-1), >(ACut-1), >(AFeed2-1), >(AAi-1), >(APaintB-1)

; A use begins: the console's, after its play, or the player's, at the
; cursor. If none waits, the console plays.
        SUBROUTINE
ATool   bit atool
        bvs .b
        lda atool
        and #AT_PEND
        bne .a
        lda #AS_AI
        sta astage
        sec
        rts
.b      TIME_LEFT ATOOL_TICKS
        bcs .bgo
        rts
.bgo    lda atool               ; (the timer's check took A)
        and #AT_BTOOL
        lsr
        lsr
        jmp AStart
.a      TIME_LEFT ATOOL_TICKS
        bcs .ago
        rts
.ago    lda curx
        sta tgx
        lda cury
        sta tgy
        lda atool
        and #AT_PEND
        lsr
        lsr
        lsr
        lsr
; A, the tool: FEED's square of 5, CUT's of 3, or SHAKE's slides.
AStart  cmp #AT_SHAKE
        bne .sq
        jmp AShakeSet
.sq     ldx #2
        ldy #AS_FEED
        cmp #AT_CUT
        bne .f
        dex
        ldy #AS_CUT
.f      sty astage
        jsr ASquare
        jsr AFeedRow            ; (for CUT it does no harm)
        sec
        rts

; X -> 0 for the player's use, 1 for the console's.
        SUBROUTINE
AWho    ldx #0
        bit atool
        bvc .a
        inx
.a      rts

; The place in the tables a use's dice start from: noise + 31 x (1 + who).
        SUBROUTINE
ADice   lda anoise
        clc
        adc #31
        bit atool
        bvc .a
        clc
        adc #31
.a      rts

; A square of X either side of the target, inside the jar's 48 by 62: its
; columns as a row in AA, its rows ay to amidx.
        SUBROUTINE
ASquare stx aspr
        lda #0
        ldy #5
.z      sta AA,y
        dey
        bpl .z
        lda tgy
        sec
        sbc aspr
        bcs .top
        lda #0
.top    sta ay
        lda tgy
        clc
        adc aspr
        cmp #CELL_ROWS
        bcc .bot
        lda #CELL_ROWS-1
.bot    sta amidx
        lda tgx                 ; the last column,
        clc
        adc aspr
        cmp #JAR_W
        bcc .last
        lda #JAR_W-1
.last   sta adi
        lda tgx                 ; and the first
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

; Row ay's mask, for byte 5 -> A, as AMaskOf (arena_jobs.inc).
        SUBROUTINE
ATMaskOf
        ldx ay
        cpx #A_FULL_FROM
        bcs .full
        inx
        lda ATMaskAt,x
        rts
.full   lda #A_FULL_AT
        rts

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

; FEED, row ay, first part: the strain whose use it is, in the five rows from
; ay - 2, together, into nA, a row at a time while there is time; adi is the
; row it has got to (AFeedRow begins it).
        SUBROUTINE
AFeed   TIME_LEFT AFEED_TICKS
        bcs .go
        rts
.go     lda adi
        sec
        sbc ay
        cmp #3                  ; ay + 3: all five
        beq .done
        lda adi
        cmp #CELL_ROWS          ; outside the jar: none (below 0 is 254 or 255)
        bcs .nk
        tay
        iny
        lda jbank
        jsr JarGet              ; A
        bit atool
        bvc .or
        ldx #5                  ; B: the second plane less A
.ca     lda jr,x
        sta hB,x
        dex
        bpl .ca
        lda jbank
        jsr JarGetB
        ldx #5
.cb     lda hB,x
        eor #$FF
        and jr,x
        sta jr,x
        dex
        bpl .cb
.or     ldx #5
.o      lda jr,x
        ora nA,x
        sta nA,x
        dex
        bpl .o
.nk     inc adi
        jmp AFeed
.done   lda #AS_FEED2
        sta astage
        sec
        rts

; A fed row begun: nothing gathered, from row ay - 2.
AFeedRow
        ldx #5
        lda #0
.z      sta nA,x
        dex
        bpl .z
        lda ay
        sec
        sbc #2
        sta adi
        rts

; FEED, row ay, the rest: where the strain is near, in the square, inside
; the jar and empty, the coin says which cells it takes. Into the bank not
; on the screen.
        SUBROUTINE
AFeed2  TIME_LEFT AFEED2_TICKS
        bcs .go
        rts
.go     ldx #5                  ; two columns either way: spread, and again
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
        jsr ATMaskOf
        sta akeepA              ; byte 5's mask
        lda ay                  ; and its coin: the dice + 6 x row + 5
        asl
        sta aspr
        asl
        clc
        adc aspr
        sta aspr
        jsr ADice
        clc
        adc aspr
        clc
        adc #5
        sta adi
        ldx #5
.n      ldy akeepA
        lda ATMasks,y           ; inside the jar,
        and AA,x                ; the square,
        and nA,x                ; near the strain,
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
        bit atool               ; A's: the first plane too
        bvs .nb
        ora jr,x
        sta jr,x
.nb     pla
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
        ldx ay
        inc ay
        cpx amidx
        bcs .last
        jsr AFeedRow            ; the next row
        lda #AS_FEED
        bne .more
.last   lda tgy                 ; done: back from the first row
        sec
        sbc #2
        bcs .top
        lda #0
.top    sta ay
        lda #AS_BACK
.more   sta astage
        sec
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
        jsr ADice
        sta adi
        ldx #0
.d      lda adi
        and #127
        tay
        lda ATS64,y             ; 1 in 2's table, mod 7, less 3
        cmp #7 << 5
        bcc .m4
        sbc #7 << 5
.m4     cmp #7 << 4
        bcc .m3
        sbc #7 << 4
.m3     cmp #7 << 3
        bcc .m2
        sbc #7 << 3
.m2     cmp #7 << 2
        bcc .m1
        sbc #7 << 2
.m1     cmp #7 << 1
        bcc .m0
        sbc #7 << 1
.m0     cmp #7
        bcc .r
        sbc #7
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
.go     jsr ATMaskOf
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
        and ATMasks,y
        sta hB,x
        lda hA,x
        and ATMasks,y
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

; A use done: a charge less. The player's: its cell of the strip drawn
; again, and the console plays. The console's: the next generation.
        SUBROUTINE
AUsed   jsr AWho                ; (the tests look at the jar here)
        lda atool
        cpx #0
        bne .t
        lsr                     ; the player's tool is two bits higher
        lsr
.t      lsr
        lsr
        and #3
        tay
        lda acharge,x
        sec
        sbc AChargeOne-1,y
        sta acharge,x
        cpx #0
        bne .b
        lda AUsedCell-1,y
        ora adirty
        sta adirty
        lda atool
        and #$FF-AT_PEND
        sta atool
        lda #AS_AI
        sta astage
        sec
        rts
.b      lda atool
        and #$FF-AT_B-AT_BTOOL
        sta atool
        lda #AS_BEGIN
        sta astage
        sec
        rts
AChargeOne .byte 1, 1 << 3, 1 << 5
AUsedCell  .byte AD_CELL0 << AT_FEED, AD_CELL0 << AT_CUT, AD_CELL0 << AT_SHAKE

;---------------------------------------------------------------- the console
; The console plays B, as console_play() in sims/arena_cart.py. B's lamp
; goes halfway between B's first row and A's last, as the engine noted them
; for the generation just shown (aai, aai+1). Every 8 generations, when the
; count is 4 more than a multiple of 8, perhaps one tool: SHAKE if B is
; squeezed into its last 17 rows and a third of the match is gone; else CUT
; just above A's last row, at A's leftmost cell there; else FEED at B's
; first row, at B's leftmost cell there.
        SUBROUTINE
AAi     TIME_LEFT AAI_TICKS
        bcs .go
        rts
.go     lda aai
        bpl .front
        jmp .none               ; (never: the match is over without B)
.front  clc
        adc aai+1
        lsr
        sta ameet
        sec                     ; B's lamp, centred there
        sbc #A_LAMP_H/2
        bcs .lo
        lda #0
.lo     cmp #CELL_ROWS-A_LAMP_H+1
        bcc .lamp
        lda #CELL_ROWS-A_LAMP_H
.lamp   ldx lampb               ; the rows to paint: both bands
        sta lampb
        stx apaint
        cmp apaint
        bcs .p
        sta apaint
        txa
.p      clc
        adc #A_LAMP_H-1
        sta apend
        lda egen                ; the count, mod 8: units + 2 x tens + 4 x hundreds
        and #$0F
        sta aspr
        lda egen
        lsr
        lsr
        lsr
        and #$1E
        clc
        adc aspr
        sta aspr
        lda egenh
        asl
        asl
        clc
        adc aspr
        and #7
        cmp #4
        beq .tools
        jmp .done
.tools  lda acharge+1
        and #AC_SHAKE
        beq .cut
        lda ameet               ; squeezed into B's last 17 rows,
        cmp #CELL_ROWS-17
        bcc .cut
        lda lab                 ; and a third of the match gone
        and #LAB_LENGTH
        tax
        lda egenh
        cmp AThirdHi,x
        bcc .cut
        bne .shake
        lda egen
        cmp AThirdLo,x
        bcc .cut
.shake  lda #AT_SHAKE << 2
        bne .use
.cut    lda acharge+1
        and #AC_CUT
        beq .feed
        lda aai+1               ; A's leftmost cell in its last row
        tay
        iny
        lda jbank
        jsr JarGet
        jsr AFirst
        bcs .feed
        stx tgx
        ldx aai+1               ; the row above it
        beq .c0
        dex
.c0     stx tgy
        lda #AT_CUT << 2
        bne .use
.feed   lda acharge+1
        and #AC_FEED
        beq .done
        ldy aai                 ; B's leftmost cell in its first row
        iny
        lda jbank
        jsr JarGet
        ldx #5
.fa     lda jr,x
        sta hB,x
        dex
        bpl .fa
        lda jbank
        jsr JarGetB
        ldx #5
.fb     lda hB,x
        eor #$FF
        and jr,x
        sta jr,x
        dex
        bpl .fb
        jsr AFirst
        bcs .done
        stx tgx
        lda aai
        sta tgy
        lda #AT_FEED << 2
.use    ora #AT_B               ; the console's use, after B's lamp is painted
        ora atool
        sta atool
.done   lda #AS_PAINT
        sta astage
AAiDone sec                     ; (the tests look at the console's play here)
        rts
.none   lda #AS_BEGIN
        sta astage
        sec
        rts
AThirdLo .byte $00, $33, $66, $00     ; a third of the length: to the last counts as 300
AThirdHi .byte $01, $00, $00, $01

; The leftmost cell of the row in jr -> X its column, carry clear; carry set
; if the row is empty.
        SUBROUTINE
AFirst  ldx #0
.b      lda jr,x
        bne .bit
        inx
        cpx #6
        bne .b
        sec
        rts
.bit    ldy #0
.l      asl
        bcs .got
        iny
        bne .l
.got    sty aspr
        txa
        asl
        asl
        asl
        ora aspr
        tax
        clc
        rts

; B's lamp in the picture, rows apaint to apend, both banks, a row at a
; time while there is time. Then the console's use, if it chose one.
        SUBROUTINE
APaintB TIME_LEFT APAINT_TICKS
        bcs .go
        rts
.go     ldx #<(JAR_BK+$400)
        stx jp
        ldx #>(JAR_BK+$400)
        stx jp+1
.row    ldy apaint
        cpy #CELL_ROWS
        bcs .done
        lda #SKY_COL            ; the colour, as APaint in arena.inc
        cpy #LIGHT_MIN
        bcc .at
        ldx #0
        tya
        sec
        sbc lshown
        cmp #A_LAMP_H
        bcs .a
        inx
.a      tya
        sec
        sbc lampb
        cmp #A_LAMP_H
        bcs .c
        inx
        inx
.c      lda ATLampCol,x
.at     iny
        jsr JarPoke
        lda apaint
        inc apaint
        cmp apend
        bcs .done
        TIME_LEFT APAINT_TICKS
        bcs .row
        rts
.done   ldx #AS_TOOL            ; the console's use,
        bit atool
        bvs .t
        ldx #AS_BEGIN           ; or the next generation
.t      stx astage
        sec
        rts
ATLampCol .byte A_DARK_COL, A_LAMP_COL, B_LAMP_COL, AB_LAMP_COL

        SUBROUTINE              ; (the kit's fixed slice follows, and starts without one)
        include "arena_tools_tables.inc"
        IF ATJob != $F000
            ECHO "ATJob must be the slice's first byte: JarCall enters at $F000"
            ERR
        ENDIF
