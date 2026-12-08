; ------------------------------------------------------------------ the port
; Docked at the world chosen (qsel). The stick, left and right, steps through
; what the port offers: the goods it trades, fuel, repairs, a yard's upgrades
; (at a yard of tech 5 or more) and LEAVE. Fire on one asks how many: the
; amount starts at the most that can be done, the stick up and down changes
; it, fire does it and left backs out (SPEC, "Trade"). As model/game.py's
; port: buy, sell, refuel, repair, upgrade and leave. The drive and the
; scanner are sold only at Halcyon Yard.
;
; Line 1: the credits, the hold and the fuel; or, choosing an amount, what it
; comes to. Line 2: the item chosen; or how to choose the amount.
;
; Above them, the port's picture (tools/port_pic.py, kept in the orbit's
; slice), copied in a column a unit before the prices are worked out, and its
; beacon, which blinks.

PI_FUEL         = 5             ; the items: 0-4 the goods, then these
PI_REPAIR       = 6
PI_TANK         = 7             ; the upgrades, in the ship's order from SH_TANK
PI_HOLD         = 8
PI_SHIELD       = 9
PI_GUN          = 10
PI_DRIVE        = 11            ; Halcyon Yard's
PI_SCANNER      = 12
PI_LEAVE        = 13
PI_N            = 14
PO_PRICES       = PRICES - SHIP ; offsets for StGet and StPut
PO_IMP          = IMPACTS - SHIP
PO_NEXT         = IMP_NEXT - SHIP
PRICE_TICKS     = 40            ; a price, with the ship's trades in it (test_market)
PIC_TICKS       = 36            ; a column of the picture, 64 bytes (about 2,100 cycles)
BLINK           = 32            ; the beacon is lit half of every 64 frames
YARD_KT         = 3             ; a yard's kind in qr_kt (the kind + 1)

P_BUY   = 14
P_SELL  = 15
P_CRS   = 16
P_EACH  = 17
P_HULL  = 18
P_CR    = 19
P_H     = 20
P_F     = 21
P_HELP  = 22
P_SLASH = 23

        SUBROUTINE
PortInit
        ldx #qr_star
        ldy #WREC
        lda #QREC_N
        jsr StLoad
        lda #0
        sta ppic                ; the picture first, then the prices, a unit each
        sta pstep
        sta pitem
        sta pmode
        sta qlstate
        sta qldirty
        sta pyard
        ldx qsel
        lda qr_kt,x
        and #7
        cmp #YARD_KT
        bne .x
        lda qr_kt,x
        and #$38
        cmp #4 << 3             ; tech - 1 at least 4
        bcc .x
        inc pyard
.x      lda qr_flags            ; Halcyon Yard: the written world, chosen
        and #8
        beq .h
        lda qsel
        bne .h
        lda qr_wi
        cmp #WRITTEN_HALCYON
        bne .h
        lda pyard
        ora #2
        sta pyard
.h      rts

; A = 0 in the frame's first spell (input is fresh), 1 in the second.
        SUBROUTINE
PortWork
        tax
        bne .spell2
        lda pstep
        cmp #5
        bcc .units
        jsr PoInput
        jmp .units
.spell2 lda ppic
        cmp #12
        bcc .units
        jsr PoLight
.units  lda ppic
        cmp #12
        bcs .prices
        TIME_LEFT PIC_TICKS
        bcc .x
        jmp PoPic
.prices lda pstep
        cmp #5
        bcs .text
        TIME_LEFT PRICE_TICKS
        bcc .x
        jmp PoPrice
.text   lda qldirty
        beq .x
        TIME_LEFT BUILD_TICKS
        bcc .x
        lda qlstate
        lsr
        bcs .draw
        jmp PoBuild
.draw   FAR QuadText, SL_TEXT   ; half a line drawn
.x      rts

; PoPic: column ppic of the picture into the picture's RAM.
        SUBROUTINE
PoPic   ldx ppic
        lda PoColLo,x
        sta wp
        lda PoColHi,x
        sta wp+1
        lda PoSrcLo,x
        sta tptr
        lda PoSrcHi,x
        sta tptr+1
        ldx #SL_ORBIT
        jsr PicCol
        inc ppic
        rts

