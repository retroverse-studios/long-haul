; How old the news of a quadrant is: game.Game.delay, in 6507. A macro,
; because the chart's scan (the galaxy's slice) and its text (the chart's
; words) both need it, each with its own copy of the tables
; (tools/news.py): NDELAY Near, Bcn, where Near is NEAR_TABLE and Bcn the
; beacons' BCN_TABLES.
;
;   A = a quadrant, y * 16 + x  ->  A = the days its news is old.
;
; The distance to the ship, or through the lit beacons: the nearest lit
; beacon's distance from the quadrant, a day, and the nearest's from the
; ship. At most MAX_DELAY. When Lantern Reach (beacon BCN_FIXED, L-6) is lit,
; non-blind quadrants within LANTERN_REACH return $FF (-1 day, tomorrow's news).
; Uses X, Y, t0, ga, mw, mw+1, mb, r0, r1, r2, and 4 bytes of stack more than its call.

LIT_O           = LIT - SHIP    ; the lit beacons' byte, as StGet reads it

        MAC NDELAY
        sta r0                  ; the quadrant
        and #15
        sta mw
        lda r0
        lsr
        lsr
        lsr
        lsr
        sta mw+1
        ldy #LIT_O              ; read LIT once: bits 4+ are the dark beacons
        jsr StGet
        lsr
        lsr
        lsr
        lsr
        sta ga
        lda shipx               ; its distance to the ship
        ldx shipy
        jsr .dist
        sta mb
        lda #$FF                ; r1 < 0 signals the quadrant pass (for Lantern Reach -1)
        sta r1
        lda r0                  ; the nearest lit beacon to it
        jsr .near
        cmp #$FF
        beq .r                  ; -1 day: tomorrow's news from Lantern Reach
        sta r1
        lda shipx               ; and to the ship
        sta mw
        lda shipy
        sta mw+1
        asl
        asl
        asl
        asl
        ora shipx
        jsr .near
        sec                     ; through them: and a day
        adc r1
        cmp mb
        bcs .s
        sta mb
.s      lda mb
        cmp #MAX_DELAY+1
        bcc .r
        lda #MAX_DELAY
.r      rts

; A = a quadrant, mw and mw+1 its x and y: A = the nearest lit beacon's
; distance, or $FF if measuring the quadrant (r1 < 0) and Lantern Reach is lit
; within LANTERN_REACH (and not in the blind spot). Unrolled over the 2 dark
; beacons (BCN_FIXED = Lantern Reach, BCN_FIXED+1 = Cinder) for speed & stack.
.near   lsr
        tay
        lda {1},y
        bcc .lo
        lsr
        lsr
        lsr
        lsr
.lo     and #15
        sta r2
        lda ga                  ; bit 0 = Lantern Reach, bit 1 = Cinder
        beq .ndone
        lsr
        bcc .cinder
        lda {2}+BCN_FIXED
        ldx {2}+N_BEACONS+BCN_FIXED
        jsr .dist
        bit r1                  ; quadrant pass (r1 < 0)?
        bpl .lrmin
        cmp #LANTERN_REACH+1
        bcs .lrmin
        pha
        lda r0
        jsr GalBlindQ
        pla
        bcs .lrmin
        lda #$FF                ; -1 day ahead!
        rts
.lrmin  cmp r2
        bcs .cinder
        sta r2
.cinder lda ga
        and #2
        beq .ndone
        lda {2}+BCN_FIXED+1
        ldx {2}+N_BEACONS+BCN_FIXED+1
        jsr .dist
        cmp r2
        bcs .ndone
        sta r2
.ndone  lda r2
        rts

; A = x, X = y: A = the quadrants from (mw, mw+1) to there, the diagonal one.
.dist   sec
        sbc mw
        bcs .px
        eor #$FF
        adc #1
.px     tay
        txa
        sec
        sbc mw+1
        bcs .py
        eor #$FF
        adc #1
.py     sty t0
        cmp t0
        bcs .m
        lda t0
.m      rts
        ENDM
