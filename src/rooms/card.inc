; The test card, in a slice of its own: make build/agar-card.bin. The jar
; full of noise that never grows, for checking the picture dot for dot.

; Row ey of the card into both banks: the second plane is a card row, and
; the first only where the row 31 further on is lit too. So moss where both,
; mites elsewhere.
        SUBROUTINE
CardRow lda ey
        cmp #CELL_ROWS
        bcs .floor
        clc
        adc #31
        cmp #CELL_ROWS
        bcc .r2
        sbc #CELL_ROWS
.r2     tax
        lda Card6Lo,x
        sta jp
        lda Card6Hi,x
        sta jp+1
        ldy #5
.m      lda (jp),y
        sta jr,y
        dey
        bpl .m
        ldx ey
        lda Card6Lo,x
        sta jp
        lda Card6Hi,x
        sta jp+1
        ldy #5
.c      lda (jp),y
        and jr,y
        sta jr,y
        dey
        bpl .c
        ldy ey                  ; the moss, in both planes (no deeper call: the
        iny                     ; stack has room for five)
        lda #RAM_JAR_A
        jsr JarPut
        ldy ey
        iny
        lda #RAM_JAR_B
        jsr JarPut
        ldy #5                  ; then the whole card in the second
.c2     lda (jp),y
        sta jr,y
        dey
        bpl .c2
        ldy ey
        iny
        lda #RAM_JAR_A
        jsr JarPutB
        ldy ey
        iny
        lda #RAM_JAR_B
        jmp JarPutB
.floor  ldx #5
        lda #0
.z      sta jr,x
        dex
        bpl .z
        ldy ey
        iny
        lda #RAM_JAR_A
        jsr JarPut
        ldy ey
        iny
        lda #RAM_JAR_B
        jmp JarPut

        include "card.inc"
Card6Lo
N       SET 0
        REPEAT 62
        .byte <(Card+6*N)
N       SET N+1
        REPEND
Card6Hi
N       SET 0
        REPEAT 62
        .byte >(Card+6*N)
N       SET N+1
        REPEND
