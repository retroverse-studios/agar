; Agar's own routines for the fixed slice. The jar's picture is in
; cartridge RAM, which takes the room's place in the window, so the kernel
; and everything that touches the picture live here.

        IF RAM_JAR_B != RAM_JAR_A + 1
            ECHO "JarPoke counts from one jar bank to the other"
            ERR
        ENDIF

; JarCall: from the jar room, run the routine at the start of slice X (a job
; of the engine, or of the care) and come back. Carry comes back too.
        SUBROUTINE
JarCall stx curslice
        stx $3F
        jsr $F000
        lda #SL_JAR
        sta curslice
        sta $3F
        rts

; JarPoke: A to the table at jp (write port), index Y, in both jar banks.
        SUBROUTINE
JarPoke ldx #RAM_JAR_A
        stx $3E
        sta (jp),y
        inx                     ; RAM_JAR_B
        stx $3E
        sta (jp),y
        ldx curslice
        stx $3F
        rts

; ---------------------------------------------------------------- the kernel
; The jar, drawn whole every frame: 128 scanlines, two to a row of cells.
;
;   the cells        the two sprites, three copies each, as one picture 48
;                    clocks wide (the "48 pixel" kernel), from the jar's bank
;   the glass        PF2, with the playfield reflected
;   the sky and      the background's colour, row by row
;   the light
;   the cursor       the ball, in the glass's colour
;
; A row's first line shows the first kind, from one plane, and its second line
; the first kind and the second, from another (jar_defs.inc). Each line has 12 cycles to spare
; beside the sprites. The first spends 7 of them on the cursor and 5 on the
; row's index; the second 14 on the background and the glass, which therefore
; change one scanline into their row (tools/make_tables.py allows for that in
; the glass). The first line ends on WSYNC; the second is counted, 76 cycles
; with the branch.
;
; The numbers are the cycle each instruction ends on. The four writes that
; land while the sprites are being drawn end on 44, 47, 50 and 53.

        MAC SIX                 ; {1}: the plane, JAR_ or JAR2_
        lda {1}COL3,y           ; 25
        sta jtmp                ; 28
        ldx {1}COL4,y           ; 32
        lda {1}COL5,y           ; 36
        tay                     ; 38
        lda jtmp                ; 41
        sta GRP1                ; 44
        stx GRP0                ; 47
        sty GRP1                ; 50
        sta GRP0                ; 53
        ldy jrow                ; 56
        ENDM

; While the picture is being made: 128 black lines.
        SUBROUTINE
JarBlack
        ldy #128
.b      sta WSYNC
        dey
        bne .b
        jmp HiTail

; Entered early in the blank line before the picture (about cycle 46), with
; the room's slice in the window. KIT.md, "A kernel of your own".
        SUBROUTINE
JarKernel
        ldy jbank               ; 49
        bmi JarBlack            ; 51
        sty $3E                 ; 54
        ldy #0                  ; 56
        lda JAR_COL0+1          ; 60    the first row's first two bytes
        sta GRP0                ; 63
        lda JAR_COL1+1          ; 67
        sta GRP1                ; 70
        sta WSYNC               ; the end of the blank line

JarLine1                        ; Y = the row's index, less 1
        lda JAR_COL2+1,y        ; 4
        sta GRP0                ; 7
        lda JAR_ENT+1,y         ; 11
        sta ENABL               ; 14
        iny                     ; 16
        sty jrow                ; 19
        nop                     ; 21
        SIX JAR_                ; 56
        lda JAR2_COL0,y         ; 60    the second line's first two bytes
        sta GRP0                ; 63
        lda JAR2_COL1,y         ; 67
        sta GRP1                ; 70
        sta WSYNC               ; 73

JarLine2                        ; Y = the row's index
        lda JAR2_COL2,y         ; 4
        sta GRP0                ; 7
        ldx JAR_BK,y            ; 11
        stx COLUBK              ; 14    in the blank before the line
        lda JAR_PF2,y           ; 18
        sta PF2                 ; 21
        SIX JAR2_               ; 56
        lda JAR_COL0+1,y        ; 60    the next row's first two bytes
        sta GRP0                ; 63
        lda JAR_COL1+1,y        ; 67
        sta GRP1                ; 70
        cpy jlast               ; 73