; PoLight: the beacon, lit or out by the frame.
        SUBROUTINE
PoLight lda #<(COL0+WOFF+LIGHT_COL/3*$100+LIGHT_COL%3*81)
        sta wp
        lda #>(COL0+WOFF+LIGHT_COL/3*$100+LIGHT_COL%3*81)
        sta wp+1
        lda frame
        and #BLINK
        beq .out
        lda #LIGHT_BITS
.out    ldy #79-LIGHT_TOP
.l      jsr PicPut
        dey
        cpy #79-LIGHT_TOP-LIGHT_ROWS
        bne .l
        rts

; PoPrice: the price of good pstep today, into PRICES; when all five are in,
; the lines.
        SUBROUTINE
PoPrice lda pstep
        bne .p
        sta psells
.p      jsr PoWorld
        lda pstep
        sta mk_g
        FAR MkPrice, SL_MARKET
        pha
        lda pstep
        clc
        adc #PO_PRICES
        tay
        pla
        jsr StPut
        cmp #0
        beq .n                  ; not traded here
        lda mk_buys
        bne .n                  ; the world buys it: the ship sells
        ldx pstep
        lda PoBit,x
        ora psells
        sta psells
.n      inc pstep
        lda pstep
        cmp #5
        bne .x
        lda pitem               ; the item chosen, if it is still offered
        jsr PoAvail
        bcs .r
        jsr PoRight
.r      jmp PoRedraw
.x      rts

; PoWorld: the market's inputs for the world docked at: mk_wid, mk_kind,
; mk_tech and mk_day (today). Uses A, X and pt.
        SUBROUTINE
PoWorld lda shipy               ; the world: the quadrant * 4 + its index
        asl
        asl
        asl
        asl
        ora shipx
        sta pt
        lda #0
        sta mk_wid+1
        lda pt
        asl
        rol mk_wid+1
        asl
        rol mk_wid+1
        sta mk_wid
        ldx qsel
        lda qr_flags
        and #8
        beq .g
        dex                     ; a written world is first, and its index 3
        bpl .g
        ldx #3
.g      txa
        ora mk_wid
        sta mk_wid
        ldx qsel
        lda qr_kt,x
        and #7
        sec
        sbc #1
        sta mk_kind
        lda qr_kt,x
        lsr
        lsr
        lsr
        and #7
        clc
        adc #1
        sta mk_tech
        lda day
        sta mk_day
        lda day+1
        sta mk_day+1
        rts

; PoAvail: A = an item: the carry set if the port offers it. Uses Y.
        SUBROUTINE
PoAvail cmp #PI_FUEL
        bcs .other
        adc #PO_PRICES          ; a good: if it has a price here
        tay
        jsr StGet
        cmp #1
        rts
.other  cmp #PI_TANK
        bcc .yes
        cmp #PI_LEAVE
        bcs .yes
        cmp #PI_DRIVE           ; the upgrades: at a yard, or at Halcyon Yard
        lda pyard
        bcs .hal
        and #1
        cmp #1
        rts
.hal    and #2
        cmp #2
        rts
.yes    sec
        rts

; PoRight, PoLeft: the next item the port offers, or the one before.
        SUBROUTINE
PoRight lda pitem
.r      clc
        adc #1
        cmp #PI_N
        bcc .c
        lda #0
.c      sta pitem
        jsr PoAvail
        lda pitem
        bcc .r
        rts
PoLeft  lda pitem
.l      sec
        sbc #1
        bcs .d
        lda #PI_N-1
.d      sta pitem
        jsr PoAvail
        lda pitem
        bcc .l
        rts

; PoRedraw: both lines again.
        SUBROUTINE
PoRedraw
        lda #3
        sta qldirty
        lda #0
        sta qlstate
        rts

; PoInput: the stick and fire, in the frame's first spell.
        SUBROUTINE
PoInput lda btnNew
        lsr                     ; RESET: a new game, on the chart
        bcc .r
        lda #$FF
        sta newgame
        lda #ROOM_CHART
        sta nextroom
        rts
