; The room of the jump into the blind spot (rings.inc).
rtime   ds 1                    ; frames so far
rph     ds 1                    ; how far the rings have opened, in eighths of a dot
rstep   ds 1                    ; the halves of the line of text drawn
rm      ds 1                    ; rings met so far, going down the picture
rdy     ds 1                    ; rows from the middle
rp0     ds 1                    ; the next row's playfield,
rp1     ds 1
rp2     ds 1
rpc     ds 1                    ; and its colour
ry      ds 6                    ; the rings' half-heights in rows, the largest first; the last is $FF
pre0    ds 6                    ; the sides of the rings outside each
pre1    ds 6
pre2    ds 6
ed0     ds 5                    ; and its top or bottom edge, with those sides
ed1     ds 5
ed2     ds 5
