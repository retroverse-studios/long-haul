; The bridge (ship status) room's variables (ROOM_BRIDGE).
bstep   ds 1                    ; drawing step: 0..19 (row = step>>1, half = step&1); 20: ready
bbuf    ds 12                   ; half-line text buffer (12 characters)
bcur    ds 1                    ; temp column / slot counter
bjobc   ds 1                    ; active job count printed on row 7
