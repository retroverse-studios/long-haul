; Long Haul, M0 test ROM 3: a world beside text (SPEC.md, "M0").
;
; A plain 4K cartridge, one still screen: the orbit screen of the mock-ups.
; Twelve columns of text on the left, a banded world on the right.
;
; The text is the 48-dot trick: both players, three copies each, close,
; delayed (VDELP0/1), six bytes a line, two 3-dot letters a byte (the lab
; kit's font). The last four bytes of a line are stored at fixed cycles as
; the beam crosses the copies, so a text line takes almost a whole scan line.
; The world is the playfield, reflected: its right half is the world, and
; its left half, the mirror image, is drawn in black by setting the
; playfield's colour to black at the start of every line and to the world's
; colour again in the middle, just before the world begins.
;
; So the screen is 96 rows of two lines. Line B shows a row of text. Line A,
; before it, blanks the players (so it shows no text) and readies the
; first three bytes of the row and the world's playfield for it. Text on
; every second line is how the lab kit's text looks too.

        processor 6502
        include "vcs.h"

XFIX            = 8             ; the positioning loop lands 8 dots left (jump ROM)
        IFNCONST TXV            ; dasm -DTXV=n tries another place
TXV             = 17
        ENDIF
TX              = TXV           ; the text's left edge. With the timed stores ending at
                                ; cycles 33, 36, 39 and 42, every column was right from
                                ; 14 to 20 (measured in the checker); 17 is the middle
TEXT_COL        = $0C
DOCKED          = 0

        SEG.U vars
        ORG $80
row     ds 1
tmp     ds 1

        SEG code
        ORG $F000

Start   sei
        cld
        ldx #0
        txa
.clr    dex
        txs
        pha
        bne .clr

Frame   lda #2
        sta VBLANK
        sta VSYNC
        sta WSYNC
        sta WSYNC
        sta WSYNC
        lda #0
        sta VSYNC
        lda #43
        sta TIM64T

        lda #3                  ; three copies, close
        sta NUSIZ0
        sta NUSIZ1
        lda #1
        sta VDELP0
        sta VDELP1
        sta CTRLPF              ; the playfield reflected
        lda #TEXT_COL
        sta COLUP0
        sta COLUP1
        lda #0
        sta PF0
        lda #TX
        ldx #0
        jsr Pos
        lda #TX+8
        ldx #1
        jsr Pos
        sta WSYNC
        sta HMOVE

.w      lda INTIM
        bne .w
        sta WSYNC
        sta HMCLR
        lda #0
        sta VBLANK
        jsr Orbit

        lda #2
        sta VBLANK
        lda #0
        sta GRP0
        sta GRP1
        sta GRP0
        sta PF1
        sta PF2
        sta COLUPF
        lda #36
        sta TIM64T
.o      lda INTIM
        bne .o
        sta WSYNC
        jmp Frame

; Pos: A = x, X = the object (0 P0, 1 P1). One line.
        SUBROUTINE
Pos     clc
        adc #XFIX
        sec
        sta WSYNC
.d      sbc #15
        bcs .d
        IF >.d != >*
            ECHO "Pos's loop crosses a page"
            ERR
        ENDIF
        eor #7
        asl
        asl
        asl
        asl
        sta HMP0,x
        sta RESP0,x
        rts

; Orbit: 96 rows of two lines. The cycle each store ends on is in the
; comments; the timed ones are marked.
        SUBROUTINE
        ALIGN 128               ; the loop's branch must not cross a page
Orbit   ldy #0
        sty row
.lineA  sta WSYNC               ; line A: no text; ready the row
        lda #0                  ; 2
        sta COLUPF              ; 5   the left half black
        sta GRP0                ; 8   the players blank: with VDEL, three
        sta GRP1                ; 11  stores clear both the shown bytes
        sta GRP0                ; 14
        lda PlP1,y              ; 18
        sta PF1                 ; 21  the world's row
        lda PlP2,y              ; 25
        sta PF2                 ; 28
        ldx PlCol,y             ; 32
        lda PlP0,y              ; 36
        sta PF0                 ; 39  the world's right edge (shown from clock 144)
        lda Col0,y              ; 43
        sta GRP0                ; 46  byte 0, after the text block (to clock 64) has passed
        nop                     ; 48
        stx COLUPF              ; 51  the world's colour, by clock 88  (timed)
        lda Col1,y              ; 55
        sta GRP1                ; 58  byte 1
        lda Col2,y              ; 62
        sta GRP0                ; 65  byte 2
.lineB  sta WSYNC               ; line B: the text
        lda #0                  ; 2
        sta COLUPF              ; 5   the left half black
        lda Col5,y              ; 9
        sta tmp                 ; 12
        ldx Col4,y              ; 16
        lda Col3,y              ; 20
        ldy tmp                 ; 23
        nop                     ; 25
        nop                     ; 27
        bit tmp                 ; 30
        sta GRP1                ; 33  byte 3                        (timed)
        stx GRP0                ; 36  byte 4                        (timed)
        sty GRP1                ; 39  byte 5                        (timed)
        sta GRP0                ; 42  shows byte 5 in the last copy  (timed)
        ldy row                 ; 45
        ldx PlCol,y             ; 49
        stx COLUPF              ; 52  the world's colour             (timed)
        iny                     ; 54
        sty row                 ; 57
        cpy #ROWS               ; 59
        bne .lineA              ; 62
        IF >.lineA != >*
            ECHO "the orbit loop's branch crosses a page"
            ERR
        ENDIF
        rts

        include "tables.inc"

        ORG $FFFA
        .word Start, Start, Start
