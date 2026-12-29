; The quadrant: its star, its worlds, a station and a nebula (SPEC.md, "The
; quadrant"), and the jump that brings the ship there ("The jump").
;
; Entered from the chart with arrive set, the room plays the jump as
; m0/galaxy does: deep space (the stars at full speed and long, nothing in
; the middle), the flash, and the star growing in as the stars slow. Meanwhile
; the register walks to the quadrant (GalSeek) and is decoded into the record,
; a world at a time, and the two lines are built from it. Entered without it
; (fire on the ship's own quadrant), the quadrant is simply there. Fire in
; the jump skips the rest of it; fire on the quadrant goes back to the chart.
;
; The picture is m0/galaxy's kernel in 15 bands of 8 lines. Under it the kit's
; registers are put back, and the players set where its text has them.

P_DEEP   = 0                    ; the jump's phases
P_FLASH  = 1
P_ARRIVE = 2
P_CRUISE = 3
DEEP_FRAMES = 60
FLASH_FRAMES = 8
ARRIVE_FRAMES = 120
BUILD_TICKS = 46               ; half a line of text
SEEK_TICKS = 36                ; 48 steps of the register (2,700 cycles measured for 64), and its FarCall
DECODE_TICKS = 16              ; the quadrant's record, its written world looked for
WORLD_TICKS = 26               ; a world's mix and name: 1,400 cycles measured, and its FarCall
WORLD_COL = $0A                ; the worlds: grey
NEB_COL  = $62                 ; the nebula: a dim violet
STATION_COL = $0E              ; the station: white
XFIX     = 8                   ; the kernel's positioning loop lands 8 dots left

        SUBROUTINE
QuadInit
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
        jmp QuPlace             ; the kit draws this frame's picture straight after a
                                ; room's start, before its work: the objects now

; A = 0 in the frame's first spell (input is fresh), 1 in the second.
        SUBROUTINE
QuadWork
        tax                     ; the spell, for this branch only
        bne .units
        jsr QuPhase
        jsr QuInput
        jsr QuPlace             ; the objects: after the kit's Frame, which puts
.units  lda qstep               ; the players where its text wants them
        bne .n
        jmp .text
.n      cmp #1
        bne .decode
        TIME_LEFT SEEK_TICKS    ; 48 steps of the register, and the FarCall
        bcs .seek
        jmp .out
.seek   FAR GalSeek, SL_RULES
        bcs .arrived
        rts
.arrived
        lda #2
        sta qstep
        rts
.decode cmp #2
        bne .world
        TIME_LEFT DECODE_TICKS  ; the quadrant, and its written world
        bcs .dec
        jmp .out
.dec    FAR GalQuadA, SL_RULES
        lda #0
        sta qj
        lda #3
        sta qstep
        rts
.world  lda qj
        cmp qr_n
        bcs .done
        TIME_LEFT WORLD_TICKS   ; a world: the mix is six bytes of eight steps
        bcs .wor
        jmp .out
.wor    lda qj
        FAR GalQuadW, SL_RULES
        inc qj
        rts
.done   jsr QuShow
        lda #0
        sta qstep
        sta qlstate
        lda #3
        sta qldirty
.text   bit arrive              ; on jump arrival (arrive=$FF, phase=CRUISE): check raiders
        bpl .tx
        lda phase
        cmp #P_CRUISE
        bne .tx
        TIME_LEFT 32
        bcc .out
        FAR CardCheckRaid, SL_CARD
        bcs .out
.tx     TIME_LEFT BUILD_TICKS
        bcc .out
        FAR QuadText, SL_TEXT  ; the words are the galaxy's slice's; or a page turned
.out    rts

; QuPhase: once a frame. The stars, and the jump's phases, as m0/galaxy has
; them: deep space, the flash, the arrival, then cruising.
        SUBROUTINE
QuPhase inc ptime
        jsr Stars
        lda phase
        cmp #P_DEEP
        bne .fl
        lda #1                  ; deep space: the stars at full speed, long,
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

; QuShow: the record into the picture's own variables. The worlds, the
; station and the nebula are QuPlace's, every frame.
        SUBROUTINE
QuShow  ldx qr_star
        lda StarHue,x
        sta hue
        lda StarSize,x
        sta tsize
        lda phase               ; looking, not arriving: the star is simply there
        cmp #P_CRUISE
        bne .x
        lda tsize
        sta psize
.x      rts

; QuPlace: the objects for this frame, with the picture off. PosObject lands
; an object a clock left of its number, the ball two. The motion registers
; are cleared after the HMOVE, so the kernel's, a band at a time for the
; background stars, move nothing else.
        SUBROUTINE
QuPlace lda #0                  ; deep space, or the record not yet decoded:
        sta wmask               ; no worlds, station or nebula
        sta smask
        sta nbase
        ldx phase
        cpx #P_DEEP
        beq .on
        ldx qstep
        bne .on
        ldx qr_n                ; worlds
        beq .w
        dec wmask               ; $FF
.w      lda qr_flags
        and #1                  ; a station
        beq .s
        lda #2
        sta smask
.s      lda qr_flags            ; a nebula, of one shape or the other
        and #2
        beq .on
        ldx #Q_BANDS
        bit reg+1
        bpl .n
        ldx #Q_BANDS*2
.n      stx nbase
.on     ldx psize
        lda PGfxLo,x
        sta pgfx
        lda PGfxHi,x
        sta pgfx+1
        lda PSizeN,x
        ora width
        sta NUSIZ0
        lda reg+1               ; the star a little off the middle
        lsr
        lsr
        lsr
        lsr
        and #7
        sec
        sbc #4
        clc
        adc PSizeX,x
        ldx #0
        jsr PosObject
        lda reg+1               ; where the worlds start
        and #31
        clc
        adc #13
        ldx #1
        jsr PosObject
        lda reg+1               ; the station
        and #$60
        lsr
        lsr
        lsr
        clc
        adc #114
        ldx #4
        jsr PosObject
        sta WSYNC
        sta HMOVE
        sta HMCLR
        rts

; ------------------------------------------------------------------ input
        SUBROUTINE
QuInput lda btnNew
        lsr                     ; RESET: back to Title (RESUME or NEW GAME)
        bcc .r
        lda #ROOM_TITLE
        sta nextroom
        rts
.r      lda btnNew
        bpl .stick
        lda phase               ; fire in the jump: straight to the quadrant,
        cmp #P_CRUISE           ; as the arrival's last frame leaves it
        beq .act
        lda #P_ARRIVE
        sta phase
        lda #ARRIVE_FRAMES-1
        sta ptime
        rts
.act    lda qstep
        bne .x                  ; not decoded yet: nothing to choose
        lda qsel
        cmp qr_n
        bcc .orbit
        bne .bridge
        lda #ROOM_CHART         ; fire on CHART: back to the chart
        sta nextroom
        rts
.bridge lda #ROOM_QUAD          ; fire on BRIDGE: save WREC and open ship status
        sta bret
        lda #ROOM_BRIDGE
        bne .savew
.orbit  lda #ROOM_ORBIT         ; fire on a world: into orbit, the record with it
.savew  sta nextroom
        lda #<qr_star
        sta mw
        lda #0
        sta mw+1
        lda #<(WREC+$F400)
        sta tptr
        lda #>(WREC+$F400)
        sta tptr+1
        ldy #QREC_N-1
        jmp StCopy
.stick  lda phase               ; the stick steps the choice: worlds, CHART, BRIDGE
        cmp #P_CRUISE
        bne .x
        lda qstep
        bne .x
        lda joyNew
        asl                     ; right
        bcc .left
        ldx qr_n
        inx                     ; qr_n + 1 is BRIDGE
        stx t0
        lda qsel
        cmp t0
        bcs .x
        inc qsel
        bcc .moved
.left   asl
        bcc .x
        lda qsel
        beq .x
        dec qsel
.moved  jmp Line2Again            ; the second line again
.x      rts

; ------------------------------------------------------------------ the stars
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

; ------------------------------------------------------------------ the kernel
; m0/galaxy's quadrant: 15 bands of 8 lines. Line 0 of a band moves missile 0
; to the band's star; line 1 strobes HMOVE, sets the band's nebula and readies
; the next band; lines 2-7 draw the star, the worlds, the station and the
; band's star. Then five black lines with the kit's registers put back, and
; the players where the kit's text has them, as kit_fixed.inc places them.
        SUBROUTINE
QuadKern sta WSYNC              ; the end of the blank line before the picture
        lda phase
        cmp #P_FLASH
        bne Quad
        lda #0                  ; the flash: white, fading in eight frames
        sta GRP0
        sta GRP1
        sta ENAM0
        sta ENABL
        sta PF1
        sta PF2
        lda ptime
        asl
        eor #$0E
        and #$0E
        sta COLUBK
        ldx #127
.f      sta WSYNC
        dex
        bne .f
        lda #0
        sta COLUBK
        jmp HiTail

Quad    ldx qr_n                ; how many worlds, and their colour
        lda WorldN,x
        sta NUSIZ1
        lda #WORLD_COL
        sta COLUP1
        lda #NEB_COL            ; the nebula, or the station's colour without one
        ldx nbase
        bne .c
        lda #STATION_COL
.c      sta COLUPF
        lda #$21                ; the ball 4 wide, the nebula reflected
        sta CTRLPF
        ldy #0
        sty sidx
        lda sx
        clc
        adc #XFIX
        sta nextx
.band   lda nextx
        sec
        sta WSYNC               ; line 0
.div    sbc #15
        bcs .div
        IF >.div != >*
            ECHO "Quad's positioning loop crosses a page: a cycle more each time round"
            ERR
        ENDIF
        eor #7
        asl
        asl
        asl
        asl
        sta HMM0
        sta RESM0
        iny
        sta WSYNC               ; line 1
        sta HMOVE
        tya                     ; the band, y / 8
        lsr
        lsr
        lsr
        adc nbase
        tax
        lda NebL,x
        sta PF1
        lda NebR,x
        sta PF2
        ldx sidx
        tya
        clc
        adc StarRow,x
        sta qtrow
        inc sidx
        ldx sidx
        lda sx,x
        clc
        adc #XFIX
        sta nextx
        iny
.draw   sta WSYNC               ; lines 2-7, in the order the beam needs them:
        lda #0                  ; the band's star first, as it may be far left
        cpy qtrow
        bne .off
        lda #2
.off    sta ENAM0
        lda WorldRow,y          ; the worlds
        and wmask
        sta GRP1
        lda (pgfx),y            ; the star
        sta GRP0
        lda Lum,y
        ora hue
        sta COLUP0
        lda StRow,y
        and smask
        sta ENABL
        iny
        tya
        and #7
        bne .draw
        cpy #Q_BANDS*8
        bne .band
        sta WSYNC               ; 69: the end of the picture's 120th line (121st of the kernel's)

        lda #0                  ; 58 cycles: the kit's registers back
        sta GRP0
        sta GRP1
        sta ENAM0
        sta ENABL
        sta PF0
        sta PF1
        sta PF2
        sta COLUBK
        lda #6
        sta NUSIZ0
        sta NUSIZ1
        lda #CELL_COL
        sta COLUP0
        sta COLUP1
        lda #CURSOR_COL
        sta COLUPF
        lda #$10
        sta CTRLPF
        ldx #0                  ; scanlines: even place; flicker: alternate by frame
        lda flicker
        beq .qpl
        lda frame
        and #1
        tax
.qpl    ldy #3                  ; the lines 122-124
.b      sta WSYNC
        dey
        bne .b
        sta WSYNC               ; 125
        nop                     ; 126, as kit_fixed.inc: the fine shifts,
        lda PlaceP0,x           ; then RESP0 at cycle 33 and RESP1 at 37
        sta HMP0
        lda PlaceP1,x
        sta HMP1
        jsr Return
        nop
        bit frame
        sta RESP0
        nop
        sta RESP1
        sta WSYNC
        sta HMOVE               ; 127
        sta WSYNC
        jmp HiTail              ; early in the 128th line: 128 WSYNCs, QuadKern's first among them

StarHue  .byte $40, $10, $00, $80      ; red dwarf, yellow, white, blue giant
StarSize .byte 0, 1, 1, 2
WorldN   .byte 0, $00, $02, $06        ; NUSIZ1: none, one, two medium, three medium
PSizeN   .byte $00, $05, $07, $00
PSizeX   .byte 77, 73, 65, 65
PGfxLo   .byte <(Star0), <(Star1), <(Star2), <(Star3)
PGfxHi   .byte >(Star0), >(Star1), >(Star2), >(Star3)
