; The arena room's variables, laid over the jar room's from `tool` to the byte
; before `culture`: 65 bytes. The first 22 of the jar's, `jbank` to `crow`,
; stay where they are, since the jar's kernel and its routines for rows
; (cart_fixed.inc) use them: the arena draws with the jar's kernel.
;
; Kept from the jar's: jbank, jlast, jr and jp as the kernel and the rows
; want them; curx, cury and curat, the cursor; `light`, A's lamp's top row
; where the player wants it, and lshown, where the picture has it; held and
; lastjoy, as the jar uses them.

astage  ds 1            ; the engine's stage, AS_BEGIN and so on
ay      ds 1            ; the row it has got to; while the picture is made, how far that is
anoise  ds 1            ; the place in the tables this generation starts from
adi     ds 1            ; the row's place in the tables, for the byte being worked out
amidx   ds 1            ; and its place in AMasks
adirty  ds 1            ; words to draw again
; The two strains, two bytes each:
;       kind << 7 | spread << 3 | bite         kind 1 a mite; traits 1 to 5
;       lamps << 6 | armour << 3 | life        lamps: the match has lamps and tools
astrA   ds 2
astrB   ds 2
lampb   ds 1            ; B's lamp's top row
alamp   ds 1            ; A's, as this generation has it: `light` when it began
acharge ds 2            ; the tools' charges, A's and B's
atool   ds 1            ; the tool in hand
aai     ds 2            ; the console's play
alive   ds 1            ; bit 0: A has a cell this generation, bit 1: B has
lagA    ds 1            ; the new row's byte before, a byte behind
lagB    ds 1
pSprA   ds 2            ; A's spread table for this row
pSprB   ds 2            ; and B's
; Four rows of cells, each with an empty byte either side for the spread:
; the next row (n) and this one (h), the strains A and B.
ag0     ds 1
nA      ds 6
ag1     ds 1
nB      ds 6
ag2     ds 1
hA      ds 6
ag3     ds 1
hB      ds 6
ag4     ds 1
AA      ds 6            ; the row above, A, spread
AB      ds 6            ; and B
AENG_END                ; the engine clears from ag0 to here at each generation

; While the jar is made, and after the end, the engine's rows are free: a
; line of words on its way to the screen, then the counts and the result.
aline   = ag0           ; 24 characters, ag0 to hB+1
acntA   = AA            ; A's cells, 4 digits in decimal
acntB   = AA+2          ; B's
aresult = AA+4          ; who won and why: 0 to 5, as AEndW (arena.inc)

; The other four tables' pointers are pairs of the kit's scratch, and the
; engine's sums use the rest of it, and a byte of the kit's text. All are set
; again in every job that uses them, so none needs to last between jobs.
pAtkBA  = mw            ; B attacking A
pAtkAB  = r0            ; A attacking B
pAgeA   = t0            ; t0 and the low byte of pSL
pAgeB   = jrow          ; jrow and jtmp, the kernel's, free with the picture off
aspr    = mb
anearA  = pSH
anearB  = pDL
afallA  = pDH           ; A fallen, then B kept
afallB  = r2
atmp    = tlen          ; the kit's text's, free but while words are drawn
akeepA  = atmp
