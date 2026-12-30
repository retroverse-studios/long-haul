; The title & options room's variables (ROOM_TITLE).
tmode   ds 1                    ; 0: illustrated title screen; 1: options & seed screen
tsel    ds 1                    ; selected menu item
tdig    ds 1                    ; selected hex digit in SEED HEX (0..3, left to right)
tstep   ds 1                    ; text step: 0..19 (title) or 0..31 (options); even=build, odd=draw
tflick  ds 1                    ; last drawn flicker value (redraws live on difficulty switch)
tpic    ds 1                    ; picture/clear step: 0..11 top banner/clear, 12..23 bottom clear
tsk     ds 1                    ; SaveKey load state: 0 idle, 1..32 read, 33..40 verify, 41..48 unpack
tsum    ds 1                    ; running checksum during SaveKey verify
tmsg    ds 1                    ; Title row 0 status: 0 normal, 1 loading, 2 no savekey, 3 no save
trep    ds 1                    ; not 0: no voyage is under way, and the last one's report is there
tbuf    ds 12                   ; half-line text buffer (12 characters)
