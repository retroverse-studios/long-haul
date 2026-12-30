; The cut scene theater's variables (ROOM_SCENE = 7), overlaid at GAMEZP_END.
scid    ds 1                    ; scene ID (SC_MARROW..SC_END_OPEN)
scret   ds 1                    ; room to return to (ROOM_QUAD / ROOM_CHART / ROOM_TITLE)
spicid  ds 1                    ; picture ID (0..4: Wreck, Beacon, Edge, Seal, Open)
spic    ds 1                    ; picture columns copied, 0..12
sstep   ds 1                    ; text draw step, 0..15 (4 rows * 2 halves * build+draw)
smode   ds 1                    ; 0 = narrative/choice, 1 = ending stats page
ssel    ds 1                    ; choice on SC_BLIND (0 = SEAL, 1 = OPEN)
schart  ds 1                    ; count of charted quadrants (computed for ending summary)
scarg   ds 1                    ; wild site index (0..10) for SC_WILD_SITE
sbuf    ds 12                   ; half-line text buffer
