; This cartridge's routines in the fixed slice: what must run while a RAM
; bank, or another slice, is in the window.
;
;   CkKern       the chart's kernel: into RAM bank 1, or a blank chart until the kernel is copied
;   CkCopy       bytes from a ROM slice, or zero page, to a RAM bank
;   CkPatch      a row's store opcodes and dots into its block
;   StCharted    is a quadrant charted; StSet charts it; StClear: a new game; StChartByte: the map itself
;   StDanger     a quadrant's danger into RAM bank 3; StDangerGet: back
;   StLoad       bytes of RAM bank 3 into zero page; StSave: back. StGet, StPut: a byte of the ship's
;   GalBlind     A = x, X = y: carry set if in the blind spot; GalBlindQ: A = a quadrant
;   ChQuad       the cursor's quadrant; ChDist: its distance from the ship
;   FarCall      a routine in another slice

; The chart's kernel. Entered early in the blank line before the picture.
; Until the RAM holds the kernel, 127 black lines, then the kit's text.
        SUBROUTINE
CkKern   lda ckstep
        cmp #CK_READY
        bcc .blank
        lda #BANK_A
        sta $3E
        jmp (ckvec)             ; CkStart, in the RAM
.blank   sta WSYNC
        ldx #127
.l      sta WSYNC
        dex
        bne .l
        jmp HiTail

; CkCopy: ckcn bytes (1-255) from slice ckcs at ckcsrc to RAM bank ckcb at
; ckcdst (the write half). The source may be zero page (ckcsrc+1 = 0), which
; any slice can read. The bytes must not cross a page of the write half, nor
; of the source. 64 bytes take about 2,200 cycles.
        SUBROUTINE
CkCopy  ldy #0
.l      lda ckcs
        sta $3F
        lda (ckcsrc),y
        tax
        lda ckcb
        sta $3E
        txa
        sta (ckcdst),y
        iny
        cpy ckcn
        bne .l
        lda curslice
        sta $3F
        rts

; CkPatch: X = a row, 0-15. buf[0..15] are its quadrants' store opcodes and
; buf[16..21] its dots' playfield bytes (and a spare): into its block and its
; dots, in RAM bank 1 for the rows 0-7 and bank 2 for the rest. About 450 cycles.
        SUBROUTINE
CkPatch lda #BANK_A
        cpx #8
        bcc .a
        lda #BANK_B
.a      sta $3E
        txa
        and #7
        tay
        sty ckcn                ; the block: the loop below uses Y
        lda PatLo,y
        sta ckcdst
        lda PatHi,y
        clc
        adc #4                 ; the write half
        sta ckcdst+1
        ldy #0
        ldx #0
.l      lda buf,x
        sta (ckcdst),y
        iny
        iny
        inx
        cpx #16
        bne .l
        lda ckcn                ; the block: its dots are at its place in the table
        asl
        asl
        asl
        clc
        adc #<(CkDots+2+$400)
        sta ckcdst
        lda #>(CkDots+2+$400)
        adc #0
        sta ckcdst+1
        ldy #0
        ldx #16
.e      lda buf,x
        sta (ckcdst),y
        iny
        inx
        cpx #22
        bne .e
        ldx curslice
        stx $3F
        rts

PatLo   .byte <CkBlk0,<CkBlk1,<CkBlk2,<CkBlk3,<CkBlk4,<CkBlk5,<CkBlk6,<CkBlk7
PatHi   .byte >CkBlk0,>CkBlk1,>CkBlk2,>CkBlk3,>CkBlk4,>CkBlk5,>CkBlk6,>CkBlk7

; The charted map, RAM bank 3: 32 bytes, a bit a quadrant, y * 16 + x.
; StCharted: X = a quadrant, A = 1 if it is charted, else 0.
        SUBROUTINE
StCharted
        lda #STATE
        sta $3E
        txa
        lsr
        lsr
        lsr
        tay
        txa
        and #7
        tax
        lda StBit,x
        and CHARTED+$F000,y
        beq .n
        lda #1
.n      pha
        ldx curslice
        stx $3F
        pla
        rts

; StSet: chart the quadrant X.
        SUBROUTINE
