; The lab's words, slice 13: the lab's own slice (lab.inc) is full. The
; jar's slice calls this after the lab's work, when that leaves carry set,
; as the engine's loop calls each of the arena engine's slices: LS_OPEN is
; its stage (AStageSlice, jar.inc).

; A piece a call while there is time, then back: the first line built, its
; halves, the strip's halves. Called by JarCall from the jar's slice, as
; LabEntry is, so DrawStr's own call stays within two. Carry back clear. lbuf holds a line as the screen will, a byte a
; column; the strip is drawn only when the first line is done with it.
        SUBROUTINE
LWords  lda lact
        cmp #LA_GO              ; GO, asked for by the lab's slice
        bne .check
        TIME_LEFT LCHECK_TICKS
        bcc .out1
        jsr LGo
        jmp LWords
.check  lda ldirty
        and #LD_CHECK
        beq .check2
        TIME_LEFT LCHECK_TICKS  ; a code typed: read into the tube, if it
        bcc .out1               ; can be a strain's
        jsr LDecode
        lda ldirty
        and #$FF-LD_CHECK
        bcc .wrong
        ora #LD_CHECK2
        bne .flags
.wrong  ora #LD_WRONG|LD_T1|LD_T2
        and #$FF-LD_BUILT
.flags  sta ldirty
        jmp LWords
.check2 lda ldirty
        and #LD_CHECK2
        beq .lines
        TIME_LEFT LCHECK_TICKS  ; and its code written again, to compare
        bcc .out1
        lda lcur
        asl
        clc
        adc lcur
        sta jp
        tay
        jsr LEncode
        jsr LMatch
        jmp LWords
.lines  lda ldirty
        and #LD_T1|LD_T2
        bne .line1
        jmp .strip
.out1   clc
        rts
.line1  lda ldirty
        and #LD_BUILT
        bne .t
        TIME_LEFT LBUILD_TICKS
        bcc .out1
        jsr LLine1
        lda ldirty
        ora #LD_BUILT
        sta ldirty
        jmp LWords
.t      TIME_LEFT LTEXT_TICKS
        bcc .out1
        lda #ST_ROW
        sta trow
        lda ldirty
        lsr
        bcc .t2
        lda ldirty
        and #$FF-LD_T1
        sta ldirty
        lda #0
        beq .draw
.t2     lda ldirty
        and #$FF-LD_T2
        sta ldirty
        lda #12
.draw   sta tcol
        clc
        adc #<lbuf
        sta tptr
        lda #>lbuf
        sta tptr+1
        lda #12
        sta tlen
        jsr DrawStr
        jmp LWords
.strip  lda ldirty
        and #LD_S1|LD_S2
        beq .out
        TIME_LEFT LTEXT_TICKS
        bcc .out
        lda #KN_ROW
        sta trow
        ldx #0                  ; the first half, or the second
        lda ldirty
        and #LD_S1
        beq .s2
        lda ldirty
        and #$FF-LD_S1
        bcs .s                  ; (TIME_LEFT left carry set: always)
.s2     ldx #12
        lda ldirty
        and #$FF-LD_S2
.s      sta ldirty
        lda lcpos               ; typing a code: a ^ under the character
        beq .plain
        ldy #11
        lda #" "
.blank  sta lbuf,x
        inx
        dey
        bpl .blank
        lda #"^"
        ldy lcpos
        sta lbuf+LCODE_AT-1,y
        jmp .half
.plain  ldy #11                 ; the half, plain,
.c      lda LStripW,x
        sta lbuf,x
        inx
        dey
        bpl .c
        lda ltool               ; and the mark on the tool in hand: * or,
        and #7                  ; chosen in the strip, >. Outside this half
        sta t0                  ; it lands where nothing is drawn
        asl
        asl
        adc t0                  ; (carry is clear)
        tay
        lda #"*"
        bit ltool
        bpl .m
        lda #">"
.m      sta lbuf,y
.half   txa                     ; X: the half's column + 12
        sec
        sbc #12
        jmp .draw
.out    clc
        rts

; GO on the tube under the cursor, a full tube on the shelf. The first GO
; marks it as A, the fighter; GO on it again asks for a match against the
; console's wild strain, and GO on another for a match between the two, the
; console playing the second. A match asked for: the strains to bank 3's
; fight row, room 3 to the arena's slice, and the room started again. The
; dice saved, as at every action's end. The lab's rows are all drawn when
; this runs, so the mark's are simply asked for.
        SUBROUTINE
LGo     lda #LA_NONE
        sta lact
        ldx lcur
        cpx #BENCH_FIRST
        bcs .state
        txa
        asl
        adc lcur                ; 3 x the tube (carry is clear)
        tay
        lda lslots,y
        beq .state
        inx                     ; the tube + 1
        lda lgo
        bne .fight
        stx lgo                 ; the first: marked
        lda #LSHELF_Y-LCAPS
        sta lrow
        lda #LSHELF_Y+LTUBE_H-1
        sta lend
