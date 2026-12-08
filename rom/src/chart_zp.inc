; The chart room's variables. The kernel, in the RAM banks, reads the first
; block on every line.
ckc0    ds 1                    ; the row's three colours: in A, X and Y
ckc1    ds 1
ckc2    ds 1
ckptr   ds 2                    ; the row's block of stores
ckret   ds 2                    ; where a block returns to: the line's tail
ckrow   ds 1                    ; the row being drawn, 0-15
ckrow8  ds 1                    ; ckrow * 8: its dots in the kernel's table
ckvec   ds 2                    ; the kernel's entry, in the RAM
; for CkCopy and CkPatch in the fixed slice, which this room uses
ckcs    ds 1                    ; the slice to copy from
ckcb    ds 1                    ; the RAM bank to copy to
ckcsrc  ds 2
ckcdst  ds 2
ckcn    ds 1                    ; how many bytes
buf     ds 22                   ; half a line of text; or a row's 16 opcodes and 6 of dots
; the room's own
ckstep  ds 1                    ; 0-17: copying the kernel into its banks; 18: ready
scan    ds 1                    ; 1: a row to scan, 2: a row to write; 0: none
scanrow ds 1                    ; the row, 0-15
scol    ds 1                    ; its quadrant the scan is at, 0-16
scnt    ds 1                    ; GalScan2: the quadrants still to do in this call
nstage  ds 1                    ; a new game's stages; 0 when dealt
ldirty  ds 1                    ; bit 0 line 1, bit 1 line 2, to draw again
lstate  ds 1                    ; a dirty line: 0 to build a half, 1 to draw it
lhalf   ds 1                    ; which half: 0 left, 1 right
lline   ds 1                    ; the line being drawn: its picture row
cblink  ds 1                    ; 2 when the cursor shows this frame, else 0: the kernel's
msg     ds 1                    ; line 1 shows this message, or 0: the quadrant
ckspell ds 1                    ; this spell: 0 before the picture, 1 after
crange1 ds 1                    ; the drive's range + 1 (game.DRIVE_RANGE)
