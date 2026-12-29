; The port's text builder and strings, in a paired slice (SL_PTEXT).
; Called from port.inc (PortWork) via FarCall, with lfrom, lend, tptr already
; set up (after TxtPage). Returns the final column in X (for TxtEnd).
; Never makes a FarCall of its own, keeping the stack shallow.

; PoBuild: build half a line into qbuf (window lfrom..lend at tptr).
; Out: X = final column Y.
        SUBROUTINE
PoBuild ldy #0
        lda qldirty
        lsr
        bcs .l1
        lsr
        bcc .x
        jmp .l2
.x      ldx #0
        rts

.l1     lda pmode
        beq .state
        jmp .amt
.state  lda #P_CR               ; CR 400 H 0/20 F 20/20
        jsr PtStr
        ldx #SH_CREDIT
        jsr PtGet
        sta mw
        ldx #SH_CREDIT+1
        jsr PtGet
        sta mw+1
        jsr TxtU16
        lda #P_H
        jsr PtStr
        sty pt+1
        jsr PtUsed
        ldy pt+1
        jsr TxtU8
        tya                     ; the left half full: the rest is not needed
        sec
        sbc lfrom
        bcc .more
        cmp #12
        bcc .more
        jmp .done
.more   lda #P_SLASH
        jsr PtStr
        sty pt+1
        jsr PtHoldMax
        ldy pt+1
        jsr TxtU8
        lda #P_F
        jsr PtStr
        lda fuel
        jsr TxtU8
        lda #P_SLASH
        jsr PtStr
        sty pt+1
        jsr PtFuelMax
        ldy pt+1
        jsr TxtU8
        jmp .done

.amt    lda pitem               ; BUY 12 GRAIN CR 168, REPAIR 5 CR 40, BUY TANK CR 300
        cmp #PI_JOB
        bne .amt2
        lda #L_FULL1            ; the board's job in full
.job    asl                     ; a job line, as made while docking: mw at it,
        asl                     ; 48 letters a line
        asl
        asl
        sta t0
        asl
        adc t0
        sta mw
        lda #>[JB_LINES+$F000]
        adc #0
        sta mw+1
        ldy lfrom
.jl     jsr StRead
        jsr TxtPut
        tya
        sec
        sbc lfrom
        cmp #12
        bcc .jl
        sty t0                  ; a second page, if it starts with a letter:
        ldy #24                 ; the line is long (TxtEnd sees past 24)
        jsr StRead
        ldy t0
        cmp #' 
        beq .jd
        cpy #25
        bcs .jd
        ldy #25
.jd     jmp .done
.amt2   cmp #PI_REPAIR
        beq .rep1
        jsr PtVerb
        lda pitem
        cmp #PI_TANK
        bcs .nm
        lda pn
        jsr TxtU8
        lda #' 
        jsr TxtPut
.nm     lda pitem
        jsr PtStr
        jmp .cr
.rep1   jsr PtStr
        lda #' 
        jsr TxtPut
        lda pn
        jsr TxtU8
.cr     lda #P_CRS
        jsr PtStr
        lda pval
        sta mw
        lda pval+1
        sta mw+1
        jsr TxtU16
        jmp .done

.l2     lda pitem
        cmp #PI_JOB
        bcc .l2b
        cmp #PI_LEAVE
        bcs .l2b
        ldx pmode               ; a job: its line, or the board's in full
        beq .browse
        lda #L_FULL2
        ldx pmax
        bne .jb
        lda #L_NOROOM
        bne .jb
.browse sbc #PI_JOB-L_BOARD-1   ; the carry is clear: item - 9
.jb     jmp .job
.l2b    lda pmode
        beq .item
        lda #P_HELP
        ldx pitem
        cpx #PI_TANK
        bcc .l2p
        ldx pmax
        bne .l2p
        lda #P_LOWCR            ; unaffordable upgrade: say why
.l2p    jsr PtStr
        jmp .done
