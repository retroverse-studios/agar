; The jar room: the controls, the light, the cursor and the words. The moss
; is the engine's (engine.inc), and water, trimming and the lid are the
; care's (care.inc).
;
;       stick           moves the cursor
;       fire            uses the tool in hand
;       down past the floor     into the strip of tools: left and right choose
;                       one, up goes back into the jar
;       RESET           a new jar of the same culture
;       SELECT          back to the shelf (the kit does that)
;
; The shelf's settings: time lapse turns the picture off and gives the
; engine the picture's time too (JarLapse), with no waiting between
; generations, and no tools; fire held looks at the jar. A length stops the
; jar after so many generations. The second line counts them in both.
;
; A new jar begins with the pour, a scene of a few seconds: a stream from
; the mouth, the agar rising, and the culture sown as it sets.
;
; The tools: H2O water, CUT trim, SUN the light (it follows the cursor while
; fire is held), HOT one step warmer and round, LID on and off.
;
; The test card ROM (make build/agar-card.bin) fills the jar with noise
; that never grows, for checking the picture.

        include "jar_tables.inc"

        SUBROUTINE
JarInit
        ldx #eo+5-jbank         ; every variable of the room's
        lda #0
.z      sta jbank,x
        dex
        bpl .z
        lda #NOT_READY
        sta jbank
        lda #CELL_ROWS
        sta jlast
        lda #START_X
        sta curx
        lda #START_Y
        sta cury
        lda #START_LIGHT
        sta light
        sta lshown
        sta elight
        lda #WARM_START
        sta warm
        lda #WATER_MAX
        sta drops
        lda #MOOD_CONTENT
        sta emood
        lda #D_MOOD|D_SPORES|D_DROPS|D_WARM
        sta edirty
        lda #0                  ; no generations yet
        sta egen
        sta egenh
        sta pour
    IFNCONST TESTCARD
        lda #P_FALL
        sta pour
    ELSE
        sta lab                 ; no shelf, so no settings
    ENDIF
        lda lab                 ; a new run
        and #$FF-LAB_DONE
        sta lab
        bpl .watch
        lda edirty              ; time lapse: the count on the second line
        ora #D_LABEL|D_GENSW|D_GENH|D_GENL
        sta edirty
.watch
        lda culture             ; chosen on the shelf
        beq .life
        lda #M_SEED             ; moss and mites: the engine sows the jar
        sta estage
.life   lda #$FF
        sta curat
        rts

; Called twice a frame with the picture off: A = 0 before the picture. The
; care goes first, then the light and the cursor, then the words, and the
; engine has what is left.
        SUBROUTINE
JarWork
    IFNCONST TESTCARD
        ldx culture             ; the arena, in time lapse
        cpx #ARENA_BOTTLE
        bne .jar
        jmp ArenaWork
.jar
    ENDIF
        tax
        bne .after
        lda jbank
        bmi .make
        inc ewait
        bne .input
        dec ewait               ; no further than 255
.input  jsr JarInput
        jsr JarPour
        jsr JarRefill
        jsr JarSetup            ; the TIA as the kernel needs it
        jmp .care
.after  lda #CURSOR_COL         ; as the kit left them
        sta COLUPF
        lda #$10
        sta CTRLPF
        lda jbank
        bmi .make
.care   lda cjob
        beq .jobs
        TIME_LEFT CARE_TICKS
        bcc .jobs
        ldx #SL_CARE
        jsr JarCall
        jmp .care
.jobs   TIME_LEFT UNIT_TICKS
        bcc .words
        jsr JarJob
        bcs .jobs               ; carry set: there may be more
.words  TIME_LEFT WORD_TICKS
        bcc .engine
        jsr JarWords
.engine lda cjob                ; the engine waits for the care to finish,
        ora pour                ; and for the pour
        bne .out
        bit lab                 ; and stops at the end
        bvs .out
        TIME_LEFT ENGINE_TICKS
        bcc .out
        ldx culture
        lda CultureSlice,x
        tax
        jsr JarCall
        php
        jsr JarCount
        plp
        bcs .engine
.out    rts
.make   TIME_LEFT WORD_TICKS
        bcc .out
        jsr JarMake
        lda jbank
        bmi .make
        rts

