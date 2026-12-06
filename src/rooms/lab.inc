; The lab, room 3 when no match is asked for: a shelf of six tubes, a bench
; of three children, and the tools to fill them. The jar's slice sends the
; room here (ArenaInit, jar.inc). sims/lab_cart.py is the rule;
; tests/test_lab.py holds this to it. The shelf is kept in RAM bank 3
; (RAM_LAB) and copied into zero page (lab_zp.inc) while the lab is open.
;
;       left, right     the tube under the cursor, which is lifted
;       down, up        between the shelf, the bench when it has children,
;                       and the strip of tools on the second line: left and
;                       right choose one there, up goes back
;       fire            the tool in hand, on the tube under the cursor:
;                       WILD a wild sample into an empty tube, while any are
;                       left. MATE marks a parent, or unmarks it; a second
;                       is crossed with the first, and three children wait
;                       on the bench, replacing any there. On a child,
;                       whatever is in hand: it is kept, in the first empty
;                       tube. POUR empties a tube. CODE on an empty tube:
;                       type a code, up and down for the character, left
;                       and right to move, left from the first to give up;
;                       fire, and if it is a strain's, the strain is in
;                       the tube (slice 13 reads it). GO on a full tube
;                       marks it as the first fighter; GO on it again, a
;                       match against the console's wild strain; on
;                       another, a match between the two, the console
;                       playing the second (slice 13 asks for it)
;       SELECT          back to the shelf of bottles (the kit does that)
;
; The picture: each tube is a byte of the jar's row, eight cells: glass at
; either side, and the strain's four traits as bars of 2 to 10 rows, spread,
; bite, armour and life from the left. A cell strain's bars are in both
; planes, a mite's in the second only, so a mite looks as mites do in the
; arena: half a cell high.
;
; The words are slice 13's (lab_words.inc). Each routine here goes at most
; two calls below LabEntry, and those two levels down push nothing: one more
; and the stack reaches `culture`.

; The lab's work, from the jar's slice by JarCall: this must be the slice's
; first byte. A = A_INIT to start the room, or 0 or 1, the part of the frame.
; Carry back set when the words may be drawn: the jar's slice then calls the
; slice for stage LS_OPEN, as it calls the arena engine's (AStageSlice).
        SUBROUTINE
LabEntry
        cmp #A_INIT
        bne .work
        ldx #LAB_END-lstage-1   ; every variable of the lab's: LS_LOAD
        lda #0
.z      sta lstage,x
        dex
        bpl .z
        sta lcpos               ; no code being typed
        lda #NOT_READY
        sta jbank
        clc
        rts
.work   ldx lstage
        bne .open
        jsr LLoad               ; the shelf from bank 3, or a new one
        clc
        rts
.open   tax                     ; (A, the part)
        bne .after
        lda jbank
        bmi .make
        jsr LInput
        jsr LSetup
        jmp .jobs
.after  lda #CURSOR_COL         ; as the kit left them
        sta COLUPF
        lda #$10
        sta CTRLPF
        lda jbank
        bmi .make
.jobs   lda lact                ; an action asked for, or the next part of one
        beq .rows
        cmp #LA_GO              ; GO is slice 13's, after the rows
        beq .rows
        TIME_LEFT LACT_TICKS
        bcc .none
        jsr LAct
        jmp .jobs
.rows   lda lend                ; rows to draw again
        cmp lrow
        bcc .idle
        TIME_LEFT LROW_TICKS
        bcc .none
        ldy lrow
        jsr LCells
        inc lrow
        jmp .rows
.idle   lda #$FF
        sta lrow
        lda #0
        sta lend
        sec                     ; the words: the engine's loop in the jar's
        rts                     ; slice calls slice 13 for stage LS_OPEN
.make   TIME_LEFT LMAKE_TICKS
        bcc .none
        ldy lrow
        jsr LCells
        ldy lrow
        jsr LMakeRow
        inc lrow
        lda lrow
        cmp #JAR_ROWS
        bcc .make
        lda #$FF                ; ready: no rows to draw again
        sta lrow
        lda #0
        sta lend
        lda #LS_OPEN
        sta lstage
        lda #RAM_JAR_A
        sta jbank
