; The card room's variables (ROOM_CARD = 6), overlaid at GAMEZP_END.
cid     ds 1                    ; card ID (CARD_RAID..CARD_QUIET)
carg    ds 1                    ; card argument (raider strength 1..3, site index, etc.)
cret    ds 1                    ; room to return to (ROOM_QUAD / ROOM_PORT / ROOM_TITLE)
cpicid  ds 1                    ; picture ID (0 Raid, 1 Bar, 2 Orry)
cpic    ds 1                    ; picture columns copied, 0..12
cstep   ds 1                    ; text draw step, 0..15 (4 rows * 2 halves * build+draw)
cmode   ds 1                    ; 0 = choosing (0/1), 1 = outcome shown (Fire continues)
csel    ds 1                    ; choice cursor: 0 or 1
cout    ds 1                    ; outcome code (COUT_*) for ctext.inc
coutv   ds 1                    ; outcome numeric arg (credits, dmg, site idx, etc.)
cdest   ds 1                    ; non-zero if ship hull reached 0 (SHIP DESTROYED -> Title)
cbuf    ds 12                   ; half-line text buffer