; The TIA for the jar, and the sprites and the cursor into place: the sprites
; make one picture 48 clocks wide, and the playfield, reflected, is the
; glass. Done every frame, since the kit moves the sprites for its text.
        SUBROUTINE
JarSetup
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
        lda #MOSS_COL
        ldx pour
        beq .ink
        lda #AGAR_COL
.ink    sta COLUP0
        sta COLUP1
        lda #GLASS_COL
        sta COLUPF
        lda #SKY_COL
    IFNCONST TESTCARD
        ldx room                ; nothing but black in time lapse
        cpx #ROOM_LAPSE
        bne .sky
        lda #DARK_COL
.sky
    ENDIF
        sta COLUBK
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
        jsr JarRts              ; the HM registers are left alone for 24 cycles
        jsr JarRts
        sta HMCLR
JarRts  rts

; The controls, as sims/moss_model.py's frame() has them.
        SUBROUTINE
JarInput
        lda btnNew
        and #1                  ; RESET: start the room again
        beq .stick
        lda #ROOM_JAR
        sta nextroom
.stick
    IFNCONST TESTCARD
        ldx #ROOM_JAR           ; the kernel: time lapse's while it runs, but not
        lda lab                 ; while fire is held for a look
        and #LAB_LAPSE|LAB_DONE
        cmp #LAB_LAPSE
        bne .room
        lda pour
        bne .room
        bit btn
        bmi .room
        ldx #ROOM_LAPSE
.room   stx room
    ENDIF
        lda lab                 ; nothing more during the pour, in time lapse,
        and #LAB_LAPSE|LAB_DONE ; or after the end
        ora pour
        beq .joy
        rts
.joy    lda joy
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
.move   jsr JarMove
.fire   bit btn
        bmi .down
        lda #0
        sta fheld
        rts
.down   ldy #0                  ; Y = 1 on the frames a held fire drops water again
        inc fheld
        lda fheld
        cmp #DROP_EVERY
        bcc .when
        sty fheld
        iny
.when   lda btnNew              ; and on the frame it is pressed
        bpl .use
        ldy #1
.use    ldx culture         ; no care while a new jar is being sown
        beq .tool
        ldx estage
        cpx #M_SEED
        beq .done
.tool   ldx tool
        bmi .done               ; in the strip, fire does nothing yet
        bne .trim
        cpy #0                  ; water
        beq .done
        lda drops
        beq .done
        lda cjob
        bne .done
        dec drops
        lda curx
        sta wx
        lda cury
        sta wy
        lda #JOB_WATER
        sta cjob
        lda edirty
        ora #D_DROPS
        sta edirty
.done   rts
.trim   dex
        bne .light
        lda cjob
        bne .done
        lda #JOB_TRIM
        sta cjob
        rts
.light  dex
        bne .warm
        lda cury                ; the light, centred on the cursor
        sec
        sbc #LIGHT_H/2
        bcc .low
        cmp #LIGHT_MIN
        bcs .hi
.low    lda #LIGHT_MIN
.hi     cmp #LIGHT_MAX+1
        bcc .set
        lda #LIGHT_MAX
.set    sta light
        rts
.warm   dex
        bne .lid
        lda btnNew
        bpl .done
        inc warm
        lda warm
        cmp #WARMS
        bcc .shown
        lda #0
        sta warm
.shown  lda edirty
        ora #D_WARM
        sta edirty
        rts
.lid    lda btnNew
        bpl .done
        lda cjob
        bne .done
        lda #JOB_LID
        sta cjob
        rts

; A push of the stick: the cursor in the jar, or along the strip.
        SUBROUTINE
JarMove bit tool
        bpl .jar
        bit joy                 ; N = right, V = left
        bpl .nr
        inc tool
        lda tool
        cmp #IN_STRIP+TOOLS
        bcc .out
        lda #IN_STRIP
        sta tool
        rts
.nr     bvc .up
        dec tool
        bmi .out                ; still in the strip: $7F is past its left end
        lda #IN_STRIP+TOOLS-1
        sta tool
        rts
.up     lda joy
        and #$10
        beq .out
        lda tool
        and #$FF-IN_STRIP
        sta tool
.out    rts
.jar    bit joy
        bpl .jr
        lda curx
        cmp #JAR_W-1
        bcs .jr
        inc curx