.item   lda #'>                 ; > EXCHANGE, > BUY GRAIN CR 14, > REPAIR CR 8 HULL 15/20
        jsr TxtPut
        lda #' 
        jsr TxtPut
        lda pitem
        cmp #PI_LEAVE
        bcc .nlv
        jmp .hubtxt
.nlv    cmp #PI_REPAIR
        bne .nrp
        jmp .rp
.nrp    cmp #PI_TANK
        bcs .upitem
        jsr PtVerb
        lda pitem
        jsr PtStr
        lda #P_CRS
        jsr PtStr
        lda pitem
        cmp #PI_FUEL
        bcc .gp
        sty pt+1                ; fuel: each
        jsr PtEach
        ldy pt+1
        jsr TxtU8
        lda #P_EACH
        jsr PtStr
        jmp .done
.gp     clc                     ; a good: its price
        adc #PO_PRICES
        tax
        jsr PtGet
        jsr TxtU8
        jmp .done
.upitem sty mk_r                ; an upgrade: "> BUY X CR N" or "> X CR N NO CR"
        jsr PtUpCost
        ldy #SH_CREDIT
        jsr StGet
        sta pt
        iny
        jsr StGet
        sta pt+1
        lda pt
        cmp mw
        lda pt+1
        sbc mw+1
        ldy mk_r
        php                     ; carry set if affordable
        bcc .upnm
        lda #P_BUY
        jsr PtStr
.upnm   lda pitem
        jsr PtStr
        lda #P_CRS
        jsr PtStr
        jsr TxtU16
        plp
        bcs .done
        lda #P_NOCR
        jsr PtStr
        jmp .done
.rp     jsr PtStr
        lda #P_CRS
        jsr PtStr
        lda #REPAIR_PRICE
        jsr TxtU8
        lda #P_HULL
        jsr PtStr
        ldx #SH_HULL
        jsr PtGet
        jsr TxtU8
        lda #P_SLASH
        jsr PtStr
        lda #HULL_MAX
        jsr TxtU8
        jmp .done
.hubtxt sec                     ; PI_LEAVE (17)..PI_BACK (23): Port Hub & Bar strings
        sbc #PI_LEAVE
        cmp #2                  ; PI_HUB_SERV: show YARD if pyard != 0
        bne .hs1
        ldx pyard
        beq .hs1
        lda #7                  ; "YARD"
.hs1    jsr PtHubStr
        jmp .done
.lv     lda #P_LEAVE
        jsr PtStr
.done   tya
        tax                     ; return column Y in X for TxtEnd
        rts

; Local helpers for SL_PTEXT (no nested FarCall).
        SUBROUTINE
PtVerb  lda pitem
        cmp #PI_FUEL
        bcs .buy
        tax
        lda psells
        and PtBit,x
        bne .buy
        lda #P_SELL
        jmp PtStr
.buy    lda #P_BUY
        jmp PtStr

        SUBROUTINE
PtGet   sty mk_r
        txa
        tay
        jsr StGet
        ldy mk_r
        rts

        SUBROUTINE
PtFuelMax
        ldy #SH_TANK
        jsr StGet
        beq .n
        lda #TANK_UP
.n      clc
        adc #FUEL_MAX
        rts

        SUBROUTINE
PtHoldMax
        ldy #SH_HOLD
        jsr StGet
        beq .h
        lda #HOLD_UP
.h      clc
        adc #HOLD_MAX
        rts

        SUBROUTINE
PtUsed  lda #0
        sta mk_x
        ldy #SH_GOODS
.l      jsr StGet
        clc
        adc mk_x
        sta mk_x
        iny
        cpy #SH_GOODS+5
        bne .l
        ldy #JO_UNITS
        jsr StGet
        clc
        adc mk_x
        rts

        SUBROUTINE
PtEach  ldx qsel
        lda qr_kt,x
        lsr
        lsr
        lsr
        and #7
        tax
        lda PtFuelPrice,x
        rts

        SUBROUTINE
