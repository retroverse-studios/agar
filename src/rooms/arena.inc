; The arena room, room 3: breed and battle on the cartridge (docs/01-spec.md,
; "The arena on the cartridge"). The jar's slice calls this one (ArenaWork,
; jar.inc), so that JarCall comes back there; the engine is arena_engine.inc.
;
; So far: a match between two wild strains, sown, then left to run, to the
; last or for the shelf's length, watching or in time lapse. The lamps, the
; cursor, the tools, the console's play and the rest of the words come next.
;
;       RESET           a new match
;       SELECT          back to the shelf (the kit does that)
;       fire            in time lapse, held: a look at the jar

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
        jmp AWords
.after  lda #CURSOR_COL         ; as the kit left them
        sta COLUPF
        lda #$10
        sta CTRLPF
        lda jbank
        bpl AWords
.make   TIME_LEFT AMAKE_TICKS
        bcc .no
        jsr ArenaMake
        lda jbank
        bmi .make
.no     clc
        rts

; The controls. In time lapse the arena is room 2, with time lapse's kernel,
; once the jar is made and until the end, but not while fire is held.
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
        rts

; The words, a piece a call, then the engine may work: the second line, in
; time lapse or at the end: LAPSING 0123 GENS, or DONE AT.
        SUBROUTINE
AWords  lda adirty
        beq .out
        TIME_LEFT AWORD_TICKS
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
        bit lab
        bvc .w
        lda #<ADoneW
        bne .w
.gensw  lda adirty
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

; A new match: two wild strains, a seed, and the jar to make.
        SUBROUTINE
ArenaStart
        ldx #AENG_END-astage-1  ; every variable of the room's own
        lda #0
.z      sta astage,x
        dex
        bpl .z
        sta curx
        sta cury
        sta light               ; A's lamp at the top,
        sta egen
        sta egenh
        lda #CELL_ROWS-A_LAMP_H ; B's at the bottom
        sta lampb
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
        ldx #0
        jsr AWild
        ldx #2
        jsr AWild
        jsr ARandom
        sta anoise              ; the match's seed
        lda #AS_SEED
        sta astage
        lda lab                 ; a new match
        and #$FF-LAB_DONE
        sta lab
        bpl .watch
        lda #AD_LABEL|AD_GENSW|AD_GENH|AD_GENL
        sta adirty              ; time lapse: the count on the second line
.watch  clc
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

; Make the jar, a row a call, in both banks: no cells, the light, the glass
; with the lid on, no cursor. After the last row it is ready to be shown,
; and the engine sows it.
        SUBROUTINE
ArenaMake
        ldx #5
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
        lda #SKY_COL            ; the sky over the lid, the light under it
        ldy ay
        cpy #LIGHT_MIN
        bcc .bk
        lda #LIT_COL
.bk     iny
        jsr ABk
        ldy ay
        lda APF2,y
        iny
        jsr AGlass
        ldy ay
        iny
        lda #0
        jsr ACursorAt
        inc ay
        lda ay
        cmp #JAR_ROWS
        bcc .out
        lda #0
        sta ay
        lda #RAM_JAR_A
        sta jbank
.out    rts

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

        ALIGN 256               ; the words must share a page
AWordsAt
ALapseW .byte "LAPSING "
ADoneW  .byte "DONE AT "
AGensW  .byte " GENS   "

        include "arena_tables.inc"
        IF ArenaEntry != $F000
            ECHO "ArenaEntry must be the slice's first byte: JarCall enters at $F000"
            ERR
        ENDIF