.none   clc
        rts

; The first line to draw again: built anew, then both halves.
        MAC LDIRTY1
        lda ldirty
        ora #LD_T1|LD_T2
        and #$FF-LD_BUILT
        sta ldirty
        ENDM

; The shelf from bank 3, if it holds one, or a new one: empty, START_SAMPLES
; wild samples, and dice from the frame count. Then the picture to make.
        SUBROUTINE
LLoad   ldy #LAB_STATE
        lda #RAM_LAB
        jsr JarGet
        lda jr
        cmp #LAB_MAGIC
        bne .new
        lda jr+1
        sta lsamples
        lda jr+2
        sta ldice
        ldy #8                  ; the nine slots
.l      sty t0
        tya
        clc
        adc #LAB_SLOT
        tay
        lda #RAM_LAB
        jsr JarGet
        lda t0
        asl
        adc t0                  ; 3 x the slot (carry is clear)
        tax
        lda jr
        sta lslots,x
        lda jr+1
        sta lslots+1,x
        lda jr+2
        sta lslots+2,x
        ldy t0
        dey
        bpl .l
        bmi .made
.new    lda #START_SAMPLES      ; (the slots are clear: LabEntry cleared them)
        sta lsamples
        lda frame
        bne .d
        lda #1
.d      sta ldice
        ldx #8
.w      stx t0
        jsr LSaveSlot
        ldx t0
        dex
        bpl .w
        jsr LSaveState
.made   lda #NOT_READY
        sta jbank
        lda #CELL_ROWS
        sta jlast
        lda #0
        sta lrow
        lda #LD_ALL
        sta ldirty
        lda #LS_MAKE
        sta lstage
        rts

; Slot X to bank 3. Leaves t0 as it was.
LSaveSlot
        txa
        clc
        adc #LAB_SLOT
        tay
        txa
        sta jr+3
        asl
        adc jr+3                ; 3 x the slot (carry is clear)
        tax
        lda lslots,x
        sta jr
        lda lslots+1,x
        sta jr+1
        lda lslots+2,x
        sta jr+2
        lda #0
        sta jr+3
        sta jr+4
        sta jr+5
        lda #RAM_LAB
        jmp JarPut

; The samples left and the dice to bank 3.
LSaveState
        lda #LAB_MAGIC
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

; The TIA for the jar's kernel, every frame, as ShelfSetup: the wall behind,
; the glass's ink, no cursor.
        SUBROUTINE
LSetup  lda #3
        sta NUSIZ0
        sta NUSIZ1
        lda #1
        sta VDELP0
        sta VDELP1
        lda #JAR_CTRLPF
        sta CTRLPF
        lda #0
        sta GRP0
        sta GRP1
        sta GRP0
        lda #SHELF_INK
        sta COLUP0
        sta COLUP1
        lda #GLASS_COL
        sta COLUPF
        lda #WALL_COL
        sta COLUBK
        lda #POS_P0
        ldx #0
        jsr PosObject
        lda #POS_P0+8
        ldx #1
        jsr PosObject
        sta WSYNC
        sta HMOVE
        jsr .rts                ; the HM registers are left alone for 24 cycles
        jsr .rts
        sta HMCLR
.rts    rts

;---------------------------------------------------------------- the controls
; The stick and fire: a push moves once. Fire asks for the tool in hand, done
; by LAct, and mixes the frame count into the dice.
        SUBROUTINE
LInput  lda lcpos               ; typing a code
        beq .ntype
        jmp LType
.ntype  bit ltool
        bpl .tubes
        jmp .strip
.tubes  lda lcur
        sta jp                  ; the tube before
        bit joyNew              ; N = right, V = left
        bpl .nr
        ldx lcur
        cpx #SHELF_LAST
        beq .nr
        cpx #BENCH_FIRST
        bcc .inc
        ldy LOff+1,x            ; on the bench, while there is a child
        lda lslots,y
        beq .nr
.inc    inc lcur
.nr     bit joyNew
        bvc .nl
        ldx lcur
        beq .nl
        cpx #BENCH_FIRST
        beq .nl
        dec lcur
