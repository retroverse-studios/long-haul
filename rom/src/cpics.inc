; ------------------------------------------------------------------ card pictures
; Slice SL_CPICS: three 96x48 illustrated card scenes (576 B each = 1,728 B)
; plus column copy (CaPic) and animated light (CaLight).
; Card pictures occupy RAM_PIC rows 0..47 (indices 79..32), leaving rows
; 48..79 (indices 31..0) clear for 4 lines of 24-column text.

        include "card_pic.inc"

CPIC_RAID = 0
CPIC_BAR  = 1
CPIC_ORRY = 2

; CaPic: copy column cpic (0..11, 48 bytes) of picture cpicid (0..2) into RAM_PIC.
        SUBROUTINE
CaPic   ldx cpic
        bne .col
        ; On column 0, write this card's 14-zone colour palette into RAM_PIC ROWCOL
        ldx cpicid
        lda CaPalLo,x
        sta tptr
        lda CaPalHi,x
        sta tptr+1
        lda #<(ROWCOL+WOFF)
        sta wp
        lda #>(ROWCOL+WOFF)
        sta wp+1
        ldy #13
.pl     lda (tptr),y
        jsr PicPut
        dey
        bpl .pl
        ldx cpic
.col    lda CaColLo,x
        sta wp
        lda CaColHi,x
        sta wp+1
        lda cpicid
        beq .p0
        cmp #1
        beq .p1
        lda CaOrryLo,x
        sta tptr
        lda CaOrryHi,x
        sta tptr+1
        jmp .copy
.p0     lda CaRaidLo,x
        sta tptr
        lda CaRaidHi,x
        sta tptr+1
        jmp .copy
.p1     lda CaBarLo,x
        sta tptr
        lda CaBarHi,x
        sta tptr+1
.copy   ldy #47
.l      lda (tptr),y
        jsr PicPut
        dey
        bpl .l
        inc cpic
        rts

; CaLight: pulse the active card picture's animated detail each frame.
        SUBROUTINE
CaLight ldx cpicid
        lda CaLtColLo,x
        sta wp
        lda CaLtColHi,x
        sta wp+1
        lda frame
        and CaLtMask,x
        beq .off
        lda CaLtBits,x
.off    sta t0
        lda CaLtEnd,x
        sta r0
        ldy CaLtStart,x
.l      lda t0
        jsr PicPut
        dey
        cpy r0
        bne .l
        rts

CaColLo .byte <(COL0+WOFF+32), <(COL1+WOFF+32), <(COL2+WOFF+32), <(COL3+WOFF+32)
        .byte <(COL4+WOFF+32), <(COL5+WOFF+32), <(COL6+WOFF+32), <(COL7+WOFF+32)
        .byte <(COL8+WOFF+32), <(COL9+WOFF+32), <(COL10+WOFF+32), <(COL11+WOFF+32)
CaColHi .byte >(COL0+WOFF+32), >(COL1+WOFF+32), >(COL2+WOFF+32), >(COL3+WOFF+32)
        .byte >(COL4+WOFF+32), >(COL5+WOFF+32), >(COL6+WOFF+32), >(COL7+WOFF+32)
        .byte >(COL8+WOFF+32), >(COL9+WOFF+32), >(COL10+WOFF+32), >(COL11+WOFF+32)

CaRaidLo .byte <(CardPicRaid+0*48), <(CardPicRaid+1*48), <(CardPicRaid+2*48), <(CardPicRaid+3*48)
         .byte <(CardPicRaid+4*48), <(CardPicRaid+5*48), <(CardPicRaid+6*48), <(CardPicRaid+7*48)
         .byte <(CardPicRaid+8*48), <(CardPicRaid+9*48), <(CardPicRaid+10*48), <(CardPicRaid+11*48)