.r      lda pmode
        bne .amt
        lda btnNew
        bpl .stick
        jmp PoOpen
.stick  lda joyNew
        asl                     ; right
        bcc .nr
        jsr PoRight
        jmp Line2Again
.nr     asl                     ; left
        bcc .x
        jsr PoLeft
        jmp Line2Again
.x      rts
.amt    lda btnNew
        bpl .s
        jmp PoDo
.s      lda joyNew
        asl                     ; right: nothing
        asl                     ; left: back to the items
        bcc .nl
        lda #0
        sta pmode
        jmp PoRedraw
.nl     asl                     ; down: one fewer
        bcc .nd
        lda pn
        beq .x
        dec pn
        jmp PoValue
.nd     asl                     ; up: one more
        bcc .x
        lda pn
        cmp pmax
        bcs .x
        inc pn
        jmp PoValue

; PoGood: the good pitem: mk_g, mk_p its price; X = 1 if the ship buys it
; here, 0 if it sells.
        SUBROUTINE
PoGood  lda pitem
        sta mk_g
        clc
        adc #PO_PRICES
        tay
        jsr StGet
        sta mk_p
        ldx pitem
        lda psells
        and PoBit,x
        beq .s
        ldx #1
        rts
.s      ldx #0
        rts

; PoEach: fuel's price here, or a repair's, for the item pitem.
        SUBROUTINE
PoEach  lda pitem
        cmp #PI_FUEL
        bne .rep
        ldx qsel
        lda qr_kt,x
        lsr
        lsr
        lsr
        and #7
        tax
        lda FuelPrice,x
        rts
.rep    lda #REPAIR_PRICE
        rts

; PoSpace: room for fuel (the tank less the fuel), or repairs (the hull's
; damage). Uses Y.
        SUBROUTINE
PoSpace lda pitem
        cmp #PI_FUEL
        bne .h
        jsr PoFuelMax
        sec
        sbc fuel
        rts
.h      ldy #SH_HULL
        jsr StGet
        eor #$FF
        sec
        adc #HULL_MAX
        rts

; PoFuelMax, PoHoldMax: the tank and the hold, with their upgrades. Use Y.
        SUBROUTINE
PoFuelMax
        ldy #SH_TANK
        jsr StGet
        beq .n
        lda #TANK_UP
.n      clc
        adc #FUEL_MAX
        rts
PoHoldMax
        ldy #SH_HOLD
        jsr StGet
        beq .h
        lda #HOLD_UP
.h      clc
        adc #HOLD_MAX
        rts

; PoUsed: the units in the hold. Uses Y and mk_x.
        SUBROUTINE
PoUsed  lda #0
        sta mk_x
        ldy #SH_GOODS
.l      jsr StGet
        clc
        adc mk_x
        sta mk_x
        iny
        cpy #SH_GOODS+5
        bne .l
        rts

; PoCredit: the credits into pt. PoSetCredit: pt back.
        SUBROUTINE
PoCredit
        ldy #SH_CREDIT
        jsr StGet
        sta pt
        iny
        jsr StGet
        sta pt+1
        rts
PoSetCredit
        ldy #SH_CREDIT
        lda pt
        jsr StPut
        iny
        lda pt+1
        jmp StPut

; PoUpCost: the upgrade pitem's price into mw (the shield's, the gun's and
; the drive's go up with each), its level into mk_x. Uses X, Y and mk_t.
        SUBROUTINE
PoUpCost
        lda pitem
        sec
        sbc #PI_TANK
        sta mk_t
        clc
        adc #SH_TANK
        tay
        jsr StGet
        sta mk_x
        ldx mk_t
        lda #0
        sta mw
        sta mw+1
        ldy #1
        cpx #PI_SHIELD-PI_TANK
        bcc .t
        cpx #PI_SCANNER-PI_TANK
        beq .t
        ldy mk_x
        iny
.t      lda mw
        clc
        adc UpCostLo,x
        sta mw
        lda mw+1
        adc UpCostHi,x
        sta mw+1
        dey
        bne .t
        rts

; PoOpen: fire on an item: LEAVE leaves; anything else asks how many, from
; the most that can be done.
        SUBROUTINE
