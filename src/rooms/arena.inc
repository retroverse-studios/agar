; The arena room, room 3: breed and battle on the cartridge (docs/01-spec.md,
; "The arena on the cartridge"). The jar's slice calls this one (ArenaWork,
; jar.inc), so that JarCall comes back there; the engine is arena_engine.inc.
;
; A match between the two strains the lab's GO asked for (a wild one for
; 0), sown, then left to run, to the last or for the shelf's length, watching
; or in time lapse. The player has A's lamp and tools; the console plays B's.
;
;       stick           moves the cursor
;       down past the floor     into the strip of tools on the second line:
;                       left and right choose one, up goes back into the jar
;       fire            with LAMP, held: A's lamp follows the cursor, its
;                       band of A_LAMP_H rows centred on the cursor's row.
;                       With FEED, CUT or SHAKE: used at the cursor between
;                       this generation and the next. The cursor waits there,
;                       lit, until it is
;       RESET           a new match
;       SELECT          back to the shelf (the kit does that)
;       fire            in time lapse, held: a look at the jar
;       fire            after the end: back to the lab

; The room's work, from the jar's slice: this must be the slice's first byte.
; A = A_INIT to start the room, or 0 or 1, the part of the frame (as a room's
; work is called). Carry back: set if the engine may work now.
        SUBROUTINE
ArenaEntry
        cmp #A_INIT
        bne .work
        jmp ArenaStart
.work   tax
        bne .after
        jsr AInput
        lda jbank
        bmi .make
        jsr ArenaSetup          ; the TIA as the kernel needs it
        jmp .jobs
.after  lda #CURSOR_COL         ; as the kit left them
        sta COLUPF
        lda #$10
        sta CTRLPF
        lda jbank
        bmi .make
.jobs   TIME_LEFT AJOB_TICKS    ; the lamp's slide and the cursor
        bcs .job
        jmp AWords
.job    jsr ALamp
        bcs .jobs
        jsr ACursor
        bcs .jobs
        jmp AWords
.make   TIME_LEFT AMAKE_TICKS
        bcc .no
        jsr ArenaMake           ; carry clear: no time for the next piece
        bcc .no
        lda jbank
        bmi .make
.no     clc
        rts

; The controls. In time lapse the arena is room 2, with time lapse's kernel,
; once the jar is made and until the end, but not while fire is held. The
; stick and the lamp only while watching, before the end. After the end,
; fire goes back to the lab, with one more wild sample (decision 38).
        SUBROUTINE
AInput  lda btnNew
        and #1                  ; RESET: a new match
        beq .room
        lda #ROOM_ARENA
        sta nextroom
.room   ldx #ROOM_ARENA
        lda lab
        and #LAB_LAPSE|LAB_DONE
        cmp #LAB_LAPSE
        bne .set
        lda jbank
        bmi .set
        bit btn
        bmi .set
        ldx #ROOM_LAPSE
.set    stx room
        bit lab
        bvs .home               ; after the end, fire goes back to the lab
        bmi .out                ; in time lapse, no stick
        lda joy                 ; the stick: a push moves once, held it repeats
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
        beq .move
        cmp #KEY_WAIT+KEY_EVERY
        bne .fire
        lda #KEY_WAIT
        sta held
.move   jsr AMove
.fire   bit atool
        bmi .out                ; in the strip, fire does nothing
        lda atool
        and #3
        beq .lampt
        tax                     ; FEED, CUT or SHAKE: one use waiting at a
        lda btnNew              ; time, and only with a charge left
        bpl .out
        lda atool
        and #AT_PEND
        bne .out
        lda acharge
        and AChargeBits-1,x
        beq .out
        txa
        asl
        asl
        asl
        asl
        ora atool
        sta atool
        rts
.lampt  bit btn
        bpl .out
        lda cury                ; A's lamp, centred on the cursor
        sec
        sbc #A_LAMP_H/2
        bcs .lo
        lda #0
.lo     cmp #CELL_ROWS-A_LAMP_H+1
        bcc .lamp
        lda #CELL_ROWS-A_LAMP_H
.lamp   sta light
.out    rts
.home   bit btnNew              ; fire: one more wild sample, up to
        bpl .out                ; MAX_SAMPLES, and the lab
        ldy #LAB_STATE
        lda #RAM_LAB
        jsr JarGet
        lda jr+1
        cmp #MAX_SAMPLES
        bcs .full
        inc jr+1
