; ------------------------------------------------------------------ the rings
; The jump into the blind spot, which is not an ordinary jump: grey rings that
; open out from the middle, the flash, and then the last scene (ScEnterBlind).
; They are the tunnel Michael chose in the first test cartridge, m0/jump, and
; left out of every other jump. The playfield, reflected, 64 rows of 2 lines.
; Fire skips it. It is a room of its own, so its variables have the room.

RING_FRAMES = 150               ; two and a half seconds of rings
RING_FLASH  = 8
RING_TICKS  = 34                ; half a line of text

        SUBROUTINE
RingInit
        lda #0
        sta rtime
        sta rph
        sta rstep
        jmp Rings               ; the picture is drawn before the room's work

        SUBROUTINE
RingWork
        tax
        bne .text
        lda btnNew
        lsr                     ; RESET: the title
        bcc .r
        lda #ROOM_TITLE
        sta nextroom
        rts
.r      inc rtime
        lda btnNew
        bmi .end
        lda rtime
        cmp #RING_FRAMES+RING_FLASH
        bcs .end
        lsr                     ; faster as it goes
        lsr
        lsr
        lsr
        lsr
        clc
        adc #2
        adc rph
        sta rph
        jsr Rings
.text   lda rstep
        cmp #2
        bcs .x
        TIME_LEFT RING_TICKS
        bcc .x
        lda #ST_ROW
        sta trow
        lda #12
        sta tlen
        ldx rstep
        lda RingCol,x
        sta tcol
        clc
        adc #<RingTxt
        sta tptr
        lda #>RingTxt
        adc #0
        sta tptr+1
        jsr DrawStr
        inc rstep
.x      rts
.end    FAR ScEnterBlind, SL_SCENE
        rts
RingCol .byte 0, 12
RingTxt .byte "INTO THE BLIND SPOT     "

; Rings: five rings, their half-widths a+17, a+13, ... a+1 dots of playfield (a
; counts 0-3 and round again, so they open out) and their half-heights three
; rows a dot. Then each ring's sides, and its edge, as playfield bytes.
        SUBROUTINE
Rings   lda rph
        lsr
        lsr
        lsr
        and #3
        clc
        adc #17
        ldx #0
        stx pre0
        stx pre1
        stx pre2
        stx rm
.r      sta t0
        asl
        adc t0                  ; three rows a dot
        sta ry,x
        cmp #32                 ; too tall to meet in the top half
        bcc .in
        inc rm
.in     lda #20
        sec
        sbc t0
        tay                     ; the ring's leftmost dot
        lda pre0,x
        ora Span0,y
        sta ed0,x
        lda pre1,x
        ora Span1,y
        sta ed1,x
        lda pre2,x
        ora Span2,y
        sta ed2,x
        lda pre0,x
        ora Side0,y
        sta pre0+1,x
        lda pre1,x
        ora Side1,y
        sta pre1+1,x
        lda pre2,x
        ora Side2,y
        sta pre2+1,x
        lda t0
        sec
        sbc #4
        inx
        cpx #5
        bne .r
        lda #$FF
        sta ry+5
        lda #31                 ; the first row's bytes
        sta rdy
        ldx rm
        cmp ry,x
        bne .side
        lda ed0,x
        sta rp0
        lda ed1,x
        sta rp1
        lda ed2,x
        sta rp2
        inc rm
        bne .col
.side   lda pre0,x
        sta rp0
        lda pre1,x
        sta rp1
        lda pre2,x
        sta rp2
.col    lda rtime
        and #15
        tax
        lda RingGrey,x
        sta rpc
        rts

; RingKern: the first line of a row shows it and works out the next one's
; colour; the second works out the next one's bytes. Rows 0-31 are above the
; middle, 32-63 below.
        SUBROUTINE
RingKern
        lda rtime
        cmp #RING_FRAMES
        bcc .rings
        sbc #RING_FRAMES        ; the flash, fading
        asl
        eor #$0E
        and #$0E
        ldx #127
        sta WSYNC
        sta COLUBK
.f      sta WSYNC
        dex
        bne .f
        stx COLUBK
        jmp HiTail
.rings  lda #1                  ; reflected
        sta CTRLPF
        ldy #0
.row    sta WSYNC
        lda rpc
        sta COLUPF
        lda rp0
        sta PF0
        lda rp1
        sta PF1
        lda rp2
        sta PF2
        iny
        tya
        clc
        adc rtime
        and #15
        tax
        lda RingGrey,x
        sta rpc
        cpy #64
        beq .done
        sta WSYNC
        cpy #32
        bcs .bot
        dec rdy                 ; above: a ring's edge, or the sides outside it
        ldx rm
        lda rdy
        cmp ry,x
        bne .tside
        lda ed0,x
        sta rp0
        lda ed1,x
        sta rp1
        lda ed2,x
        sta rp2
        inc rm
        jmp .row
.tside  lda pre0,x
        sta rp0
        lda pre1,x
        sta rp1
        lda pre2,x
        sta rp2
        jmp .row
.bot    bne .on                 ; below: from the middle out
        lda #0
        sta rdy
        lda #5
        sta rm
        bne .calc
.on     inc rdy
.calc   ldx rm
        beq .bside
        dex
        lda rdy
        cmp ry,x
        bne .bin
        lda ed0,x
        sta rp0
        lda ed1,x
        sta rp1
        lda ed2,x
        sta rp2
        stx rm
        jmp .row
.bin    inx
.bside  lda pre0,x
        sta rp0
        lda pre1,x
        sta rp1
        lda pre2,x
        sta rp2
        jmp .row
.done   sta WSYNC               ; the last row's second line: dark, for the text
        lda #0
        sta PF0
        sta PF1
        sta PF2
        lda #$10
        sta CTRLPF
        jmp HiTail

        include "rings_tables.inc"
