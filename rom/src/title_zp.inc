; The title & options room's variables (ROOM_TITLE).
tmode   ds 1                    ; 0: title screen; 1: options & seed screen
tsel    ds 1                    ; selected menu item
tdig    ds 1                    ; selected hex digit in SEED HEX (0..3, left to right)
tstep   ds 1                    ; drawing step: 0..15 (row = step>>1, half = step&1); 16: ready
tflick  ds 1                    ; last drawn flicker value (redraws live on difficulty switch)
tbuf    ds 12                   ; half-line text buffer (12 characters)
