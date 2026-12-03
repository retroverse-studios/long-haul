; This cartridge's routines in the fixed slice: what must run while a RAM
; bank, or another slice, is in the window.
;
;   CkKern       the chart's kernel: into RAM bank 1, or a blank chart until the kernel is copied
;   CkCopy       bytes from a ROM slice, or zero page, to a RAM bank
;   CkPatch      a row's store opcodes and dots into its block
;   StCharted    is a quadrant charted; StSet charts it; StClear: a new game; StChartByte: the map itself
;   StDanger     a quadrant's danger into RAM bank 3; StDangerGet: back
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
        sta ckcdst+1
        bcc .d
        inc ckcdst+1
        sta ckcdst
        bcc .d
        inc ckcdst+1
.d      ldy #0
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

; StClear: no quadrant charted: a new game.
        SUBROUTINE
StClear ldx #STATE
        stx $3E
        ldy #31
        lda #0
.l      sta CHARTED+$F400,y
        dey
        bpl .l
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
; decodes them (only charted quadrants' are kept, for the chart's text).
; StDanger: A = the danger 0-3 of the quadrant X.
        SUBROUTINE
StDanger
        sta mb
        lda #STATE
        sta $3E
        txa
        lsr
        lsr
        tay
        txa
        and #3
        tax
        lda DShift,x
        beq .s
        pha
.l      asl mb
        asl mb
        pla
        sec
        sbc #1
        pha
        bne .l
        pla
.s      lda DMask,x
        and DANGERS+$F000,y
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
        tax
        lda DShift,x            ; how far down: 0, 2, 4 or 6
        beq .g
        sta ga
        lda DANGERS+$F000,y
.l      lsr
        lsr
        dec ga
        bne .l
        jmp .m
.g      lda DANGERS+$F000,y
.m      and #3
        pha
        ldx curslice
        stx $3F
        pla
        rts

StBit   .byte $80,$40,$20,$10,$08,$04,$02,$01
DMask   .byte $FC,$F3,$CF,$3F
DShift  .byte 0,2,4,6

; FarCall: Y = a slice, fvec = a routine in it. Runs the routine with that
; slice as curslice, so the kit's routines put it back after touching RAM,
; then puts the caller's slice back. A is the routine's, in and out; X and
; the flags too. Not from a routine already far: one fsave. The FAR macro
; (main.asm) sets it up.
        SUBROUTINE
FarCall ldx curslice
        stx fsave
        sty curslice            ; the slice, without touching A
        sty $3F
        jsr .j
        ldy fsave              ; the flags and A come back from the routine
        sty curslice
        sty $3F
        rts
.j      jmp (fvec)
