; The care: water, trimming and the lid, a job at a time. Each changes the
; jar on the screen and has the engine begin its generation again, so that
; care happens between two generations, as sims/moss_model.py has it.
; Between jobs this uses the engine's rows as scratch, which is safe for
; water and the lid because the engine starts again after them. Trimming may
; change nothing, and then the engine carries on, so it keeps to eo, jr and
; the kit's scratch, which the engine does not hold from one job to the next.
;
; Water and trimming reach a few columns, so they work on the one or two
; bytes of a row those columns are in, never on all six.

wx      = ec                    ; the drop: where it was aimed
wy      = ec+1
vm      = ea0                   ; nine rows, wy-4 to wy+4: which of the drop's five columns
                                ; have a cell within two columns on that row (bit 7 the left)
p0      = t0                    ; CPlace's answer: the bits in the row's byte pk
p1      = mb                    ; and in the byte after it (scratch, so that a trim that
pk      = jtmp                  ; cuts nothing touches no engine's variables)
acc     = eo+3
whi     = eo+4
wlo     = eo+5
trow_   = pSL                   ; the row
tleft   = pSH                   ; how many are left
tcut    = pDL                   ; trimming: set if anything was cut
tidx    = pDL                   ; water: which of vm, or of the drop's rows
tbase   = pDH                   ; the place in CMasks of the row's last byte
wet2    = em0                   ; water: the second plane of the row being watered
; Trimming may change nothing, and then the engine carries on, so it keeps to
; the kit's scratch and the kernel's, never to an engine's variables.
tacc    = jrow
twhi    = pDH
cut2    = ea0                   ; once something is cut the engine starts again anyway

; One job of the care under way. Carry set: there may be more.
        SUBROUTINE
CareUnit
        ldx cjob
        dex
        beq .water
        dex
        beq .trim
        jmp CLid
.water  jmp CWater
.trim   jmp CTrim

; A: bits, from the left of a byte. X: the column the left one is at, which
; may be a little off either side of the jar. -> pk, the row's byte the first
; lands in ($FF: left of the row), and p0 and p1, the bits in it and the next.
        SUBROUTINE
CPlace  sta p0
        lda #0
        sta p1
        txa
        and #7
        tay
        beq .byte
.s      lsr p0
        ror p1
        dey
        bne .s
.byte   txa                     ; the column / 8, keeping its sign
        cmp #$80
        ror
        cmp #$80
        ror
        cmp #$80
        ror
        sta pk
        rts

; Clear the 3 by 3 square under the cursor, in both planes, a row a job
; (crow counts them). A row is read and written only if it has something to
; cut, and only then does the generation start again.
        SUBROUTINE
CTrim   ldx curx
        dex
        lda #$E0                ; three columns
        jsr CPlace
        lda crow
        bne .row
        sta tcut
.row    lda cury                ; the row: cury - 1 + crow
        clc
        adc crow
        sec
        sbc #1
        sta trow_
        tay
        cpy #CELL_ROWS          ; above the jar ($FF) or in its floor: no cells
        bcs .next
        iny
        lda jbank
        jsr JarGetB             ; the second plane has every cell there is
        jsr CCutRow
        beq .next
        sta tcut
        ldx #5
.keep   lda jr,x
        sta cut2,x
        dex
        bpl .keep
        ldy trow_
        iny
        lda jbank
        jsr JarGet
        jsr CCutRow
        ldy trow_
        iny
        lda jbank
        jsr JarPut
        ldx #5
.back   lda cut2,x
        sta jr,x
        dex
        bpl .back
        ldy trow_
        iny
        lda jbank
        jsr JarPutB
.next   inc crow
        lda crow
        cmp #3
        bcs .end
        sec                     ; more rows to go
        rts
.end    lda #0
        sta crow
        lda tcut
        beq .done
        lda #E_BEGIN            ; something was cut: the generation starts again
        sta estage
.done   jmp CEnd

; Cut the square's columns out of jr. -> A, and Z clear, if anything was there.
CCutRow lda #0
        sta tacc
        ldx pk
        lda p0
        jsr CCut
        inx
        lda p1
        jsr CCut
        lda tacc
        rts

; Take the bits A out of byte X of the row, if the row has a byte X.
        SUBROUTINE
CCut    cpx #6
        bcs .out
        sta twhi
        and jr,x
        beq .out
        sta tacc
        lda twhi
        eor #$FF
        and jr,x
        sta jr,x
.out    rts

; The lid goes on, or comes off. On, it empties the air and its own row.
        SUBROUTINE
CLid    lda elid
        eor #1
        sta elid
        beq .open
        ldx #5
        lda #0
.z      sta jr,x
        dex
        bpl .z
        lda #LID_ROWS-1
        sta crow
.row    ldy crow
        iny
        lda jbank
        jsr JarPut
        dec crow
        bpl .row
        lda #0
        sta crow
        lda #LID_PF2
        bne .glass
.open   lda #LID_OPEN_PF2
.glass  ldy #<(JAR_PF2+$400)
        sty jp
        ldy #>(JAR_PF2+$400)
        sty jp+1
        ldy #LID_AT+1
        jsr JarPoke
        jmp CAgain

; A drop of water: about half the cells of the 5 by 5 square round wx, wy
; come alive, where a cell was already alive within two. Eight jobs: three look
; at the nine rows the drop can feel, before anything changes, and five pour, a row each,
; into the square's own five rows.
        SUBROUTINE
CWater  lda crow
        cmp #3
        bcs .pour
        jmp CLook
.pour   jmp CPour

; Rows 3 x crow to 3 x crow + 2 of the nine.
        SUBROUTINE
CLook   lda crow
        asl
        adc crow                ; (carry is clear)
        sta tidx
        lda #3
        sta tleft
.row    ldx tidx
        lda #0
        sta vm,x
        lda wy                  ; the row: wy - 4 + tidx
        clc
        adc tidx
        sec
        sbc #4
        cmp #CELL_ROWS
        bcs .next               ; off the jar, above (it wraps to $FC) or below
        tay
        iny
        lda jbank
        jsr JarGet
        lda wx                  ; the nine columns from wx - 4: their first byte
        sec
        sbc #4
        tax
        cmp #$80
        ror
        cmp #$80
        ror
        cmp #$80
        ror
        tay
        lda #0
        sta whi
        sta wlo
        cpy #6
        bcs .second
        lda jr,y                ; (assembled as an absolute address: no wrap)
        sta whi
.second iny
        cpy #6
        bcs .shift
        lda jr,y
        sta wlo
.shift  txa
        and #7
        tay
        beq .gather
.s      asl wlo
        rol whi
        dey
        bne .s
.gather lda whi                 ; each of the five columns: it, or any of the four
        sta acc                 ; to its right in the nine
        ldy #4
.g      asl wlo
        rol whi
        lda whi
        ora acc
        sta acc
        dey
        bne .g
        ldx tidx
        lda acc
        and #$F8
        sta vm,x
.next   inc tidx
        dec tleft
        bne .row
        inc crow
        sec
        rts

; Two rows of the square (crow 3), two more (crow 4), then the last (crow 5).
        SUBROUTINE
CPour   ldx crow
        lda PourFrom-3,x
        sta tidx
        lda PourRows-3,x
        sta tleft
.row    lda wy                  ; the row: wy - 2 + tidx
        clc
        adc tidx
        sec
        sbc #2
        sta trow_
        bmi .next               ; above the jar: not part of the square
        cmp #CELL_ROWS
        bcs .noise              ; the floor: no cells, but the noise moves on
        ldx tidx                ; within two rows: vm tidx to tidx + 4
        lda vm,x
        ora vm+1,x
        ora vm+2,x
        ora vm+3,x
        ora vm+4,x
        beq .noise
        ldx wx
        dex
        dex
        jsr CPlace
        ldx trow_               ; the row's mask: none under the lid
        inx
        lda elid
        beq .mask
        cpx #LID_ROWS+1
        bcs .mask
        ldx #0
.mask   lda CMaskAt,x
        sta tbase
        ldy trow_               ; the second plane: the cells that are taken
        iny
        lda jbank
        jsr JarGetB
        ldx #5
.w2     lda jr,x
        sta wet2,x
        dex
        bpl .w2
        ldy trow_
        iny
        lda jbank
        jsr JarGet
        ldx pk
        lda p0
        jsr CWet
        inx
        lda p1
        jsr CWet
        ldy trow_
        iny
        lda jbank
        jsr JarPut
        ldx #5
.w3     lda wet2,x
        sta jr,x
        dex
        bpl .w3
        ldy trow_
        iny
        lda jbank
        jsr JarPutB
.noise  lda cwn
        clc
        adc #7
        sta cwn
.next   inc tidx
        dec tleft
        beq .rows
        jmp .row
.rows   inc crow
        lda crow
        cmp #8
        bcc .more
        lda #0
        sta crow

; The jar has changed: the generation starts again. And the job is done.
CAgain  lda #E_BEGIN
        sta estage
CEnd    lda #JOB_NONE           ; (the tests look at the jar here)
        sta cjob
        clc
        rts
.more   sec
        rts

PourFrom .byte 0, 1, 2, 3, 4
PourRows .byte 1, 1, 1, 1, 1

; Water the cells A of byte X of the row, if the row has a byte X: those the
; noise picks that are inside the jar.
        SUBROUTINE
CWet    cpx #6
        bcs .out
        sta whi
        txa
        clc
        adc cwn
        tay
        lda Noise,y
        and whi
        sta whi
        txa
        clc
        adc tbase
        sec
        sbc #5
        tay
        lda CMasks,y
        and whi
        sta whi
        lda wet2,x              ; only into a cell nothing has
        eor #$FF
        and whi
        sta whi
        ora jr,x
        sta jr,x
        lda whi
        ora wet2,x
        sta wet2,x
.out    rts

        include "care_tables.inc"