.jr     bit joy
        bvc .jl
        lda curx
        beq .jl
        dec curx
.jl     lda joy
        and #$10                ; up
        beq .ju
        lda cury
        beq .ju
        dec cury
.ju     lda joy
        and #$20                ; down
        beq .out
        lda cury
        cmp #CELL_ROWS-1
        bcs .strip
        inc cury
        rts
.strip  lda tool
        ora #IN_STRIP
        sta tool
        rts

; The watering can gains a drop every WATER_REFILL frames until it is full.
        SUBROUTINE
JarRefill
        lda drops
        cmp #WATER_MAX
        bcs .out
        inc refill
        lda refill
        cmp #WATER_REFILL
        bcc .out
        lda #0
        sta refill
        inc drops
        lda edirty
        ora #D_DROPS
        sta edirty
.out    rts

; One small job, if there is one: carry set if one was done.
        SUBROUTINE
JarJob
        lda lshown              ; the light slides a row at a time to where it is wanted
        cmp light
        beq .cursor
        bcc .down
        dec lshown              ; up: the row above comes into the light
        ldy lshown
        lda #LIT_COL
        jsr JarBk
        lda lshown
        clc
        adc #LIGHT_H
        tay
        lda #DARK_COL
        jsr JarBk
        sec
        rts
.down   ldy lshown              ; the top row goes dark, the row below the band lights
        lda #DARK_COL
        jsr JarBk
        lda lshown
        clc
        adc #LIGHT_H
        tay
        lda #LIT_COL
        jsr JarBk
        inc lshown
        sec
        rts
.cursor ldx #$FF                ; X: where the cursor should show, eight frames in
        lda pour                ; sixteen, and not while it is in the strip or
        bne .want               ; during the pour
        bit tool
        bmi .want
        lda frame
        and #8
        bne .want
        ldx cury
        inx
.want   cpx curat
        beq .none
        stx t0
        ldy curat
        bmi .on
        lda #0
        jsr JarCursorAt
.on     ldy t0
        sty curat
        bmi .done
        lda #2
        jsr JarCursorAt
.done   sec
        rts
.none   clc
        rts

; A to the background of jar row Y; JarGlass: to its PF2; JarCursorAt: to
; the ENABL byte at index Y.
        SUBROUTINE
JarBk   iny
        ldx #<(JAR_BK+$400)
        stx jp
        ldx #>(JAR_BK+$400)
        stx jp+1
        jmp JarPoke
JarGlass
        iny
        ldx #<(JAR_PF2+$400)
        stx jp
        ldx #>(JAR_PF2+$400)
        stx jp+1
        jmp JarPoke
JarCursorAt
        ldx #<(JAR_ENT+$400)
        stx jp
        ldx #>(JAR_ENT+$400)
        stx jp+1
        jmp JarPoke

; Make the jar, a piece a call: its rows, in both banks, then the words that
; never change and the strip. After the last it is ready to be shown.
        SUBROUTINE
JarMake
        lda ey
        cmp #JAR_ROWS
        bcc .row
        sbc #JAR_ROWS
        cmp #STATICS
        bcs .cell
        ldx culture             ; a fixed word: the culture's
        beq .w
        adc #STATICS            ; (carry is clear)
.w      tax
        lda JarStaticCol,x
        sta tcol
        lda JarStaticLen,x
        sta tlen
        lda #ST_ROW
        sta trow
        lda JarStaticLo,x
        jsr JarDraw
        jmp .next
.cell   sbc #STATICS
        tax
        jsr JarCell
.next   inc ey
        lda ey
        cmp #JAR_ROWS+STATICS+TOOLS
        bcc .out
        lda #0
        sta ey
        lda #RAM_JAR_A
        sta jbank
.out    rts

.row    ldx #5
        lda #0
.z      sta jr,x
        dex
        bpl .z
    IFCONST TESTCARD
        ldx #SL_CARD            ; the test card's own slice writes the row
        jsr JarCall
        jmp .glass
    ENDIF
.cells  ldy ey
        iny
        lda #RAM_JAR_A
        jsr JarPut
        ldy ey
        iny
        lda #RAM_JAR_B
        jsr JarPut