.state  lda #LAB_MAGIC          ; the samples and the dice to bank 3
        sta jr
        lda lsamples
        sta jr+1
        lda ldice
        sta jr+2
        lda #0
        sta jr+3
        sta jr+4
        sta jr+5
        ldy #LAB_STATE
        lda #RAM_LAB
        jmp JarPut
.fight  sty t0                  ; B's first byte
        ldy #5
        lda #0
.z      sta jr,y
        dey
        bpl .z
        cpx lgo
        beq .a                  ; the same tube: B is wild
        ldy t0
        lda lslots,y
        sta jr+2
        lda lslots+1,y
        sta jr+3
.a      ldx lgo                 ; A
        dex
        stx t0
        txa
        asl
        adc t0                  ; 3 x A's tube (asl left carry clear)
        tay
        lda lslots,y
        sta jr
        lda lslots+1,y
        sta jr+1
        ldy #LAB_FIGHT
        lda #RAM_LAB
        jsr JarPut
        lda #SL_ARENA           ; room 3 to the arena's slice, started again
        sta aroom
        lda #ROOM_ARENA
        sta nextroom
        jmp .state

; The first line, into lbuf: the tube under the cursor. Full:
; CELL 3243  7KQ2M BRED  2, its kind, traits, code, and times bred; WILD
; for none. Empty: EMPTY: 4 WILD LEFT.
LLine1  ldx #23
        lda #" "
.sp     sta lbuf,x
        dex
        bpl .sp
        lda lcpos               ; typing a code: CODE: 7KQ2M  FIRE: KEEP,
        beq .tube               ; or NOT RIGHT
        ldx #4
.cc     ldy lcode,x
        lda LAlpha,y
        sta lbuf+LCODE_AT,x
        dex
        bpl .cc
        ldx #LCodeLen-1
.cw     lda LCodeW,x
        sta lbuf,x
        dex
        bpl .cw
        ldy #LKeepW-LMsgW
        bit ldirty              ; (LD_WRONG is bit 7)
        bpl .msg
        ldy #LWrongW-LMsgW
.msg    ldx #0
.mc     lda LMsgW,y
        sta lbuf+LCODE_AT+7,x
        iny
        inx
        cpx #10
        bne .mc
        rts
.tube   lda lcur
        asl
        adc lcur                ; (carry is clear)
        tay
        sty jp
        lda lslots,y
        bne .full
        ldx #LEmptyLen-1
.e      lda LEmptyW,x
        sta lbuf,x
        dex
        bpl .e
        lda lsamples
        ora #"0"
        sta lbuf+7
        rts
.full   and #$80                ; CELL or MITE
        lsr
        lsr
        lsr
        lsr
        lsr
        tax
        lda LKindW,x
        sta lbuf
        lda LKindW+1,x
        sta lbuf+1
        lda LKindW+2,x
        sta lbuf+2
        lda LKindW+3,x
        sta lbuf+3
        lda lslots,y            ; the traits
        lsr
        lsr
        lsr
        and #7
        ora #"0"
        sta lbuf+5
        lda lslots,y
        and #7
        ora #"0"
        sta lbuf+6
        lda lslots+1,y
        lsr
        lsr
        lsr
        and #7
        ora #"0"
        sta lbuf+7
        lda lslots+1,y
        and #7
        ora #"0"
        sta lbuf+8
        ldx #3                  ; WILD, or BRED and the times
        lda lslots+2,y
        bne .bred
.wild   lda LWildW,x
        sta lbuf+17,x
        dex
        bpl .wild
        bmi .code
.bred   lda LBredW,x
        sta lbuf+17,x
        dex
        bpl .bred
        lda lslots+2,y
        cmp #10
        bcc .one
        sbc #10
        ldx #"1"
        stx lbuf+22
.one    ora #"0"
        sta lbuf+23
; The code of slot offset Y (also in jp), into lbuf+11 to lbuf+15.
LEncode
.code   lda #0                  ; the code, a bit at a time, as sims/lab_cart.py's
        sta lcrc                ; encode(): 17 bits, the first written first,
        sta lacc                ; times bred, life, armour, bite, spread less 1,
        lda #5                  ; the kind; then their check, CRC-8
        sta lcnt
        lda #11
        sta lpos
        lda lslots+2,y
        asl
        asl
        asl
        asl
        ldx #4
        jsr LBits
        ldy jp
        lda lslots+1,y
        jsr LTrait
        ldy jp
        lda lslots+1,y
        lsr
        lsr
        lsr
        jsr LTrait
        ldy jp
        lda lslots,y
        jsr LTrait
        ldy jp
        lda lslots,y
        lsr
        lsr
        lsr
        jsr LTrait
        ldy jp
        lda lslots,y
        ldx #1
        jsr LBits
        lda lcrc
        ldx #8
        jmp LBits

