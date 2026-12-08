; The orbit room's variables, after the shared record (qrec_zp.inc).
ohue    ds 1                    ; the world's colour
odrift  ds 1                    ; the bands' offset, 0-127
odrifts ds 1                    ; 1 if this world's bands drift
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
