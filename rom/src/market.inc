; The market in 6507: a world's price for a good on a day, as model/market.py
; has it (price, without the ship's impacts yet). The sums that are not
; powers of 2 are tables made from the model (tools/market.py), so the
; answer is the model's to the credit. tests/test_market.py compares them.
;
;   MkPrice   mk_wid, mk_kind, mk_tech, mk_g, mk_day -> A = mk_p, 0 if the
;             world neither makes nor buys the good. About 1,450 cycles at
;             most (three mixes of the seed, the world and the day), and
;             the ship's own trades (MkImpacts): about 600 cycles more.
;   MkTrade   what units fetch or cost, all told, as the price moves.

        SUBROUTINE
MkPrice ldx mk_kind
        ldy mk_g
        lda MkSells,x
        and MkBit,y
        beq .nosell
        tya                     ; it makes the good: what it asks, by tech
        asl
        asl
        asl
        clc
        adc mk_tech
        tax
        lda MkAsk-1,x
        sta mk_p
        lda #0
        beq .drift
.nosell lda MkBuys,x
        and MkBit,y
        bne .buy
        sta mk_p                ; 0: no price here
        rts
.buy    lda MkPay,y
        sta mk_p
        lda #1
.drift  sta mk_buys
        lda mk_day              ; the drift: mix(seed, world, good, day / 4) & 31
        sta mk_d
        lda mk_day+1
        lsr
        ror mk_d
        lsr
        ror mk_d
        sta mk_d+1
        jsr MkHead
        lda mk_mix              ; the head is the same for the shortages' mixes
        sta mk_h
        lda mk_mix+1
        sta mk_h+1
        lda mk_d
        jsr MkByte
        lda mk_d+1
        jsr MkByte
        lda mk_mix
        and #31
        sta mk_t
        lda mk_g
        asl
        asl
        asl
        asl
        asl
        ora mk_t
        tax
        lda MkDrift,x
        clc
        adc mk_p
        sta mk_p
        lda mk_buys
        beq .done               ; only a world that buys the good runs short
        jsr MkDiv3              ; the epoch, day / 12, and the day's place in it
        asl
        asl
        sta mk_r
        lda mk_day
        and #3
        ora mk_r
        sta mk_r
        lda #0
        sta mk_x
        jsr MkShortage          ; this epoch's shortage
        lda mk_e                ; and the last one's, which may run on into this
        ora mk_e+1
        beq .add
        lda mk_e
        bne .dec
        dec mk_e+1
.dec    dec mk_e
        lda mk_r
        clc
        adc #12
        sta mk_r
        jsr MkShortage
.add    lda mk_p
        clc
        adc mk_x
        sta mk_p
.done   jmp MkImpacts

; MkImpacts: the ship's own trades here in the last 8 days (RAM bank 3,
; IMPACTS) move the price: a sale down, a purchase up, by (units / 4) steps
; that fade over 8 days, k * base >> 7 for k = steps * fade (MkImp). The
; price stays 1-255. MkMatch, in the fixed slice, finds them; here they are
; summed in mk_d. Uses mk_kind and mk_tech as a pointer. A = mk_p.
        SUBROUTINE
MkImpacts
        lda #0
        sta mk_d
        sta mk_d+1
        jsr MkMatch
        ldx mk_g
        lda MkImpLo,x
        sta mk_kind
        lda MkImpHi,x
        sta mk_tech
.e      ldx mk_h+1          ; the trades found, counted down
        beq .sum
        dec mk_h+1
        lda mk_e-1,x            ; k, and $80 if bought
        and #$7F
        tay
        lda mk_e-1,x
        bmi .up
        lda (mk_kind),y         ; sold here: down
        eor #$FF
        sec
        adc mk_d
        sta mk_d
        lda mk_d+1
        adc #$FF
        sta mk_d+1
        jmp .e
.up     lda (mk_kind),y         ; bought here: up
        clc
        adc mk_d
        sta mk_d
        lda mk_d+1
        adc #0
        sta mk_d+1
        jmp .e
.sum    lda mk_p                ; the price, kept to 1-255
        clc
        adc mk_d
        sta mk_p
        lda mk_d+1
        adc #0
        bmi .low
        bne .high
        lda mk_p
        bne .x
.low    lda #1
        sta mk_p
        rts
.high   lda #255
        sta mk_p
.x      lda mk_p
        rts