.glass  lda #SKY_COL
        ldy ey
        cpy #LIGHT_MIN
        bcc .bk
        lda #DARK_COL
        cpy light
        bcc .bk
        tya
        sec
        sbc light
        cmp #LIGHT_H
        lda #DARK_COL
        bcs .bk
        lda #LIT_COL
.bk     jsr JarBk
        ldy ey
        lda JarPF2,y
        jsr JarGlass
        ldy ey
        iny
        lda #0
        jsr JarCursorAt
        inc ey
        rts

; The pour, a step a frame, counting rows in ey: a stream falls from the
; mouth, the agar rises from the floor, the stream stops, and the agar sets
; from the top down, leaving the culture sown. The moss jar's spore is sown
; here; moss and mites' engine sows its jar after.
        SUBROUTINE
JarPour lda pour
        beq .out
        cmp #P_FILL
        beq .fill
        bcs .late
        ldx #2                  ; P_FALL: two rows of the stream a frame
.fall   lda #0
        jsr .fill6
        lda #$01                ; cells 23 and 24, in the middle of the mouth
        sta jr+2
        lda #$80
        sta jr+3
        jsr .row
        inc ey
        dex
        bne .fall
        lda ey
        cmp #CELL_ROWS
        bcc .out
        lda #CELL_ROWS-1
        sta ey
        inc pour
.out    rts
.fill   lda #$FF                ; P_FILL: a row of agar a frame, from the floor
        jsr .full
        dec ey
        lda ey
        cmp #FILL_TOP
        bcs .out
        lda #0
        sta ey
        inc pour
        rts
.late   cmp #P_STOP
        bne .sow
        ldx #2                  ; P_STOP: the stream goes, two rows a frame
.stop   lda #0
        jsr .full
        inc ey
        dex
        bne .stop
        lda ey
        cmp #FILL_TOP
        bcc .out
        lda #FILL_TOP
        sta ey
        inc pour
        rts
.sow    lda #0                  ; P_SOW: a row empty, or the spore's
        jsr .fill6
        lda culture
        bne .put
        lda ey
        sec
        sbc #SPORE_Y
        cmp #6
        bcs .put
        asl
        sta t0
        asl
        clc
        adc t0                  ; 6 x the spore's row
        adc #5
        tay
        ldx #5
.c      lda JarSpore,y
        sta jr,x
        dey
        dex
        bpl .c
.put    jsr .row
        inc ey
        lda ey
        cmp #CELL_ROWS
        bcc .out
        lda #0                  ; done: the jar is the rule book's new jar
        sta pour
        sta ey
        sta ewait
        rts
.full   jsr .fill6
.row    ldy ey                  ; jr to row ey, both banks (X is kept)
        iny
        lda #RAM_JAR_A
        jsr JarPut
        ldy ey
        iny
        lda #RAM_JAR_B
        jmp JarPut
.fill6  ldy #5
.f      sta jr,y
        dey
        bpl .f
        rts

; After a job of the engine: a generation shown is counted. Each one shown
; swaps the banks, so the bank on the screen, 1 or 2, and the count, even or
; odd, disagree until the count catches up. At the run's length, the end.
        SUBROUTINE
JarCount
        lda jbank
        eor egen
        lsr
        bcs .out
        sed
        lda egen
        adc #1                  ; (carry is clear)
        sta egen
        lda egenh
        adc #0
        sta egenh
        cld
        bit lab
        bpl .end                ; watching, the count is not on the screen
        lda edirty
        ora #D_GENH|D_GENL
        sta edirty
.end    lda lab
        and #LAB_LENGTH
        beq .out                ; forever
        tax
        lda egen
        cmp EndLo-1,x
        bne .out
        lda egenh
        cmp EndHi-1,x
        bne .out
        lda lab
        ora #LAB_DONE
        sta lab
        lda edirty
        ora #D_LABEL|D_GENSW|D_GENH|D_GENL
        sta edirty
.out    rts
EndLo   .byte $50, $00, $00     ; the lengths in decimal: 250, 500, 1000
EndHi   .byte $02, $05, $10

    IFNCONST TESTCARD
; Time lapse's kernel, room 2's: no jar on the screen, and the engine's jobs
; in its place. Entered early in the blank line before the picture, as
; JarKernel is, with this slice in the window and the stack empty. The jar's
; 124 lines are timed in two spells, since the timer holds 127 ticks at most,
; and the floor's four are JarKernel's own. Each spell's timer runs out in
; the middle of its last line, 20 cycles or more from either end.
        SUBROUTINE
