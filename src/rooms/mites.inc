; Moss and mites: the next generation, worked out from the bank on the screen
; into the other, a job at a time, then shown all at once. sims/mites_model.py
; is the rule, and tests/test_mites.py holds this to it generation by
; generation.
;
; Nobody counts neighbours here. Each cell asks only whether any of its eight
; neighbours is moss, or a mite: the row above, this row and the row below,
; each spread a cell left and right and ORed together, eight cells a byte.
;
;       an empty cell   becomes moss with odds 1 in 8 (Grow), if moss is beside
;                       it and its row is lit
;       moss            becomes a mite with odds 1 in 2 (Eat), if a mite is beside it
;       a mite          lives on with odds 3 in 4 (Keep)
;
; On screen the first plane is the moss and the second the moss and the mites.
;
; The engine keeps three rows: this one (hM, hP), the next (nM, nP), and the
; row above already spread (AM, AP). It writes the new row over this one a
; byte behind where it reads (lagM, lagP), so it needs no row of its own.

M_BEGIN         = 0             ; the stages: take up the light, fetch rows 0 and 1
M_ROW           = 1             ; a row of the next generation
M_WAIT          = 2             ; when it is time: the counts, and show it
M_SEED          = 3             ; a new jar: sow it, a row a job
M_ROW2          = 4             ; the second half of a row
M_OUT           = 5             ; the row written out, and the next one fetched

; In the 48 bytes the Life engine has otherwise. Each row has an empty byte
; either side of it, for the spread.
mg0     = ECULT
nM      = ECULT+1
nP      = ECULT+8
hM      = ECULT+15
hP      = ECULT+22
AM      = ECULT+29
AP      = ECULT+35
cntM    = ECULT+41              ; two bytes each
cntP    = ECULT+43
lagM    = ECULT+45
lagP    = ECULT+46
eaten   = ECULT+47
si1     = AM                    ; while sowing: the places in the tables
si2     = AM+1
si3     = AM+2
si4     = AM+3
; and the kit's scratch
spr     = mb
nearM   = pSL
nearP   = pSH
sM      = pDL
glit    = pDH
midx    = jrow

; One job. Carry set if it did something and there may be more to do.
        SUBROUTINE
MitesUnit
        ldx estage
        lda MStageHi,x
        pha
        lda MStageLo,x
        pha
        rts
MStageLo .byte <(MBegin-1), <(MRow-1), <(MWait-1), <(MSeed-1), <(MRow2-1), <(MOut-1)
MStageHi .byte >(MBegin-1), >(MRow-1), >(MWait-1), >(MSeed-1), >(MRow2-1), >(MOut-1)

; Sow row ey of a new jar, in both banks: moss where two Eat bytes agree,
; mites where two Grow bytes do and there is no moss.
        SUBROUTINE
MSeed   TIME_LEFT MBEGIN_TICKS  ; a row sown takes about as long as a generation begun
        bcs .sow
        rts
.sow    lda ey
        bne .go
        lda #1                  ; the first row: where in the tables to begin
        sta si1
        lda #5
        sta si2
        lda #11
        sta si3
        lda #7
        sta si4
.go     ldx ey
        inx
        lda MMaskAt,x
        tax                     ; X: the place in MMasks of the row's last byte
        ldy #0
.b      sty t0
        txa
        sec
        sbc #5
        clc
        adc t0
        sta spr                 ; the row's mask for byte Y
        ldx si1
        lda MEat,x
        ldx si2
        and MEat,x
        ldx spr
        and MMasks,x
        sta jr,y                ; the moss
        sta nM,y
        ldx si3
        lda MGrow,x
        ldx si4
        and MGrow,x
        ldx spr
        and MMasks,x
        ora jr,y
        sta nP,y                ; the moss and the mites, for the second plane
        lda si1
        clc
        adc #7
        sta si1
        lda si2
        clc
        adc #13
        sta si2
        lda si3
        clc
        adc #3
        sta si3
        lda si4
        clc
        adc #5
        sta si4
        txa
        clc
        adc #5
        sec
        sbc t0
        tax
        iny
        cpy #6
        bne .b
        jsr MPutBoth
        inc ey
        lda ey
        cmp #CELL_ROWS
        bcc .more
        lda #M_BEGIN
        sta estage
.more   sec
        rts

