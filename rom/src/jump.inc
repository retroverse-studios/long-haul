; The jump's slice: what the chart and the quadrant have no room for.
;
;   ChShip   the ship as a new game has it
;   QuSetup  the quadrant room's start
;   QuPhase  the jump's phases, a frame at a time, and the stars
;   RingInit, RingWork, RingKern   the room of the jump into the blind spot

; ChShip: the Concord's beacons lit, the ship as it sets out, and the coin.
        SUBROUTINE
ChShip  lda #LIT_START          ; the Concord's beacons lit
        ldy #LIT_O
        jsr StPut
        lda #<ShipNew           ; the ship as it sets out, from this slice
        sta ckcsrc
        lda #>ShipNew
        sta ckcsrc+1
        lda #SL_JUMP
        sta ckcs
        lda #STATE
        sta ckcb
        lda #<($F400+SHIP)
        sta ckcdst
        lda #>($F400+SHIP)
        sta ckcdst+1
        lda #SHIP_N
        sta ckcn
        jsr CkCopy
        lda seed                ; coin started from the active seed (seed ^ $5A5A)
        eor #$5A
        ldy #SH_COIN
        jsr StPut
        lda seed+1
        eor #$5A
        iny
        jsr StPut
        rts

; The ship as it sets out (game.Game.__init__): docked at home, the coin
; started from the seed.
ShipNew .byte <CREDIT_START, >CREDIT_START
        .byte 0, 0, 0, 0, 0
        .byte HULL_MAX
        .byte 0, 0, 0, 0, 0, 0
        .byte 0, 0
        .byte REP_C_START, REP_D_START
        .byte 0, 0, 0
        .byte SEED_LO ^ $5A, SEED_HI ^ $5A
        .byte 0                 ; docked at home, its first world
        IF * - ShipNew != SHIP_N
            ECHO "ShipNew is not SHIP_N bytes"
            ERR
        ENDIF

; ------------------------------------------------------------------ the quadrant's jump
; QuSetup: the room's start (quad.inc's QuadInit).
        SUBROUTINE
QuSetup
        lda #0
        sta qldirty
        sta qlstate
        sta qj
        sta wmask
        sta smask
        sta nbase
        sta width
        sta tsize               ; until the record is decoded
        sta hue
        ldx arrive
        dex
        beq .keep               ; back from orbit: the world it was round stays chosen
        sta qsel                ; else the first world, or the chart if there is none
.keep
        lda #3
        sta psize               ; no star until then
        lda #1
        sta rnd
        lda #6
        sta shift
        ldx #Q_BANDS-1
.s      jsr QRand
        and #$7F
        clc
        adc #16
        sta sx,x
        dex
        bpl .s
        bit arrive              ; a jump: the star left behind, if the register is there
        bpl .seek
        lda #3
        sta tsize               ; none
        lda regq
        cmp seekq
        bne .seek
        lda reg
        and #3
        tax
        lda LeftHue,x
        sta hue
        lda LeftSize,x
        sta tsize
        sta psize
.seek
        lda shipy               ; the register walks to the ship's quadrant
        asl
        asl
        asl
        asl
        ora shipx
        sta seekq
        lda #1
        sta qstep
        lda arrive
        bmi .jump
        lda #P_CRUISE
        bne .go
.jump   lda #P_DEEP
.go     sta phase
        lda #0
        sta ptime
        rts

LeftHue  .byte $40, $10, $00, $80      ; quad.inc's StarHue and StarSize
LeftSize .byte 0, 1, 1, 2

; QuPhase: once a frame. The stars, and the jump's phases, as m0/galaxy has
; them: deep space, the flash, the arrival, then cruising.
        SUBROUTINE
QuPhase inc ptime
        jsr Stars
        lda phase
        cmp #P_DEEP
        bne .fl
        lda ptime
        cmp #DEPART_FRAMES
        beq .gone
        bcs .deep
        lsr                     ; the departure: a size smaller every eight frames,
        lsr
        lsr
        sta t0
        tax
        lda DepWide,x           ; and the stars faster and longer
        sta width
        lda #4
        sec
        sbc t0
        sta shift
        lda tsize
        cmp #3
        bcs .none
        sec
        sbc t0
        bcs .left
.none   lda #3
.left   sta psize
        rts
.gone   lda #0                  ; the new quadrant's are not known yet
        sta hue
        sta tsize
.deep   lda #1                  ; deep space: the stars at full speed, long,
        sta shift               ; and nothing in the middle
        lda #$20
        sta width
        lda #3
        sta psize
        lda ptime
        cmp #DEEP_FRAMES
        bcc .x
        lda #P_FLASH
        jmp .next
.fl     cmp #P_FLASH
        bne .arr
        lda ptime               ; the flash: QuadKern fades it by ptime
        cmp #FLASH_FRAMES
        bcc .x
        lda #P_ARRIVE
        jmp .next
.arr    cmp #P_ARRIVE
        bne .cruise
        lda ptime
        lsr
        lsr
        lsr
        lsr
        lsr
        clc
        adc #2
        sta shift
        lda ptime
        cmp #64
        bcs .w0
        lda #$10
        bne .w1
.w0     lda #0
.w1     sta width
        ldx #3                  ; the star grows to its size
        lda ptime
        cmp #12
        bcc .p2
        ldx #0
        cmp #24
        bcc .p2
        cpx tsize
        beq .p2
        inx
        cmp #36
        bcc .p2
        cpx tsize
        beq .p2
        inx
.p2     stx psize
        lda ptime
        cmp #ARRIVE_FRAMES
        bcc .x
.cruise lda #6                  ; still, with a drift every eighth frame
        sta shift
        lda frame
        and #7
        bne .c1
        lda #5
        sta shift
.c1     lda #0
        sta width
        lda #P_CRUISE
.next   sta phase
        lda #0
        sta ptime
.x      rts
DepWide .byte 0, $10, $10

; Stars: each away from the middle by its distance >> shift; one that leaves
; is born again near the middle.
        SUBROUTINE
Stars   lda shift
        cmp #6
        beq .x
        ldx #Q_BANDS-1
.l      lda sx,x
        sec
        sbc #80
        ldy shift
        beq .d
.sh     cmp #$80
        ror
        dey
        bne .sh
.d      cmp #0
        bne .m
        lda sx,x
        cmp #80
        lda #1
        bcs .m
        lda #$FF
.m      clc
        adc sx,x
        cmp #4
        bcc .born
        cmp #156
        bcc .put
.born   jsr QRand
        and #31
        adc #64
.put    sta sx,x
        dex
        bpl .l
.x      rts

        SUBROUTINE
QRand   lda rnd
        lsr
        bcc .n
        eor #$B8
.n      sta rnd
        rts


        include "rings.inc"
