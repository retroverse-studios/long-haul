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

; ------------------------------------------------------------------ chart markers
; CkMarkers: pulse CkDots each frame (called from CkFrame when scan == 0) for:
;   1. Active held job destinations (all overlays, 16f on / 16f off).
;   2. Known relay beacons on News overlay (lit: 8f pulse; dark & charted: 32f pulse).
;   3. Discovered rumour/story sites on Chart overlay (3 sites/frame, 16f pulse).
        SUBROUTINE
CkMarkers
        lda newgame             ; bit 7: a game is being dealt, and the jobs are not yet cleared
        and #$80
        ora scan
        beq .go
        rts
.go     lda #JOBS-SHIP          ; 1. Active held jobs
        sta ga
.jl     ldy ga
        jsr StGet
        bpl .jn
        iny
        iny
        iny
        iny                     ; due lo
        lda day
        sta t0
        jsr StGet
        cmp t0
        iny
        jsr StGet
        sbc day+1
        bcc .jn
        iny
        iny
        iny                     ; wid lo (+8)
        jsr StGet
        sta r0
        iny                     ; wid hi (+9)
        jsr StGet
        lsr
        ror r0
        lsr
        ror r0
        lda #$10
        jsr CkPhase
        lda r0
        jsr CkDotPulse
.jn     lda ga
        clc
        adc #10
        sta ga
        cmp #[JOBS-SHIP]+30
        bne .jl

        lda ovl                 ; 2. Relay beacons on News overlay (ovl == 2): 3 beacons/frame
        cmp #2
        bne .sites
        ldy #LIT-SHIP
        jsr StGet
        sta r1                  ; lit bitmask
        ldx #3
        lda frame
        lsr
        bcc .b0
        lsr r1
        lsr r1
        lsr r1
        lda #3
        ldx #N_BEACONS
        bne .bgo
.b0     lda #0
.bgo    sta r0                  ; beacon index (0..2 or 3..5)
        stx gx                  ; end index (3 or 6)
.bl     ldx r0
        lda CkBcn+N_BEACONS,x
        asl
        asl
        asl
        asl
        ora CkBcn,x
        sta ga                  ; beacon quadrant
        lsr r1
        bcc .bdark
        lda #$08                ; lit beacon: fast pulse
        jsr CkPhase
        lda ga
        jsr CkDotPulse
        jmp .bn
.bdark  ldx ga
        jsr StCharted
        beq .bn
        lda #$20                ; dark charted beacon: slow pulse
        jsr CkPhase
        lda ga
        jsr CkDotPulse
.bn     inc r0
        lda r0
        cmp gx
        bcc .bl
        rts

.sites  lda ovl                 ; 3. Discovered sites on Chart overlay (ovl == 0)
        bne .x
        lda frame               ; 3 sites/frame: s = (frame & 7) * 3 -> 0..21
        and #7
        sta ga
        asl
        clc
        adc ga
        sta ga
        lda #3
        sta r1
        lda #$10
        jsr CkPhase
.sl     lda ga
        lsr
        lsr
        lsr
        tay                     ; byte 0..2 in DISCOVERED
        lda #<(DISCOVERED+$F000)
        sta mw
        lda #>(DISCOVERED+$F000)
        sta mw+1
        lda #BANK_EXT
        jsr BankRd
        sta r0
        lda ga
        and #7
        tax
        lda StBit,x
        and r0
        beq .sn
        ldx ga
        lda CkSiteQ2,x
        jsr CkDotPulse
.sn     inc ga
        dec r1
        bne .sl
.x      rts

; CkPhase: A = blink bit mask ($08, $10, or $20). Sets t0 = $FF if (frame & A) == 0, else 0.
        SUBROUTINE
CkPhase and frame
        beq .on
        lda #0
        sta t0
        rts
.on     lda #$FF
        sta t0
        rts

; CkDotPulse: A = quadrant (y*16 + x), t0 = $FF set dot / 0 clear dot.
; Clobbers A, X, Y, mb, mw, tptr (keeps r0, r1, ga, gx, t0).
        SUBROUTINE
CkDotPulse
        pha
        and #15
        tax
        lda CkCellBit,x
        sta mb
        lda CkCellByte,x
        clc
        adc #2
        sta mw
        pla
        lsr
        lsr
        lsr
        lsr
        ldx #BANK_A
        cmp #8
        bcc .b
        ldx #BANK_B
        and #7
.b      asl
        asl
        asl
        clc
        adc mw
        clc
        adc #<CkDots
        sta mw
        sta tptr
        lda #>CkDots
        adc #0
        sta mw+1
        clc
        adc #4
        sta tptr+1
        ldy #0
        txa
        pha
        jsr BankRd
        bit t0
        bmi .on
        eor #$FF
        ora mb
        eor #$FF
        jmp .wr
.on     ora mb
.wr     tax
        pla
        jmp BankWr

CkCellByte .byte 0,0,0,0,1,1,1,2,2,3,3,3,4,4,4,4
CkCellBit  .byte $40,$10,$04,$01,$04,$10,$40,$10,$80,$40,$10,$04,$01,$04,$10,$40
CkBcn      BCN_TABLES
CkSiteQ2   WRITTEN_QUADS