PoOpen  lda pitem
        cmp #PI_LEAVE
        bne .o
        ldy #SH_DOCK            ; LEAVE: back to the quadrant, the ship in space
        lda #$FF
        jsr StPut
        lda #1
        sta arrive
        lda #ROOM_QUAD
        sta nextroom
        rts
.o      lda #1
        sta pmode
        jsr PoCredit
        lda pitem
        cmp #PI_FUEL
        bcs .nogood
        jsr PoGood
        txa
        beq .sell
        lda pt                  ; buying: as many as the hold and the credits allow
        sta mk_e
        lda pt+1
        sta mk_e+1
        jsr PoUsed
        sta mk_t
        jsr PoHoldMax
        sec
        sbc mk_t
        ldx #1
        FAR MkTrade, SL_MARKET
        lda mk_r                ; the most, and what it costs: done
        sta pmax
        sta pn
        lda mk_d
        sta pval
        lda mk_d+1
        sta pval+1
        jmp PoRedraw
.sell   lda pitem               ; selling: all that is held
        clc
        adc #SH_GOODS
        tay
        jsr StGet
        jmp .set
.nogood cmp #PI_TANK
        bcs .up
        jsr PoEach              ; fuel or repairs: as many as there is room for
        sta pval                ; and the credits cover
        jsr PoSpace
        sta pval+1
        ldx #0
.f      cpx pval+1
        bcs .fd
        lda pt
        sec
        sbc pval
        tay
        lda pt+1
        sbc #0
        bcc .fd
        sta pt+1
        sty pt
        inx
        bne .f
.fd     txa
.set    sta pmax
        sta pn
        jmp PoValue
.up     jsr PoUpCost            ; an upgrade: one, if below its most and affordable
        lda mw
        sta pval
        lda mw+1
        sta pval+1
        lda #0
        sta pmax
        ldx mk_t
        lda mk_x
        cmp UpMax,x
        bcs .n
        lda pt
        cmp pval
        lda pt+1
        sbc pval+1
        bcc .n
        inc pmax
.n      lda pmax
        sta pn
        jmp PoRedraw

; PoValue: what pn of the item comes to, into pval; then the lines.
        SUBROUTINE
PoValue lda pitem
        cmp #PI_FUEL
        bcs .nogood
        jsr PoGood
        lda #$FF                ; no limit
        sta mk_e
        sta mk_e+1
        lda pn
        FAR MkTrade, SL_MARKET
        lda mk_d
        sta pval
        lda mk_d+1
        sta pval+1
        jmp PoRedraw
.nogood cmp #PI_TANK
        bcs .r                  ; an upgrade's price is set
        jsr PoEach
        sta pt
        lda #0
        sta pval
        sta pval+1
        ldx pn
        beq .r
.m      lda pval
        clc
        adc pt
        sta pval
        bcc .mm
        inc pval+1
.mm     dex
        bne .m
.r      jmp PoRedraw

; PoDo: fire on the amount: done, as model/game.py's _port does it.
        SUBROUTINE
PoDo    lda #0
        sta pmode
        lda pn
        bne .do
        jmp PoRedraw
.do     jsr PoCredit
        lda pitem
        cmp #PI_FUEL
        bcc .good
        jmp .ng
.good   clc
        adc #SH_GOODS
        sta mk_t                ; the good's place in the ship
        jsr PoGood
        txa
        beq .sell
        jsr PoPay               ; bought
        ldy mk_t
        jsr StGet
        clc
        adc pn
        jsr StPut
        lda pn
        eor #$FF
        clc
        adc #1                  ; - pn: an impact up
        jmp .imp
.sell   lda pt                  ; sold: the credits, at most CREDIT_MAX
        clc
        adc pval
        sta pt
        lda pt+1
        adc pval+1
        sta pt+1
        bcs .max
        cmp #>CREDIT_MAX
        bcc .ok
        bne .max
        lda pt
        cmp #<[CREDIT_MAX+1]
        bcc .ok
.max    lda #<CREDIT_MAX
        sta pt
        lda #>CREDIT_MAX
        sta pt+1