JarLapse
        lda #0
        sta GRP0
        sta GRP1
        sta GRP0
        sta ENABL
        sta PF2
        sta WSYNC               ; the end of the blank line
        jsr Return              ; 12
        jsr Return              ; 24
        lda #LAPSE_TIM1         ; 26
        jsr .work               ; the timer set on cycle 36: it runs out in line 108
        sta WSYNC
        lda #LAPSE_TIM2         ; 2
        jsr .work               ; set on cycle 12: it runs out in line 124
        sta WSYNC
        jmp JarFloor
.work   sta TIM64T
        lda culture             ; the arena's engine, as AEngine but written
        cmp #ARENA_BOTTLE       ; out again: a call to it would take the stack
        bne .e                  ; down onto `culture`
.arena  TIME_LEFT AENGINE_TICKS
        bcc .wait
        ldx astage
        lda AStageSlice,x
        tax
        jsr JarCall
        bcs .arena
        bcc .wait
.e      bit lab
        bvs .wait               ; the end has come
        TIME_LEFT ENGINE_TICKS
        bcc .wait
        ldx culture
        lda CultureSlice,x
        tax
        jsr JarCall
        jsr JarCount
        jmp .e
.wait   WAIT_TIMER
        rts
    ENDIF

; The words, a piece a call: the strip when the tool in hand or the cursor's
; place has changed, otherwise whichever of the mood, the spores, the drops
; and the warmth has.
        SUBROUTINE
JarWords
        lda tool
        cmp tshown
        beq .status
        eor tshown
        and #7
        beq .new
        lda tshown              ; the cell left behind, drawn plain
        and #7
        tax
        lda tool
        and #7
        ora #$40                ; and next time round, the new one
        sta tshown
        jmp JarCell
.new    lda tool
        sta tshown
        and #7
        tax
        jmp JarCell
.status lda #ST_ROW
        sta trow
        lda edirty
        bne .some
        rts
.some   lsr
        bcc .spores
        lda edirty
        and #$FF-D_MOOD
        sta edirty
        lda culture             ; moss and mites: the moss, per cent
        beq .mood
        lda espores
        ldx #4
        bne .bcd
.mood   lda #0
        sta tcol
        lda #8
        sta tlen
        ldx emood
        lda JarMoodLo,x
        jmp JarDraw
.spores lsr
        bcc .drops
        lda edirty
        and #$FF-D_SPORES
        sta edirty
        ldx culture             ; the spores, or the mites per cent
        lda JarSporeCol,x
        tax
        lda espores
        ldy culture
        beq .bcd
        lda eflags
.bcd    pha
        lsr
        lsr
        lsr
        lsr
        ora #"0"
        sta jp
        pla
        and #$0F
        ora #"0"
        bne .two
.drops  lsr
        bcc .more
        lda edirty
        and #$FF-D_DROPS
        sta edirty
        ldx culture
        lda JarDropCol,x
        tax
        lda drops
        ora #"0"
        bne .one
.more   lsr
        bcs .warm
        ldy #KN_ROW             ; the second line, in time lapse or at the end
        sty trow
        lsr
        bcc .genl
        lda edirty
        and #$FF-D_GENH
        sta edirty
        lda egenh
        ldx #8
        bne .bcd
.genl   lsr
        bcc .label
        lda edirty
        and #$FF-D_GENL
        sta edirty
        lda egen
        ldx #10
        bne .bcd
.label  lsr
        bcc .gensw
        lda edirty
        and #$FF-D_LABEL
        sta edirty
        lda #0
        sta tcol
        lda #8
        sta tlen
        lda #<JarLapseW
        bit lab
        bvc .lw
        lda #<JarDoneW
.lw     jmp JarDraw
.gensw  lda edirty
        and #$FF-D_GENSW
        sta edirty
        lda #12
        sta tcol
        lda #8
        sta tlen
        lda #<JarGensW
        jmp JarDraw
.warm   lda edirty
        and #$FF-D_WARM
        sta edirty
        ldx culture
        lda JarWarmCol,x
        tax
        lda warm
        clc
        adc #"1"
.one    sta jp                  ; a digit and a space
        lda #" "
