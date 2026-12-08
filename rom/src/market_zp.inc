; The market's variables (market.inc), at the start of each room that asks a
; price. In: the world, the good and the day; out: the price.
mk_wid  ds 2                    ; the world: quadrant * 4 + its index (3 for a written world)
mk_kind ds 1                    ; its kind, 0-5 (a world with no market has no price)
mk_tech ds 1                    ; its tech, 1-8
mk_g    ds 1                    ; the good, 0-4
mk_day  ds 2                    ; the day the price is of: today, or as the news has it
mk_p    ds 1                    ; the price
; MkPrice's own
mk_buys ds 1                    ; 1 if the world buys the good, 0 if it makes it
mk_d    ds 2                    ; the day / 4: the drift's period
mk_e    ds 2                    ; the day / 12: the shortage's epoch
mk_r    ds 1                    ; the day's place in that epoch, 0-11 (12-23 for the one before)
mk_x    ds 1                    ; the shortage's extra, the larger of the two epochs'
mk_t    ds 1
mk_mix  ds 2                    ; the mix's register
mk_h    ds 2                    ; the mix with the seed, the world and the good in it