.ok     jsr PoSetCredit
        ldy mk_t
        jsr StGet
        sec
        sbc pn
        jsr StPut
        lda pn
.imp    jsr PoImpact
        lda #0                  ; the prices again: the trade moved one
        sta pstep
        jmp PoRedraw
.ng     jsr PoPay
        lda pitem
        cmp #PI_FUEL
        bne .rep
        lda fuel
        clc
        adc pn
        sta fuel
        jmp PoRedraw
.rep    cmp #PI_REPAIR
        bne .upg
        ldy #SH_HULL
        jsr StGet
        clc
        adc pn
        jsr StPut
        jmp PoRedraw
.upg    sec                     ; an upgrade: its level up one
        sbc #PI_TANK-SH_TANK
        tay
        jsr StGet
        clc
        adc #1
        jsr StPut
        jmp PoRedraw

; PoPay: the credits (pt) less pval, into the ship.
        SUBROUTINE
PoPay   lda pt
        sec
        sbc pval
        sta pt
        lda pt+1
        sbc pval+1
        sta pt+1
        jmp PoSetCredit

; PoImpact: A = the units (+ sold, - bought) of good pitem, today, here: into
; the next of the 8 entries (game.Game._impact).
        SUBROUTINE
PoImpact
        sta mk_x
        jsr PoWorld
        ldy #PO_NEXT
        jsr StGet
        sta mk_t
        asl
        adc mk_t
        asl                     ; * 6
        adc #PO_IMP
        tay
        lda mk_wid
        jsr StPut
        iny
        lda mk_wid+1
        jsr StPut
        iny
        lda pitem
        jsr StPut
        iny
        lda mk_x
        jsr StPut
        iny
        lda mk_day
        jsr StPut
        iny
        lda mk_day+1
        jsr StPut
        lda mk_t
        clc
        adc #1
        and #7
        ldy #PO_NEXT
        jmp StPut

; ------------------------------------------------------------------ the port's text
; PoBuild: half a line into qbuf, as QuBuild does: the line qldirty's lowest
; set bit asks for, the half qlstate's bit 1 names. Y is the column.
        SUBROUTINE
PoBuild lda #<qbuf
        sta tptr
        lda #>qbuf
        sta tptr+1
        lda #0
        sta lfrom
        lda qlstate
        and #2
        beq .l
        lda #12
        sta lfrom
        lda tptr
        sec
        sbc #12
        sta tptr
.l      ldy #0
        lda qldirty
        lsr
        bcs .l1
        lsr
        bcc .x
        jmp .l2
.x      rts

.l1     lda pmode
        beq .state
        jmp .amt
.state  lda #P_CR               ; CR 400 H 0/20 F 20/20
        jsr PoStr
        ldx #SH_CREDIT
        jsr PoGet
        sta mw
        ldx #SH_CREDIT+1
        jsr PoGet
        sta mw+1
        jsr PoU16
        lda #P_H
        jsr PoStr
        sty pt+1
        jsr PoUsed
        ldy pt+1
        jsr TxtU8
        lda #P_SLASH
        jsr PoStr
        sty pt+1
        jsr PoHoldMax
        ldy pt+1
        jsr TxtU8
        lda #P_F
        jsr PoStr
        lda fuel
        jsr TxtU8
        lda #P_SLASH
        jsr PoStr
        sty pt+1
        jsr PoFuelMax
        ldy pt+1
        jsr TxtU8
        jmp .pad

.amt    lda pitem               ; BUY 12 GRAIN CR 168, REPAIR 5 CR 40, BUY TANK CR 300
        cmp #PI_REPAIR
        beq .rep1
        jsr PoVerb
        lda pitem
        cmp #PI_TANK
        bcs .nm
        lda pn
        jsr TxtU8
        lda #' 
        jsr TxtPut
.nm     lda pitem
        jsr PoStr
        jmp .cr
.rep1   jsr PoStr
        lda #' 
        jsr TxtPut
        lda pn
        jsr TxtU8
.cr     lda #P_CRS
        jsr PoStr
        lda pval
        sta mw
        lda pval+1
        sta mw+1
        jsr PoU16
        jmp .pad

