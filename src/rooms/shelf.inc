; The shelf: the room the console starts in, and where SELECT goes. Bottles
; of cultures stand on a plank; the one in hand is lifted.
;
;       left, right     another bottle
;       fire, RESET     pour it into a jar: the jar room
;       down            to the settings on the line below: left and right
;                       choose one, fire changes it, up goes back
;
; It draws in the jar's picture, with the jar's kernel, so it shares the jar
; room's variables (jar_zp.inc) under names of its own. The tables are made
; by tools/make_tables.py.

        include "shelf_tables.inc"

pick    = curx                  ; the bottle in hand
spot    = tool                  ; bit 7: the cursor is on the settings; bit 0: which
sy      = ey                    ; the next row to draw: while the picture is being made, all
                                ; of them; after, the bottles again, to SHELF_END
sdirty  = edirty                ; S_NAME and so on: words to draw again
srow    = pSL                   ; ShelfRow's scratch
splane  = pSH
sidx    = pDL
sbot    = pDH
sbuf    = ECULT                 ; a setting's 12 characters, on their way to the screen

        SUBROUTINE
ShelfInit
        ldx #eo+5-jbank         ; every variable of the room's
        lda #0
.z      sta jbank,x
        dex
        bpl .z
        sta pour
        lda #NOT_READY
        sta jbank
        lda #CELL_ROWS
        sta jlast
        lda egenh               ; the console has just been switched on: the
        cmp #$A0                ; settings start plain
        bcc .known
        lda #0
        sta lab
        sta egenh
.known  lda culture
        sta pick
        lda #S_NAME|S_LENGTH|S_LAPSE
        sta sdirty
        rts

; Called twice a frame with the picture off, as the jar's work is.
        SUBROUTINE
ShelfWork
        tax
        bne .after
        lda jbank
        bmi .make
        jsr ShelfInput
        jsr ShelfSetup
        jmp .rows
.after  lda #CURSOR_COL         ; as the kit left them
        sta COLUPF
        lda #$10
        sta CTRLPF
        lda jbank
        bmi .make
.rows   lda sy
        cmp #SHELF_END
        bcs .words
        TIME_LEFT SROW_TICKS
        bcc .out
        ldy sy
        jsr ShelfRow
        inc sy
        jmp .rows
.words  TIME_LEFT SWORD_TICKS
        bcc .out
        jsr ShelfWords
.out    rts
.make   TIME_LEFT SROW_TICKS
        bcc .out
        ldy ey
        jsr ShelfRow
        inc ey
        lda ey
        cmp #JAR_ROWS
        bcc .make
        lda #SHELF_END
        sta sy
        lda #RAM_JAR_A
        sta jbank
        rts

; The TIA as the kernel needs it, as JarSetup has it, with no cursor.
        SUBROUTINE
ShelfSetup
        lda #3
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

        SUBROUTINE
ShelfInput
        lda btnNew
        and #1                  ; RESET pours, as fire does
        bne .pour
        bit spot
        bmi .set
        bit joyNew              ; on the shelf: N = right, V = left
        bpl .nr
        lda pick
        cmp #SHELF_N-1
        bcs .out
        inc pick
        bne .moved
.nr     bvc .nl
        lda pick
        beq .out
        dec pick
.moved  lda #SHELF_FIRST        ; draw the bottles again, the name, and the
        sta sy                  ; length, since the arena's are its own
        lda sdirty
        ora #S_NAME|S_LENGTH
        sta sdirty
        rts
.nl     lda joyNew
        and #$20                ; down, to the settings
        beq .fire
        lda #IN_STRIP
        sta spot
        bne .marks
.fire   bit btnNew
        bpl .out
.pour   lda pick
        sta culture
        ldx #ROOM_JAR
        cmp #ARENA_BOTTLE
        bne .room
        ldx #ROOM_ARENA         ; breed and battle has a room of its own
.room   stx nextroom
.out    rts
.set    lda joyNew
        and #$C0                ; left or right: the other setting
        beq .up
        lda spot
        eor #1
        sta spot
        bne .marks
.up     lda joyNew
        and #$10
        beq .change
        lda #0
        sta spot
        beq .marks
.change bit btnNew
        bpl .out
        lda spot
        lsr
        bcs .lapse
        lda lab                 ; the length, one step longer and round
        tax
        and #$FF-LAB_LENGTH
        sta lab
        inx
        txa
        and #LAB_LENGTH
        ora lab
        sta lab
        jmp .marks
.lapse  lda lab
        eor #LAB_LAPSE
        sta lab
.marks  lda sdirty
        ora #S_LENGTH|S_LAPSE
        sta sdirty
        rts

; Row Y of the shelf, in both banks and both planes, with its wall or plank.
        SUBROUTINE
ShelfRow
        sty srow
        lda #0
        sta splane              ; 0, then the second plane's place in the bottles
