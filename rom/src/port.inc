; The port: docked at the world chosen. For now its name and LEAVE; the
; market, fuel, repairs and the yard are to come (M3).

        SUBROUTINE
PortInit
        ldx #qr_star
        ldy #WREC
        lda #QREC_N
        jsr StLoad
        lda #0
        sta qlstate
        lda #3
        sta qldirty
        rts

        SUBROUTINE
PortWork
        tax
        bne .text
        lda btnNew
        bpl .text
        ldy #SH_DOCK            ; LEAVE: back to the quadrant, the ship in space
        lda #$FF
        jsr StPut
        lda #1
        sta arrive
        lda #ROOM_QUAD
        sta nextroom
.text   lda qldirty
        beq .x
        TIME_LEFT BUILD_TICKS
        bcc .x
        FAR QuadText, SL_TEXT
.x      rts
