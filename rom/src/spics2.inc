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

; ScWildRow: build row A (0=title, 1=reward) of SC_WILD_SITE (scarg 0..10) into sbuf.
        SUBROUTINE
ScWildRow
        sta ga
        ldy #0
        ldx scarg
        lda WildLo,x
        sta mw
        lda WildHi,x
        sta mw+1
        sty r0
        lda (mw),y
        sta t0
        lda ga
        beq .s0
        ldy t0
        iny
        lda (mw),y
        sta t0
        sty r1
        jmp .l
.s0     sty r1
.l      inc r1
        ldy r1
        lda (mw),y
        ldy r0
        jsr TxtPut
        sty r0
        dec t0
        bne .l
        ldy r0
        lda #24
        jmp TxtPad

WP0  .byte 21,"CHANDLERY C-8 SALVAGE", 23,"SCAVENGED +2 PARTS +5XP"
WP1  .byte 19,"COLDWELL G-14 VAULT",   23,"CRACKED SAFE +60CR +5XP"
WP2  .byte 18,"SHALE N-12 BELT",       21,"SCOOPED +3 ORE  +5 XP"
WP3  .byte 21,"ORCHARD B-15 WILD FRM", 23,"HARVESTED +3 GRAIN +5XP"
WP4  .byte 18,"PILGRIM'S REST O-8",    23,"ORRY REMEMBERS!  +15 XP"
WP5  .byte 20,"GLASSHOUSE J-14 SHIP",  23,"DERELICT +2 MED   +5 XP"
WP6  .byte 17,"TINDER P-15 STASH",     23,"RAIDER CACHE +4FUEL+5XP"
WP7  .byte 20,"HOLLOW K-2 EMPTY STN",  23,"ANSWERED HAIL +1LUX+5XP"
WP8  .byte 18,"DROVER'S CROSS H-1",    23,"CONVOY NOD DRT+1  +5 XP"
WP9  .byte 22,"QUIET O-3 TOMORROW BUOY",23,"DATED TOMORROW!  +15 XP"
WP10 .byte 19,"THE LEE P-5 SHELTER",   23,"PATCHED +5 HULL   +5 XP"

WildLo  .byte <WP0,<WP1,<WP2,<WP3,<WP4,<WP5,<WP6,<WP7,<WP8,<WP9,<WP10
WildHi  .byte >WP0,>WP1,>WP2,>WP3,>WP4,>WP5,>WP6,>WP7,>WP8,>WP9,>WP10
