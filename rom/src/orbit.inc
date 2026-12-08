; The orbit: the world chosen on the quadrant screen, large in the middle,
; banded in its kind's colour (tools/orbit.py), and two lines: the world, and
; DOCK or LEAVE. The stick chooses, fire acts. Docking costs a day unless the
; ship is docked here already (game.Game._dock); it goes to the port. LEAVE
; goes back to the quadrant, the world still chosen. Orbit costs nothing.
;
; Farms and capitals have bands that drift, as weather does (SPEC.md, "A
; world that moves"). The moon and the pulsing light are still to come.

DRIFT_MASK = 15                 ; the bands move a line every 16 frames
DOCK_TICKS = 48                 ; a unit of the board's work: 2,900 cycles at most
LINE_TICKS = 56                 ; a unit of the job lines: 3,450 at most (the first spell only)

        SUBROUTINE
OrbitInit
        ldx #qr_star            ; the record and the world, as the quadrant left them
        ldy #WREC
        lda #QREC_N
        jsr StLoad
        lda qsel
        sta qj
        FAR QuKind, SL_TEXT     ; A = its kind's code: 0 a rock, 1-6 a market, 7-8 wild, edge
        tax
        lda OrbHue,x
        sta ohue
        lda OrbDrift,x
        sta odrifts
        lda #0
        sta odrift
        sta odock
        sta qlstate
        cpx #1                  ; a market: it can dock
        bcc .no
        cpx #7
        bcs .no
        lda #1
.no     sta ocan
        eor #1
        sta ochoice             ; DOCK if it can, else LEAVE
        lda #3
        sta qldirty
        rts

; A = 0 in the frame's first spell, 1 in the second.
        SUBROUTINE
OrbitWork
        ldx odock
        beq .orbit
.dock   ldy #JO_BOARD           ; docking: units while there is time, then the port
        jsr StGet
        and #JB_DONE
        bne .lines
        TIME_LEFT DOCK_TICKS
        bcc .x
        bcs .unit
.lines  TIME_LEFT LINE_TICKS
        bcc .x
.unit   FAR JbDock, SL_JOBS
        bcc .dock
        lda #0
        sta odock
        lda #ROOM_PORT
        sta nextroom
        rts
.orbit  tax
        bne .text
        jsr OrbInput
        lda odrifts
        beq .text
        lda frame
        and #DRIFT_MASK
        bne .text
        lda odrift
        clc
        adc #1
        and #127
        sta odrift
.text   lda qldirty
        beq .x
        TIME_LEFT BUILD_TICKS
        bcc .x
        FAR QuadText, SL_TEXT
.x      rts

        SUBROUTINE
OrbInput
        lda btnNew
        lsr                     ; RESET: a new game, on the chart
        bcc .r
        lda #$FF
        sta newgame
        lda #ROOM_CHART
        sta nextroom
        rts
.r      lda btnNew
        bpl .stick
        lda ochoice
        bne .leave
        ldy #SH_DOCK            ; DOCK: a day, unless docked here already
        jsr StGet
        cmp qsel
        beq .port
        lda qsel
        jsr StPut
        inc day
        bne .deliver
        inc day+1
.deliver
        FAR JbDeliver, SL_JOBS  ; the jobs for this world, paid
.port   lda #1                  ; then the board and the job lines, before the port
        sta odock
        lda #0
        sta jb_st
        ldy #JO_BOARD
        jmp StPut
.leave  lda #1                  ; back to the quadrant, the world still chosen
        sta arrive
        lda #ROOM_QUAD
        sta nextroom
        rts
.stick  lda ocan
        beq .x
        lda joyNew
        and #$C0                ; left or right: the other
        beq .x
        lda ochoice
        eor #1
        sta ochoice
        jmp Line2Again
.x      rts

; The kernel: the disc, a line at a time, its band's colour, then the kit's
; registers back. 128 WSYNCs, the first ending the blank line before it.
        SUBROUTINE
OrbitKern
        sta WSYNC
        lda #1                  ; reflected
        sta CTRLPF
        lda #0
        sta PF0
        ldy #0
.l      sta WSYNC
        lda OrbPF1,y            ; the left half, before the beam reaches it
        sta PF1
        lda OrbPF2,y
        sta PF2
        tya
        clc
        adc odrift
        and #127
        tax
        lda OrbLum,x
        ora ohue
        sta COLUPF
        iny
        cpy #121                ; 121 lines of picture, then the kit's set-up
        bne .l
        sta WSYNC               ; 123: the kit's registers back
        lda #0
        sta PF1
        sta PF2
        lda #CURSOR_COL
        sta COLUPF
        lda #$10
        sta CTRLPF
        lda frame               ; and the players as the kit places them for its
        and #1                  ; text, as QuadKern does
        tax
        ldy #2                  ; the lines 124-125
.b      sta WSYNC
        dey
        bne .b
        sta WSYNC               ; 126
        nop
        lda PlaceP0,x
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
        jmp HiTail              ; early in the 128th line
