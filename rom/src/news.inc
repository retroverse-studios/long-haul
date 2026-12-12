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
; ship. At most MAX_DELAY. Uses X, Y, t0, mw, mw+1, mb, r0, r1, r2, and 4 bytes of stack more than its call. About
; 300 cycles, 450 with Lantern Reach and Cinder both lit.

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
        lda shipx               ; its distance to the ship
        ldx shipy
        jsr .dist
        sta mb
        lda r0                  ; the nearest lit beacon to it
        jsr .near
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
; distance. The Concord's four from the table; the others measured.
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
        ldy #LIT_O
        jsr StGet
        lsr
        lsr
        lsr
        lsr                     ; the beacons after the Concord's four
        ldx #BCN_FIXED
.b      lsr
        bcc .nb
        pha                     ; the bits still to look at
        txa
        pha                     ; and this beacon
        ldy {2},x               ; its x
        lda {2}+N_BEACONS,x     ; its y
        tax
        tya
        jsr .dist
        cmp r2
        bcs .far
        sta r2
.far    pla
        tax
        pla
.nb     inx
        cpx #N_BEACONS
        bcc .b
        lda r2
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