.nl     lda joyNew
        and #$20                ; down: to the bench, if it has children,
        beq .nd
        ldx lcur
        cpx #BENCH_FIRST
        bcs .tostrip
        lda lslots+3*BENCH_FIRST
        beq .tostrip
        txa                     ; the child under the tube, or the nearest
        sec
        sbc #LBENCH_AT
        bcs .c1
        lda #0
.c1     cmp #3
        bcc .c2
        lda #2
.c2     clc
        adc #BENCH_FIRST
        tax
.c3     ldy LOff,x              ; or the last child, if fewer
        lda lslots,y
        bne .c4
        dex
        bne .c3
.c4     stx lcur
.nd     lda joyNew
        and #$10                ; up: from the bench, the tube over the child
        beq .moved
        lda lcur
        cmp #BENCH_FIRST
        bcc .moved
        sbc #BENCH_FIRST-LBENCH_AT
        sta lcur
.moved  lda lcur
        cmp jp
        beq .fire
        jsr LRowsOf             ; both tubes drawn again, the one lifted and
        lda jp                  ; the one put down, and the first line
        jsr LRowsOf
        LDIRTY1
.fire   bit btnNew
        bpl .out
        lda lact                ; not while an action is under way
        bne .out
        ldx #LA_KEEP            ; on a child: keep it
        lda lcur
        cmp #BENCH_FIRST
        bcs .act
        lda ltool               ; on a tube: the tool in hand
        and #7
        tax
        inx
.act    stx lact
        lda ldice
        eor frame
        bne .d
        lda #1
.d      sta ldice
.out    rts
.tostrip
        lda ltool               ; or into the strip of tools
        ora #LT_STRIP
        bne .tool
.strip  lda joyNew
        beq .out
        and #$10                ; up, back to the tubes
        beq .lr
        lda ltool
        and #$FF-LT_STRIP
        bpl .tool
.lr     ldx ltool
        bit joyNew
        bpl .r
        cpx #LT_STRIP+LT_GO
        beq .r
        inx
.r      bit joyNew
        bvc .l
        cpx #LT_STRIP
        beq .l
        dex
.l      txa
.tool   sta ltool
        lda ldirty
        ora #LD_S1|LD_S2
        sta ldirty
        rts
SHELF_LAST      = 5
BENCH_FIRST     = 6
BENCH_LAST      = 8

; The rows of slot A's place, the shelf's or the bench's, to draw again.
LRowsOf ldx #0
        cmp #BENCH_FIRST
        bcc .s
        inx
.s      lda LTop,x
        cmp lrow
        bcs .t
        sta lrow
.t      lda LBot,x
        cmp lend
        bcc .b
        sta lend
.b      rts
LTop    .byte LSHELF_Y-LCAPS, LBENCH_Y-LCAPS
LBot    .byte LSHELF_Y+LTUBE_H-1, LBENCH_Y+LTUBE_H-1

;---------------------------------------------------------------- the tools
; The action asked for, on the tube under the cursor, as sims/lab_cart.py
; has it. Each saves the dice to bank 3 at its end, mixed whether or not it
; did anything.
        SUBROUTINE
LAct    lda lact
        bpl .tool
        jmp LBreed
.tool   ldx #LA_NONE
        stx lact
        cmp #LA_WILD
        bne .mate
        jmp LWild
.mate   cmp #LA_MATE
        bne .keep
        jmp LMate
.keep   cmp #LA_KEEP
        bne .pour
        jmp LKeep
.pour   cmp #LA_POUR
        bne .code
        jmp LPour
.code   cmp #LA_CODE
        bne .none
        jmp LCode
.none   jmp LSaveState

; WILD: a wild sample, as wild(), into an empty tube on the shelf while any
; are left. The traits gather in the kit's scratch, mw to r0.
        SUBROUTINE
LWild   lda lcur
        cmp #BENCH_FIRST
        bcs .none
        lda lsamples
        beq .none
        ldx lcur
        lda LOff,x
        tax
        lda lslots,x
        bne .none
        lda #1                  ; every trait 1,
        sta mw
        sta mw+1
        sta mb
        sta r0
        lda #8                  ; then 8 points, each to a trait the dice
        sta r1                  ; pick, or the next with room