.l2     lda pmode
        beq .item
        lda #P_HELP
        jsr PoStr
        jmp .pad
.item   lda #'>                 ; > BUY GRAIN CR 14, > REPAIR CR 8 HULL 15/20
        jsr TxtPut
        lda #' 
        jsr TxtPut
        lda pitem
        cmp #PI_LEAVE
        beq .lv
        cmp #PI_REPAIR
        beq .rp
        jsr PoVerb
        lda pitem
        jsr PoStr
        lda #P_CRS
        jsr PoStr
        lda pitem
        cmp #PI_FUEL
        bcc .gp
        bne .upc
        sty pt+1                ; fuel: each
        jsr PoEach
        ldy pt+1
        jsr TxtU8
        lda #P_EACH
        jsr PoStr
        jmp .pad
.gp     clc                     ; a good: its price
        adc #PO_PRICES
        tax
        jsr PoGet
        jsr TxtU8
        jmp .pad
.upc    sty pt+1                ; an upgrade: its price
        jsr PoUpCost
        ldy pt+1
        jsr PoU16
        jmp .pad
.rp     jsr PoStr
        lda #P_CRS
        jsr PoStr
        lda #REPAIR_PRICE
        jsr TxtU8
        lda #P_HULL
        jsr PoStr
        ldx #SH_HULL
        jsr PoGet
        jsr TxtU8
        lda #P_SLASH
        jsr PoStr
        lda #HULL_MAX
        jsr TxtU8
        jmp .pad
.lv     jsr PoStr

.pad    lda #24
        jsr TxtPad
        lda qlstate
        ora #1
        sta qlstate
        rts

; PoVerb: BUY, or SELL for a good the world buys.
        SUBROUTINE
PoVerb  lda pitem
        cmp #PI_FUEL
        bcs .buy
        tax
        lda psells
        and PoBit,x
        bne .buy
        lda #P_SELL
        jmp PoStr
.buy    lda #P_BUY
        jmp PoStr

; PoGet: X = an offset in the ship's block: A = that byte. Keeps Y.
        SUBROUTINE
PoGet   sty mk_r
        txa
        tay
        jsr StGet
        ldy mk_r
        rts

; PoStr: A = one of the port's words, at column Y.
        SUBROUTINE
PoStr   tax
        lda PStrOff,x
        tax
        lda PStrTab,x
        sta t0
.l      inx
        lda PStrTab,x
        jsr TxtPut
        dec t0
        bne .l
        rts

; PoU16: mw, 0-65,535, in decimal with no leading zeros. Uses X, t0 and mb.
        SUBROUTINE
PoU16   lda #0
        sta mb                  ; $80 once a digit is down
        ldx #3                  ; 10,000, 1,000, 100, 10
.d      lda #'0
        sta t0
.s      lda mw+1
        cmp PoTenHi,x
        bcc .put
        bne .sub
        lda mw
        cmp PoTenLo,x
        bcc .put
.sub    lda mw
        sec
        sbc PoTenLo,x
        sta mw
        lda mw+1
        sbc PoTenHi,x
        sta mw+1
        inc t0
        bne .s
.put    lda t0
        cmp #'0
        bne .p
        bit mb
        bpl .n                  ; a leading nought: none
.p      jsr TxtPut
        lda #$80
        sta mb
.n      dex
        bpl .d
        lda mw
        clc
        adc #'0
        jmp TxtPut

; The picture's columns: where each goes (rows 0-63 are indices 16-79) and
; where it comes from.
PoColLo .byte <(COL0+WOFF+16), <(COL1+WOFF+16), <(COL2+WOFF+16), <(COL3+WOFF+16)
        .byte <(COL4+WOFF+16), <(COL5+WOFF+16), <(COL6+WOFF+16), <(COL7+WOFF+16)
        .byte <(COL8+WOFF+16), <(COL9+WOFF+16), <(COL10+WOFF+16), <(COL11+WOFF+16)
PoColHi .byte >(COL0+WOFF+16), >(COL1+WOFF+16), >(COL2+WOFF+16), >(COL3+WOFF+16)
        .byte >(COL4+WOFF+16), >(COL5+WOFF+16), >(COL6+WOFF+16), >(COL7+WOFF+16)
        .byte >(COL8+WOFF+16), >(COL9+WOFF+16), >(COL10+WOFF+16), >(COL11+WOFF+16)