; jr to row ey of both banks, both planes, then nP to their second planes.
; Flat, not nested: the stack has room for five calls deep and no more.
MPutBoth
        ldy ey
        iny
        lda #RAM_JAR_A
        jsr JarPut
        ldy ey
        iny
        lda #RAM_JAR_B
        jsr JarPut
        ldx #5
.c      lda nP,x
        sta jr,x
        dex
        bpl .c
        ldy ey
        iny
        lda #RAM_JAR_A
        jsr JarPutB
        ldy ey
        iny
        lda #RAM_JAR_B
        jmp JarPutB

; A generation begins: the light it lives by, empty sums, rows 0 and 1.
        SUBROUTINE
MBegin  TIME_LEFT MBEGIN_TICKS  ; wait for a spell with room
        bcs .go
        rts
.go     lda light
        sta elight
        lda #0
        ldx #ECULT_END-ECULT-1
.z      sta ECULT,x
        dex
        bpl .z
        sta ey
        ldy #1                  ; row 0 into this row
        jsr MGet
        ldx #12
.mv     lda nM,x                ; nM, mg1, nP to hM, mg3, hP
        sta hM,x
        dex
        bpl .mv
        ldy #2                  ; row 1 into the next
        jsr MGet
        lda #M_ROW
        sta estage
        sec
        rts

; The row at index Y of the bank on the screen into nM and nP.
MGet    sty t0
        lda jbank
        jsr JarGet
        ldx #5
.m      lda jr,x
        sta nM,x
        dex
        bpl .m
        ldy t0
        lda jbank
        jsr JarGetB
        ldx #5
.p      lda nM,x                ; the second plane is moss and mites
        eor #$FF
        and jr,x
        sta nP,x
        dex
        bpl .p
        rts

; The spread of row {1} at byte X: each cell, or a cell either side, is set.
        MAC MSPREAD
        lda {1}-1,x
        lsr
        lda {1},x
        ror
        sta spr
        lda {1}+1,x
        asl
        lda {1},x
        rol
        ora spr
        ora {1},x
        ENDM

; Row ey of the next generation, to the bank not on the screen, in three jobs:
; bytes 5 to 3 (MRow), bytes 2 to 0 (MRow2), then the row written out (MOut).
; Between them only the engine's own variables are kept, so each job works
; out again what the row needs.
        SUBROUTINE
MRow    TIME_LEFT MROW1_TICKS
        bcs .go
        rts                     ; (carry clear: wait for a longer spell)
.go     jsr MSetup
        lda #0
        sta lagM
        sta lagP
        lda #2                  ; stop when byte 2 is next
        sta t0
        ldx #5
        jmp MByte

MRow2   TIME_LEFT MROW2_TICKS
        bcs .go2
        rts
.go2    jsr MSetup
        lda midx
        sec
        sbc #3
        sta midx
        lda edi
        sec
        sbc #3
        sta edi
        lda #$FF                ; stop after byte 0
        sta t0
        ldx #2
        jmp MByte

; The row's mask (midx), whether it is lit (glit), and its place in the
; tables (edi), each for byte 5.
MSetup  ldx ey                  ; the row's mask: none under the lid
        inx
        lda elid
        beq .mask
        cpx #LID_ROWS+1
        bcs .mask
        ldx #0
.mask   lda MMaskAt,x
        sta midx
        ldx #0                  ; is the row lit? the open air always is
        lda ey
        cmp #AIR_ROWS
        bcc .lit
        sec
        sbc elight
        cmp #LIGHT_H
        bcs .dark
.lit    dex
.dark   stx glit
        lda ey                  ; the place in the tables: noise + 6 x row + 5
        asl
        sta spr
        asl
        clc
        adc spr
        clc
        adc enoise
        clc
        adc #5
        sta edi
        rts

MByte   MSPREAD nM
        sta nearM
        MSPREAD hM
        sta sM
        ora nearM
        ora AM,x
        sta nearM
        lda sM
        sta AM,x                ; for the next row, this one spread
        MSPREAD nP
        sta nearP
        MSPREAD hP
        sta sM
        ora nearP
        ora AP,x
        sta nearP
        lda sM
        sta AP,x
        ldy edi
        lda hM,x                ; moss beside a mite, eaten
        and nearP
        and MEat,y
        sta eaten
        lda hP,x                ; mites: those that live, and the eaters
        and MKeep,y
        ora eaten
        pha
        lda hM,x                ; moss grows into an empty cell beside moss
        ora hP,x
        eor #$FF
        and nearM
        and MGrow,y
        and glit
        ldy midx
        and MMasks,y
        sta nearM
        lda hM,x
        eor eaten
        ora nearM               ; A: the new moss
        ldy lagM                ; the byte before, a byte behind
        sty hM+1,x
        ldy lagP
        sty hP+1,x
        sta lagM
        tay
        lda MPop,y
        clc
        adc cntM
        sta cntM
        bcc .cm
        inc cntM+1