.pt     jsr LRoll
        and #3
        tay
.full   lda mw,y
        cmp #5
        bcc .add
        iny
        tya
        and #3
        tay
        bpl .full
.add    adc #1                  ; (carry is clear)
        sta mw,y
        dec r1
        bne .pt
        lda mw                  ; spread << 3 | bite
        asl
        asl
        asl
        ora mw+1
        sta lslots,x
        jsr LRoll               ; a mite, one in three
        cmp #85
        bcs .cell
        lda lslots,x
        ora #$80
        sta lslots,x
.cell   lda mb                  ; armour << 3 | life
        asl
        asl
        asl
        ora r0
        sta lslots+1,x
        lda #0                  ; bred 0 times
        sta lslots+2,x
        dec lsamples
        ldx lcur
        jsr LSaveSlot
        lda lcur
        jsr LRowsOf
        LDIRTY1
.none   jmp LSaveState

; MATE on a full tube: the first parent marked, or unmarked if it is the
; first again; a second, and the cross begins, the first marked as the
; rule book's a.
        SUBROUTINE
LMate   ldx lcur
        cpx #BENCH_FIRST
        bcs .none
        ldy LOff,x
        lda lslots,y
        beq .none
        inx                     ; the tube + 1
        cpx lpa
        bne .other
        lda #0                  ; the first again: unmarked
        sta lpa
        beq .shelf
.other  lda lpa
        bne .second
        stx lpa
.shelf  lda #0                  ; the cap on or off
        jsr LRowsOf
.none   jmp LSaveState
.second stx lpb
        lda #LA_BREED           ; the cross, in six parts
        sta lact
        rts

; A part of the cross, as cross() and breed(): three children, each in two
; parts. The first takes each trait from a parent and brings them back to
; 12; the second mutates them, chooses the kind and counts the times bred,
; and saves the child. The child waits in its bench slot between the two.
; jr holds the child's traits, mw to r0 the second parent's; jp the child's
; slot; tcol the kind or which way a point moves, tlen and trow a trait
; and the tries left.
        SUBROUTINE
LBreed  lda lact
        and #$7F
        lsr
        tax                     ; the child; carry, the half
        lda LOff+BENCH_FIRST,x
        sta jp
        bcc .first
        jmp .second
.first  ldx lpa
        ldy LOff-1,x
        ldx #0
        jsr LUnpack             ; a's traits to jr
        ldx lpb
        ldy LOff-1,x
        ldx #<(mw-jr)
        jsr LUnpack             ; b's to mw
        ldx #0
.pick   jsr LRoll               ; each trait from a, or from b
        lsr
        bcc .a
        lda mw,x
        sta jr,x
.a      inx
        cpx #4
        bne .pick
.sum    lda jr                  ; back to 12, a point at a time
        clc
        adc jr+1
        adc jr+2
        adc jr+3
        cmp #12
        beq .pack
        bcc .up
        jsr LRoll               ; too many: one off a trait the dice pick
        and #3                  ; with more than 1, or the next that has
        tax
.d      lda jr,x
        cmp #2
        bcs .dec
        inx
        txa
        and #3
        tax
        bpl .d
.dec    dec jr,x
        jmp .sum
.up     jsr LRoll               ; too few: one on a trait with room
        and #3
        tax
.u      lda jr,x
        cmp #5
        bcc .inc
        inx
        txa
        and #3
        tax
        bpl .u
.inc    inc jr,x
        jmp .sum
.pack   lda #0
        sta tcol
        ldx jp
        jsr LPack
        inc lact
        rts
.second ldy jp                  ; the child so far
        ldx #0
        jsr LUnpack
.mut    jsr LRoll               ; trait X mutates, 1 in 8:
        and #7
        bne .nk
        jsr LRoll               ; up or down,
        and #1
        sta tcol
        jsr LRoll               ; with the trait the dice pick, or the next
        and #3                  ; that can give or take the point
        tay
        lda tcol
        beq .dn
        lda jr,x
        cmp #5
        bcs .nk
        bcc .find