StSet   lda #STATE
        sta $3E
        txa
        lsr
        lsr
        lsr
        tay
        txa
        and #7
        tax
        lda StBit,x
        ora CHARTED+$F000,y
        sta CHARTED+$F400,y
        lda curslice
        sta $3F
        rts

; StLoad: A bytes from RAM bank 3 at offset Y into zero page at X.
        SUBROUTINE
StLoad  sty t0
        clc
        adc t0
        sta t0                  ; where to stop
        lda #STATE
        sta $3E
.l      lda $F000,y
        sta $00,x
        inx
        iny
        cpy t0
        bne .l
        ldy curslice
        sty $3F
        rts

; MkMatch (market.inc's MkImpacts): the ship's trades (IMPACTS, RAM bank 3)
; of the good mk_g at the world mk_wid in the 8 days to mk_day, each as
; k = (|units| / 4) * (8 - age), $80 set if it was a purchase, in a list at
; mk_e; how many in mk_h+1. Here because the bank is read in the window
; where the market's slice sits. Uses mk_h+1.
        SUBROUTINE
MkMatch lda #STATE
        sta $3E
        ldx #0
        ldy #IMPACTS
.l      lda $F003,y             ; an empty entry: no units
        beq .n
        lda $F000,y
        cmp mk_wid
        bne .n
        lda $F001,y
        cmp mk_wid+1
        bne .n
        lda $F002,y
        cmp mk_g
        bne .n
        lda mk_day              ; its age
        sec
        sbc $F004,y
        sta mk_h+1
        lda mk_day+1
        sbc $F005,y
        bne .n                  ; after today (a borrow), or long ago
        lda mk_h+1
        cmp #8
        bcs .n
        eor #7                  ; 7 - age: the loop below adds 8 - age times
        sta mk_h+1
        lda $F003,y             ; the steps: |units| / 4
        bpl .p
        eor #$FF
        clc
        adc #1
.p      lsr
        lsr
        sta mk_e,x
        lda #0
        clc
.k      adc mk_e,x
        dec mk_h+1
        bpl .k
        pha
        lda $F003,y
        and #$80
        sta mk_h+1
        pla
        ora mk_h+1
        sta mk_e,x
        inx
.n      tya
        clc
        adc #6
        tay
        cpy #IMPACTS+48
        bne .l
        stx mk_h+1
        lda curslice
        sta $3F
        rts

; PicCol: 64 bytes from slice X at (tptr) to the picture's RAM at (wp): a
; column of the picture's rows 0-63 (port.inc, PortPic). Uses t0.
        SUBROUTINE
PicCol  ldy #63
.l      stx $3F
        lda (tptr),y
        sta t0
        lda #RAM_PIC
        sta $3E
        lda t0
        sta (wp),y
        dey
        bpl .l
        lda curslice
        sta $3F
        rts

; PicPut: A into the picture's RAM at (wp),Y.
        SUBROUTINE
PicPut  ldx #RAM_PIC
        stx $3E
        sta (wp),y
        ldx curslice
        stx $3F
        rts

; StRead: A = RAM bank 3's byte at (mw),y. Keeps X and Y.
        SUBROUTINE
StRead  lda #STATE
        sta $3E
        lda (mw),y
        pha
        lda curslice
        sta $3F
        pla
        rts

; StCopy: Y + 1 bytes from (mw), to read, to (tptr), to write, with RAM
; bank 3 mapped in (either may be zero page).
        SUBROUTINE
StCopy  lda #STATE
        sta $3E
.l      lda (mw),y
        sta (tptr),y
        dey
        bpl .l
        lda curslice
        sta $3F
        rts

; StGet: Y = an offset in the ship's block: A = that byte. Keeps X and Y.
        SUBROUTINE
StGet   lda #STATE
        sta $3E
        lda SHIP+$F000,y
        pha
        lda curslice
        sta $3F
        pla
        rts

; StPut: A into the ship's block at offset Y. Keeps A, X, Y and the carry.
        SUBROUTINE
StPut   pha
        lda #STATE
        sta $3E
        pla
        sta SHIP+$F400,y
        pha
        lda curslice
        sta $3F
        pla
        rts

; StSave: A bytes from zero page at X into RAM bank 3 at offset Y.
        SUBROUTINE
StSave  sty t0
        clc
        adc t0
        sta t0
        lda #STATE
        sta $3E
.l      lda $00,x
        sta $F400,y
        inx
        iny
        cpy t0
        bne .l
        ldy curslice
        sty $3F
        rts

; Line2Again: the second of the two lines (qldirty, qlstate) to be built and
; drawn again, from its left half; if the first is being drawn, after it.
        SUBROUTINE
Line2Again
        lda qldirty
        lsr
        bcs .on
        lda #0
        sta qlstate
.on     lda qldirty
        ora #2
        sta qldirty
        rts

; StClear: no quadrant charted and no trades made: a new game.
        SUBROUTINE
StClear ldx #STATE
        stx $3E
        ldy #31
        lda #0
.l      sta CHARTED+$F400,y
        dey
        bpl .l
        ldy #STATE_END-IMPACTS-1
.m      sta IMPACTS+$F400,y     ; no trades (no units), no jobs, no boards taken
        dey
        bpl .m
        ldx curslice
        stx $3F
        rts

; StChartByte: A = 0-31, that byte of the charted map.
        SUBROUTINE
StChartByte
        tay
        lda #STATE
        sta $3E
        lda CHARTED+$F000,y
        pha
        ldx curslice
        stx $3F
        pla
        rts

; The dangers, RAM bank 3: 64 bytes, two bits a quadrant, as the model
; decodes them (galaxy.make_quadrant's danger), for the chart's text.
; StDanger: A = the danger 0-3 of the quadrant X. Its two bits are bits
; 2 * (X & 3) of byte X / 4. Uses mb and t0; nothing on the stack.
        SUBROUTINE
StDanger
        sta mb
        lda #STATE
        sta $3E
        txa
        lsr
        lsr
        tay                     ; its byte
        txa
        and #3
        tax                     ; how many pairs of bits up
        lda #$FC
        sta t0                  ; the mask: its two bits clear
        cpx #0
        beq .s
.l      asl mb
        asl mb
        sec
        rol t0
        sec
        rol t0
        dex
        bne .l
.s      lda DANGERS+$F000,y
        and t0
        ora mb
        sta DANGERS+$F400,y
        lda curslice
        sta $3F
        rts

; StDangerGet: X = a quadrant, A = its danger.
        SUBROUTINE
StDangerGet
        lda #STATE
        sta $3E
        txa
        lsr
        lsr
        tay                     ; its byte
        txa
        and #3
        tax                     ; how many pairs of bits down
        lda DANGERS+$F000,y
        cpx #0
        beq .m
.l      lsr
        lsr
        dex
        bne .l
.m      and #3
        pha
        ldx curslice
        stx $3F
        pla
        rts

StBit   .byte $80,$40,$20,$10,$08,$04,$02,$01

; GalBlind: A = x, X = y: carry set if in the blind spot. Keeps X and Y.
        SUBROUTINE
GalBlind
        sec
        sbc #BLIND_X
        cmp #BLIND_W
        bcs .no
        txa
        sec
        sbc #BLIND_Y
        cmp #BLIND_H
        bcs .no
        sec
        rts
.no     clc
        rts

; GalBlindQ: A = a quadrant: carry set if it is in the blind spot. Keeps Y.
        SUBROUTINE
GalBlindQ
        tax
        lsr
        lsr
        lsr
        lsr
        sec
        sbc #BLIND_Y
        cmp #BLIND_H
        bcs .no
        txa
        and #15
        sec
        sbc #BLIND_X
        cmp #BLIND_W
        bcs .no
        sec
        rts
.no     clc
        rts

; ChQuad: the cursor's quadrant in X and in A, y * 16 + x.
        SUBROUTINE
ChQuad  lda cury
        asl
        asl
        asl
        asl
        ora curx
        tax
        rts

; ChDist: A = quadrants from the ship to the cursor. Uses t0; keeps Y.
        SUBROUTINE
ChDist  lda curx
        sec
        sbc shipx
        bpl .x
        eor #$FF
        clc
        adc #1
.x      sta t0
        lda cury
        sec
        sbc shipy
        bpl .y
        eor #$FF
        clc
        adc #1
.y      cmp t0
        bcs .d
        lda t0
.d      cmp #0                  ; the flags say whether it is nought
        rts

; FarCall: Y = a slice, fvec = a routine in it. Runs the routine with that
; slice as curslice, so the kit's routines put it back after touching RAM,
; then puts the caller's slice back. A, X and the carry are the routine's,
; in and out (N and Z follow A); Y is the routine's out. The caller's slice
; waits on the stack, so a far routine may make a FarCall of its own. The
; FAR macro (main.asm) sets it up.
        SUBROUTINE
FarCall sta fsave              ; A, for a moment
        lda curslice
        pha                     ; the slice to go back to
        sty curslice
        sty $3F
        lda fsave
        jsr .j
        sta fsave              ; the routine's A, for a moment
        pla                     ; the caller's slice: the carry is the routine's still
        sta curslice
        sta $3F
        lda fsave
        rts
.j      jmp (fvec)

; ------------------------------------------------------------------ text helpers
; Here so every slice's text can use them: a line is built at (tptr),y, y the
; column, lfrom the first column the buffer holds (text.inc).
        SUBROUTINE
TxtPut  cpy lfrom                ; only the twelve columns the buffer holds:
        bcc .s                  ; lfrom to lend
        cpy lend
        bcs .s
        sta (tptr),y
.s      iny
        rts

; TxtU8: A = 0-255 in decimal, no leading zeros.
        SUBROUTINE
TxtU8   ldx #0
        stx t0                  ; the hundreds, and so whether a digit is down already
.h      cmp #100
        bcc .hd
        sec
        sbc #100
        inx
        bne .h
.hd     cpx #0
        beq .t
        dec t0                  ; $FF: a digit is down
        sta mb                  ; the tens and ones, kept
        txa
        clc
        adc #'0
        jsr TxtPut
        lda mb
.t      ldx #0
.t0     cmp #10
        bcc .td
        sec
        sbc #10
        inx
        bne .t0
.td     cpx #0
        bne .tn
        bit t0
        bpl .o                  ; less than ten, and nothing before it: the digit alone
.tn     sta mb                  ; the ones digit, over the tens (not on the stack:
        txa                     ; the text is deep in it already)
        clc
        adc #'0
        jsr TxtPut
        lda mb
.o      clc
        adc #'0
        jmp TxtPut

; TxtU16: mw, 0-65,535, in decimal with no leading zeros. Shifted into
; decimal (BCD) a bit at a time: the high byte's, then the low byte's.
; Uses X, mw, t0, mb and ga.
        SUBROUTINE
TxtU16  lda mw+1                 ; under 256: TxtU8's way, quicker
        bne .big
        lda mw
        jmp TxtU8
.big    lda #0
        sta t0                  ; tens and ones
        sta mb                  ; thousands and hundreds
        sta ga                  ; ten thousands, 0-6
        ldx #8
        sed
.z      asl mw+1                ; the high byte's leading noughts add nothing
        bcs .in                 ; (it has a 1)
        dex
        bne .z
.h      asl mw+1                ; its bits: under 256, so nothing for ga
.in     lda t0
        adc t0
        sta t0
        lda mb
        adc mb
        sta mb
        dex
        bne .h
        ldx #8
.l      asl mw                  ; the low byte's
        lda t0
        adc t0
        sta t0
        lda mb
        adc mb
        sta mb
        rol ga
        dex
        bne .l
        cld
        lda ga                  ; X = 0 until a digit is down
        jsr .dig
        lda mb
        jsr .two
        lda t0
        sta mw
        lsr
        lsr
        lsr
        lsr
        jsr .dig
        ldx #1                  ; the ones: even a nought
        lda mw
        and #15
        bpl .dig
.two    sta mw
        lsr
        lsr
        lsr
        lsr
        jsr .dig
        lda mw
        and #15
.dig    bne .p
        cpx #0
        beq .x
.p      clc
        adc #'0
        ldx #1
        jmp TxtPut
.x      rts

; TxtPad: A = the line's length. Spaces from y up to it.
        SUBROUTINE
TxtPad  sta t0
        lda #' 
.l      cpy t0
        bcs .d
        jsr TxtPut
        bne .l                  ; (Y is never 0 after TxtPut)
.d      rts