.plane  ldx #5                  ; the title's row, or nothing
        lda srow
        sec
        sbc #TITLE_Y
        cmp #TITLE_H
        bcs .empty
        sta t0
        asl
        adc t0
        asl                     ; 6 x the title's row
        adc #5
        tay
.t      lda Title,y
        sta jr,x
        dey
        dex
        bpl .t
        bmi .bottles
.empty  lda #0
.e      sta jr,x
        dex
        bpl .e
.bottles
        ldx #SHELF_N-1
.b      lda #REST_Y
        cpx pick
        bne .rest
        lda #REST_Y-LIFT
.rest   sta t0
        lda srow
        sec
        sbc t0                  ; the bottle's row, if it has one here
        cmp #BOTTLE_H
        bcs .next
        adc BottleAt,x          ; (carry is clear)
        adc splane
        sta sidx
        stx sbot
        ldy ShelfSlot,x
        ldx sidx
        lda BottleL,x
        ora jr,y
        sta jr,y
        lda BottleR,x
        ora jr+1,y
        sta jr+1,y
        ldx sbot
.next   dex
        bpl .b
        ldy srow
        iny
        lda splane
        bne .two
        lda #RAM_JAR_A
        jsr JarPut
        ldy srow
        iny
        lda #RAM_JAR_B
        jsr JarPut
        lda #SHELF_N*BOTTLE_H
        sta splane
        jmp .plane
.two    lda #RAM_JAR_A
        jsr JarPutB
        ldy srow
        iny
        lda #RAM_JAR_B
        jsr JarPutB
        lda #<(JAR_BK+$400)     ; the wall, or the plank
        sta jp
        lda #>(JAR_BK+$400)
        sta jp+1
        ldy srow
        lda #WALL_COL
        cpy #PLANK_Y
        bcc .bk
        cpy #PLANK_Y+2
        bcs .bk
        lda #PLANK_COL
.bk     iny
        jsr JarPoke
        lda #<(JAR_PF2+$400)    ; no glass
        sta jp
        lda #>(JAR_PF2+$400)
        sta jp+1
        ldy srow
        iny
        lda #0
        jsr JarPoke
        lda #<(JAR_ENT+$400)    ; no cursor
        sta jp
        lda #>(JAR_ENT+$400)
        sta jp+1
        ldy srow
        iny
        lda #0
        jmp JarPoke

; The words, a piece a call: half the name, or a setting.
        SUBROUTINE
ShelfWords
        lda sdirty
        bne .some
        rts
.some   ldx #ST_ROW
        stx trow
        ldx #12
        stx tlen
        lsr
        bcc .half2
        lda sdirty              ; the name's first half
        and #$FF-$01
        sta sdirty
        lda #0
        beq .name
.half2  lsr
        bcc .length
        lda sdirty
        and #$FF-$02
        sta sdirty
        lda #12
.name   sta tcol
        ldx pick                ; ShelfNames + 24 x the bottle + the half
        clc
        adc NameAt,x
        adc #<ShelfNames
        sta tptr
        lda #>ShelfNames
        adc #0
        sta tptr+1
        jmp DrawStr
.length lsr
        bcc .lapse
        lda sdirty
        and #$FF-S_LENGTH
        sta sdirty
        lda lab
        and #LAB_LENGTH
        ldy pick                ; the arena's lengths follow the rest
        cpy #ARENA_BOTTLE
        bne .jar
        adc #6-1                ; (carry is set)
.jar    ldy #0                  ; the setting's place on the line
        beq .set
.lapse  lda sdirty
        and #$FF-S_LAPSE
        sta sdirty
        lda lab
        asl
        lda #0
        rol
        clc
        adc #4                  ; its words follow the lengths'
        ldy #1
.set    sty t0
        tax
        lda SetAt,x
        tax                     ; X: the setting's first character
        bit spot                ; the mark: > when the cursor is on it
        bpl .blank
        lda spot
        and #1
        cmp t0
        bne .blank
        lda #">"
        bne .mark
.blank  lda #" "
.mark   sta sbuf
        ldy #0
.c      lda SetWords,x
        sta sbuf+1,y
        inx
        iny
        cpy #11
        bcc .c
        lda t0
        beq .left
        lda #12
.left   sta tcol
        lda #KN_ROW
        sta trow
        lda #<sbuf
        sta tptr
        lda #>sbuf
        sta tptr+1
        jmp DrawStr

NameAt  .byte 0, 24, 48, 72
SetAt   .byte 0, 11, 22, 33, 44, 55, 66, 77, 88, 99

; The settings' words, 11 characters each: the four lengths, watching and
; time lapse, then the arena's lengths.
SetWords
        .byte "FOREVER    "
        .byte "250 GENS   "
        .byte "500 GENS   "
        .byte "1000 GENS  "
        .byte "WATCH      "
        .byte "TIME LAPSE "
        .byte "TO THE LAST"
        .byte "100 GENS   "
        .byte "200 GENS   "
        .byte "300 GENS   "