.dn     lda jr,x
        cmp #2
        bcc .nk
.find   stx tlen
        lda #4
        sta trow
.f      cpy tlen
        beq .fn
        lda tcol
        beq .fd
        lda jr,y                ; up: the point from trait Y
        cmp #2
        bcc .fn
        sbc #1                  ; (carry is set)
        sta jr,y
        inc jr,x
        bne .nk
.fd     lda jr,y                ; down: the point to trait Y
        cmp #5
        bcs .fn
        adc #1                  ; (carry is clear)
        sta jr,y
        dec jr,x
        bne .nk
.fn     iny
        tya
        and #3
        tay
        dec trow
        bne .f
.nk     inx
        cpx #4
        bne .mut
        jsr LRoll               ; the kind: a's or b's,
        lsr
        ldx lpa
        bcc .ka
        ldx lpb
.ka     ldy LOff-1,x
        lda lslots,y
        and #$80
        sta tcol
        jsr LRoll               ; and it flips 1 in 16
        and #15
        bne .gen
        lda tcol
        eor #$80
        sta tcol
.gen    ldx lpa                 ; bred once more than the more bred parent
        ldy LOff-1,x
        lda lslots+2,y
        ldx lpb
        ldy LOff-1,x
        cmp lslots+2,y
        bcs .g
        lda lslots+2,y
.g      cmp #15
        bcs .most
        adc #1                  ; (carry is clear)
.most   ldx jp
        sta lslots+2,x
        jsr LPack
        lda lact                ; the child to bank 3
        and #$7F
        lsr
        clc
        adc #BENCH_FIRST
        tax
        jsr LSaveSlot
        inc lact
        lda lact
        cmp #LA_BREED+6
        bne .out
        lda #0                  ; the three are on the bench: the caps off,
        sta lact                ; and the cursor on the first child
        sta lpa
        sta lpb
        jsr LRowsOf
        lda #BENCH_FIRST
        sta lcur
        jsr LRowsOf
        LDIRTY1
        jmp LSaveState
.out    rts

; Slot offset Y's traits to jr+X to jr+X+3: spread, bite, armour, life.
LUnpack lda lslots,y
        lsr
        lsr
        lsr
        and #7
        sta jr,x
        lda lslots,y
        and #7
        sta jr+1,x
        lda lslots+1,y
        lsr
        lsr
        lsr
        and #7
        sta jr+2,x
        lda lslots+1,y
        and #7
        sta jr+3,x
        rts

; The traits at jr, and the kind in tcol, to slot offset X.
LPack   lda jr
        asl
        asl
        asl
        ora jr+1
        ora tcol
        sta lslots,x
        lda jr+2
        asl
        asl
        asl
        ora jr+3
        sta lslots+1,x
        rts

; Fire on a child: it goes into the first empty tube, and the children after
; it move up the bench. The cursor stays on the bench while it has children,
; and then goes to the tube. With the shelf full, nothing.
        SUBROUTINE
LKeep   ldx #0
.e      ldy LOff,x
        lda lslots,y
        beq .got
        inx
        cpx #BENCH_FIRST
        bne .e
        jmp LSaveState
.got    stx tlen                ; the tube
        ldx lcur
        lda LOff,x
        tax                     ; X: the child's slot, Y: the tube's
        lda lslots,x
        sta lslots,y
        lda lslots+1,x
        sta lslots+1,y
        lda lslots+2,x
        sta lslots+2,y
.sh     cpx #3*BENCH_LAST
        bcs .clr
        lda lslots+3,x
        sta lslots,x
        inx
        bne .sh
.clr    lda #0
        sta lslots+3*BENCH_LAST
        sta lslots+3*BENCH_LAST+1
        sta lslots+3*BENCH_LAST+2
        ldx lcur                ; the cursor: the same place on the bench,
        ldy LOff,x              ; or the last child, or the tube
        lda lslots,y
        bne .cur
        dex
        cpx #BENCH_FIRST
        bcs .cur
        ldx tlen
.cur    stx lcur
        ldx tlen
        jsr LSaveSlot
        lda #BENCH_FIRST
