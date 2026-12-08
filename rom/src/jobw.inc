; ------------------------------------------------------------------ the market worlds
; Slice SL_JOBW: every world with a market, in the model's order
; (tools/jobs.py), and the two things done with the list: the scan for the
; jobs board (those within JOB_REACH of it) and a world's name.

        include "jobs_tables.inc"

; JwScan: up to JW_UNIT worlds of the list from jb_i, those within JOB_REACH
; quadrants of (jb_x, jb_y) and not in its own: X = 0 counts them into jb_n;
; X = 1 counts jb_n down and stops on the one it reaches 0 at: its place in
; jb_pk, its wid in jb_wl and jb_hi, its distance in jb_d. Carry set when
; the list is done, or the world found (X = 1). Uses mw, t0 and gx.
JW_UNIT = 22                    ; about 2,600 cycles
        SUBROUTINE
JwScan  stx gx
        lda #JW_UNIT
        sta t0
        lda #<JwQ               ; mw: at JwQ + jb_i
        clc
        adc jb_i
        sta mw
        lda #>JwQ
        adc jb_i+1
        sta mw+1
.e      lda jb_i+1              ; the list done?
        cmp #>JW_N
        bne .go
        lda jb_i
        cmp #<JW_N
        bne .go
        sec
        rts
.go     ldy #0
        lda (mw),y              ; its quadrant
        and #15                 ; |dx|
        sec
        sbc jb_x
        bcs .dx
        eor #$FF
        adc #1
.dx     sta jb_d
        lda (mw),y              ; |dy|
        lsr
        lsr
        lsr
        lsr
        sec
        sbc jb_y
        bcs .dy
        eor #$FF
        adc #1
.dy     cmp jb_d                ; the larger
        bcc .d
        sta jb_d
.d      lda jb_d
        beq .next               ; its own quadrant
        cmp #JOB_REACH+1
        bcs .next
        lda gx
        bne .pick
        inc jb_n
        bne .next
        inc jb_n+1
        bne .next
.pick   lda jb_n
        ora jb_n+1
        beq .this
        lda jb_n
        bne .lo
        dec jb_n+1
.lo     dec jb_n
.next   inc mw
        bne .i
        inc mw+1
.i      inc jb_i
        bne .n
        inc jb_i+1
.n      dec t0
        bne .e
        clc
        rts
.this   lda jb_i                ; this one
        sta jb_pk
        lda jb_i+1
        sta jb_pk+1
        lda (mw),y              ; its wid: the quadrant * 4 + its index
        sta jb_wl
        lda #0
        asl jb_wl
        rol
        asl jb_wl
        rol
        sta jb_hi
        lda mw                  ; its index, JW_N on
        clc
        adc #<JW_N
        sta mw
        lda mw+1
        adc #>JW_N
        sta mw+1
        lda (mw),y
        ora jb_wl
        sta jb_wl
        sec
        rts

; JwName: the name of world mw (its place in the list), at column jb_col
; (a FarCall brings Y the slice); Y the column after. Uses X, mw and t0.
        SUBROUTINE
JwName  ldy jb_col
        lda mw                  ; its syllables: mw becomes a pointer into JwS0
        clc
        adc #<JwS0
        sta mw
        lda mw+1
        adc #>JwS0
        sta mw+1
        sty t0
        ldy #0
        lda (mw),y
        ldy t0
        tax
        bmi .written
        jsr .syl                ; s0
        jsr .next
        jsr .syl                ; s1
        jsr .next
        cmp #$FF
        beq .x                  ; no third
.syl    sta t0                  ; a syllable: its two or three letters
        asl
        adc t0
        tax
        lda JSyl,x
        jsr TxtPut
        lda JSyl+1,x
        jsr TxtPut
        lda JSyl+2,x
        beq .x
        jmp TxtPut
.next   lda mw                  ; the next table: JW_N on
        clc
        adc #<JW_N
        sta mw
        lda mw+1
        adc #>JW_N
        sta mw+1
        sty t0
        ldy #0
        lda (mw),y
        ldy t0
.x      rts
.written
        and #$7F
        tax
        lda JwWOff,x
        tax
        lda JwWritten,x
        sta t0
.w      inx
        lda JwWritten,x
        jsr TxtPut
        dec t0
        bne .w
        rts