PtUpCost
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
        adc PtUpCostLo,x
        sta mw
        lda mw+1
        adc PtUpCostHi,x
        sta mw+1
        dey
        bne .t
        rts

        SUBROUTINE
PtStr   tax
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

PtBit   .byte 1, 2, 4, 8, 16
PtFuelPrice .byte FUEL_PRICE_1, FUEL_PRICE_2, FUEL_PRICE_3, FUEL_PRICE_4
        .byte FUEL_PRICE_5, FUEL_PRICE_6, FUEL_PRICE_7, FUEL_PRICE_8
PtUpCostLo .byte <UP_TANK_COST, <UP_HOLD_COST, <UP_SHIELD_COST, <UP_GUN_COST, <UP_DRIVE_COST, <UP_SCANNER_COST
PtUpCostHi .byte >UP_TANK_COST, >UP_HOLD_COST, >UP_SHIELD_COST, >UP_GUN_COST, >UP_DRIVE_COST, >UP_SCANNER_COST

PStrTab
PStr0   .byte 5
        .byte "GRAIN"
PStr1   .byte 3
        .byte "ORE"
PStr2   .byte 5
        .byte "PARTS"
PStr3   .byte 8
        .byte "MEDICINE"
PStr4   .byte 8
        .byte "LUXURIES"
PStr5   .byte 4
        .byte "FUEL"
PStr6   .byte 6
        .byte "REPAIR"
PStr7   .byte 4
        .byte "TANK"
PStr8   .byte 4
        .byte "HOLD"
PStr9   .byte 6
        .byte "SHIELD"
PStr10  .byte 3
        .byte "GUN"
PStr11  .byte 5
        .byte "DRIVE"
PStr12  .byte 7
        .byte "SCANNER"
PStr13  .byte 5
        .byte "LEAVE"
PStr14  .byte 4
        .byte "BUY "
PStr15  .byte 5
        .byte "SELL "
PStr16  .byte 4
        .byte " CR "
PStr17  .byte 5
        .byte " EACH"
PStr18  .byte 6
        .byte " HULL "
PStr19  .byte 3
        .byte "CR "
PStr20  .byte 3
        .byte " H "
PStr21  .byte 3
        .byte " F "
PStr22  .byte 23
        .byte "UP/DOWN FIRE OK LEFT NO"
PStr23  .byte 1
        .byte "/"
PStr24  .byte 6
        .byte " NO CR"
PStr25  .byte 18
        .byte "NOT ENOUGH CREDITS"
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
        .byte PStr24-PStrTab
        .byte PStr25-PStrTab
        IF (* - PStrTab) > 255
            ECHO "PStrTab exceeds 255 bytes"
            ERR
        ENDIF

; PtHubStr: A = hub string index (0=LAUNCH, 1=EXCHANGE, 2=SERVICES, 3=BAR,
; 4=RUMOUR CR 30, 5=TALK AT BAR, 6=BACK TO CONCOURSE, 7=YARD).
        SUBROUTINE
PtHubStr
        tax
        lda PHubOff,x
        tax
        lda PHubTab,x
        sta t0
.l      inx
        lda PHubTab,x
        jsr TxtPut
        dec t0
        bne .l
        rts
PHubTab
PH0     .byte 6,"LAUNCH"
PH1     .byte 8,"EXCHANGE"
PH2     .byte 8,"SERVICES"
PH3     .byte 3,"BAR"
PH4     .byte 12,"RUMOUR CR 30"
PH5     .byte 11,"TALK AT BAR"
PH6     .byte 17,"BACK TO CONCOURSE"
PH7     .byte 4,"YARD"
PHubOff .byte PH0-PHubTab, PH1-PHubTab, PH2-PHubTab, PH3-PHubTab
        .byte PH4-PHubTab, PH5-PHubTab, PH6-PHubTab, PH7-PHubTab