.cm     pla                     ; the new mites
        sta lagP
        tay
        lda MPop,y
        clc
        adc cntP
        sta cntP
        bcc .cp
        inc cntP+1
.cp     dec midx
        dec edi
        dex
        cpx t0
        beq .half
        jmp MByte
.half   txa                     ; X is 2: the first half is done ($FF: the second)
        bpl .first
        lda #M_OUT
        sta estage
        sec
        rts
.first  lda #M_ROW2
        sta estage
        sec
        rts

        SUBROUTINE
MOut    TIME_LEFT MOUT_TICKS
        bcs .go
        rts
.go     lda lagM
        sta hM
        lda lagP
        sta hP
        ldx #5                  ; the new row, out: the moss in both planes,
.o      lda hM,x                ; then the moss and mites in the second
        sta jr,x
        dex
        bpl .o
        ldy ey
        iny
        lda jbank
        eor #RAM_JAR_A^RAM_JAR_B
        jsr JarPut
        ldx #5
.o2     lda hM,x
        ora hP,x
        sta jr,x
        dex
        bpl .o2
        ldy ey
        iny
        lda jbank
        eor #RAM_JAR_A^RAM_JAR_B
        jsr JarPutB
        ldx #12                 ; the next row becomes this one
.mv     lda nM,x
        sta hM,x
        dex
        bpl .mv
        lda #M_ROW              ; and the next row's first half is next
        sta estage
        inc ey
        lda ey
        cmp #CELL_ROWS
        bcs .last
        cmp #CELL_ROWS-1
        bcs .floor              ; the next row is the floor: nothing to fetch
        adc #2                  ; (carry is clear) the row after it, by index
        tay
        jsr MGet
        sec
        rts
.floor  ldx #12
        lda #0
.f      sta nM,x
        dex
        bpl .f
        sec
        rts
.last   lda #M_WAIT
        sta estage
        sec
        rts

; When it is time, the generation is shown, with how much of the jar is moss
; and how much mites, as a percentage in decimal.
        SUBROUTINE
MWait   bit lab                 ; time lapse: no waiting
        bmi .due
        ldx warm
        lda ewait
        cmp MGenFrames,x
        bcs .due
        clc
        rts
.due    ldx #0
        jsr MPct
        cmp espores
        beq .p
        sta espores
        lda edirty
        ora #D_MOOD
        sta edirty
.p      ldx #2
        jsr MPct
        cmp eflags
        beq .s
        sta eflags
        lda edirty
        ora #D_SPORES
        sta edirty
.s      lda enoise
        clc
        adc #M_NOISE_STEP
        sta enoise
        lda jbank
        eor #RAM_JAR_A^RAM_JAR_B
        sta jbank
MShown  lda #0                  ; (the tests look at the jar here)
        sta ewait
        lda #M_BEGIN
        sta estage
        clc
        rts

; The count at cntM+X as a share of the jar: a quarter of it, times 19, over
; 128, at most 99. -> A, in decimal.
        SUBROUTINE
MPct    lsr cntM+1,x
        ror cntM,x
        lsr cntM+1,x
        ror cntM,x              ; q, a quarter
        lda cntM,x
        sta spr
        lda cntM+1,x
        sta t0                  ; t0:spr = q
        asl spr
        rol t0                  ; 2q
        lda spr
        clc
        adc cntM,x
        sta nearM
        lda t0
        adc cntM+1,x
        sta nearP               ; nearP:nearM = 3q
        asl spr
        rol t0
        asl spr
        rol t0
        asl spr
        rol t0                  ; 16q
        lda spr
        clc
        adc nearM
        sta nearM
        lda t0
        adc nearP               ; A:nearM = 19q
        asl nearM
        rol                     ; over 128: the high byte of twice it
        cmp #100
        bcc .dec
        lda #99
.dec    ldy #0
.t      cmp #10
        bcc .bcd
        sbc #10
        iny
        bne .t
.bcd    sta t0
        tya
        asl
        asl
        asl
        asl
        ora t0
        rts

        include "mites_tables.inc"
