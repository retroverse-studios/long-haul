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
PI_JOB          = 13            ; the board's job (jobs.inc)
PI_HELD         = 14            ; the jobs held, three
PI_LEAVE        = 17            ; LAUNCH (Concourse)
PI_HUB_EXCH     = 18            ; Concourse -> Exchange (pplace 1)
PI_HUB_SERV     = 19            ; Concourse -> Services / Yard (pplace 2)
PI_HUB_BAR      = 20            ; Concourse -> Bar (pplace 3)
PI_RUMOUR       = 21            ; Bar -> Buy rumour (30 CR)
PI_TALK         = 22            ; Bar -> Talk / encounter card
PI_BACK         = 23            ; Exchange / Services / Bar -> Concourse (pplace 0)
PI_N            = 24
P_LEAVE         = 13            ; LEAVE's word
PO_PRICES       = PRICES - SHIP ; offsets for StGet and StPut
PO_IMP          = IMPACTS - SHIP
PO_NEXT         = IMP_NEXT - SHIP
PRICE_TICKS     = 40            ; a price, with the ship's trades in it (test_market)
LOG_TICKS       = 46            ; a trade into the ledger (test_report)
PIC_TICKS       = 42            ; a column of the picture, 64 bytes via PicPut (~2,450 cycles)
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
P_NOCR  = 24
P_LOWCR = 25

        SUBROUTINE
PortInit
        lda #0
        sta plog
        FAR PoStart, SL_JOBS    ; (in the jobs slice, for room)
        lda #PAL_CONCOURSE
        clc
        adc pplace
        FAR PalLoad, SL_TPIC
        rts

; A = 0 in the frame's first spell (input is fresh), 1 in the second.
        SUBROUTINE
PortWork
        tax
        bne .spell2
        lda pmode
        cmp #2
        bcc .in
        bne .held
        FAR JbTake, SL_JOBS     ; a job taken, here where the stack is shallow;
        rts                     ; pmode 3 + its place
.held   sbc #3                  ; (the carry is set) and in the next frame, its line
        tax
        FAR JbHeld, SL_JOBS
        lda #0
        sta pmode
        jsr PoRight
        jmp PoRedraw
.in     lda ppic
        cmp #12
        bcc .units
        lda pstep
        cmp #6
        bcc .units
        jsr PoInput
        jmp .units
.spell2 lda ppic
        cmp #12
        bcc .units
        lda pplace
        cmp #2
        bcs .lt2
        FAR PoLight1, SL_PICS1
        jmp .units
.lt2    FAR PoLight2, SL_PICS2
.units  ldx plog                ; something was traded: into the ledger, before anything else
        beq .pics
        TIME_LEFT LOG_TICKS
        bcc .y
        dex
        txa
        FAR LgTrade, SL_LOG
        lda #0
        sta plog
        rts
.pics   lda ppic
        cmp #12
        bcs .prices
        TIME_LEFT PIC_TICKS
        bcc .y
        lda pplace
        cmp #2
        bcs .pc2
        FAR PoPic1, SL_PICS1
        rts
.pc2    FAR PoPic2, SL_PICS2
.y      rts
.prices lda pstep
        cmp #5
        beq .board
        bcs .text
        TIME_LEFT PRICE_TICKS
        bcc .y
        jmp PoPrice
.board  TIME_LEFT PRICE_TICKS    ; the board, made while docking: the item chosen
        bcc .y
        inc pstep               ; ready: the item chosen, if it is still offered
        lda pitem
        jsr PoAvail
        bcs .r
        jsr PoRight
.r      jmp PoRedraw
.text   lda qldirty
        beq .draw               ; nothing to build: QuadText turns a page, if due
        TIME_LEFT BUILD_TICKS
        bcc .x
        lda qlstate
        lsr
        bcs .draw
        jmp PoText
.draw   FAR QuadText, SL_TEXT   ; half a line drawn
.x      rts

; PoPrice: the price of good pstep today, into PRICES; when all five are in,
; the lines.
        SUBROUTINE
PoPrice lda pstep
        bne .p
        sta psells
.p      FAR PoWorld, SL_JOBS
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
        rts

; PoAvail: A = an item: the carry set if the current Port Hub place (pplace) offers it. Uses Y.
        SUBROUTINE
PoAvail ldx pplace
        beq .p0
        dex
        beq .p1
        dex
        beq .p2
        ; pplace == 3 (BAR): JOB, HELD, RUMOUR, TALK, BACK
        cmp #PI_JOB
        bcc .no
        beq .job
        cmp #PI_LEAVE
        bcc .held
        cmp #PI_RUMOUR
        bcs .yes
        bcc .no