; MkTrade: A = units, X = 0 to sell, 1 to buy, at the price mk_p of the good
; mk_g: what they fetch or cost, all told, in mk_d (market.trade): a unit
; at a time, the price a step (MkUnit) lower, or higher, every 4 units. A
; purchase stops before the total would pass mk_e (the credits): mk_r is
; the units it came to, all of them if it never did.
        SUBROUTINE
MkTrade sta mk_x                ; the units still to come
        stx mk_buys
        lda #0
        sta mk_d
        sta mk_d+1
        sta mk_r                ; the units so far
        sta mk_tech
        lda mk_p                ; this unit's price, before the floor of 1: mk_kind,
        sta mk_kind             ; mk_tech (signed: a sale can take it below nought)
        lda mk_x
        beq .x
.l      lda mk_tech
        bmi .one
        bne .val
        lda mk_kind
        bne .val
.one    lda #1                  ; a sale's price is at least 1
        ldx #0
        beq .add
.val    lda mk_kind
        ldx mk_tech
.add    clc
        adc mk_d
        sta mk_t
        txa
        adc mk_d+1              ; the total with this unit: mk_t, A
        ldx mk_buys
        beq .ok                 ; a sale has no limit
        cmp mk_e+1
        bcc .ok
        bne .x                  ; past the credits: stop
        ldx mk_t
        cpx mk_e
        beq .ok
        bcs .x
.ok     sta mk_d+1
        lda mk_t
        sta mk_d
        inc mk_r
        lda mk_r
        and #3
        bne .m
        ldx mk_g                ; every 4 units, a step: up buying, down selling
        lda mk_buys
        beq .down
        lda mk_kind
        clc
        adc MkUnit,x
        sta mk_kind
        bcc .m
        inc mk_tech
        bne .m
.down   lda mk_kind
        sec
        sbc MkUnit,x
        sta mk_kind
        bcs .m
        dec mk_tech
.m      dec mk_x
        bne .l
.x      rts

; MkShortage: the shortage of the epoch mk_e, if one is on mk_r days into it:
; mix(seed, world, good, epoch, $51). One epoch in 16 has one, starting on
; its day (h >> 4) & 7 and lasting 10 days. The larger extra into mk_x.
        SUBROUTINE
MkShortage
        lda mk_h
        sta mk_mix
        lda mk_h+1
        sta mk_mix+1
        lda mk_e
        jsr MkByte
        lda mk_e+1
        jsr MkByte
        lda #$51
        jsr MkByte
        lda #0
        jsr MkByte
        lda mk_mix
        and #15
        bne .x
        lda mk_mix
        lsr
        lsr
        lsr
        lsr
        and #7
        sta mk_t                ; the day it started
        lda mk_r
        sec
        sbc mk_t
        bcc .x                  ; not yet
        cmp #10
        bcs .x                  ; over
        sta mk_t                ; its age: the extra is MkShort[good * 10 + age]
        lda mk_g
        asl
        asl
        clc
        adc mk_g
        asl                     ; good * 10
        clc
        adc mk_t
        tax
        lda MkShort,x
        cmp mk_x
        bcc .x
        sta mk_x
.x      rts

; MkHead: the mix started, with the seed, the world and the good in it.
        SUBROUTINE
MkHead  lda #RNG_START_LO
        sta mk_mix
        lda #RNG_START_HI
        sta mk_mix+1
        lda seed
        jsr MkByte
        lda seed+1
        jsr MkByte
        lda mk_wid
        jsr MkByte
        lda mk_wid+1
        jsr MkByte
        lda mk_g
        jsr MkByte
        lda #0
; MkByte: A exclusive-or'd into the mix and stirred eight steps; a state of
; nought goes back to the start (rng.mix). Uses X.
MkByte  eor mk_mix              ; eight steps at once (tools/market.py)
        tax
        lda mk_mix+1
        eor MkStepLo,x
        sta mk_mix
        lda MkStepHi,x
        sta mk_mix+1
        ora mk_mix
        bne .ok
        lda #RNG_START_LO
        sta mk_mix
        lda #RNG_START_HI
        sta mk_mix+1
.ok     rts

; MkDiv3: mk_e = mk_d / 3, and A the remainder.
        SUBROUTINE
MkDiv3  lda mk_d
        sta mk_e
        lda mk_d+1
        sta mk_e+1
        lda #0
        ldx #16
.l      asl mk_e
        rol mk_e+1
        rol
        cmp #3
        bcc .n
        sbc #3
        inc mk_e
.n      dex
        bne .l
        rts

MkBit   .byte 1, 2, 4, 8, 16
