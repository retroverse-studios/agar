; The table of rooms. Room 0, the kit's menu, is the jar.
RoomSlice   .byte SL_JAR
RoomInitLo  .byte <(JarInit-1)
RoomInitHi  .byte >(JarInit-1)
RoomWorkLo  .byte <(JarWork-1)
RoomWorkHi  .byte >(JarWork-1)
RoomKernLo  .byte <(JarKernel-1)
RoomKernHi  .byte >(JarKernel-1)