JarBr   bne JarLine1            ; 76

        IF (>JarLine1) != (>(JarBr+2))
            ECHO "the jar's loop crosses a page: its branch costs a cycle it does not have"
            ERR
        ENDIF

; Rows 62 and 63, four scanlines, no cells: the floor, and the screen handed
; back as the kit keeps it. The first of them starts one cycle from here.
; Time lapse's kernel (jar.inc) comes here too, at the start of a line.
JarFloor
        lda #$FE                ; 1     the floor, three lines of it
        sta PF2                 ; 4
        lda #0                  ; 6
        sta GRP0                ; 9
        sta ENABL               ; 12
        sta VDELP0              ; 15
        sta VDELP1              ; 18
        sta GRP1                ; 21
        sta GRP0                ; 24
        lda frame               ; 27
        and #1                  ; 29
        tax                     ; 31
        lda #6                  ; 33
        sta NUSIZ0              ; 36
        sta NUSIZ1              ; 39
        sta WSYNC
        lda PlaceP0,x           ; 4     the sprites back to the kit's places for this
        sta HMP0                ; 7     frame, timed as the kit's own frame start is
        lda PlaceP1,x           ; 11
        sta HMP1                ; 14
        lda #DARK_COL           ; 16    black from here, so the HMOVE's comb cannot show
        sta COLUBK              ; 19
        nop                     ; 21
        nop                     ; 23
        nop                     ; 25
        bit frame               ; 28
        nop                     ; 30
        sta RESP0               ; 33
        nop                     ; 35
        sta RESP1               ; 38
        sta WSYNC
        sta HMOVE               ; 3
        lda #CELL_COL
        sta COLUP0
        sta COLUP1
        jsr Return              ; 23: HMCLR lands 25 cycles after the HMOVE
        nop                     ; 25
        sta HMCLR
        sta WSYNC
        lda #0                  ; the 128th line
        sta PF2
        jmp HiTail

; ---------------------------------------------------------------- rows of the picture
; JarPut: A = a jar bank, Y = a row's index. The six bytes at jr go to that
; row, both planes. JarPutB: to its second plane only. Y is 63 at most, so no
; write crosses a page.
        SUBROUTINE
JarPutB sta $3E
        bne .two                ; every caller has just loaded A, a bank: never 0
JarPut  sta $3E
        lda jr
        sta JAR_COL0+$400,y
        lda jr+1
        sta JAR_COL1+$400,y
        lda jr+2
        sta JAR_COL2+$400,y
        lda jr+3
        sta JAR_COL3+$400,y
        lda jr+4
        sta JAR_COL4+$400,y
        lda jr+5
        sta JAR_COL5+$400,y
.two    lda jr
        sta JAR2_COL0+$400,y
        lda jr+1
        sta JAR2_COL1+$400,y
        lda jr+2
        sta JAR2_COL2+$400,y
        lda jr+3
        sta JAR2_COL3+$400,y
        lda jr+4
        sta JAR2_COL4+$400,y
        lda jr+5
        sta JAR2_COL5+$400,y
        jmp JarBack

; JarGetB: A = a jar bank, Y = a row's index. The second plane's six bytes to jr.
        SUBROUTINE
JarGetB sta $3E
        lda JAR2_COL0,y
        sta jr
        lda JAR2_COL1,y
        sta jr+1
        lda JAR2_COL2,y
        sta jr+2
        lda JAR2_COL3,y
        sta jr+3
        lda JAR2_COL4,y
        sta jr+4
        lda JAR2_COL5,y
        sta jr+5
        jmp JarBack

; JarGet: A = a jar bank, Y = a row's index. The row's six bytes to jr.
        SUBROUTINE
JarGet  sta $3E
        lda JAR_COL0,y
        sta jr
        lda JAR_COL1,y
        sta jr+1
        lda JAR_COL2,y
        sta jr+2
        lda JAR_COL3,y
        sta jr+3
        lda JAR_COL4,y
        sta jr+4
        lda JAR_COL5,y
        sta jr+5
JarBack lda curslice            ; the room's slice back in the window
        sta $3F
        rts