.full   ldy #LAB_STATE
        lda #RAM_LAB
        jsr JarPut
        lda #SL_LAB
        sta aroom
        lda #ROOM_ARENA
        sta nextroom
        rts

; The cursor a cell the way the stick is pushed, inside the picture, unless a
; use waits for it; or in the strip, a tool the way it is pushed.
AMove   bit atool
        bpl .jar
        lda atool               ; the cell left behind, drawn again
        and #3
        tax
        lda ACellBit,x
        ora adirty
        sta adirty
        bit joy                 ; N = right, V = left
        bpl .nr
        inx
.nr     bvc .nl
        dex
.nl     txa
        and #3
        tax
        lda joy
        and #$10                ; up: back into the jar
        beq .hand
        lda atool
        and #$FF-AT_STRIP
        sta atool
.hand   lda atool
        and #$FF-3
        stx aspr
        ora aspr
        sta atool
        lda ACellBit,x          ; and the cell in hand
        ora adirty
        sta adirty
        rts
.jar    lda atool
        and #AT_PEND
        bne .d
        bit joy
        bpl .r
        lda curx
        cmp #JAR_W-1
        bcs .r
        inc curx
.r      bit joy
        bvc .l
        lda curx
        beq .l
        dec curx
.l      lda joy
        and #$10                ; up
        beq .u
        lda cury
        beq .u
        dec cury
.u      lda joy
        and #$20                ; down
        beq .d
        lda cury
        cmp #CELL_ROWS-1
        bcs .strip
        inc cury
.d      rts
.strip  lda atool               ; past the floor, into the strip
        ora #AT_STRIP
        sta atool
        and #3
        tax
        lda ACellBit,x
        ora adirty
        sta adirty
        rts
AChargeBits .byte AC_FEED, AC_CUT, AC_SHAKE
ACellBit    .byte AD_CELL0, AD_CELL0 << 1, AD_CELL0 << 2, AD_CELL0 << 3

; A's lamp slides a row at a time to where the player wants it, as the jar's
; light does: two rows of the background each step. Carry set if it moved.
        SUBROUTINE
ALamp   lda lshown
        cmp light
        beq .none
        bcc .down
        dec lshown              ; up: the row above comes into the light,
        ldy lshown
        jsr APaint
        lda lshown              ; and the row below the band leaves it
        clc
        adc #A_LAMP_H
        tay
        jsr APaint
        sec
        rts
.down   inc lshown              ; down: the top row leaves the light,
        ldy lshown
        dey
        jsr APaint
        lda lshown              ; and the band's new last row comes into it
        clc
        adc #A_LAMP_H-1
        tay
        jsr APaint
        sec
        rts
.none   clc
        rts

; The cursor shown eight frames in sixteen, or all the time while a use
; waits for it; not in the strip, in time lapse or after the end. Carry set
; if it changed.
        SUBROUTINE
ACursor ldx #$FF                ; X: where it should show, $FF nowhere
        lda lab
        and #LAB_LAPSE|LAB_DONE
        bne .want
        bit atool
        bmi .want
        lda atool
        and #AT_PEND
        bne .show
        lda frame
        and #8
        bne .want
.show   ldx cury
        inx
.want   cpx curat
        beq .none
        stx aspr
        ldy curat
        bmi .on
        lda #0
        jsr ACursorAt
.on     ldy aspr
        sty curat
        bmi .done
        lda #2
        jsr ACursorAt
.done   sec
        rts
.none   clc
        rts

; Row Y's background, both banks, from where the lamps are in the picture:
; the sky above the mouth, then dark, A's lamp, B's, or both. It calls
; nothing of its own: two calls deep from ArenaEntry is as deep as the stack
; may go above `culture`.
        SUBROUTINE
APaint  lda #SKY_COL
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
        bcs .b
        inx
        inx
.b      lda ALampCol,x
.at     iny
        jmp ABk
ALampCol .byte A_DARK_COL, A_LAMP_COL, B_LAMP_COL, AB_LAMP_COL

; The words, a piece a call, then the engine may work: the second line, the
; strip while watching, LAPSING 0123 GENS in time lapse; after the end,
; AEndWords.
        SUBROUTINE
AWords  lda adirty
        bne .any
        sec
        rts
