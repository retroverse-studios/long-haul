; The galaxy in 6507: the shift register, the mix and the decode, as the
; model has them (model/rng.py, model/galaxy.py), and the chart's scan. The
; rooms reach it by FarCall. The ROM must do what the model does, and
; tests/test_galaxy.py walks every quadrant to see that it does.
;
;   GalStep, GalBack  the register one on, one back. Keep X and Y
;   GalSeek           walk it to the quadrant seekq, 64 steps a call; carry set when there
;   GalMix            A = a world's index: mix(seed, the quadrant, the index), in mw
;   GalQuadA          decode the register's quadrant: star, station, nebula, danger, a written world
;   GalQuadW          A = a world: its kind, tech and name into the record
;   GalDanger         A = the quadrant's danger, by its region
;   GalConcord        X = a quadrant: carry set if it is the Concord's
;   GalBlind          A = x, X = y: carry set if in the blind spot
;   GalXYDist         A = x, X = y: its distance from the ship
;   GalScanRow        X = a row of the chart: its 16 store opcodes into buf
;   The text: TxtPut, TxtStr, TxtU8, TxtU2, TxtDay, TxtCode, TxtKind, TxtName, TxtPad
;
; The record a room's text is built from (quad_zp.inc): qr_star, qr_danger,
; qr_flags (bit 0 a station, 1 a nebula, 2 the blind spot, 3 a written world,
; bits 4-5 its tier), qr_n, qr_wi, qr_kt (a world: kind + 1, or 0 for barren
; rock, and tech - 1 above it), qr_syl (a world: s0 with the third's mark,
; then s1 with s2).

mix     = mw                    ; the mix's register: the kit's multiply is out

; ------------------------------------------------------------------ the register
        SUBROUTINE
GalStep lsr reg+1
        ror reg
        bcc .x
        lda reg+1
        eor #$B4
        sta reg+1
.x      rts

        SUBROUTINE
GalBack lda reg+1
        bpl .z                  ; the top bit set only if the taps went in
        eor #$B4
        sta reg+1
        sec
        bcs .r
.z      clc
.r      rol reg
        rol reg+1
        rts

; GalSeek: the register is at the quadrant regq ($FF: the seed itself) and is
; walked to seekq, 64 steps a call. Carry set when it has arrived.
        SUBROUTINE
GalSeek ldx #64                 ; 64 register steps: eight quadrants a call
.l      lda regq
        bmi .f
        cmp seekq
        beq .done
        bcs .back
.f      ldy #8
.fs     jsr GalStep
        dey
        bne .fs
        inc regq
        jmp .n
.back   ldy #8
.bs     jsr GalBack
        dey
        bne .bs
        dec regq
.n      dex
        dex
        dex
        dex
        dex
        dex
        dex
        dex
        bne .l
        lda regq
        cmp seekq
        beq .done
        clc
        rts
.done   sec
        rts

; GalMix: A = a world's index in its quadrant. The model's mix of the seed,
; the quadrant and the index: each byte exclusive-or'd in and stirred eight
; steps; a state of nought goes back to the start. In mw.
        SUBROUTINE
GalMix  sta t0
        lda #SEED_LO
        sta mix
        lda #SEED_HI
        sta mix+1
        lda seed
        jsr GalMixByte
        lda seed+1
        jsr GalMixByte
        lda regq
        jsr GalMixByte
        lda #0
        jsr GalMixByte
        lda t0
        jsr GalMixByte
        lda #0                ; fall through: the last byte
GalMixByte                     ; A exclusive-or'd in, and eight steps
        eor mix
        sta mix
        ldy #8
.s      lsr mix+1
        ror mix
        bcc .n
        lda mix+1
        eor #$B4
        sta mix+1
.n      dey
        bne .s
        lda mix
        ora mix+1
        bne .ok
        lda #SEED_LO
        sta mix
        lda #SEED_HI
        sta mix+1
.ok     rts

; ------------------------------------------------------------------ the quadrants
        SUBROUTINE
GalConcord                      ; X = a quadrant: carry set if it is the Concord's
        txa
        and #15
        sec
        sbc #CONCORD_X
        bpl .x
        eor #$FF
        clc
        adc #1