CaRaidHi .byte >(CardPicRaid+0*48), >(CardPicRaid+1*48), >(CardPicRaid+2*48), >(CardPicRaid+3*48)
         .byte >(CardPicRaid+4*48), >(CardPicRaid+5*48), >(CardPicRaid+6*48), >(CardPicRaid+7*48)
         .byte >(CardPicRaid+8*48), >(CardPicRaid+9*48), >(CardPicRaid+10*48), >(CardPicRaid+11*48)

CaBarLo  .byte <(CardPicBar+0*48), <(CardPicBar+1*48), <(CardPicBar+2*48), <(CardPicBar+3*48)
         .byte <(CardPicBar+4*48), <(CardPicBar+5*48), <(CardPicBar+6*48), <(CardPicBar+7*48)
         .byte <(CardPicBar+8*48), <(CardPicBar+9*48), <(CardPicBar+10*48), <(CardPicBar+11*48)
CaBarHi  .byte >(CardPicBar+0*48), >(CardPicBar+1*48), >(CardPicBar+2*48), >(CardPicBar+3*48)
         .byte >(CardPicBar+4*48), >(CardPicBar+5*48), >(CardPicBar+6*48), >(CardPicBar+7*48)
         .byte >(CardPicBar+8*48), >(CardPicBar+9*48), >(CardPicBar+10*48), >(CardPicBar+11*48)

CaOrryLo .byte <(CardPicOrry+0*48), <(CardPicOrry+1*48), <(CardPicOrry+2*48), <(CardPicOrry+3*48)
         .byte <(CardPicOrry+4*48), <(CardPicOrry+5*48), <(CardPicOrry+6*48), <(CardPicOrry+7*48)
         .byte <(CardPicOrry+8*48), <(CardPicOrry+9*48), <(CardPicOrry+10*48), <(CardPicOrry+11*48)
CaOrryHi .byte >(CardPicOrry+0*48), >(CardPicOrry+1*48), >(CardPicOrry+2*48), >(CardPicOrry+3*48)
         .byte >(CardPicOrry+4*48), >(CardPicOrry+5*48), >(CardPicOrry+6*48), >(CardPicOrry+7*48)
         .byte >(CardPicOrry+8*48), >(CardPicOrry+9*48), >(CardPicOrry+10*48), >(CardPicOrry+11*48)

CaLtColLo .byte <(COL0+WOFF+CL0_COL/3*$100+CL0_COL%3*81)
          .byte <(COL0+WOFF+CL1_COL/3*$100+CL1_COL%3*81)
          .byte <(COL0+WOFF+CL2_COL/3*$100+CL2_COL%3*81)
CaLtColHi .byte >(COL0+WOFF+CL0_COL/3*$100+CL0_COL%3*81)
          .byte >(COL0+WOFF+CL1_COL/3*$100+CL1_COL%3*81)
          .byte >(COL0+WOFF+CL2_COL/3*$100+CL2_COL%3*81)
CaLtMask  .byte $08, $20, $10
CaLtBits  .byte CL0_BITS, CL1_BITS, CL2_BITS
CaLtStart .byte 79-CL0_TOP, 79-CL1_TOP, 79-CL2_TOP
CaLtEnd   .byte 79-CL0_TOP-CL0_ROWS, 79-CL1_TOP-CL1_ROWS, 79-CL2_TOP-CL2_ROWS

; 14-zone palettes for the 3 card scenes (CPIC_RAID=0, CPIC_BAR=1, CPIC_ORRY=2)
CaPalLo .byte <CaP0, <CaP1, <CaP2
CaPalHi .byte >CaP0, >CaP1, >CaP2
CaP0    .byte $1E, $1E, $00, $0E, $4C, $4A, $4C, $9C, $0E, $4A, $4A, $4A, $4A, $4A
CaP1    .byte $1E, $1E, $00, $0E, $1E, $2A, $2C, $8C, $9C, $1E, $5C, $5C, $6C, $5C
CaP2    .byte $1E, $1E, $00, $0E, $9E, $8C, $AC, $0E, $9E, $AC, $9C, $9C, $8C, $8A