.any    bit lab
        bvc .play
        jmp AEndWords
.play   TIME_LEFT AWORD_TICKS
        bcc .out
        lda #KN_ROW
        sta trow
        lda adirty
        lsr
        bcc .genl
        lda adirty
        and #$FF-AD_GENH
        sta adirty
        lda egenh
        ldx #8
        bne .bcd
.genl   lsr
        bcc .label
        lda adirty
        and #$FF-AD_GENL
        sta adirty
        lda egen
        ldx #10
.bcd    stx tcol
        pha
        lsr
        lsr
        lsr
        lsr
        ora #"0"
        sta jp
        pla
        and #$0F
        ora #"0"
        sta jp+1
        lda #<jp
        sta tptr
        lda #>jp
        sta tptr+1
        lda #2
        bne .draw
.label  lsr
        bcc .gensw
        lda adirty
        and #$FF-AD_LABEL
        sta adirty
        lda #0
        sta tcol
        lda #<ALapseW
        bne .w
.gensw  lsr
        bcc .cells
        lda adirty
        and #$FF-AD_GENSW
        sta adirty
        lda #12
        sta tcol
        lda #<AGensW
.w      sta tptr
        lda #>AWordsAt
        sta tptr+1
        lda #8
.draw   sta tlen
        jsr DrawStr
.out    sec
        rts
.cells  ldx #0                  ; the strip: the first cell to draw, X
.k      lsr
        bcs .cell
        inx
        bne .k
.cell   lda ACellBit,x
        eor #$FF
        and adirty
        sta adirty
        lda lab                 ; not in time lapse or after the end
        and #LAB_LAPSE|LAB_DONE
        bne .out
        txa                     ; six characters: a mark, the name, the charges
        asl
        sta jp
        asl
        adc jp                  ; (carry is clear)
        sta tcol
        tay
        lda #" "
        sta jr
        lda atool
        and #3
        sta jp
        cpx jp
        bne .name
        lda #"*"                ; in hand,
        bit atool
        bpl .mark
        lda #">"                ; or chosen in the strip
.mark   sta jr
.name   lda ANames,y
        sta jr+1
        lda ANames+1,y
        sta jr+2
        lda ANames+2,y
        sta jr+3
        lda ANames+3,y
        sta jr+4
        lda ANames+4,y
        sta jr+5
        lda acharge             ; the charges: FEED's,
        cpx #AT_FEED
        bne .cut
        and #AC_FEED
        bpl .digit
.cut    cpx #AT_CUT             ; CUT's,
        bne .shake
        lsr
        lsr
        lsr
        and #3
.digit  ora #"0"
        sta jr+5
        bne .put
.shake  cpx #AT_SHAKE           ; and SHAKE's, its name while it has one
        bne .put
        and #AC_SHAKE
        bne .put
        lda #"-"
        sta jr+1
        sta jr+2
        sta jr+3
        sta jr+4
        sta jr+5
.put    lda #<jr
        sta tptr
        lda #>jr
        sta tptr+1
        lda #6
        jmp .draw

; A new match: the two strains the lab asked for, or wild ones, a seed, and
; the jar to make.
        SUBROUTINE
ArenaStart
        ldx #AENG_END-astage-1  ; every variable of the room's own
        lda #0
.z      sta astage,x
        dex
        bpl .z
        sta light               ; A's lamp at the top,
        sta lshown
        sta egen
        sta egenh
        lda #CELL_ROWS-A_LAMP_H ; B's at the bottom
        sta lampb
        lda #A_START_X
        sta curx
        lda #A_START_Y
        sta cury
        lda #0
        sta held
        sta lastjoy
        lda #NOT_READY
        sta jbank
        lda #CELL_ROWS
        sta jlast
        lda #$FF
        sta curat
        lda frame               ; the dice: frames since the console was switched on
        eor #$5A
        bne .d
        lda #1
.d      sta aspr
        ldy #LAB_FIGHT          ; the strains the lab asks for, in bank 3
        lda #RAM_LAB
        jsr JarGet
        ldx #0
        jsr AStrain
        ldx #2
        jsr AStrain
        lda astrA+1             ; a match with lamps
        ora #$40
        sta astrA+1
        jsr ARandom
        sta anoise              ; the match's seed
        lda #AS_SEED
        sta astage
        lda #AC_START           ; the tools' charges
        sta acharge
        sta acharge+1
        lda #$FF                ; no front yet: the sowing finds it
        sta aai
        lda lab                 ; a new match
        and #$FF-LAB_DONE
        sta lab
        ldx #AD_CELLS           ; watching, the strip on the second line;
        bit lab
        bpl .w
        ldx #AD_LABEL|AD_GENSW|AD_GENH|AD_GENL
