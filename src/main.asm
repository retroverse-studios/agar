; Agar: living patterns in a jar, kept by the player. A 3E
; cartridge built on the lab kit (kit/KIT.md). docs/01-spec.md says what it
; is to be; sims/moss_model.py is the rule book.
;
; The cartridge has one room, the jar. It takes the kit's menu's place, so
; the console starts in the jar and SELECT has nowhere to go.

        processor 6502

SLICES          = 16            ; 32K. Each slice is 2K; the last is the kit's fixed slice
SL_JAR          = 0             ; the jar, room 0
SL_SQUARES      = 1             ; the multiply's tables: the kit needs this slice
SL_DATA         = 2             ; help pages: none yet, but the kit names the slice
SL_ENGINE       = 3             ; a generation of the moss
SL_CARE         = 4             ; water, trimming and the lid
SL_MENU         = SL_JAR        ; the kit's name for room 0's slice

        include "kit_defs.inc"
        include "jar_defs.inc"

; The room's variables.
        org ROOMZP
        include "rooms/jar_zp.inc"
JARZP_END
        IF JARZP_END > $F4
            ECHO "the room's variables leave under 12 bytes for the stack"
            ERR
        ENDIF
ZPEND   = JARZP_END             ; for the tests' stack check

        seg code

        org SL_JAR * $800
        rorg $F000
        include "rooms/jar.inc"
        ECHO "slice 0, the jar:", [$F800 - *]d, "bytes free"

        org SL_SQUARES * $800
        rorg $F000
        include "squares.inc"   ; 2K exactly

        org SL_DATA * $800
        rorg $F000
        include "help.inc"

        org SL_ENGINE * $800
        rorg $F000
        include "rooms/engine.inc"
        ECHO "slice 3, the engine:", [$F800 - *]d, "bytes free"

        org SL_CARE * $800
        rorg $F000
        include "rooms/care.inc"
        ECHO "slice 4, care:", [$F800 - *]d, "bytes free"

; The empty slices, up to the fixed one.
        org 5 * $800
        rorg $F000
        ds (SLICES - 6) * $800, $FF

        include "kit_fixed.inc"
