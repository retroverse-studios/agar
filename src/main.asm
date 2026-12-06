; Agar: living patterns in a jar, kept by the player. A 3E
; cartridge built on the lab kit (kit/KIT.md). docs/01-spec.md says what it
; is to be; sims/moss_model.py is the rule book.
;
; The cartridge has two rooms: the shelf, which takes the kit's menu's place,
; so the console starts there and SELECT goes back to it, and the jar.

        processor 6502

SLICES          = 16            ; 32K. Each slice is 2K; the last is the kit's fixed slice
SL_JAR          = 0             ; the jar, room 0
SL_SQUARES      = 1             ; the multiply's tables: the kit needs this slice
SL_DATA         = 2             ; help pages: none yet, but the kit names the slice
SL_ENGINE       = 3             ; a generation of the moss
SL_CARE         = 4             ; water, trimming and the lid
SL_MITES        = 5             ; a generation of moss and mites
SL_CARD         = 6             ; the test card, in that build only
SL_SHELF        = 7             ; the shelf, room 0
SL_ARENA        = 8             ; the arena, room 3
SL_ARENGINE     = 9             ; the arena's engine: half a row at a time, and the chances
SL_ARJOBS       = 10            ; and its other jobs
SL_ARTOOLS      = 11            ; and the tools and the console's play
SL_LAB          = 12            ; the lab, room 3 when no match is asked for
SL_LABWORDS     = 13            ; and its words
SL_MENU         = SL_JAR        ; the kit's name for room 0's slice

        include "kit_defs.inc"
        include "jar_defs.inc"

; The room's variables.
        org ROOMZP
        include "rooms/jar_zp.inc"
JARZP_END
        IF JARZP_END > $F5
            ECHO "the room's variables leave under 11 bytes for the stack"
            ERR
        ENDIF
        IF ECULT_END - ECULT != 48
            ECHO "the cultures' shared variables are not 48 bytes"
            ERR
        ENDIF
; The arena's variables, laid over the jar's from `tool` (arena_zp.inc).
        org tool
        include "rooms/arena_zp.inc"
        IF AENG_END > culture
            ECHO "the arena's variables reach `culture`:", [AENG_END - culture]d, "bytes too many"
            ERR
        ENDIF
; The lab's, laid over the arena's (lab_zp.inc).
        org tool
        include "rooms/lab_zp.inc"
        IF LAB_END > culture
            ECHO "the lab's variables reach `culture`:", [LAB_END - culture]d, "bytes too many"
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

        org SL_MITES * $800
        rorg $F000
        include "rooms/mites.inc"
        ECHO "slice 5, moss and mites:", [$F800 - *]d, "bytes free"

        org SL_CARD * $800
        rorg $F000
    IFCONST TESTCARD
        include "rooms/card.inc"
    ENDIF

        org SL_SHELF * $800
        rorg $F000
    IFNCONST TESTCARD
        include "rooms/shelf.inc"
        ECHO "slice 7, the shelf:", [$F800 - *]d, "bytes free"
    ENDIF

        org SL_ARENA * $800
        rorg $F000
    IFNCONST TESTCARD
        include "rooms/arena.inc"
        ECHO "slice 8, the arena:", [$F800 - *]d, "bytes free"
    ENDIF

        org SL_ARENGINE * $800
        rorg $F000
    IFNCONST TESTCARD
        include "rooms/arena_engine.inc"
        ECHO "slice 9, the arena's engine:", [$F800 - *]d, "bytes free"
    ENDIF

        org SL_ARJOBS * $800
        rorg $F000
    IFNCONST TESTCARD
        include "rooms/arena_jobs.inc"
        ECHO "slice 10, the arena's other jobs:", [$F800 - *]d, "bytes free"
    ENDIF

        org SL_ARTOOLS * $800
        rorg $F000
    IFNCONST TESTCARD
        include "rooms/arena_tools.inc"
        ECHO "slice 11, the arena's tools and the console:", [$F800 - *]d, "bytes free"
    ENDIF

        org SL_LAB * $800
        rorg $F000
    IFNCONST TESTCARD
        include "rooms/lab.inc"
        ECHO "slice 12, the lab:", [$F800 - *]d, "bytes free"
    ENDIF

        org SL_LABWORDS * $800
        rorg $F000
    IFNCONST TESTCARD
        include "rooms/lab_words.inc"
        ECHO "slice 13, the lab's words:", [$F800 - *]d, "bytes free"
    ENDIF

; The empty slice, up to the fixed one.
        org 14 * $800
        rorg $F000
        ds (SLICES - 15) * $800, $FF

        include "kit_fixed.inc"