.p0     ; pplace == 0 (CONCOURSE): LAUNCH (17), EXCHANGE (18), SERVICES (19), BAR (20)
        cmp #PI_LEAVE
        bcc .no
        cmp #PI_RUMOUR
        bcc .yes
        bcs .no
.p1     ; pplace == 1 (EXCHANGE): traded goods 0..4, BACK (23)
        cmp #PI_BACK
        beq .yes
        cmp #PI_FUEL
        bcs .no
        adc #PO_PRICES
        tay
        jsr StGet
        cmp #1
        rts
.p2     ; pplace == 2 (SERVICES / YARD): FUEL (5), REPAIR (6), upgrades (7..12), BACK (23)
        cmp #PI_BACK
        beq .yes
        cmp #PI_FUEL
        bcc .no
        cmp #PI_TANK
        bcc .yes
        cmp #PI_JOB
        bcc .up
        bcs .no
.job    ldy #JO_BOARD           ; the board's job: bit 7, there and not taken
        jsr StGet
        asl
        rts
.held   sbc #PI_HELD-1          ; a job held: its bit (the carry is clear)
        tax
        ldy #JO_AVAIL
        jsr StGet
        and PoBit,x
        cmp #1
        rts
.up     tax                     ; the upgrades: at a yard, or at Halcyon/Low Harbour, and not maxed
        cmp #PI_DRIVE
        lda pyard
        bcs .hal
        and #1
        beq .no
        bne .chkmax
.hal    and #2
        beq .no
.chkmax txa
        sec
        sbc #PI_TANK
        tax
        clc
        adc #SH_TANK
        tay
        jsr StGet
        cmp UpMax,x
        bcs .no
.yes    sec
        rts
.no     clc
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
        lsr                     ; RESET: back to Title (RESUME or NEW GAME)
        bcc .r
        lda #ROOM_TITLE
        sta nextroom
        rts
.r      lda pmode
        bne .amt
        lda btnNew
        and #2                  ; SELECT in Port: undock straight to Chart
        beq .nsel
        ldy #SH_DOCK
        lda #$FF
        jsr StPut
        lda #ROOM_CHART
        sta nextroom
        rts
.nsel   lda btnNew
        bpl .stick
        jmp PoOpen
.stick  lda joyNew
        asl                     ; right
        bcc .nr
        lda #SFX_TICK
        jsr PoSfx
        jsr PoRight
        jmp Line2Again
.nr     asl                     ; left
        bcc .x
        lda #SFX_TICK
        jsr PoSfx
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
        ldy #JO_UNITS           ; and the jobs'
        jsr StGet
        clc
        adc mk_x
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

; PoGoPlace: switch Port Hub place (A = 0..3), start picture copy, pick first item.
        SUBROUTINE
PoGoPlace
        sta pplace
        clc
        adc #PAL_CONCOURSE
        FAR PalLoad, SL_TPIC
        lda #SFX_TICK
        jsr PoSfx
        lda #0
        sta ppic
        sta pmode
        ldx pplace
        dex
        beq PoPick
        lda PoFirst+1,x
        sta pitem
        jsr PoAvail
        bcs .ok
        jsr PoRight
.ok     jmp PoRedraw
PoFirst .byte PI_HUB_EXCH, 0, PI_FUEL, PI_JOB

; PoPick: what the Exchange opens on: the first good in the hold that this world
; buys, or with none, the first it sells.
        SUBROUTINE
PoPick  lda #0
        sta pitem
.h      clc
        adc #SH_GOODS
        tay
        jsr StGet
        beq .n                  ; none held
        lda pitem
        jsr PoAvail
        bcc .n                  ; not traded here
        ldx pitem
        lda psells
        and PoBit,x
        beq .ok
.n      inc pitem
        lda pitem
        cmp #PI_FUEL
        bne .h
        ldx #0                  ; psells has only goods traded here
.b      lda psells
        and PoBit,x
        bne .x
        inx
        cpx #PI_FUEL
        bne .b
        ldx #PI_BACK
.x      stx pitem
.ok     jmp PoRedraw

; PoOpen: fire on an item: hub places switch room; LAUNCH leaves; else trade/job/bar.
        SUBROUTINE
PoOpen  lda pitem
        cmp #PI_LEAVE
        bne .hub
        ldy #SH_DOCK            ; LAUNCH: back to the quadrant, the ship in space
        lda #$FF
        jsr StPut
        lda #1
        sta arrive
        lda #ROOM_QUAD
        sta nextroom
        rts
