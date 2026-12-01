; The engine: the next generation of the moss, worked out from the bank on
; the screen into the other, a job at a time, and then shown all at once.
; sims/moss_model.py's step() is the rule, and tests/test_engine.py holds
; this to it generation by generation. So far it knows one kind of moss,
; LIFE: born on three neighbours, living on with two or three.
;
; Care takes hold between generations. The light is read when a generation
; begins. Water, trimming and the lid change the jar on the screen at once,
; and the generation under way is begun again (care.inc). So nothing a
; generation does to the score or the history happens until it is shown.
;
; How a row is worked out. For each cell of a row, the count of the cell and
; its two neighbours is a number from 0 to 3, held as two bits in two bytes
; for eight cells. A cell's eight neighbours are the counts of the row above
; and the row below, and the two cells beside it. Adding three such numbers,
; eight cells at a time, tells whether there are two or three neighbours.

tL      = t0                    ; the cells to the left; later s0
ts0     = t0                    ; the row below: cell and neighbours, the ones
tm0     = mb                    ; the row below: two neighbours, the ones
tm1     = pSL                   ; and the twos
ts1     = pSH                   ; the row below: cell and neighbours, the twos
tbit    = pDL                   ; the neighbours' count, its lowest bit
tc      = pDH                   ; a carry
tp      = jtmp
emi     = jrow                  ; the place in Masks

; One job. Carry set if it did something and there may be more to do.
        SUBROUTINE
EngineUnit
        ldx estage
        lda EStageHi,x
        pha
        lda EStageLo,x
        pha
        rts

EStageLo .byte <(EBegin-1), <(ERow-1), <(EScore-1), <(EAir-1), <(EWait-1)
EStageHi .byte >(EBegin-1), >(ERow-1), >(EScore-1), >(EAir-1), >(EWait-1)

        SUBROUTINE
EBegin
    IFCONST TESTCARD
        clc                     ; the test card never grows
        rts
    ELSE
        lda light
        sta elight
        lda #0
        ldx #29                 ; ea0, ea1, ec, em0, em1
.z      sta ea0,x
        dex
        bpl .z
        sta eflags
        sta echg
        sta echg+1
        lda #$FF                ; begin a row above the first, to take up row 0
        sta ey
        lda #E_ROW
        sta estage
        sec
        rts
    ENDIF

        SUBROUTINE
ENoCells
        ldx #5
        lda #0
.z      sta jr,x
        dex
        bpl .z
        rts

; Row ey of the next generation. ey is $FF for the row above the jar, which
; only takes up row 0.
        SUBROUTINE
ERow    ldy ey                  ; the row below, from the picture on the screen
        iny
        iny
        lda jbank
        jsr JarGet
        lda jr
        ora jr+1
        ora jr+2
        ora jr+3
        ora jr+4
        ora jr+5
        beq .nobelow
        lda eflags
        ora #F_BELOW
        sta eflags
.nobelow
        lda eflags
        and #F_ABOVE|F_HERE|F_BELOW
        bne .work
        lda ey                  ; nothing near: the new row is empty, as jr is,
        bmi .skip               ; and the sums are already what they should be
        jsr EStore
.skip   jmp .shift

.work   TIME_LEFT ROW_TICKS     ; a row with cells near it takes longer: wait for
        bcs .time               ; a spell with room for it (nothing is changed yet
        rts                     ; that a second visit would not change again)
.time   lda eflags
        and #$FF-F_LIT
        sta eflags
        ldx ey                  ; the row's mask: none above the jar, or under the lid
        inx
        lda elid
        beq .mask
        cpx #LID_ROWS+1
        bcs .mask
        ldx #0
.mask   lda MaskAt,x
        sta emi
        lda ey                  ; the open air is always lit
        bmi .dark               ; (above the jar: it makes no difference)
        cmp #AIR_ROWS
        bcc .lit
        sec
        sbc elight
        bcc .dark
        cmp #LIGHT_H
        bcs .dark
