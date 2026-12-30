; ------------------------------------------------------------------ port pictures 1
; Slice SL_PICS1: PortPic (place 0: Concourse/Docking Pad) and ExchPic
; (place 1: Exchange Market Hall), plus column copy and animated light.

        include "port_pic1.inc"

; PoPic1: copy column ppic of place pplace (0=PortPic, 1=ExchPic) into RAM_PIC.
        SUBROUTINE
PoPic1  ldx ppic
        lda P1ColLo,x
        sta wp
        lda P1ColHi,x
        sta wp+1
        lda pplace
        bne .ex
        lda P1PortLo,x
        sta tptr
        lda P1PortHi,x
        sta tptr+1
        jmp .go
.ex     lda P1ExchLo,x
        sta tptr
        lda P1ExchHi,x
        sta tptr+1
.go     ldy #63
.cl     lda (tptr),y
        jsr PicPut
        dey
        bpl .cl
        inc ppic
        rts

; PoLight1: animated light for place 0 (diegetic relay beacon) or 1 (exchange ticker).
        SUBROUTINE
PoLight1
        lda pplace
        bne .ex
        lda #<(COL0+WOFF+L0_COL/3*$100+L0_COL%3*81)
        sta wp
        lda #>(COL0+WOFF+L0_COL/3*$100+L0_COL%3*81)
        sta wp+1
        ; Diegetic beacon: brisk in Concord (<=4 from H-9), slow in dark Drift,
        ; rapid if Lantern Reach (LIT bit 4) is lit.
        ldy #LIT-SHIP
        jsr StGet
        and #$10
        bne .fast
        lda shipx
        sec
        sbc #CONCORD_X
        bcs .dx
        eor #$FF
        adc #1
.dx     sta pt
        lda shipy
        sec
        sbc #CONCORD_Y
        bcs .dy
        eor #$FF
        adc #1
.dy     cmp pt
        bcs .dm
        lda pt
.dm     cmp #CONCORD_REACH+1
        bcs .slow
        lda #$10                ; Concord: steady brisk blink
        bne .chk
.fast   lda #$08                ; Lantern Reach lit: rapid telemetry pulse
        bne .chk
.slow   lda #$40                ; Drift: slow lonely blink
.chk    and frame
        beq .out0
        lda #L0_BITS
.out0   ldy #79-L0_TOP
.l0     jsr PicPut
        dey
        cpy #79-L0_TOP-L0_ROWS
        bne .l0
        ; Subtle city skyline shimmer on Concourse Zone 10 (amber/gold/cyan)
        lda #<(ROWCOL+WOFF)
        sta wp
        lda #>(ROWCOL+WOFF)
        sta wp+1
        lda frame
        lsr
        lsr
        lsr
        lsr
        and #3
        tax
        lda P1CityC,x
        ldy #10
        jmp PicPut
P1CityC .byte $1E, $2E, $9E, $1E
.ex     lda #<(COL0+WOFF+L1_COL/3*$100+L1_COL%3*81)
        sta wp
        lda #>(COL0+WOFF+L1_COL/3*$100+L1_COL%3*81)
        sta wp+1
        lda frame
        and #$10
        beq .out1
        lda #L1_BITS
.out1   ldy #79-L1_TOP
.l1     jsr PicPut
        dey
        cpy #79-L1_TOP-L1_ROWS
        bne .l1
        rts

P1ColLo .byte <(COL0+WOFF+16), <(COL1+WOFF+16), <(COL2+WOFF+16), <(COL3+WOFF+16)
        .byte <(COL4+WOFF+16), <(COL5+WOFF+16), <(COL6+WOFF+16), <(COL7+WOFF+16)
        .byte <(COL8+WOFF+16), <(COL9+WOFF+16), <(COL10+WOFF+16), <(COL11+WOFF+16)
P1ColHi .byte >(COL0+WOFF+16), >(COL1+WOFF+16), >(COL2+WOFF+16), >(COL3+WOFF+16)
        .byte >(COL4+WOFF+16), >(COL5+WOFF+16), >(COL6+WOFF+16), >(COL7+WOFF+16)
        .byte >(COL8+WOFF+16), >(COL9+WOFF+16), >(COL10+WOFF+16), >(COL11+WOFF+16)
P1PortLo .byte <(PortPic), <(PortPic+64), <(PortPic+128), <(PortPic+192), <(PortPic+256), <(PortPic+320)
         .byte <(PortPic+384), <(PortPic+448), <(PortPic+512), <(PortPic+576), <(PortPic+640), <(PortPic+704)
P1PortHi .byte >(PortPic), >(PortPic+64), >(PortPic+128), >(PortPic+192), >(PortPic+256), >(PortPic+320)
         .byte >(PortPic+384), >(PortPic+448), >(PortPic+512), >(PortPic+576), >(PortPic+640), >(PortPic+704)
P1ExchLo .byte <(ExchPic), <(ExchPic+64), <(ExchPic+128), <(ExchPic+192), <(ExchPic+256), <(ExchPic+320)
         .byte <(ExchPic+384), <(ExchPic+448), <(ExchPic+512), <(ExchPic+576), <(ExchPic+640), <(ExchPic+704)
P1ExchHi .byte >(ExchPic), >(ExchPic+64), >(ExchPic+128), >(ExchPic+192), >(ExchPic+256), >(ExchPic+320)
         .byte >(ExchPic+384), >(ExchPic+448), >(ExchPic+512), >(ExchPic+576), >(ExchPic+640), >(ExchPic+704)
