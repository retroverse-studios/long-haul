; The galaxy in 6507: the shift register, the mix and the decode, as the
; model has them (model/rng.py, model/galaxy.py), and the chart's scan. The
; rooms reach it by FarCall. The ROM must do what the model does, and
; tests/test_galaxy.py looks at quadrants all over the galaxy to see that it does.
;
;   GalStep, GalBack  the register one on, one back. Keep X and Y
;   GalSeed           the register from the seed to quadrant 0
;   GalSeek           walk it to the quadrant seekq, six quadrants a call; carry set when there
;   GalMix            A = a world's index: mix(seed, the quadrant, the index), in mw
;   GalQuadA          decode the register's quadrant: star, station, nebula, danger, a written world
;   GalQuadW          A = a world: its kind, tech and name into the record
;   GalDanger         A = the quadrant's danger: its region's, then the written world's and the blind spot's rule
;   GalConcord        X = a quadrant: carry set if it is the Concord's
;   GalXYDist         A = x, X = y: its distance from the ship
;   GalScan2          two quadrants of the chart's scan into buf
;   GalChartRow       ga = a row: the Concord's quadrants in it, charted at the start
; GalBlind and GalBlindQ are in the fixed slice (cart_fixed.inc), for every slice.
;
; The register always holds the state of the quadrant regq, 0-255: GalSeed
; puts it at quadrant 0, and every walk keeps the two together.
;
; The record a room's text is built from (quad_zp.inc): qr_star, qr_danger,
; qr_flags (bit 0 a station, 1 a nebula, 2 the blind spot, 3 a written world,
; bits 4-5 its tier), qr_n, qr_wi (the written world's entry in Written),
; and for world j (the written world, if there is one, is world 0):
; qr_kt+j (kind + 1, or 0 for barren rock, and tech - 1 above it) and
; qr_syl+2j, qr_syl+2j+1 (s0 with bit 5 set if the third syllable is in the
; name, then s1 with s2 in bits 5-6).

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

; GalSeed: the register from the seed (rng.quadrant_state: a seed of 0 is
; START) eight steps on, to quadrant 0. Y is kept.
        SUBROUTINE
GalSeed lda seed
        sta reg
        lda seed+1
        sta reg+1
        ora reg
        bne .s
        lda #RNG_START_LO
        sta reg
        lda #RNG_START_HI
        sta reg+1
.s      ldx #8
.l      jsr GalStep
        dex
        bne .l
        stx regq                ; 0
        rts

; GalSeek: the register is at the quadrant regq and is walked to seekq,
; six quadrants (48 steps) a call. Carry set when it has arrived.
SEEK_QUADS = 6
        SUBROUTINE
GalSeek ldx #SEEK_QUADS
.l      lda regq
        cmp seekq
        beq .done
        bcs .back
        jsr GalStep8
        jmp .n
.back   ldy #8
.bs     jsr GalBack
        dey
        bne .bs
        dec regq
.n      dex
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
        lda #RNG_START_LO
        sta mix
        lda #RNG_START_HI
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
        lda #RNG_START_LO
        sta mix
        lda #RNG_START_HI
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

; GalDanger: A = the register's quadrant's danger, as galaxy.make_quadrant
; has it: its region's by the register's two bits; then 0 in the blind spot
; or at a port, and at least 1 at a wild or edge world (QTier). Uses t0, X.
        SUBROUTINE
GalDanger
        lda reg
        rol
        rol
        rol
        and #3
        sta t0
        ldx regq
        jsr GalConcord
        ldx t0
        bcc .drift
        lda DangerConcord,x
        jmp .w
.drift  lda DangerDrift,x
.w      sta t0
        ldx regq
        lda QTier,x
        beq .r                  ; nothing written here
        cmp #2
        beq .wild
        lda #0                  ; a port, or the blind spot
        rts
.wild   lda t0
        bne .x
        lda #1
.x      rts
.r      lda t0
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
        lda regq                ; a written world here?
        ldy #0
        ldx #0
.w      cmp Written,y
        beq .found
        iny                     ; four bytes an entry
        iny
        iny
        iny
        inx
        cpx #N_WRITTEN
        bne .w
        rts
.found  stx qr_wi               ; its entry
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
.wild   lda qr_danger
        bne .x
        inc qr_danger
.x      rts

; GalQuadW: A = a world's number, 0 to qr_n - 1. Its kind, tech and name
; into the record, at its number. The written world, if there is one, is
; world 0 and the generated ones are one lower in the model's count.
        SUBROUTINE
GalQuadW tax
        lda qr_flags
        and #8
        beq .gen
        cpx #0
        bne .sh
        lda qr_wi               ; the written world: its kind and tech from the table
        asl
        asl
        tay
        lda Written+3,y         ; tech, 0 for a wild or edge world
        beq .t
        sec
        sbc #1
.t      asl
        asl
        asl
        ora Written+2,y         ; kind + 1
        sta qr_kt
        lda #0
        sta qr_syl
        sta qr_syl+1
        rts
.sh     dex                     ; the generated ones are one lower
.gen    stx ga                  ; the model's index
        txa
        jsr GalMix
        ldy ga                  ; the world's number: one more after a written one
        lda qr_flags
        and #8
        beq .p
        iny
.p      sty gx
        lda mix
        and #7                  ; (h & $FF) % 8: six kinds, six and seven barren rock
        cmp #6
        bcc .k
        lda #$FF                ; barren: 0 after the one below
.k      clc
        adc #1                  ; kind + 1
        sta t0
        lda mix+1
        and #7                  ; tech - 1: (h >> 8) & 7
        asl
        asl
        asl
        ora t0
        sta qr_kt,y
        tya
        asl
        clc
        adc #qr_syl
        tax                     ; ZP destination: qr_syl + 2*y
; GalPackSyl: pack syllables of mix (mw) into ZP $00,x (s0|third<<5) and $01,x (s1|s2<<5).
GalPackSyl
        lda mix+1               ; galaxy.name_from(h >> 3): s0 = (h >> 4) & 31
        lsr
        lda mix
        ror
        lsr
        lsr
        lsr
        sta $00,x
        lda mix+1               ; s1 = (h >> 9) & 31
        lsr
        and #31
        sta t0
        lda mix+1               ; s2 = h >> 14, into bits 5-6
        and #$C0
        lsr
        ora t0
        sta $01,x
        lda mix
        and #8                  ; three syllables if (h >> 3) & 1 ...
        beq .x
        ldy $00,x               ; ... and the three fit in eight letters
        lda SylLen,y
        ldy t0
        clc
        adc SylLen,y
        sta t0
        lda $01,x
        lsr
        lsr
        lsr
        lsr
        lsr
        tay
        lda SylLen,y
        clc
        adc t0
        cmp #NAME_MAX+1
        bcs .x
        lda $00,x
        ora #$20
        sta $00,x
.x      rts

; ------------------------------------------------------------------ the scan
; GalScan2: two quadrants of the chart's scan, row scanrow from column scol:
; each one's store opcode into buf at its column: $85 black for an
; uncharted quadrant, $86 or $84 for a charted one by the overlay (chart: in
; reach of the ship or not; danger: calm or wild). Every quadrant's danger,
; the model's, goes to RAM bank 3 for the chart's text. The register is walked to each: one
; quadrant on from the last, or from the seed for the scan's first quadrant
; (and if it is somewhere else, the scan starts again). Carry set when the
; row's sixteen are done; scol moves on.
        SUBROUTINE
GalScan2
        lda scol
        cmp #16
        bcc .ok
        sec                     ; the row is done already
        rts
.ok     lda #2
        ldx ovl
        cpx #2
        bcc .two_q
        lda #1                  ; the news: one quadrant a unit, for its delay
.two_q  sta scnt
.q      lda scanrow             ; the quadrant wanted
        asl
        asl
        asl
        asl
        ora scol
        beq .seed               ; the scan's first: from the seed
        sec
        sbc #1
        cmp regq
        beq .fwd                ; the one after the register's
        lda #0                  ; out of step: the scan starts again
        sta scanrow
        sta scol
.seed   jsr GalSeed
        jmp .lvl
.fwd    jsr GalStep8
; Its danger into RAM bank 3, charted or not; then its level, 0-2, for the
; overlay ovl, into Y
.lvl    jsr GalDanger
        pha
        ldx regq
        jsr GalDangerPut
        ldx regq
        jsr StCharted
        bne .ch
        pla
        lda #0                  ; uncharted: black
        jmp .got
.ch     pla
        ldx ovl
        beq .reach
        dex
        beq .danger
        dex
        bne .market
        lda regq                ; the news: fresh (<= 2 or $FF = -1 ahead), or old
        jsr GalDelay
        cmp #$FF
        beq .two
        cmp #NEWS_FRESH+1
        bcc .two
        bcs .one
.market bit nwi+1               ; the market: pays well, as heard (chtext.inc's NwUnit)
        bpl .one                ; not all heard yet
        lda regq
        clc
        adc #<(MKP + $F000)
        sta mw
        lda #>(MKP + $F000)
        adc #0
        sta mw+1
        ldy #0
        jsr StRead
        beq .one                ; no buyer
        pha
        lda regq
        lsr
        ora #<(MKG + $F000)
        sta mw
        lda #>(MKG + $F000)
        sta mw+1
        jsr StRead
        tax
        lda regq
        lsr
        txa
        bcc .lo
        lsr
        lsr
        lsr
        lsr
.lo     and #15
        tax
        pla
        cmp GalWell,x
        bcs .two
        bcc .one
.reach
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
        pla
        bcs .one
        jsr GalXYDist
        beq .one                ; the ship's own quadrant
        cmp crange1              ; the drive's range, + 1
        bcs .one
        cmp fuel
        beq .two
        bcs .one                ; more fuel than the ship has
.two    lda #2
        bne .got
.danger cmp #2
        bcs .two
.one    lda #1
.got    tay
        ldx scol
        lda OpCod,y
        sta buf,x
        inc scol
        dec scnt
        beq .e
        jmp .q
.e      lda scol
        cmp #16
        beq .done
        clc
        rts
.done   sec
        rts

OpCod   .byte $85,$86,$84       ; sta, stx, sty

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

; GalDelay: A = a quadrant: A = the days its news is old (news.inc).
        SUBROUTINE
GalDelay
        NDELAY GalNear, GalBcn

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

; GalStep8: advance reg 8 steps and increment regq. Keeps X.
        SUBROUTINE
GalStep8
        ldy #8
.s      jsr GalStep
        dey
        bne .s
        inc regq
        rts

; GalDangerPut: A = danger 0-3 of quadrant X into RAM bank 3 DANGERS.
        SUBROUTINE
GalDangerPut
        sta mb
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
.s      jmp StDangerPut

; GalBuild1: one unit of decoding quadrant nwq (0-255) into RAM banks BANK_GAL
; and BANK_NAMES for any 16-bit seed. scol=0 starts quadrant nwq (register,
; blind/written check); scol=1..buf+1 decodes generated world (scol-1) (~1,900
; cycles worst case). Carry set when quadrant 255 finishes.
        SUBROUTINE
GalBuild1
        lda scol
        bne .genw
        lda nwq
        bne .step
        jsr GalSeed             ; quadrant 0: start register from seed
        jmp .chkbl
.step   jsr GalStep8
.chkbl  lda #0
        sta buf                 ; has_port = 0
        lda nwq
        jsr GalBlindQ
        bcc .notbl
        jmp .nextq
.notbl  lda reg                 ; generated worlds: (reg >> 2) & 3
        lsr
        lsr
        and #3
        sta buf+1               ; limit
        ldy #0                  ; scan Written (24 entries, 4 bytes each)
        ldx #0
.wloop  lda Written,y
        cmp nwq
        beq .wfound
        iny
        iny
        iny
        iny
        inx
        cpx #N_WRITTEN
        bne .wloop
        beq .chkgen
.wfound lda buf+1               ; written world takes slot 0: cap generated to <= 2
        cmp #3
        bcc .wlim
        lda #2
        sta buf+1
.wlim   lda Written+2,y         ; kind + 1 (0 for wild/edge: no market)
        beq .chkgen
        sec
        sbc #1                  ; kind 0..5
        asl
        asl
        ora #3                  ; index = 3 (written world)
        sta buf+4
        lda Written+3,y         ; tech 1..8
        sec
        sbc #1
        asl
        asl
        asl
        asl
        asl
        ora buf+4
        sta buf+4               ; meta byte
        txa                     ; written port index 0..7 (matches JwWritten order)
        ora #$80
        sta buf+5               ; syl0 = $80 | written_idx
        lda #0
        sta buf+6               ; syl1 = 0
        jsr .append
.chkgen lda buf+1               ; any generated worlds to decode?
        beq .portbit            ; none: finish quadrant in this same unit
        lda #1
        sta scol
        clc
        rts
.genw   sec                     ; decode generated world i = scol - 1
        sbc #1
        sta buf+2
        jsr GalMix              ; mix(seed, regq, i) -> mw (mix)
        lda mix
        and #7
        cmp #6
        bcs .gnext              ; 6 or 7: barren rock (no market)
        asl
        asl
        ora buf+2               ; index 0..2
        sta buf+4
        lda mix+1
        and #7                  ; tech - 1
        asl
        asl
        asl
        asl
        asl
        ora buf+4
        sta buf+4               ; meta byte
        ldx #buf+5              ; pack syllables into buf+5, buf+6 (shared with GalQuadW)
        jsr GalPackSyl
        jsr .append
.gnext  lda scol
        cmp buf+1
        bcs .gdone
        inc scol
        clc
        rts
.gdone  lda #0
        sta scol
.portbit
        lda buf
        beq .nextq
        lda #<(GAL_PORTMAP+$F000)
        sta mw
        lda #>(GAL_PORTMAP+$F000)
        sta mw+1
        lda #<(GAL_PORTMAP+$F400)
        sta tptr
        lda #>(GAL_PORTMAP+$F400)
        sta tptr+1
        lda nwq
        lsr
        lsr
        lsr
        tay
        lda #BANK_GAL
        jsr BankRd
        sta t0
        lda nwq
        and #7
        tax
        lda StBit,x
        ora t0
        tax
        lda #BANK_GAL
        jsr BankWr
.nextq  inc nwq
        bne .more
        ; All 256 quadrants built: write 16-bit market count into GAL_NW_N
        lda #<(GAL_NW_N+$F400)
        sta tptr
        lda #>(GAL_NW_N+$F400)
        sta tptr+1
        ldy #0
        ldx nwi
        lda #BANK_GAL
        jsr BankWr
        iny
        ldx nwi+1
        lda #BANK_GAL
        jsr BankWr
        sec
        rts
.more   clc
        rts

; .append: store (nwq, buf+4) into BANK_GAL GAL_MKT[2*nwi] and
; (buf+5, buf+6) into BANK_NAMES GAL_SYL[2*nwi], set buf=1, inc nwi.
.append lda #1
        sta buf
        lda nwi
        asl
        sta tptr
        lda nwi+1
        rol
        sta tptr+1
        ; BANK_NAMES: GAL_SYL = $000 -> tptr+$F400
        lda tptr+1
        pha
        clc
        adc #>(GAL_SYL+$F400)
        sta tptr+1
        ldy #0
        ldx buf+5
        lda #BANK_NAMES
        jsr BankWr
        iny
        ldx buf+6
        lda #BANK_NAMES
        jsr BankWr
        ; BANK_GAL: GAL_MKT = $022 -> tptr+$F422
        pla
        sta tptr+1
        lda tptr
        clc
        adc #<(GAL_MKT+$F400)
        sta tptr
        lda tptr+1
        adc #>(GAL_MKT+$F400)
        sta tptr+1
        ldy #0
        ldx nwq
        lda #BANK_GAL
        jsr BankWr
        iny
        ldx buf+4
        lda #BANK_GAL
        jsr BankWr
        inc nwi
        bne .ax
        inc nwi+1
.ax     rts