.sv     sta trow
        tax
        jsr LSaveSlot
        ldx trow
        inx
        txa
        cpx #BENCH_LAST+1
        bne .sv
        lda #0
        jsr LRowsOf
        lda #BENCH_FIRST
        jsr LRowsOf
        LDIRTY1
        jmp LSaveState

; POUR on a full tube: it is emptied, and unmarked if it was a parent or the
; first fighter.
        SUBROUTINE
LPour   ldx lcur
        cpx #BENCH_FIRST
        bcs .none
        ldy LOff,x
        lda lslots,y
        beq .none
        lda #0
        sta lslots,y
        sta lslots+1,y
        sta lslots+2,y
        inx
        cpx lpa
        bne .go
        sta lpa
.go     cpx lgo                 ; and a fighter's mark
        bne .save
        sta lgo
.save   ldx lcur
        jsr LSaveSlot
        lda #0
        jsr LRowsOf
        LDIRTY1
.none   jmp LSaveState

; CODE on an empty tube: a code to type, 22222 to begin with.
        SUBROUTINE
LCode   ldx lcur
        cpx #BENCH_FIRST
        bcs .none
        ldy LOff,x
        lda lslots,y
        bne .none
        ldx #4
.z      sta lcode,x
        dex
        bpl .z
        lda #1
        sta lcpos
        lda #LD_ALL
        sta ldirty
.none   jmp LSaveState

; The stick while a code is typed: a push moves once, held it repeats. Up
; and down the character, left and right the place; left from the first,
; no code. Fire asks slice 13 to read it.
        SUBROUTINE
LType   lda joy
        cmp lastjoy
        beq .same
        sta lastjoy
        lda #0
        sta held
        lda joyNew
        bne .move
        beq .fire
.same   tax
        beq .fire
        inc held
        lda held
        cmp #KEY_WAIT
        beq .rep
        cmp #KEY_WAIT+KEY_EVERY
        bne .fire
        lda #KEY_WAIT
        sta held
.rep    lda joy
.move   sta t0
        bit t0                  ; N = right, V = left
        bpl .nr
        lda lcpos
        cmp #5
        beq .nr
        inc lcpos
.nr     bit t0
        bvc .nl
        dec lcpos
.nl     ldx lcpos
        beq .words
        lda t0
        and #$10                ; up: the next character
        beq .nu
        inc lcode-1,x
.nu     lda t0
        and #$20                ; down: the one before
        beq .nd
        dec lcode-1,x
.nd     lda lcode-1,x
        and #31
        sta lcode-1,x
.words  lda ldirty
        ora #LD_ALL
        and #$FF-LD_BUILT-LD_WRONG
        sta ldirty
.fire   bit btnNew
        bpl .out
        lda ldirty
        ora #LD_CHECK
        sta ldirty
.out    rts

; The dice: the shift register stepped eight times, from two tables
; (lab_tables.inc). -> A, never 0. Keeps X and Y.
LRoll   sty lry
        lda ldice
        and #$0F
        tay
        lda LDiceLo,y
        sta lrt
        lda ldice
        lsr
        lsr
        lsr
        lsr
        tay
        lda LDiceHi,y
        eor lrt
        sta ldice
        ldy lry
        rts
LOff    .byte 0, 3, 6, 9, 12, 15, 18, 21, 24        ; each slot's first byte

;---------------------------------------------------------------- the picture
; Row Y of the picture, made: the wall or a plank behind, no glass and no
; cursor. LCells has drawn its tubes.
        SUBROUTINE
LMakeRow
        sty t0
        lda #<(JAR_BK+$400)
        sta jp
        lda #>(JAR_BK+$400)
        sta jp+1
        lda #WALL_COL
        cpy #LSHELF_Y+LTUBE_H
        beq .plank
        cpy #LSHELF_Y+LTUBE_H+1
        beq .plank
        cpy #LBENCH_Y+LTUBE_H
        beq .plank
        cpy #LBENCH_Y+LTUBE_H+1
        bne .bk
