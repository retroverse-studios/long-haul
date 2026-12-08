; The chart's kernel, assembled for $F000 and run from RAM banks 1 and 2.
;
; The room copies this image into both banks when it starts. The code is the
; same in both; the blocks and the dots are not: bank 1 has the rows 0-7 and
; bank 2 the rows 8-15, at the same addresses. On the grid line under row 7
; the kernel writes 2 to $3E and carries on: the next instruction comes from
; bank 2 at the same address, where the code is the same.
;
; The chart is 16 quadrants wide and a line is 160 colour clocks, so a
; quadrant is 9 clocks: three 6507 cycles, the least a store takes. A colour
; line is 17 zero-page stores to COLUBK three cycles apart, from a block in
; the RAM whose store opcodes the room rewrites to choose which of the three
; colours in A, X and Y each quadrant gets ($85 sta, $86 stx, $84 sty). The
; first lands at clock 16 and the 17th at 160: it writes black, for A is
; always the uncharted colour, which is black. The block ends four cycles
; into the next line, where its return's WSYNC blanks the rest of it: so each
; colour line has a black line under it for nothing.
;
; A quadrant row is 8 lines: colour, black, colour, black, colour, black, the
; dots, the grid line. On the dots line the charted quadrants each show a dot
; of COLUPF, 4 clocks wide where it fits in the quadrant's 9. The grid line
; clears the playfield and sets the next row's missiles and pointers.
;
; The ship and the cursor are the missiles, 8 clocks wide, placed by the room
; and switched on for their rows here; the cursor blinks. The players are the
; kit's, left alone for its text. Entered from CkKern in the fixed slice with
; bank 1 in the window; leaves for the kit's HiTail early in the 128th line.

CK_DOTS = $08                   ; the dots' colour: a grey

        MAC CKCOL               ; {1}: the tail the block returns to
        lda #<{1}              ; 0-1
        sta ckret              ; 2-4
        lda ckc0               ; 5-7
        ldx ckc1               ; 8-10
        ldy ckc2               ; 11-13
        nop                    ; 14-15
        nop                    ; 16-17
        nop                    ; 18-19
        jmp (ckptr)            ; 20-24: the block's first store lands at cycle 27
        ENDM

CkStart sta WSYNC               ; the end of the blank line before the picture
CkRow   CKCOL CkR2
CkR2    sta WSYNC               ; the line under a colour line: black
        CKCOL CkR3
CkR3    sta WSYNC
        CKCOL CkR4
CkR4    sta WSYNC
        lda #CK_DOTS           ; the dots line
        sta $08
        ldx ckrow8
        lda CkDots+2,x
        sta $0E                ; PF1, the left half
        lda CkDots+3,x
        sta $0F                ; PF2
        ldy ckrow              ; the next row, while the left half's PF0 passes
        iny
        sty ckrow
        lda CkDots+4,x
        sta $0D                ; PF0, the right half: cycle 37, after the left's (28)
        lda CkDots+5,x
        sta $0E                ; PF1: 44, after the left's is drawn (39)
        lda CkDots+6,x
        sta $0F                ; PF2: 51, after the left's is drawn (50)
        tya
        and #7                 ; its block: rows 8-15 use bank 2's first eight
        tax
        lda CkBlkLo,x
        sta ckptr
        lda CkBlkHi,x
        sta ckptr+1
        sta WSYNC              ; the rest of the line: the dots stay up
CkGrid  ldx ckrow              ; the grid line, black
        cpx #16
        beq CkExit
        lda #0
        sta $08                ; COLUPF black again
        sta $0E                ; and the dots out
        sta $0F
        sta $0D
        txa
        and #7                 ; the row's dots: the same place in either bank
        asl
        asl
        asl
        sta ckrow8
        lda #0
        cpx shipy
        bne .ns
        lda #2
.ns     sta $1D                ; ENAM0: the ship's marker, for this row
        lda #0
        cpx cury
        bne .nc
        lda cblink             ; the cursor's, blinking: the room says
.nc     sta $1E                ; ENAM1
        cpx #8
        bne .same
        lda #BANK_B            ; bank 1 has drawn its last row
        sta $3E                ; from here, bank 2, where this code is the same
.same   jmp CkStart

; The 128th line: the kit's registers back, then its two lines of text.
CkExit  lda #0                 ; entered at cycle 7
        sta $1D
        sta $1E
        sta $09
        sta $0D
        sta $0E
        sta $0F
        lda #CELL_COL
        sta $06
        sta $07
        lda #CURSOR_COL
        sta $08
        lda #6
        sta $04
        sta $05
        jmp HiTail

        ALIGN 256
; A row's dots: two spare bytes, then PF1, PF2 (the left half), PF0, PF1, PF2
CkDots  ds 64, 0                ; (the right). The room writes them (CkPatch).
CkBlkLo .byte <(CkBlk0),<(CkBlk1),<(CkBlk2),<(CkBlk3),<(CkBlk4),<(CkBlk5),<(CkBlk6),<(CkBlk7)
CkBlkHi .byte >(CkBlk0),>(CkBlk1),>(CkBlk2),>(CkBlk3),>(CkBlk4),>(CkBlk5),>(CkBlk6),>(CkBlk7)

; The blocks: 17 stores and a jump, one a row in a bank. None crosses a page.
        MAC CKBLOCK
        sta COLUBK
        sta COLUBK
        sta COLUBK
        sta COLUBK
        sta COLUBK
        sta COLUBK
        sta COLUBK
        sta COLUBK
        sta COLUBK
        sta COLUBK
        sta COLUBK
        sta COLUBK
        sta COLUBK
        sta COLUBK
        sta COLUBK
        sta COLUBK
        sta COLUBK             ; the 17th: black, past the last quadrant
        jmp (ckret)
        ENDM

        ALIGN 256
CkBlk0  CKBLOCK
CkBlk1  CKBLOCK
CkBlk2  CKBLOCK
CkBlk3  CKBLOCK
CkBlk4  CKBLOCK
CkBlk5  CKBLOCK
        ALIGN 256
CkBlk6  CKBLOCK
CkBlk7  CKBLOCK
        IF * > $F400
            ECHO "the chart's image is over 1K"
            ERR
        ENDIF