.x      cmp #CONCORD_REACH+1
        bcs .no
        txa
        lsr
        lsr
        lsr
        lsr
        sec
        sbc #CONCORD_Y
        bpl .y
        eor #$FF
        clc
        adc #1
.y      cmp #CONCORD_REACH+1
        bcs .no
        sec
        rts
.no     clc
        rts

        SUBROUTINE
GalBlind                        ; A = x, X = y: carry set if in the blind spot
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

        SUBROUTINE
GalXYDist                       ; A = x, X = y: A = quadrants from the ship to it
        sec
        sbc shipx
        bpl .x
        eor #$FF
        clc
        adc #1
.x      sta ga
        txa
        sec
        sbc shipy
        bpl .y
        eor #$FF
        clc
        adc #1
.y      sta gx
        cmp ga
        bcs .d
        lda ga
.d      cmp #0                  ; the flags say whether it is nought
        rts

        SUBROUTINE
GalDistY                        ; for a room, by FarCall: Y = the distance
        jsr GalXYDist
        tay
        rts

        SUBROUTINE
GalDanger                       ; A = the register's quadrant's danger, by its region
        lda reg
        rol
        rol
        rol
        and #3
        sta t0
        ldx regq
        jsr GalConcord
        lda t0
        tax
        bcc .drift
        lda DangerConcord,x
        rts
.drift  lda DangerDrift,x
        rts

; GalQuadA: the register's quadrant into the record, its worlds apart.
        SUBROUTINE
GalQuadA
        lda regq
        and #15
        sta ga
        lda regq
        lsr
        lsr
        lsr
        lsr
        sta gx
        lda #0
        sta qr_flags
        sta qr_n
        sta qr_wi
        lda reg
        and #3
        sta qr_star
        lda ga
        ldx gx
        jsr GalBlind
        bcc .open
        lda #4                  ; the blind spot: nothing generated, nothing dangerous
        sta qr_flags
        lda #0
        sta qr_danger
        rts
.open   lda reg
        and #$10
        beq .s
        inc qr_flags            ; a station
.s      lda reg
        and #$20
        beq .n
        lda reg+1
        and #$40
        beq .n
        lda qr_flags
        ora #2                  ; a nebula
        sta qr_flags
.n      jsr GalDanger
        sta qr_danger
        lda reg
        lsr
        lsr
        and #3
        sta qr_n
        lda gx                  ; a written world here?
        asl
        asl
        asl
        asl
        ora ga
        sta t0
        ldy #0
        ldx #0
.w      lda Written,y
        cmp t0
        beq .found
        iny
        iny
        iny
        iny
        iny
        iny
        inx
        cpx #N_WRITTEN
        bne .w
        rts
.found  stx qr_wi
        lda Written+1,y
        asl
        asl
        asl
        asl
        ora qr_flags
        ora #8                  ; a written world: the tier above the three bits
        sta qr_flags
        inc qr_n                ; one more world, three at most
        lda qr_n
        cmp #4
        bcc .c
        lda #3
        sta qr_n
.c      lda Written+1,y         ; a port is tame; a wild or edge world is not
        cmp #1
        bne .wild
        lda #0
        sta qr_danger
        rts
.wild  lda qr_danger
        bne .x
        inc qr_danger
.x      rts

; GalQuadW: A = a world's number, 0 to qr_n - 1. Its kind, tech and name
; into the record. The written world, if there is one, is the first.
        SUBROUTINE
GalQuadW tax
        lda qr_flags
        and #8
        beq .gen
        cpx #0
        bne .sh
        ldy qr_wi               ; the written world: its kind and tech from the table
        lda Written+3,y
        sec
        sbc #1
        asl
        asl
        asl
        ora Written+2,y
        sta qr_kt
        lda #0
        sta qr_syl
        sta qr_syl+1
        rts
.sh     dex                     ; the generated ones are one lower
.gen    stx ga                  ; their index
        lda ga
        jsr GalMix
        lda mix
        and #7                  ; six and seven are barren rock
        cmp #6
        bcc .k
        lda #0