.plank  lda #PLANK_COL
.bk     iny
        jsr JarPoke
        lda #<(JAR_PF2+$400)
        sta jp
        lda #>(JAR_PF2+$400)
        sta jp+1
        ldy t0
        iny
        lda #0
        jsr JarPoke
        lda #<(JAR_ENT+$400)
        sta jp
        lda #>(JAR_ENT+$400)
        sta jp+1
        ldy t0
        iny
        lda #0
        jmp JarPoke

; Row Y's tubes, both planes, both banks: the shelf's six, or the bench's
; children, a byte each. The first plane gathers in jr, the second in the
; kit's scratch, mw to r2; jp holds the tube's top row and then its row
; within the tube, jp+1 the slot; tlen what a trait needs to reach the row.
        SUBROUTINE
LCells  sty t0
        ldx #5
        lda #0
.k      sta jr,x
        sta mw,x
        dex
        bpl .k
        ldx #5                  ; byte X, from the right
.byte   lda t0
        cmp #LBENCH_Y-LCAPS
        bcs .bench
        txa                     ; the shelf: tube X
        ldy #LSHELF_Y
        bne .slot
.bench  cpx #LBENCH_AT
        bcc .next
        cpx #LBENCH_AT+3
        bcs .next
        txa                     ; the bench: child X - LBENCH_AT
        adc #BENCH_FIRST-LBENCH_AT      ; (carry is clear)
        ldy #LBENCH_Y
.slot   sta jp+1
        cmp lcur                ; lifted under the cursor
        bne .top
        dey
        dey
.top    sty jp
        lda t0
        sec
        sbc jp                  ; the row within the tube
        cmp #LTUBE_H
        bcc .tube
        cmp #$FF                ; the row over it: a parent's cap
        beq .cap
        cmp #$FE                ; and over that: the first fighter's mark
        bne .next
        ldy lgo
        dey
        cpy jp+1
        bne .next
        lda #$18
        bne .both
.cap    ldy lpa
        dey
        cpy jp+1
        bne .next
        lda #$3C
        bne .both
.tube   sta jp
        lda jp+1
        asl
        adc jp+1                ; (carry is clear)
        tay                     ; Y: the slot's first byte
        lda lslots,y
        bne .glass
        lda jp+1                ; an empty child: nothing at all
        cmp #BENCH_FIRST
        bcs .next
.glass  lda jp
        cmp #LTUBE_H-1
        bne .walls
        lda #$7E                ; the bottom
.both   ora jr,x
        sta jr,x
        ora mw,x
        sta mw,x
.next   dex
        bpl .byte
        bmi .out
.walls  lda #$42                ; the glass,
        sta jr,x
        sta mw,x
        lda lslots,y
        beq .next
        lda #LTUBE_H            ; and the bars: a trait of v reaches the row
        sec                     ; if v >= (12 - the row) / 2
        sbc jp
        lsr
        sta tlen
        lda #0
        sta tcol
        lda lslots,y            ; spread,
        lsr
        lsr
        lsr
        and #7
        cmp tlen
        rol tcol
        lda lslots,y            ; bite,
        and #7
        cmp tlen
        rol tcol
        lda lslots+1,y          ; armour,
        lsr
        lsr
        lsr
        and #7
        cmp tlen
        rol tcol
        lda lslots+1,y          ; life
        and #7
        cmp tlen
        lda tcol
        rol
        asl
        asl                     ; spread is bit 5, life bit 2
        sta tcol
        ora mw,x                ; the second plane, every strain
        sta mw,x
        lda lslots,y
        bmi .next               ; the first, a cell strain's only
        lda tcol
        ora jr,x
        sta jr,x
        jmp .next
.out    ldy t0                  ; the first plane, both banks and both planes,
        iny
        lda #RAM_JAR_A
        jsr JarPut
        ldy t0
        iny
        lda #RAM_JAR_B
        jsr JarPut
        ldx #5                  ; then the second
.c      lda mw,x
        sta jr,x
        dex
        bpl .c
        ldy t0
        iny
        lda #RAM_JAR_A
        jsr JarPutB
        ldy t0
        iny
        lda #RAM_JAR_B
        jmp JarPutB

        include "lab_tables.inc"

        IF LabEntry != $F000
            ECHO "LabEntry must be the slice's first byte: JarCall enters at $F000"
            ERR
        ENDIF
