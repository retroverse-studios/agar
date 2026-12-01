; The table of rooms. Room 0, the kit's menu, is the shelf; room 1 the jar.
; Room 3 is the arena, which draws with the jar's kernel; its start and work
; are in the jar's slice, which calls the arena's own (jar.inc).
; Room 2 is the jar again with time lapse's kernel: the jar moves itself
; between 1 and 2 (JarInput), never through `nextroom`, so it does not start
; again. The test card has only the jar.
    IFCONST TESTCARD
RoomSlice   .byte SL_JAR
RoomInitLo  .byte <(JarInit-1)
RoomInitHi  .byte >(JarInit-1)
RoomWorkLo  .byte <(JarWork-1)
RoomWorkHi  .byte >(JarWork-1)
RoomKernLo  .byte <(JarKernel-1)
RoomKernHi  .byte >(JarKernel-1)
    ELSE
RoomSlice   .byte SL_SHELF, SL_JAR, SL_JAR, SL_JAR
RoomInitLo  .byte <(ShelfInit-1), <(JarInit-1), <(JarInit-1), <(ArenaInit-1)
RoomInitHi  .byte >(ShelfInit-1), >(JarInit-1), >(JarInit-1), >(ArenaInit-1)
RoomWorkLo  .byte <(ShelfWork-1), <(JarWork-1), <(JarWork-1), <(ArenaWork-1)
RoomWorkHi  .byte >(ShelfWork-1), >(JarWork-1), >(JarWork-1), >(ArenaWork-1)
RoomKernLo  .byte <(JarKernel-1), <(JarKernel-1), <(JarLapse-1), <(JarKernel-1)
RoomKernHi  .byte >(JarKernel-1), >(JarKernel-1), >(JarLapse-1), >(JarKernel-1)
    ENDIF