.w      stx adirty              ; time lapse, the count
        clc
        rts

; Strain X/2 of the match: the lab's, from jr+X, or wild if it is 0.
AStrain lda jr,x
        beq AWild
        sta astrA,x
        lda jr+1,x
        sta astrA+1,x
        rts

; A wild strain into astrA+X: every trait 1, then 8 points, each to a trait
; that has room, chosen by the dice. One in three is a mite.
AWild   lda #1
        ldy #3
.one    sta nA,y                ; the traits, for now, in the engine's row
        dey
        bpl .one
        lda #8
        sta atmp
.pt     jsr ARandom
        and #3
        tay
.full   lda nA,y
        cmp #5
        bcc .add
        iny
        tya
        and #3
        tay
        bpl .full
.add    adc #1                  ; (carry is clear)
        sta nA,y
        dec atmp
        bne .pt
        lda nA                  ; spread << 3 | bite
        asl
        asl
        asl
        ora nA+1
        sta astrA,x
        jsr ARandom
        cmp #85
        bcs .cell
        lda astrA,x
        ora #$80                ; a mite
        sta astrA,x
.cell   lda nA+2                ; armour << 3 | life
        asl
        asl
        asl
        ora nA+3
        sta astrA+1,x
        lda #0
        ldy #3
.clr    sta nA,y
        dey
        bpl .clr
        rts

; The dice: an eight-bit shift register in aspr. -> A, never 0.
ARandom lda aspr
        lsr
        bcc .n
        eor #$B8
.n      sta aspr
        rts

; Make the jar, a row a call, in both banks: no cells, the lamps, the glass
; with the lid on, no cursor. After the last row it is ready to be shown,
; and the engine sows it.
        SUBROUTINE
ArenaMake
        lda ay
        cmp #JAR_ROWS
        bcc .row
        jmp AMakeWords
.row    ldx #5
        lda #0
.z      sta jr,x
        dex
        bpl .z
        ldy ay
        iny
        lda #RAM_JAR_A
        jsr JarPut
        ldy ay
        iny
        lda #RAM_JAR_B
        jsr JarPut
        ldy ay                  ; the sky over the lid, the lamps under it
        jsr APaint
        ldy ay
        lda APF2,y
        iny
        jsr AGlass
        ldy ay
        iny
        lda #0
        jsr ACursorAt
        inc ay
        sec
        rts

; Then the first line, the two strains, in two halves: CELL 3243  VS  MITE
; 4233, the traits spread, bite, armour, life. After the second the jar is
; ready to be shown. Reached by a jump, so that DrawStr's own call stays
; within two of ArenaEntry.
        SUBROUTINE
AMakeWords
        TIME_LEFT ATEXT_TICKS
        bcs .go
        rts
.go     lda #ST_ROW
        sta trow
        lda #12
        sta tlen
        lda ay
        cmp #JAR_ROWS
        bne .right
        inc ay
        ldx #23                 ; the line, into aline
.t      lda ALine1,x
        sta aline,x
        dex
        bpl .t
        ldx #0                  ; A, then B
        ldy #0
.str    lda astrA,x             ; CELL or MITE
        and #$80
        lsr
        lsr
        lsr
        lsr
        lsr
        sty jp
        stx jp+1
        tax
        lda AKindW,x
        sta aline,y
        lda AKindW+1,x
        sta aline+1,y
        lda AKindW+2,x
        sta aline+2,y
        lda AKindW+3,x
        sta aline+3,y
        ldx jp+1
        lda astrA,x             ; spread and bite,
        lsr
        lsr
        lsr
        and #7
        ora #"0"
        sta aline+5,y
        lda astrA,x
        and #7
        ora #"0"
        sta aline+6,y
        lda astrA+1,x           ; armour and life
        lsr
        lsr
        lsr
        and #7
        ora #"0"
        sta aline+7,y
        lda astrA+1,x
        and #7
        ora #"0"
        sta aline+8,y
        inx
        inx
        ldy #15
        cpx #4
        bne .str
        lda #0
        beq .draw
