; ------------------------------------------------------------------ scene pictures 1
; Slice SL_SPICS1: 96x48 cut scenes 0..2 (Wreck, Beacon, Edge) + column copy & light.

        include "scene_pic1.inc"

SPIC_WRECK  = 0
SPIC_BEACON = 1
SPIC_EDGE   = 2
SPIC_SEAL   = 3
SPIC_OPEN   = 4

; ScPic1: copy column spic (0..11, 48 bytes) of picture spicid (0..2) into RAM_PIC.
        SUBROUTINE
ScPic1  ldx spic
        lda S1ColLo,x
        sta wp
        lda S1ColHi,x
        sta wp+1
        lda spicid
        beq .p0
        cmp #1
        beq .p1
        lda S1EdgeLo,x
        sta tptr
        lda S1EdgeHi,x
        sta tptr+1
        jmp .copy
.p0     lda S1WrkLo,x
        sta tptr
        lda S1WrkHi,x
        sta tptr+1
        jmp .copy
.p1     lda S1BcnLo,x
        sta tptr
        lda S1BcnHi,x
        sta tptr+1
.copy   ldy #47
.l      lda (tptr),y
        jsr PicPut
        dey
        bpl .l
        inc spic
        rts

; ScLight1: animate the cut scene's light (spicid 0..2).
        SUBROUTINE
ScLight1
        ldx spicid
        lda S1LtLo,x
        sta wp
        lda S1LtHi,x
        sta wp+1
        lda frame
        and S1LtMask,x
        beq .off
        lda S1LtBits,x
.off    sta t0
        lda S1LtEnd,x
        sta r0
        ldy S1LtStart,x
.l      lda t0
        jsr PicPut
        dey
        cpy r0
        bne .l
        rts

S1ColLo .byte <(COL0+WOFF+32), <(COL1+WOFF+32), <(COL2+WOFF+32), <(COL3+WOFF+32)
        .byte <(COL4+WOFF+32), <(COL5+WOFF+32), <(COL6+WOFF+32), <(COL7+WOFF+32)
        .byte <(COL8+WOFF+32), <(COL9+WOFF+32), <(COL10+WOFF+32), <(COL11+WOFF+32)
S1ColHi .byte >(COL0+WOFF+32), >(COL1+WOFF+32), >(COL2+WOFF+32), >(COL3+WOFF+32)
        .byte >(COL4+WOFF+32), >(COL5+WOFF+32), >(COL6+WOFF+32), >(COL7+WOFF+32)
        .byte >(COL8+WOFF+32), >(COL9+WOFF+32), >(COL10+WOFF+32), >(COL11+WOFF+32)

S1WrkLo .byte <(ScPicWreck+0*48), <(ScPicWreck+1*48), <(ScPicWreck+2*48), <(ScPicWreck+3*48)
        .byte <(ScPicWreck+4*48), <(ScPicWreck+5*48), <(ScPicWreck+6*48), <(ScPicWreck+7*48)
        .byte <(ScPicWreck+8*48), <(ScPicWreck+9*48), <(ScPicWreck+10*48), <(ScPicWreck+11*48)
S1WrkHi .byte >(ScPicWreck+0*48), >(ScPicWreck+1*48), >(ScPicWreck+2*48), >(ScPicWreck+3*48)
        .byte >(ScPicWreck+4*48), >(ScPicWreck+5*48), >(ScPicWreck+6*48), >(ScPicWreck+7*48)
        .byte >(ScPicWreck+8*48), >(ScPicWreck+9*48), >(ScPicWreck+10*48), >(ScPicWreck+11*48)

S1BcnLo .byte <(ScPicBeacon+0*48), <(ScPicBeacon+1*48), <(ScPicBeacon+2*48), <(ScPicBeacon+3*48)
        .byte <(ScPicBeacon+4*48), <(ScPicBeacon+5*48), <(ScPicBeacon+6*48), <(ScPicBeacon+7*48)
        .byte <(ScPicBeacon+8*48), <(ScPicBeacon+9*48), <(ScPicBeacon+10*48), <(ScPicBeacon+11*48)
S1BcnHi .byte >(ScPicBeacon+0*48), >(ScPicBeacon+1*48), >(ScPicBeacon+2*48), >(ScPicBeacon+3*48)
        .byte >(ScPicBeacon+4*48), >(ScPicBeacon+5*48), >(ScPicBeacon+6*48), >(ScPicBeacon+7*48)
        .byte >(ScPicBeacon+8*48), >(ScPicBeacon+9*48), >(ScPicBeacon+10*48), >(ScPicBeacon+11*48)

S1EdgeLo .byte <(ScPicEdge+0*48), <(ScPicEdge+1*48), <(ScPicEdge+2*48), <(ScPicEdge+3*48)
         .byte <(ScPicEdge+4*48), <(ScPicEdge+5*48), <(ScPicEdge+6*48), <(ScPicEdge+7*48)
         .byte <(ScPicEdge+8*48), <(ScPicEdge+9*48), <(ScPicEdge+10*48), <(ScPicEdge+11*48)
S1EdgeHi .byte >(ScPicEdge+0*48), >(ScPicEdge+1*48), >(ScPicEdge+2*48), >(ScPicEdge+3*48)
         .byte >(ScPicEdge+4*48), >(ScPicEdge+5*48), >(ScPicEdge+6*48), >(ScPicEdge+7*48)
         .byte >(ScPicEdge+8*48), >(ScPicEdge+9*48), >(ScPicEdge+10*48), >(ScPicEdge+11*48)

S1LtLo    .byte <(COL0+WOFF+SL0_COL/3*$100+SL0_COL%3*81)
          .byte <(COL0+WOFF+SL1_COL/3*$100+SL1_COL%3*81)
          .byte <(COL0+WOFF+SL2_COL/3*$100+SL2_COL%3*81)
S1LtHi    .byte >(COL0+WOFF+SL0_COL/3*$100+SL0_COL%3*81)
          .byte >(COL0+WOFF+SL1_COL/3*$100+SL1_COL%3*81)
          .byte >(COL0+WOFF+SL2_COL/3*$100+SL2_COL%3*81)
S1LtMask  .byte $10, $08, $08
S1LtBits  .byte SL0_BITS, SL1_BITS, SL2_BITS
S1LtStart .byte 79-SL0_TOP, 79-SL1_TOP, 79-SL2_TOP
S1LtEnd   .byte 79-SL0_TOP-SL0_ROWS, 79-SL1_TOP-SL1_ROWS, 79-SL2_TOP-SL2_ROWS
