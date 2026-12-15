; ------------------------------------------------------------------ the market worlds
; Slice SL_JOBW: scans the multi-seed market world list in RAM bank 4 (BANK_GAL:
; GAL_NW_N, GAL_MKT) for the jobs board, and prints world names from RAM bank 5
; (BANK_NAMES: GAL_SYL) plus JSyl and JwWritten (tools/jobs.py).

        include "jobs_tables.inc"

; JwScan: up to JW_UNIT worlds of BANK_GAL's GAL_MKT from jb_i, those within
; JOB_REACH quadrants of (jb_x, jb_y) and not in its own: X = 0 counts them
; into jb_n; X = 1 counts jb_n down and stops on the one it reaches 0 at: its
; place in jb_pk, its wid in jb_wl and jb_hi, its distance in jb_d. Carry set
; when the list is done, or the world found (X = 1). Uses mw, t0, r0, r1, gx.
JW_UNIT = 16                    ; ~2,400 cycles (well inside BOARD_BUDGET 2,944)
        SUBROUTINE
JwScan  stx gx
        lda #<(GAL_NW_N+$F000)  ; read 16-bit market count into (r1, r0)
        sta mw
        lda #>(GAL_NW_N+$F000)
        sta mw+1
        ldy #0
        lda #BANK_GAL
        jsr BankRd
        sta r0
        iny
        lda #BANK_GAL
        jsr BankRd
        sta r1
        lda #JW_UNIT
        sta t0
        lda jb_i                ; mw = GAL_MKT + $F000 + 2 * jb_i
        asl
        sta mw
        lda jb_i+1
        rol
        sta mw+1
        lda mw
        clc
        adc #<(GAL_MKT+$F000)
        sta mw
        lda mw+1
        adc #>(GAL_MKT+$F000)
        sta mw+1
.e      lda jb_i+1              ; the list done?
        cmp r1
        bne .go
        lda jb_i
        cmp r0
        bne .go
        sec
        rts
.go     ldy #0
        lda #BANK_GAL
        jsr BankRd              ; byte 0: quadrant
        sta r2
        and #15                 ; |dx|
        sec
        sbc jb_x
        bcs .dx
        eor #$FF
        adc #1
.dx     sta jb_d
        lda r2                  ; |dy|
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
.next   lda mw                  ; advance 2 bytes in GAL_MKT
        clc
        adc #2
        sta mw
        bcc .i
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
        lda r2                  ; wid = quadrant * 4 + (meta & 3)
        sta jb_wl
        lda #0
        asl jb_wl
        rol
        asl jb_wl
        rol
        sta jb_hi
        ldy #1
        lda #BANK_GAL
        jsr BankRd              ; byte 1: meta (index in bits 0-1)
        and #3
        ora jb_wl
        sta jb_wl
        sec
        rts

; JwName: the name of world mw (its place in GAL_MKT), at column jb_col
; (a FarCall brings Y the slice); Y the column after. Uses X, mw, t0, r0, r1.
        SUBROUTINE
JwName  asl mw                  ; mw = GAL_SYL + $F000 + 2 * place
        rol mw+1
        lda mw+1
        clc
        adc #>(GAL_SYL+$F000)
        sta mw+1
        ldy #0
        lda #BANK_NAMES
        jsr BankRd              ; syl0 (or $80 | written_port_idx)
        sta r0
        iny
        lda #BANK_NAMES
        jsr BankRd              ; syl1
        sta r1
        ldy jb_col
        lda r0
        bmi .written
        and #31
        jsr .syl                ; s0
        lda r1
        and #31
        jsr .syl                ; s1
        lda r0
        and #$20                ; 3rd syllable flag
        beq .x
        lda r1
        lsr
        lsr
        lsr
        lsr
        lsr                     ; s2 (0..3)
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
