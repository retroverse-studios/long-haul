; ------------------------------------------------------------------ port pictures 2
; Slice SL_PICS2: YardPic (place 2: Services/Hangar) and BarPic
; (place 3: Spaceport Bar/Cantina), plus column copy and animated light.

        include "port_pic2.inc"

; PoPic2: copy column ppic of place pplace (2=YardPic, 3=BarPic) into RAM_PIC.
        SUBROUTINE
PoPic2  ldx ppic
        lda P2ColLo,x
        sta wp
        lda P2ColHi,x
        sta wp+1
        lda pplace
        cmp #3
        beq .bar
        lda P2YardLo,x
        sta tptr
        lda P2YardHi,x
        sta tptr+1
        jmp .go
.bar    lda P2BarLo,x
        sta tptr
        lda P2BarHi,x
        sta tptr+1
.go     ldy #63
.cl     lda (tptr),y
        jsr PicPut
        dey
        bpl .cl
        inc ppic
        rts

; PoLight2: animated light for place 2 (welding spark) or 3 (neon BAR sign).
        SUBROUTINE
PoLight2
        lda pplace
        cmp #3
        beq .bar
        lda #<(COL0+WOFF+L2_COL/3*$100+L2_COL%3*81)
        sta wp
        lda #>(COL0+WOFF+L2_COL/3*$100+L2_COL%3*81)
        sta wp+1
        lda frame
        and #$08
        beq .out2
        lda #L2_BITS
.out2   ldy #79-L2_TOP
.l2     jsr PicPut
        dey
        cpy #79-L2_TOP-L2_ROWS
        bne .l2
        rts
.bar    lda #<(COL0+WOFF+L3_COL/3*$100+L3_COL%3*81)
        sta wp
        lda #>(COL0+WOFF+L3_COL/3*$100+L3_COL%3*81)
        sta wp+1
        lda frame
        and #$20
        beq .out3
        lda #L3_BITS
.out3   ldy #79-L3_TOP
.l3     jsr PicPut
        dey
        cpy #79-L3_TOP-L3_ROWS
        bne .l3
        ; Rolling neon rainbow across Spaceport Bar top neon bands (Zones 13..10)
        lda #<(ROWCOL+WOFF)
        sta wp
        lda #>(ROWCOL+WOFF)
        sta wp+1
        lda frame
        lsr
        lsr
        lsr
        and #7
        sta t0
        ldy #13
.rb     lda t0
        and #7
        tax
        lda P2NeonC,x
        jsr PicPut
        inc t0
        dey
        cpy #9
        bne .rb
        rts
P2NeonC .byte $5C, $6C, $8E, $9E, $CE, $1E, $3C, $4C

P2ColLo .byte <(COL0+WOFF+16), <(COL1+WOFF+16), <(COL2+WOFF+16), <(COL3+WOFF+16)
        .byte <(COL4+WOFF+16), <(COL5+WOFF+16), <(COL6+WOFF+16), <(COL7+WOFF+16)
        .byte <(COL8+WOFF+16), <(COL9+WOFF+16), <(COL10+WOFF+16), <(COL11+WOFF+16)
P2ColHi .byte >(COL0+WOFF+16), >(COL1+WOFF+16), >(COL2+WOFF+16), >(COL3+WOFF+16)
        .byte >(COL4+WOFF+16), >(COL5+WOFF+16), >(COL6+WOFF+16), >(COL7+WOFF+16)
        .byte >(COL8+WOFF+16), >(COL9+WOFF+16), >(COL10+WOFF+16), >(COL11+WOFF+16)
P2YardLo .byte <(YardPic), <(YardPic+64), <(YardPic+128), <(YardPic+192), <(YardPic+256), <(YardPic+320)
         .byte <(YardPic+384), <(YardPic+448), <(YardPic+512), <(YardPic+576), <(YardPic+640), <(YardPic+704)
P2YardHi .byte >(YardPic), >(YardPic+64), >(YardPic+128), >(YardPic+192), >(YardPic+256), >(YardPic+320)
         .byte >(YardPic+384), >(YardPic+448), >(YardPic+512), >(YardPic+576), >(YardPic+640), >(YardPic+704)
P2BarLo  .byte <(BarPic), <(BarPic+64), <(BarPic+128), <(BarPic+192), <(BarPic+256), <(BarPic+320)
         .byte <(BarPic+384), <(BarPic+448), <(BarPic+512), <(BarPic+576), <(BarPic+640), <(BarPic+704)
P2BarHi  .byte >(BarPic), >(BarPic+64), >(BarPic+128), >(BarPic+192), >(BarPic+256), >(BarPic+320)
         .byte >(BarPic+384), >(BarPic+448), >(BarPic+512), >(BarPic+576), >(BarPic+640), >(BarPic+704)
