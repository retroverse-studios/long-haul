; The bridge (ship status) room's variables (ROOM_BRIDGE).
bstep   ds 1                    ; drawing step: 0..39 (row = step>>2, half = (step>>1)&1, odd=draw)
bbuf    ds 12                   ; half-line text buffer (12 characters)
bcur    ds 1                    ; temp column / slot counter
bjobc   ds 1                    ; active job count printed on row 7
bsel    ds 1                    ; row 9 choice: 0 = BACK, 1 = SAVE
bsk     ds 1                    ; SaveKey save state: 0 idle, 1..8 pack, 9..40 write blocks 0..31
bsum    ds 1                    ; running checksum during SaveKey pack
bmsg    ds 1                    ; row 9 status: 0 menu, 1 saving, 2 saved, 3 no savekey
