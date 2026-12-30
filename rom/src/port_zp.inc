; The port's variables, after the shared record and the market's. The ship's
; block stays in RAM bank 3: the port reads and writes it a byte at a time
; (StGet, StPut), and keeps its prices there (PRICES).
pitem   ds 1                    ; the item chosen: 0-4 a good, then PI_FUEL to PI_LEAVE
pmode   ds 1                    ; 0: choosing an item; 1: its amount
pn      ds 1                    ; the amount
pmax    ds 1                    ; the most it can be
pval    ds 2                    ; what pn comes to, in credits
pstep   ds 1                    ; the price being worked out, 0-4; 5: all done
pyard   ds 1                    ; bit 0: a yard of tech 5 or more; bit 1: Halcyon Yard
psells  ds 1                    ; bit g: the world sells good g (the ship buys it)
pt      ds 2                    ; for a moment
ppic    ds 1                    ; the picture's columns copied in, 0-12
pplace  ds 1                    ; port hub place: 0 Concourse, 1 Exchange, 2 Services/Yard, 3 Bar
plog    ds 1                    ; an item just traded, and 1: the ledger is to have it (log.inc)