PoSrcLo .byte <(PortPic), <(PortPic+64), <(PortPic+128), <(PortPic+192), <(PortPic+256), <(PortPic+320)
        .byte <(PortPic+384), <(PortPic+448), <(PortPic+512), <(PortPic+576), <(PortPic+640), <(PortPic+704)
PoSrcHi .byte >(PortPic), >(PortPic+64), >(PortPic+128), >(PortPic+192), >(PortPic+256), >(PortPic+320)
        .byte >(PortPic+384), >(PortPic+448), >(PortPic+512), >(PortPic+576), >(PortPic+640), >(PortPic+704)

PoTenLo .byte <10, <100, <1000, <10000
PoTenHi .byte >10, >100, >1000, >10000
PoBit   .byte 1, 2, 4, 8, 16
FuelPrice .byte FUEL_PRICE_1, FUEL_PRICE_2, FUEL_PRICE_3, FUEL_PRICE_4
        .byte FUEL_PRICE_5, FUEL_PRICE_6, FUEL_PRICE_7, FUEL_PRICE_8
UpCostLo .byte <UP_TANK_COST, <UP_HOLD_COST, <UP_SHIELD_COST, <UP_GUN_COST, <UP_DRIVE_COST, <UP_SCANNER_COST
UpCostHi .byte >UP_TANK_COST, >UP_HOLD_COST, >UP_SHIELD_COST, >UP_GUN_COST, >UP_DRIVE_COST, >UP_SCANNER_COST
UpMax   .byte UP_TANK_MAX, UP_HOLD_MAX, UP_SHIELD_MAX, UP_GUN_MAX, UP_DRIVE_MAX, UP_SCANNER_MAX

PStrTab
PStr0 .byte 5
        .byte "GRAIN"
PStr1 .byte 3
        .byte "ORE"
PStr2 .byte 5
        .byte "PARTS"
PStr3 .byte 8
        .byte "MEDICINE"
PStr4 .byte 8
        .byte "LUXURIES"
PStr5 .byte 4
        .byte "FUEL"
PStr6 .byte 6
        .byte "REPAIR"
PStr7 .byte 4
        .byte "TANK"
PStr8 .byte 4
        .byte "HOLD"
PStr9 .byte 6
        .byte "SHIELD"
PStr10 .byte 3
        .byte "GUN"
PStr11 .byte 5
        .byte "DRIVE"
PStr12 .byte 7
        .byte "SCANNER"
PStr13 .byte 5
        .byte "LEAVE"
PStr14 .byte 4
        .byte "BUY "
PStr15 .byte 5
        .byte "SELL "
PStr16 .byte 4
        .byte " CR "
PStr17 .byte 5
        .byte " EACH"
PStr18 .byte 6
        .byte " HULL "
PStr19 .byte 3
        .byte "CR "
PStr20 .byte 3
        .byte " H "
PStr21 .byte 3
        .byte " F "
PStr22 .byte 23
        .byte "UP/DOWN FIRE OK LEFT NO"
PStr23 .byte 1
        .byte "/"
PStrOff
        .byte PStr0-PStrTab
        .byte PStr1-PStrTab
        .byte PStr2-PStrTab
        .byte PStr3-PStrTab
        .byte PStr4-PStrTab
        .byte PStr5-PStrTab
        .byte PStr6-PStrTab
        .byte PStr7-PStrTab
        .byte PStr8-PStrTab
        .byte PStr9-PStrTab
        .byte PStr10-PStrTab
        .byte PStr11-PStrTab
        .byte PStr12-PStrTab
        .byte PStr13-PStrTab
        .byte PStr14-PStrTab
        .byte PStr15-PStrTab
        .byte PStr16-PStrTab
        .byte PStr17-PStrTab
        .byte PStr18-PStrTab
        .byte PStr19-PStrTab
        .byte PStr20-PStrTab
        .byte PStr21-PStrTab
        .byte PStr22-PStrTab
        .byte PStr23-PStrTab