; A trait's three bits, less 1, from A's low three.
LTrait  and #7
        sec
        sbc #1
        asl
        asl
        asl
        asl
        asl
        ldx #3
; The top X bits of A into the code, the first first: each into the check,
; and every fifth makes a character, at lbuf + lpos. Uses t0, Y.
LBits   sta t0
.b      asl t0
        rol lacc
        lda lacc
        lsr                     ; the bit again
        lda lcrc
        bcc .n
        eor #$80
.n      asl
        bcc .k
        eor #$07
.k      sta lcrc
        dec lcnt
        bne .x
        ldy lacc
        lda LAlpha,y
        ldy lpos
        sta lbuf,y
        inc lpos
        lda #0
        sta lacc
        lda #5
        sta lcnt
.x      dex
        bne .b
        rts

; The code typed, read as sims/lab_cart.py's decode() reads one, into the
; tube under the cursor: times bred, life, armour, bite, spread less 1, the
; kind. Carry back clear if those cannot be a strain; its check is not read
; here: LEncode writes the code again, and LMatch compares the two. jp: the
; tube's slot.
        SUBROUTINE
LDecode lda lcpos
        beq .not
        lda #0
        sta tcol                ; the character
        sta tlen                ; its bits left
        lda lcur
        asl
        clc
        adc lcur
        sta jp
        ldx #4
        jsr LTake
        ldy jp
        sta lslots+2,y
        lda #3                  ; life, armour, bite, spread: 1 to 5
        sta r1
.t      ldx #3
        jsr LTake
        clc
        adc #1
        cmp #6
        bcs .no
        ldx r1
        sta jr,x
        dec r1
        bpl .t
        ldx #1                  ; the kind
        jsr LTake
        lsr
        ror
        sta r1
        lda jr                  ; 12 in all
        clc
        adc jr+1
        adc jr+2
        adc jr+3
        cmp #12
        bne .no
        ldy jp
        lda jr
        asl
        asl
        asl
        ora jr+1
        ora r1
        sta lslots,y
        lda jr+2
        asl
        asl
        asl
        ora jr+3
        sta lslots+1,y
        sec
        rts
.no     ldy jp
        lda #0
        sta lslots+2,y
.not    clc
        rts

; The next X bits of the code typed, the first first. -> A. Uses t0, Y,
; tcol, tlen and trow.
LTake   lda #0
        sta t0
.b      dec tlen
        bpl .have
        ldy tcol
        inc tcol
        lda lcode,y
        asl
        asl
        asl
        sta trow
        lda #4
        sta tlen
.have   asl trow
        rol t0
        dex
        bne .b
        lda t0
        rts

; The code written again from the strain read: the same as typed, and the
; strain is kept, in bank 3, and typing is over; else the tube is emptied
; again, and NOT RIGHT.
        SUBROUTINE
LMatch  ldx #4
.c      ldy lcode,x
        lda LAlpha,y
        cmp lbuf+11,x
        bne .no
        dex
        bpl .c
        ldy jp
        lda lslots,y
        sta jr
        lda lslots+1,y
        sta jr+1
        lda lslots+2,y
        sta jr+2
        lda #0
        sta jr+3
        sta jr+4
        sta jr+5
        sta lcpos
        lda lcur
        clc
        adc #LAB_SLOT
        tay
        lda #RAM_LAB
        jsr JarPut
        lda #LSHELF_Y-LCAPS     ; the shelf drawn again
        cmp lrow
        bcs .t
        sta lrow
.t      lda #LSHELF_Y+LTUBE_H-1
        cmp lend
        bcc .b
        sta lend
.b      lda #LD_ALL
        sta ldirty
        rts
.no     ldy jp
        lda #0
        sta lslots,y
        sta lslots+1,y
        sta lslots+2,y
        lda ldirty
        and #$FF-LD_CHECK2-LD_BUILT
        ora #LD_WRONG|LD_T1|LD_T2
        sta ldirty
        rts

LCODE_AT        = 6             ; the code's column, while it is typed
LCodeW  .byte "CODE: "
LCodeLen = * - LCodeW
LMsgW
LKeepW  .byte "FIRE: KEEP"
LWrongW .byte "NOT RIGHT "
LStripW .byte " WILD MATE POUR CODE GO "
LEmptyW .byte "EMPTY: 0 WILD LEFT"
LEmptyLen = * - LEmptyW
LKindW  .byte "CELLMITE"
LWildW  .byte "WILD"
LBredW  .byte "BRED"
LAlpha  .byte "23456789ABCDEFGHJKLMNPQRSTUVWXYZ"

        IF LWords != $F000
            ECHO "LWords must be the slice's first byte: JarCall enters at $F000"
            ERR
        ENDIF