.lit    lda eflags
        ora #F_LIT
        sta eflags
.dark   lda ey                  ; the place in Keep of the row's last byte:
        asl                     ; noise + 6 x row + 5
        sta tp
        asl
        clc
        adc tp
        clc
        adc enoise
        clc
        adc #5
        sta edi

        ldx #5
EByte   lda jr-1,x              ; is there anything near these eight cells?
        ora jr,x
        ora jr+1,x
        ora ec,x
        ora em0,x
        ora em1,x
        ora ea0,x
        ora ea1,x
        bne .full
        sta eo,x                ; no: they stay empty, and so do their sums
        jmp .next

.full   lda jr-1,x              ; the row below: each cell's left neighbour
        lsr
        lda jr,x
        ror
        sta tL
        lda jr+1,x              ; and its right
        asl
        lda jr,x
        rol
        tay
        eor tL
        sta tm0                 ; the two of them: the ones
        tya
        and tL
        sta tm1                 ; and the twos
        lda tm0
        and jr,x
        ora tm1
        sta ts1                 ; with the cell itself: the twos
        lda tm0
        eor jr,x
        sta ts0                 ; and the ones

        lda ea0,x               ; the neighbours: above + below + beside
        eor ts0
        tay
        eor em0,x
        sta tbit                ; the count's lowest bit
        tya
        and em0,x
        sta tc
        lda ea0,x
        and ts0
        ora tc
        sta tc                  ; the carry from the ones
        eor em1,x               ; the count is 2 or 3 when just one of the three
        sta tp                  ; twos and the carry is set: odd, and no pair
        lda ea1,x
        eor ts1
        eor tp
        sta tp
        lda em1,x
        and tc
        sta tc
        lda ea1,x
        and ts1
        ora tc
        eor #$FF
        and tp                  ; 2 or 3 neighbours
        bit eflags
        bpl .night
        sta tc
        lda tbit                ; in the light: 3 lives, and 2 if it was alive
        ora ec,x
        and tc
        jmp .masked
.night  and ec,x                ; in the dark: no births, and some fade
        ldy edi
        and Keep,y
.masked ldy emi
        and Masks,y
        sta eo,x
        eor ec,x                ; count the cells that changed
        beq .same
        tay
        lda Pop,y
        clc
        adc echg
        sta echg
        bcc .same
        inc echg+1
.same   lda em0,x               ; move up a row: this one's sums become those above
        and ec,x
        ora em1,x
        sta ea1,x
        lda em0,x
        eor ec,x
        sta ea0,x
        lda jr,x                ; and the row below becomes this one
        sta ec,x
        lda tm0
        sta em0,x
        lda tm1
        sta em1,x
.next   dec emi
        dec edi
        dex
        bmi .done
        jmp EByte

.done   lda ey
        bpl .write
        jmp .shift
.write
        ldx #5
.copy   lda eo,x
        sta jr,x
        dex
        bpl .copy
        lda eo
        ora eo+1
        ora eo+2
        ora eo+3
        ora eo+4
        ora eo+5
        beq .store
        ldy ey                  ; note where the new cells are
        bne .not0
        lda eflags
        ora #F_ROW0|F_AIR
        sta eflags
        bne .store
.not0   cpy #AIR_ROWS
        lda #F_AIR
        bcc .note
        lda #F_BODY
.note   ora eflags
        sta eflags
.store  jsr EStore

.shift  lda eflags              ; here becomes above, below becomes here
        tax
        and #F_HERE|F_BELOW
        lsr
        sta tp
        txa
        and #$FF-(F_ABOVE|F_HERE|F_BELOW)
        ora tp
        sta eflags
        inc ey
        lda ey
        cmp #CELL_ROWS
        bne .more
        lda #E_SCORE
        sta estage
.more   sec
        rts

; jr to row ey of the picture not on the screen.
EStore  ldy ey
        iny
        lda jbank
        eor #RAM_JAR_A^RAM_JAR_B
        jmp JarPut

; A new cell in row 0, with the lid off, has left the jar.
        SUBROUTINE
