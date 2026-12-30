; ------------------------------------------------------------------ title picture
; Slice SL_TPIC (26): 96x40 illustrated Title Screen banner (480 bytes) +
; column copy (TiPic), top-half clear for Options (TiClrCol), and twinkling
; relay beacon light (TiLight).
; Occupies RAM_PIC rows 0..39 (indices 79..40), leaving rows 40..79 clear for
; the 5-row Title menu below.

        include "title_pic.inc"

; TiPic: copy column tpic (0..11, 40 bytes) of TitlePic into RAM_PIC rows 0..39.
        SUBROUTINE
TiPic   ldx tpic
        lda TpColLo,x
        sta wp
        lda TpColHi,x
        sta wp+1
        lda TpSrcLo,x
        sta tptr
        lda TpSrcHi,x
        sta tptr+1
        ldy #39
.l      lda (tptr),y
        jsr PicPut
        dey
        bpl .l
        inc tpic
        rts

; TiClrCol: clear column tpic (0..11, 40 bytes) of RAM_PIC rows 0..39 (for Options).
        SUBROUTINE
TiClrCol
        ldx tpic
        lda TpColLo,x
        sta wp
        lda TpColHi,x
        sta wp+1
        ldy #39
.l      lda #0
        jsr PicPut
        dey
        bpl .l
        inc tpic
        rts

; TiLight: pulse the Title banner's relay beacon star (col TL_COL, rows TL_TOP..+TL_ROWS-1).
        SUBROUTINE
TiLight lda #<(COL0+WOFF+TL_COL/3*$100+TL_COL%3*81)
        sta wp
        lda #>(COL0+WOFF+TL_COL/3*$100+TL_COL%3*81)
        sta wp+1
        lda frame
        and #$18
        beq .off
        lda #TL_BITS
        bne .go
.off    lda #0
.go     sta t0
        ldy #[79-TL_TOP]
.l      lda t0
        jsr PicPut
        dey
        cpy #[79-TL_TOP-TL_ROWS]
        bne .l
        rts

TpColLo .byte <(COL0+WOFF+40), <(COL1+WOFF+40), <(COL2+WOFF+40), <(COL3+WOFF+40)
        .byte <(COL4+WOFF+40), <(COL5+WOFF+40), <(COL6+WOFF+40), <(COL7+WOFF+40)
        .byte <(COL8+WOFF+40), <(COL9+WOFF+40), <(COL10+WOFF+40), <(COL11+WOFF+40)
TpColHi .byte >(COL0+WOFF+40), >(COL1+WOFF+40), >(COL2+WOFF+40), >(COL3+WOFF+40)
        .byte >(COL4+WOFF+40), >(COL5+WOFF+40), >(COL6+WOFF+40), >(COL7+WOFF+40)
        .byte >(COL8+WOFF+40), >(COL9+WOFF+40), >(COL10+WOFF+40), >(COL11+WOFF+40)

TpSrcLo .byte <(TitlePic+0*40), <(TitlePic+1*40), <(TitlePic+2*40), <(TitlePic+3*40)
        .byte <(TitlePic+4*40), <(TitlePic+5*40), <(TitlePic+6*40), <(TitlePic+7*40)
        .byte <(TitlePic+8*40), <(TitlePic+9*40), <(TitlePic+10*40), <(TitlePic+11*40)
TpSrcHi .byte >(TitlePic+0*40), >(TitlePic+1*40), >(TitlePic+2*40), >(TitlePic+3*40)
        .byte >(TitlePic+4*40), >(TitlePic+5*40), >(TitlePic+6*40), >(TitlePic+7*40)
        .byte >(TitlePic+8*40), >(TitlePic+9*40), >(TitlePic+10*40), >(TitlePic+11*40)