.k      sta gx                  ; kind + 1
        lda mix+1
        and #7                  ; tech - 1
        asl
        asl
        asl
        ora gx
        ldy ga
        ldx qr_flags            ; the written world, if there is one, is the first
        and #8
        beq .p
        iny
.p      sta qr_kt,y
        tya
        asl
        tax
        lda mix
        and #8                  ; a third syllable: the mark goes to bit 5
        asl
        asl
        sta gx
        lda mix
        lsr
        lsr
        lsr
        lsr
        and #31                 ; s0: bits 4-8
        ora gx
        sta qr_syl,x
        lda mix+1
        lsr
        and #31                 ; s1: bits 9-13
        sta gx
        lda mix+1
        lsr
        lsr
        lsr
        lsr
        lsr
        lsr                     ; s2: bits 14-15
        asl
        asl
        asl
        asl
        asl
        ora gx
        sta qr_syl+1,x
        rts

; ------------------------------------------------------------------ the scan
; GalBlindQ: A = a quadrant: carry set if it is in the blind spot. For the
; rooms, by FarCall, which changes X.
        SUBROUTINE
GalBlindQ
        tax
        txa
        and #15
        pha
        txa
        lsr
        lsr
        lsr
        lsr
        tax
        pla
        jmp GalBlind

; GalScan2: the register is at some quadrant; two on from it, each one's
; store opcode into buf at scol: $85 black for an uncharted quadrant, $86 or
; $84 for a charted one by the overlay (chart: in reach of the ship or not;
; danger: calm or wild). The charted ones' dangers go to RAM bank 3 for the
; chart's text. Carry set when the row's sixteen are done; scol moves on. A
; row is eight calls: a piece is 27 ticks on an uncharted row and 25 on a
; charted one, where each quadrant does more.
        SUBROUTINE
GalScan2
        lda scol
        cmp #16
        bcc .ok
        sec                     ; the row is done already
        rts
.ok     lda #2
        pha                     ; the quadrants still to do: Y is GalLevel's
.q      lda #8
        sta ga
.s      jsr GalStep
        dec ga
        bne .s
        inc regq
        lda scol
        pha                     ; the column: GalLevel uses the scratch bytes
        jsr GalLevel
        tay
        pla
        tax
        lda OpCod,y
        sta buf,x
        inc scol
        pla
        sec
        sbc #1
        beq .e
        pha
        jmp .q
.e      lda scol
        cmp #16
        beq .done
        clc
        rts
.done   sec
        rts

OpCod   .byte $85,$86,$84       ; sta, stx, sty

        SUBROUTINE
GalLevel                        ; A = the quadrant regq's level, 0-2, for the overlay ovl
        ldx regq
        jsr StCharted
        beq .zero
        jsr GalDanger
        pha
        ldx regq
        jsr StDanger
        pla
        ldx ovl
        bne .danger
        lda regq                ; the chart's overlay: in reach?
        lsr
        lsr
        lsr
        lsr
        tax                     ; y
        lda regq
        and #15                 ; x
        pha
        jsr GalBlind
        bcs .one
        pla
        jsr GalXYDist
        beq .one                ; the ship's own quadrant
        cmp #JUMP_RANGE+1
        bcs .one
        cmp fuel
        beq .two
        bcs .one                ; more fuel than the ship has
.two    lda #2
        rts
.danger cmp #2
        bcc .one
        lda #2
        rts
.one    lda #1
        rts
.zero   lda #0
        rts

; GalChartRow: ga = a row (a FarCall changes X, so not X). Its two bytes of
; the charted map into buf: a quadrant is charted if it is the Concord's and
; not in the blind spot.
        SUBROUTINE
GalChartRow
        lda #0
        sta buf
        sta buf+1
        ldx #0                  ; x
.l      lda ga
        asl
        asl
        asl
        asl
        stx gx
        ora gx
        tax
        jsr GalConcord
        bcc .off
        lda gx
        ldx ga
        jsr GalBlind
        bcs .off
        lda gx
        and #7
        tay
        lda StBit,y
        ldx gx
        cpx #8
        bcs .hi
        ora buf
        sta buf
        jmp .off
.hi     ora buf+1
        sta buf+1
.off    ldx gx
        inx
        cpx #16
        bne .l
        rts

