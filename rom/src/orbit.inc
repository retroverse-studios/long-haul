; The orbit: the world chosen on the quadrant screen, large in the middle,
; banded in its kind's colour (tools/orbit.py), and two lines: the world, and
; DOCK or LEAVE. The stick chooses, fire acts. Docking costs a day unless the
; ship is docked here already (game.Game._dock); it goes to the port. LEAVE
; goes back to the quadrant, the world still chosen. Orbit costs nothing.
;
; Each world moves in its own way (SPEC.md, "A world that moves"):
;   0 still (mines, barren rocks, most wild space)
;   1 bands that drift (farms, The Orchard)
;   2 a pulsing light on the dark side (capitals, yards, Lantern Reach, buoys)
;   3 an orbiting moon (free ports, outposts) — hidden while behind the disc.

DRIFT_MASK = 15                 ; the bands move a line every 16 frames
DOCK_TICKS = 48                 ; a unit of the board's work: 2,900 cycles at most
LINE_TICKS = 56                 ; a unit of the job lines: 3,450 at most (the first spell only)
ORB_HIDE   = $80                ; oobjy value never matching y = 1..120 (y - $80 >= 129)
PULSE_X    = 96                 ; city/beacon light on the right side of the disc
PULSE_Y    = 66
MOON_COL   = $0C                ; bright lunar grey
MOON_FY    = 58                 ; front pass Y (slight orbital tilt)
MOON_BY    = 52                 ; back pass Y
MOON_MINX  = 36                 ; behind-disc occlusion left edge
MOON_MAXX  = 119                ; behind-disc occlusion right edge

        SUBROUTINE
OrbitInit
        lda #<(WREC+$F000)      ; the record and the world, as the quadrant left them
        sta mw
        lda #>(WREC+$F000)
        sta mw+1
        lda #<qr_star
        sta tptr
        lda #0
        sta tptr+1
        ldy #QREC_N-1
        jsr StCopy
        lda qsel
        sta qj
        FAR QuKind, SL_TEXT     ; A = its kind's code: 0 a rock, 1-6 a market, 7-8 wild, edge
        tax
        lda OrbHue,x
        sta ohue
        lda OrbMotion,x         ; default motion by kind
        ldy qsel                ; written world (world 0 when qr_flags bit 3 set) overrides
        bne .mot
        lda qr_flags
        and #8
        beq .motk
        ldy qr_wi
        lda OrbWrittenMotion,y
        jmp .mot
.motk   lda OrbMotion,x
.mot    sta omotion
        lda #ORB_HIDE
        sta oobjy
        lda #0
        sta odrift
        sta ophase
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
        lda odock               ; if DOCK was just pressed, skip P0 placement
        bne .x
        jsr OrbAnim
.text   TIME_LEFT BUILD_TICKS
        bcc .x
        FAR QuadText, SL_TEXT   ; a line, or a page turned
.x      rts

; OrbAnim: update band drift, pulsing light, or orbiting moon (spell 0, VBLANK).
        SUBROUTINE
OrbAnim lda omotion
        beq .done
        cmp #1
        bne .spr
        lda frame
        and #DRIFT_MASK
        bne .done
        lda odrift
        clc
        adc #1
        and #127
        sta odrift
.done   rts
.spr    cmp #2
        bne .moon
        inc ophase              ; pulsing light: 16-step warm amber luminance curve
        lda ophase
        lsr
        lsr
        lsr
        and #15
        tax
        lda OrbPulseLum,x
        beq .hide
        sta oobjcol
        lda #PULSE_Y
        sta oobjy
        lda #PULSE_X
        sta oobjx
        lda #6
        sta oobjoff
        bne .place
.moon   inc ophase              ; orbiting moon: 64-step circular path (128 frames/orbit)
        lda ophase
        lsr
        and #63
        tax
        lda OrbMoonX,x
        sta oobjx
        cpx #32
        bcc .mfront
        cmp #MOON_MINX          ; back pass: hide while behind the planet's disc
        bcc .mback
        cmp #MOON_MAXX
        bcc .hide
.mback  lda #MOON_BY
        bne .mshow
.mfront lda #MOON_FY
.mshow  sta oobjy
        lda #MOON_COL
        sta oobjcol
        lda #0
        sta oobjoff
.place  lda #0                  ; single copy P0, positioned before OrbitKern
        sta NUSIZ0
        lda oobjcol
        sta COLUP0
        lda oobjx
        ldx #0
        jsr PosObject
        sta WSYNC
        sta HMOVE
        jsr Return
        jsr Return
        sta HMCLR
        rts
.hide   lda #ORB_HIDE
        sta oobjy
        rts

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
.port   lda #ORB_HIDE           ; hide P0 while docking runs
        sta oobjy
        lda #1                  ; then the board and the job lines, before the port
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

; The kernel: the disc, a line at a time, its band's colour, and P0 (moon or
; pulsing light) with all TIA writes in HBLANK; then the kit's registers back.
; 128 WSYNCs, the first ending the blank line before it.
        SUBROUTINE
OrbitKern
        sta WSYNC
        lda #1                  ; reflected
        sta CTRLPF
        lda #0
        sta PF0
        ldx odrift
        lda OrbLum,x
        ora ohue
        sta t0                  ; line 0's COLUPF
        ldy #0
        lda #0                  ; line 0's GRP0 (oobjy is >= 1 or ORB_HIDE)
.l      sta WSYNC               ; 0
        sta GRP0                ; 3   (HBLANK: zero mid-line tear)
        lda t0                  ; 6
        sta COLUPF              ; 9   (HBLANK)
        lda OrbPF1,y            ; 13
        sta PF1                 ; 16  (HBLANK)
        lda OrbPF2,y            ; 20
        sta PF2                 ; 23  (HBLANK)
        iny                     ; 25
        cpy #121                ; 27
        beq .done               ; 29
        tya                     ; 31
        clc                     ; 33
        adc odrift              ; 36
        and #127                ; 38
        tax                     ; 40
        lda OrbLum,x            ; 44
        ora ohue                ; 47
        sta t0                  ; 50  (next line's COLUPF)
        tya                     ; 52
        sec                     ; 54
        sbc oobjy               ; 57
        cmp #6                  ; 59
        bcs .noobj              ; 61 (62 if taken)
        adc oobjoff             ; 64 (carry clear: 0 moon, 6 pulse light)
        tax                     ; 66
        lda OrbSpr,x            ; 70 (aligned: never crosses page)
        jmp .l                  ; 73
.noobj  lda #0                  ; 64
        beq .l                  ; 67
.done   sta WSYNC               ; 123: the kit's registers back
        lda #0
        sta PF1
        sta PF2
        sta GRP0
        lda #6                  ; restore P0 to 3 copies, kit text colour
        sta NUSIZ0
        lda #CELL_COL
        sta COLUP0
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