.two    sta jp+1
        stx tcol
        lda #2
        sta tlen
        lda #<jp
        sta tptr
        lda #>jp
        sta tptr+1
        jmp DrawStr
.out    rts

; Cell X of the strip: its name, marked if it is the tool in hand.
        SUBROUTINE
JarCell lda #KN_ROW
        sta trow
        txa
        asl
        asl
        sta tcol                ; cells are four characters
        lda tool
        and #7
        sta t0
        cpx t0
        bne .plain
        lda #<(JarMarked-JarWordsAt)
        bit tool
        bpl .at
        lda #<(JarChosen-JarWordsAt)
        bne .at
.plain  lda #<(JarPlain-JarWordsAt)
.at     clc
        adc tcol
        adc #<JarWordsAt
        ldx #4
        stx tlen
; and into JarDraw

; Draw tlen characters from the words, at the low byte A.
JarDraw sta tptr
        lda #>JarWordsAt
        sta tptr+1
        jmp DrawStr

        ALIGN 256               ; the words must share a page
JarWordsAt
JarDead     .byte "DEAD    "
JarAsleep   .byte "ASLEEP  "
JarContent  .byte "CONTENT "
JarBoiling  .byte "BOILING "
JarWater    .byte "H2O "
JarHot      .byte "HOT "
JarS        .byte "S "
JarPlain    .byte " H2O", " CUT", " SUN", " HOT", " LID"
JarMarked   .byte "*H2O", "*CUT", "*SUN", "*HOT", "*LID"
JarChosen   .byte ">H2O", ">CUT", ">SUN", ">HOT", ">LID"

JarMossW    .byte "MOSS"
JarMiteW    .byte "% MITE"
JarPctW     .byte "%  W"
JarHW       .byte " H"
JarLapseW   .byte "LAPSING "
JarDoneW    .byte "DONE AT "
JarGensW    .byte " GENS   "

JarMoodLo   .byte <JarDead, <JarAsleep, <JarContent, <JarBoiling
; The fixed words, the moss jar's then moss and mites'. Moss and mites' line:
; MOSS12% MITE14%  W4  H3
STATICS     = 4
JarStaticCol .byte 8, 14, 20, 0,  0, 6, 14, 20
JarStaticLen .byte 4, 4, 2, 8,  4, 6, 4, 2
JarStaticLo  .byte <JarWater, <JarHot, <JarS, <JarContent,  <JarMossW, <JarMiteW, <JarPctW, <JarHW
JarSporeCol  .byte 22, 12
JarDropCol   .byte 12, 18
JarWarmCol   .byte 18, 22
CultureSlice .byte SL_ENGINE, SL_MITES

;---------------------------------------------------------------- the arena
; Room 3's start and work: the lab's (lab.inc) or a match's. Their own slices
; do them (arena.inc, and the engine in arena_engine.inc and arena_jobs.inc),
; called from here so that JarCall comes back here. In time lapse the arena is in room 2, as the jar is, and
; room 2's work comes here (JarWork); time lapse's kernel runs the engine.
; At the slice's end, after the words' page, where there is room.
    IFNCONST TESTCARD
        SUBROUTINE
ArenaInit
        lda aroom               ; from the shelf, the lab; else a match again
        bne .start
        lda #SL_LAB
        sta aroom
.start  lda #A_INIT
ArenaWork
        ldx aroom               ; the lab's slice, or the arena's
        jsr JarCall             ; carry back: the engine may work
        bcc AEnd
AEngine TIME_LEFT AENGINE_TICKS ; the engine's jobs, while there is time
        bcc AEnd
        ldx astage              ; each stage's slice
        lda AStageSlice,x
        tax
        jsr JarCall
        bcs AEngine
AEnd    rts
AStageSlice .byte SL_ARJOBS, SL_ARJOBS, SL_ARENGINE, SL_ARJOBS, SL_ARJOBS, SL_ARJOBS, SL_ARJOBS, SL_ARJOBS
            .byte SL_ARTOOLS, SL_ARTOOLS, SL_ARTOOLS, SL_ARTOOLS, SL_ARTOOLS, SL_ARTOOLS, SL_ARTOOLS, SL_ARTOOLS
            .byte SL_LABWORDS   ; LS_OPEN, the lab's words
    ENDIF