.hub    cmp #PI_HUB_EXCH
        bne .hs
        lda #1
        jmp PoGoPlace
.hs     cmp #PI_HUB_SERV
        bne .hb
        lda #2
        jmp PoGoPlace
.hb     cmp #PI_HUB_BAR
        bne .hbk
        lda #3
        jmp PoGoPlace
.hbk    cmp #PI_BACK
        bne .o
        lda #0
        jmp PoGoPlace
.o      cmp #PI_RUMOUR
        bcs .baract
        cmp #PI_JOB
        bcc .trade
        bne .x                  ; a job held: nothing to do
        jmp .jobopen
.baract sec                     ; PI_RUMOUR (21) -> A=0, PI_TALK (22) -> A=1
        sbc #PI_RUMOUR
        FAR CardStartBar, SL_CARD
        lda #ROOM_CARD
        sta nextroom
        rts
.jobopen
        jsr PoUsed              ; the board's job: can it be taken? Room for it,
        sta mk_t                ; and fewer than three held
        jsr PoHoldMax
        sec
        sbc mk_t
        sta mk_t
        lda #0
        sta pmax
        ldy #JO_AVAIL
        jsr StGet
        and #7
        cmp #7
        beq .open
        ldy #JO_BOARD+1
        jsr StGet
        cmp mk_t
        beq .fit
        bcs .open
.fit    inc pmax
.open   lda pmax
        sta pn
        lda #1
        sta pmode
        jmp PoRedraw
.x      rts
.trade  lda #1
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
.do     lda #SFX_TRADE
        jsr PoSfx
        lda pitem
        cmp #PI_JOB
        bne .notjob
        lda #2                  ; taken next frame (PortWork)
        sta pmode
        rts
.notjob ldx pitem
        inx
        stx plog
        jsr PoCredit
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
.imp    FAR PoImpact, SL_JOBS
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
        lda pitem               ; if now maxed, step off it cleanly
        jsr PoAvail
        bcs .ur
        jsr PoRight
.ur     jmp PoRedraw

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

PoSfx   FAR AudioPlay, SL_AUDIO
        rts

; ------------------------------------------------------------------ the port's text
; PoText: prepare half-line window, run TxtPage (SL_TEXT), PoBuild (SL_PTEXT),
; TxtEnd (SL_TEXT), and pad. Zero nested FarCalls.
        SUBROUTINE
PoText  lda qlstate             ; the window: lfrom to lend, tptr = qbuf - lfrom
        and #2
        beq .h
        lda #12
.h      sta lfrom
        clc
        adc #12
        sta lend
        lda #<[qbuf+12]
        sec
        sbc lend
        sta tptr
        lda #>qbuf
        sta tptr+1
        lda qldirty             ; the second page's window, if it is its turn
        and #1
        bne .b
        lda #2
.b      FAR TxtPage, SL_TEXT
        FAR PoBuild, SL_PTEXT   ; returns final column in X
        stx pt+1
        lda qldirty
        and #1
        bne .lb
        lda #2
.lb     FAR TxtEnd, SL_TEXT
        ldy pt+1
        bcs .keep
        rts                     ; no second page after all: built again
.keep   tya                     ; spaces to the half's end, if it is not full
        sec
        sbc lfrom
        bcc .sp
        cmp #12
        bcs .full
.sp     clc
        lda lfrom
        adc #12
        jsr TxtPad
.full   lda qlstate
        ora #1
        sta qlstate
        rts

PoBit   .byte 1, 2, 4, 8, 16
FuelPrice .byte FUEL_PRICE_1, FUEL_PRICE_2, FUEL_PRICE_3, FUEL_PRICE_4
        .byte FUEL_PRICE_5, FUEL_PRICE_6, FUEL_PRICE_7, FUEL_PRICE_8
UpCostLo .byte <UP_TANK_COST, <UP_HOLD_COST, <UP_SHIELD_COST, <UP_GUN_COST, <UP_DRIVE_COST, <UP_SCANNER_COST
UpCostHi .byte >UP_TANK_COST, >UP_HOLD_COST, >UP_SHIELD_COST, >UP_GUN_COST, >UP_DRIVE_COST, >UP_SCANNER_COST
UpMax   .byte UP_TANK_MAX, UP_HOLD_MAX, UP_SHIELD_MAX, UP_GUN_MAX, UP_DRIVE_MAX, UP_SCANNER_MAX