.right  lda #0                  ; the second half, and the jar is ready
        sta ay
        lda #RAM_JAR_A
        sta jbank
        lda #12
.draw   sta tcol
        clc
        adc #<aline
        sta tptr
        lda #>aline
        sta tptr+1
        jmp DrawStr             ; (it leaves carry set)
ALine1  .byte "           VS           "
AKindW  .byte "CELLMITE"

; A to the background at index Y, both banks; AGlass to PF2; ACursorAt to ENABL.
ABk     ldx #<(JAR_BK+$400)
        stx jp
        ldx #>(JAR_BK+$400)
        stx jp+1
        jmp JarPoke
AGlass  ldx #<(JAR_PF2+$400)
        stx jp
        ldx #>(JAR_PF2+$400)
        stx jp+1
        jmp JarPoke
ACursorAt
        ldx #<(JAR_ENT+$400)
        stx jp
        ldx #>(JAR_ENT+$400)
        stx jp+1
        jmp JarPoke

; The TIA for the jar's kernel, every frame, as JarSetup does it.
        SUBROUTINE
ArenaSetup
        lda #3                  ; three copies close together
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
        lda #A_CELL_COL
        sta COLUP0
        sta COLUP1
        lda #GLASS_COL
        sta COLUPF
        lda #SKY_COL
        ldx room                ; nothing but black in time lapse
        cpx #ROOM_LAPSE
        bne .sky
        lda #DARK_COL
.sky    sta COLUBK
        lda #POS_P0
        ldx #0
        jsr PosObject
        lda #POS_P0+8
        ldx #1
        jsr PosObject
        lda curx
        clc
        adc #POS_BALL
        ldx #4
        jsr PosObject
        sta WSYNC
        sta HMOVE
        jsr .rts                ; the HM registers are left alone for 24 cycles
        jsr .rts
        sta HMCLR
.rts    rts

; After the end: who won and why, on the first line, and both strains'
; cells on the second (aline, from ACount in arena_jobs.inc), each in two
; halves of twelve.
        SUBROUTINE
AEndWords
        TIME_LEFT ATEXT_TICKS
        bcc .out
        lda adirty
        and #AD_END
        bne .some
        sta adirty              ; (nothing else is drawn after the end)
.out    sec
        rts
.some   lsr
        lsr
        lsr
        lsr
        ldx #0                  ; the first half to draw, X
.k      lsr
        bcs .got
        inx
        bne .k
.got    lda ACellBit,x
        eor #$FF
        and adirty
        sta adirty
        lda #12                 ; tlen; and the half's column
        sta tlen
        txa
        and #1
        beq .l
        lda #12
.l      sta tcol
        cpx #2
        bcs .two
        lda #ST_ROW             ; the first line: AEndW + 24 x the result + the column
        sta trow
        lda aresult
        asl
        asl
        asl
        sta jp
        asl
        adc jp                  ; (carry is clear)
        adc tcol
        adc #<AEndW
        sta tptr
        lda #>AEndW
        adc #0
        sta tptr+1
        jmp DrawStr
.two    lda #KN_ROW             ; the second: aline + the column
        sta trow
        lda tcol
        clc
        adc #<aline
        sta tptr
        lda #>aline
        sta tptr+1
        jmp DrawStr
AEndW   .byte "YOU WIN: THE LAST LEFT  "
        .byte "YOU WIN: MOST CELLS     "
        .byte "CONSOLE WINS: LAST LEFT "
        .byte "CONSOLE WINS: MOST CELLS"
        .byte "A DRAW: NOTHING LEFT    "
        .byte "A DRAW: THE SAME CELLS  "

        ALIGN 32                ; the words must share a page
AWordsAt
ANames  .byte "LAMP  FEED  CUT   SHAKE"      ; at 6 x the tool, a character on
ALapseW .byte "LAPSING "
AGensW  .byte " GENS   "

        IF >AWordsAt != >(AGensW+7)
            ECHO "the arena's words cross a page"
            ERR
        ENDIF
        include "arena_tables.inc"
        IF ArenaEntry != $F000
            ECHO "ArenaEntry must be the slice's first byte: JarCall enters at $F000"
            ERR
        ENDIF
