; The orbit room's variables, after the shared record (qrec_zp.inc).
; Keep jb_pd before port_zp.inc's pitem: JbTake writes jb_pd while in the port
; (main.asm enforces jb_pd + 2 <= pitem).
ohue    ds 1                    ; the world's colour
odrift  ds 1                    ; the bands' offset, 0-127
ochoice ds 1                    ; 0 DOCK, 1 LEAVE
ocan    ds 1                    ; 1 if the ship can dock here
odock   ds 1                    ; 1 while docking: the board and the job lines made (jobs.inc)
; The jobs board's work, done here while docking: the orbit's stack is deep
; enough for it, the port's is not. JbTake, in the port, uses jb_pd only.
jb_st   ds 1                    ; the board's step
jb_h    ds 2                    ; the board's mix; then the text's column and JbStr's X
jb_n    ds 2                    ; how many in reach, then which; then the found wid
jb_i    ds 2                    ; the scan's place in the list; then the line's step
jb_pk   ds 2                    ; the world found: its place in the list
jb_pd   ds 2                    ; the board's period, the day / JOB_DAYS
jb_wid  ds 2                    ; the world docked at
jb_d    ds 1                    ; the found world's distance
; Orbit animation variables (M3: drift, pulsing light, moon), after jb_* so
; JbTake's jb_pd never overlaps port_zp.inc.
omotion ds 1                    ; 0 still, 1 drift, 2 pulsing light, 3 moon
ophase  ds 1                    ; animation phase for pulsing light / moon
oobjy   ds 1                    ; P0 sprite top scanline (ORB_HIDE = $80 when hidden)
oobjx   ds 1                    ; P0 sprite horizontal position (colour clocks)
oobjcol ds 1                    ; P0 sprite colour (COLUP0)
oobjoff ds 1                    ; P0 sprite offset in OrbSpr (0 moon, 6 pulse light)
