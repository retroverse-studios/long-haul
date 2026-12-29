; ------------------------------------------------------------------ scene pictures 2
; Slice SL_SPICS2: 96x48 ending cut scenes 3..4 (Seal, Open) + column copy & light.

        include "scene_pic2.inc"

; ScPic2: copy column spic (0..11, 48 bytes) of ending picture spicid (3=Seal, 4=Open).
        SUBROUTINE
ScPic2  ldx spic
        lda S2ColLo,x
        sta wp
        lda S2ColHi,x
        sta wp+1
        lda spicid
        cmp #SPIC_OPEN
        beq .p4
        lda S2SealLo,x
        sta tptr
        lda S2SealHi,x
        sta tptr+1
        jmp .copy
.p4     lda S2OpenLo,x
        sta tptr
        lda S2OpenHi,x
        sta tptr+1
.copy   ldy #47
.l      lda (tptr),y
        jsr PicPut
        dey
        bpl .l
        inc spic
        rts

; ScLight2: animate the ending scene's light (spicid 3 or 4).
        SUBROUTINE
ScLight2
        lda spicid
        sec
        sbc #3
        tax
        lda S2LtLo,x
        sta wp
        lda S2LtHi,x
        sta wp+1
        lda frame
        and S2LtMask,x
        beq .off
        lda S2LtBits,x
.off    sta t0
        lda S2LtEnd,x
        sta r0
        ldy S2LtStart,x
.l      lda t0
        jsr PicPut
        dey
        cpy r0
        bne .l
        rts

S2ColLo .byte <(COL0+WOFF+32), <(COL1+WOFF+32), <(COL2+WOFF+32), <(COL3+WOFF+32)
        .byte <(COL4+WOFF+32), <(COL5+WOFF+32), <(COL6+WOFF+32), <(COL7+WOFF+32)
        .byte <(COL8+WOFF+32), <(COL9+WOFF+32), <(COL10+WOFF+32), <(COL11+WOFF+32)
S2ColHi .byte >(COL0+WOFF+32), >(COL1+WOFF+32), >(COL2+WOFF+32), >(COL3+WOFF+32)
        .byte >(COL4+WOFF+32), >(COL5+WOFF+32), >(COL6+WOFF+32), >(COL7+WOFF+32)
        .byte >(COL8+WOFF+32), >(COL9+WOFF+32), >(COL10+WOFF+32), >(COL11+WOFF+32)

S2SealLo .byte <(ScPicSeal+0*48), <(ScPicSeal+1*48), <(ScPicSeal+2*48), <(ScPicSeal+3*48)
         .byte <(ScPicSeal+4*48), <(ScPicSeal+5*48), <(ScPicSeal+6*48), <(ScPicSeal+7*48)
         .byte <(ScPicSeal+8*48), <(ScPicSeal+9*48), <(ScPicSeal+10*48), <(ScPicSeal+11*48)
S2SealHi .byte >(ScPicSeal+0*48), >(ScPicSeal+1*48), >(ScPicSeal+2*48), >(ScPicSeal+3*48)
         .byte >(ScPicSeal+4*48), >(ScPicSeal+5*48), >(ScPicSeal+6*48), >(ScPicSeal+7*48)
         .byte >(ScPicSeal+8*48), >(ScPicSeal+9*48), >(ScPicSeal+10*48), >(ScPicSeal+11*48)

S2OpenLo .byte <(ScPicOpen+0*48), <(ScPicOpen+1*48), <(ScPicOpen+2*48), <(ScPicOpen+3*48)
         .byte <(ScPicOpen+4*48), <(ScPicOpen+5*48), <(ScPicOpen+6*48), <(ScPicOpen+7*48)
         .byte <(ScPicOpen+8*48), <(ScPicOpen+9*48), <(ScPicOpen+10*48), <(ScPicOpen+11*48)
S2OpenHi .byte >(ScPicOpen+0*48), >(ScPicOpen+1*48), >(ScPicOpen+2*48), >(ScPicOpen+3*48)
         .byte >(ScPicOpen+4*48), >(ScPicOpen+5*48), >(ScPicOpen+6*48), >(ScPicOpen+7*48)
         .byte >(ScPicOpen+8*48), >(ScPicOpen+9*48), >(ScPicOpen+10*48), >(ScPicOpen+11*48)

S2LtLo    .byte <(COL0+WOFF+SL3_COL/3*$100+SL3_COL%3*81)
          .byte <(COL0+WOFF+SL4_COL/3*$100+SL4_COL%3*81)
S2LtHi    .byte >(COL0+WOFF+SL3_COL/3*$100+SL3_COL%3*81)
          .byte >(COL0+WOFF+SL4_COL/3*$100+SL4_COL%3*81)
S2LtMask  .byte $20, $08
S2LtBits  .byte SL3_BITS, SL4_BITS
S2LtStart .byte 79-SL3_TOP, 79-SL4_TOP
S2LtEnd   .byte 79-SL3_TOP-SL3_ROWS, 79-SL4_TOP-SL4_ROWS
