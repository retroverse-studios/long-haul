; ------------------------------------------------------------------ title picture & palettes
; Slice SL_TPIC (26): 96x40 illustrated Title Screen banner (480 bytes),
; column copy/clear, twinkling beacon + rolling rainbow Title logo gradient,
; and the 14-zone per-row colour palettes for all rooms (ROWCOL at $F0F2..$F0FF).

        include "title_pic.inc"

PAL_TITLE     = 0
PAL_OPTIONS   = 1
PAL_BRIDGE    = 2
PAL_CONCOURSE = 3
PAL_EXCHANGE  = 4
PAL_YARD      = 5
PAL_BAR       = 6
PAL_SC_WRECK  = 7
PAL_SC_BEACON = 8
PAL_SC_EDGE   = 9
PAL_SC_END    = 10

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

; TiLight: pulse the Title banner's relay beacon star AND gently roll the 4-band
; rainbow/sunset gradient across the "LONG HAUL" logo (Zones 13..10).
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
        ; Rolling sunset/rainbow gradient on LONG HAUL logo (Zones 13, 12, 11, 10)
        lda #<(ROWCOL+WOFF)
        sta wp
        lda #>(ROWCOL+WOFF)
        sta wp+1
        lda frame
        lsr
        lsr
        lsr
        lsr                     ; step every 16 frames (~3.7 Hz smooth roll)
        and #7
        sta t0
        ldy #13
.rl     lda t0
        and #7
        tax
        lda TiGrad,x
        jsr PicPut
        inc t0
        dey
        cpy #9
        bne .rl
        rts

; 8-step bright Atari sunset-to-aurora gradient (high luminance $xC/$xE for clarity)
TiGrad  .byte $4C, $3C, $2E, $1E, $CE, $AE, $9E, $6C

; PalLoad: A = PAL_* index (0..10). Copies 14 colour bytes to RAM_PIC ROWCOL ($F4F2..$F4FF).
        SUBROUTINE
PalLoad tax
        lda PalLo,x
        sta tptr
        lda PalHi,x
        sta tptr+1
        lda #<(ROWCOL+WOFF)
        sta wp
        lda #>(ROWCOL+WOFF)
        sta wp+1
        ldy #13
.l      lda (tptr),y
        jsr PicPut
        dey
        bpl .l
        rts

; PalTitleHi: the title's chosen row in yellow ($1E) and the others in white. With
; no game to go back to, row 0 is the status strip and keeps its own colour.
        SUBROUTINE
PalTitleHi
        lda #<(ROWCOL+WOFF)
        sta wp
        lda #>(ROWCOL+WOFF)
        sta wp+1
        ldx #0                  ; the first row that is an item
        lda tsel
        ldy hasgame
        bne .g
        ldy trep                ; the last voyage's report is a row like another
        bne .g
        inx
        clc
        adc #1
.g      sta r0                 ; the row chosen
        stx t0
.hl     ldx t0
        ldy TiItemZ,x
        lda #$0E
        cpx r0
        bne .put
        lda #$1E
.put    jsr PicPut
        inc t0
        lda t0
        cmp #5
        bne .hl
        rts
TiItemZ .byte 5, 4, 3, 1, 0     ; the rows' zones, from the top

; 14-byte palettes ordered by Zone 0..13 (bottom to top of screen):
;   Z0 (72..79)  Z1 (64..71)  Z2 (spare)   Z3 (56..63)  Z4 (48..55)  Z5 (40..47)
;   Z6 (32..39)  Z7 (24..31)  Z8 (16..23)  Z9 (10..15)  Z10(8..9)    Z11(7)
;   Z12(5..6)    Z13(0..4)

; 0: Illustrated Title Screen (sunset logo, cyan divider, white ship, blue planet, cyan status, white/yellow menu)
Pal0    .byte $1E, $0E, $00, $0E, $1E, $9C, $88, $9C, $0E, $9E, $1E, $2E, $3C, $4C
; 1: Options & Seed (gold header, white/cyan settings, yellow bottom)
Pal1    .byte $1E, $CA, $00, $0E, $0E, $9C, $0E, $9E, $0E, $0E, $1E, $1E, $1E, $1E
; 2: Bridge (10 rows: gold hdr, white CR, cyan fuel, blue hold, green UP, cyan REP, white cargo, amber jobs, cyan ORRY, yellow BACK/SAVE)
Pal2    .byte $1E, $9E, $00, $2E, $0E, $9C, $CA, $8E, $9E, $0E, $0E, $1E, $1E, $1E
; 3: Port Concourse (blue sky, gold/cyan skyline, white freighter, orange thruster, green ground, white/yellow text)
Pal3    .byte $1E, $0E, $00, $C6, $C8, $0C, $3C, $0E, $8C, $9C, $1E, $8A, $88, $86
; 4: Port Exchange (gold/amber ticker, emerald market hall, warm copper crates, tan floor, white/yellow text)
Pal4    .byte $1E, $0E, $00, $26, $F8, $3A, $2C, $C8, $CA, $2E, $1E, $1E, $2C, $2A
; 5: Port Services / Yard (steel blue hangar arch, yellow welding crane, copper hull, slate deck, white/yellow text)
Pal5    .byte $1E, $0E, $00, $08, $0A, $0C, $3C, $4A, $1E, $9A, $8C, $8A, $88, $86
; 6: Port Spaceport Bar (rolling neon rainbow top, indigo window, teal bottles, amber counter, mahogany floor, white/yellow text)
Pal6    .byte $1E, $0E, $00, $34, $46, $3A, $2C, $AC, $8A, $7A, $5C, $6C, $9E, $1E
; 7: Scene Wreck / Wild Salvage / Stranded (ice-blue/violet derelict, amber title, white story, yellow continue)
Pal7    .byte $1E, $0E, $00, $0E, $2E, $86, $7A, $0C, $8C, $9A, $8A, $88, $86, $84
; 8: Scene Beacon / Emergency Tow (gold-to-cyan relay beam, green planet ground, gold title, white story, yellow continue)
Pal8    .byte $1E, $0E, $00, $0E, $1E, $C6, $CA, $0E, $9E, $9C, $1E, $2E, $1E, $9E
; 9: Scene Edge / Blind Spot (violet-crimson static rift, coral title, white story, yellow choice)
Pal9    .byte $1E, $0E, $00, $0E, $4C, $88, $7A, $4A, $5C, $6C, $5C, $4C, $6A, $58
; 10: Scene Endings SEAL / OPEN (cosmic sunrise sky, green/blue horizon, gold title, white story, yellow summary)
Pal10   .byte $1E, $0E, $00, $0E, $1E, $86, $C8, $9C, $9E, $1E, $2E, $3C, $4C, $5C

PalLo   .byte <Pal0, <Pal1, <Pal2, <Pal3, <Pal4, <Pal5, <Pal6, <Pal7, <Pal8, <Pal9, <Pal10
PalHi   .byte >Pal0, >Pal1, >Pal2, >Pal3, >Pal4, >Pal5, >Pal6, >Pal7, >Pal8, >Pal9, >Pal10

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
