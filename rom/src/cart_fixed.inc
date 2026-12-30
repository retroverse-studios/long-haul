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
; Until the RAM holds the kernel and the galaxy, ChBusy's black lines (chart.inc).
        SUBROUTINE
CkKern   lda ckstep
        cmp #CK_READY
        bcc .busy
        bit newgame
        bmi .busy
        lda #BANK_A
        sta $3E
        jmp (ckvec)             ; CkStart, in the RAM
.busy   jmp ChBusy              ; the chart's slice is in the window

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

; CkPatch: buf[0..15] into (ckcdst) stride 2 and buf[16..21] into (tptr),
; in RAM bank ckcb (set up by chart.inc's ChWriteRow).
        SUBROUTINE
CkPatch lda ckcb
        sta $3E
        ldy #0
        ldx #0
.l      lda buf,x
        sta (ckcdst),y
        iny
        iny
        inx
        cpx #16
        bne .l
        ldy #5
.e      lda buf+16,y
        sta (tptr),y
        dey
        bpl .e
        lda curslice
        sta $3F
        rts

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

; PicPut: A into the picture's RAM at (wp),Y.
        SUBROUTINE
PicPut  ldx #RAM_PIC
        stx $3E
        sta (wp),y
        ldx curslice
        stx $3F
        rts

; ZoneOf: 80 bytes mapping kernel row index y (79 - picture row) -> colour zone 0..13
; in RAM_PIC ROWCOL ($F0F2..$F0FF). Placed so it never crosses a page boundary.
;   y= 0.. 7 (rows 72..79): zone 0  (Line 2 action / Yellow)
;   y= 8..15 (rows 64..71): zone 1  (Line 1 info / White)
;   y=16..23 (rows 56..63): zone 3
;   y=24..31 (rows 48..55): zone 4
;   y=32..39 (rows 40..47): zone 5
;   y=40..47 (rows 32..39): zone 6
;   y=48..55 (rows 24..31): zone 7
;   y=56..63 (rows 16..23): zone 8
;   y=64..69 (rows 10..15): zone 9
;   y=70..71 (rows  8.. 9): zone 10 (Title logo band 4)
;   y=72     (row   7):     zone 11 (Title logo band 3)
;   y=73..74 (rows  5.. 6): zone 12 (Title logo band 2)
;   y=75..79 (rows  0.. 4): zone 13 (Title logo band 1 / Sky top)
        IF (<*) > 256 - 80      ; on to the next page, if it would not fit on this one
            ALIGN 256
        ENDIF
ZoneOf
        ds 8, 0
        ds 8, 1
        ds 8, 3
        ds 8, 4
        ds 8, 5
        ds 8, 6
        ds 8, 7
        ds 8, 8
        ds 6, 9
        ds 2, 10
        .byte 11
        ds 2, 12
        ds 5, 13
        IF >ZoneOf != >(ZoneOf + 79)
            ECHO "ZoneOf crosses a page"
            ERR
        ENDIF

; StRead: A = RAM bank 3's byte at (mw),y. BankRd: same for RAM bank A. Keeps X and Y.
        SUBROUTINE
StRead  lda #STATE
BankRd  sta $3E
        lda (mw),y
        pha
        lda curslice
        sta $3F
        pla
        rts

; BankWr: write X to (tptr),y in RAM bank A. Keeps Y.
        SUBROUTINE
BankWr  sta $3E
        txa
        sta (tptr),y
        lda curslice
        sta $3F
        rts

; StCopy: Y + 1 bytes from (mw) to (tptr) with RAM bank 3 (BankCp: bank A) mapped in.
        SUBROUTINE
StCopy  lda #STATE
BankCp  sta $3E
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
; TAKEN_P is set to $FFFF so period 0 (days 0-5) never matches a zeroed list.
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
        lda #$FF
        sta TAKEN_P+$F400
        sta TAKEN_P+1+$F400
        ldx #BANK_GAL           ; clear GAL_PORTMAP (32) and GAL_NW_N (2) in BANK_GAL
        stx $3E
        ldy #33
        lda #0
.g      sta GAL_PORTMAP+$F400,y
        dey
        bpl .g
        ldx #BANK_EXT           ; clear BANK_EXT state ($000..EXT_END-1)
        stx $3E
        ldy #EXT_END-1
.e      sta DISCOVERED+$F400,y
        dey
        bpl .e
        ldx curslice
        stx $3F
        rts

; StClearMkp: zero all 256 bytes of MKP in RAM bank 3 (~2,560 cycles = 40 ticks).
        SUBROUTINE
StClearMkp
        lda #STATE
        sta $3E
        lda #0
        tay
.l      sta MKP+$F400,y
        iny
        bne .l
        lda curslice
        sta $3F
        rts

; StDangerPut: RAM bank 3 DANGERS[Y] = (DANGERS[Y] & t0) | mb.
; Shift/mask prep runs in galaxy.inc (GalDangerPut).
        SUBROUTINE
StDangerPut
        lda #STATE
        sta $3E
        lda DANGERS+$F000,y
        and t0
        ora mb
        sta DANGERS+$F400,y
        lda curslice
        sta $3F
        rts

StBit   = BitMask               ; shared with kit_fixed.inc ($80..$01)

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