EScore  lda #E_WAIT
        sta estage
        lda elid
        bne .out
        lda eflags
        and #F_ROW0
        beq .out
        lda eflags
        ora #F_SPORE
        sta eflags
        lda #0
        sta ey
        lda #E_AIR
        sta estage
.out    sec
        rts

; A spore: row ey of the air ends empty. Its changes are counted again, as
; the cells it had.
        SUBROUTINE
EAir    ldy ey                  ; the new row, which was counted against the old
        iny
        lda jbank
        eor #RAM_JAR_A^RAM_JAR_B
        jsr JarGet
        ldx #5
.keep   lda jr,x
        sta eo,x
        dex
        bpl .keep
        ldy ey                  ; the old row
        iny
        lda jbank
        jsr JarGet
        ldx #5
.b      ldy jr,x                ; add the old cells
        lda Pop,y
        clc
        adc echg
        sta echg
        bcc .nc
        inc echg+1
.nc     lda jr,x                ; and take off what was counted
        eor eo,x
        tay
        lda echg
        sec
        sbc Pop,y
        sta echg
        bcs .nb
        dec echg+1
.nb     dex
        bpl .b
        jsr ENoCells
        jsr EStore
        inc ey
        lda ey
        cmp #AIR_ROWS
        bcc .more
        lda eflags
        and #$FF-F_AIR
        sta eflags
        lda #E_WAIT
        sta estage
.more   sec
        rts

; When it is time, the generation is shown: first its spore is counted, if
; the moss was content, then its changes go into the history, and the history
; says how the moss is. All of it in one job, so that care can have a
; generation begun again at any moment before.
        SUBROUTINE
EWait   bit lab                 ; time lapse: no waiting
        bmi .due
        ldx warm
        lda ewait
        cmp GenFrames,x
        bcs .due
        clc
        rts
.due    lda eflags
        and #F_SPORE
        beq .hist
        lda emood
        cmp #MOOD_CONTENT
        bne .hist
        lda espores
        cmp #$99
        bcs .hist
        sed
        clc
        adc #1
        cld
        sta espores
        lda edirty
        ora #D_SPORES
        sta edirty
.hist   lda ehpos
        and #7
        tax
        lda echg+1
        beq .small
        lda #255
        bne .put
.small  lda echg
.put    sta ehist,x
        inx
        cpx #8
        bcc .pos
        ldx #$80                ; round again, and full from now on
        stx ehpos
        bmi .mood
.pos    lda ehpos
        and #$80
        stx ehpos
        ora ehpos
        sta ehpos
.mood   ldy #MOOD_DEAD
        lda eflags
        and #F_AIR|F_BODY
        beq .got
        ldx #8                  ; X: how many generations the history holds
        bit ehpos
        bmi .sum
        ldx ehpos
.sum    stx tc
        lda #0
        sta tp                  ; the sum, high byte
        clc
.s      dex
        bmi .summed
        clc
        adc ehist,x
        bcc .s
        inc tp
        bne .s
.summed ldx tc
        ldy #MOOD_ASLEEP
        sta tbit                ; the sum, low byte
        lda tp
        bne .boil
        lda tbit
        cmp SleepBelow,x
        bcc .got
.boil   ldy #MOOD_CONTENT
        lda BoilLo,x            ; boiling if the limit is below the sum
        cmp tbit
        lda BoilHi,x
        sbc tp
        bcs .got
        ldy #MOOD_BOILING
.got    cpy emood
        beq .samemood
        sty emood
        lda edirty
        ora #D_MOOD
        sta edirty
.samemood
        lda enoise
        clc
        adc #NOISE_STEP
        sta enoise
        lda jbank
        eor #RAM_JAR_A^RAM_JAR_B
        sta jbank
EShown  lda #0                  ; (the tests look at the jar here)
        sta ewait
        lda #E_BEGIN
        sta estage
        clc                     ; one generation a call to the room's work, at most
        rts

        include "engine_tables.inc"
