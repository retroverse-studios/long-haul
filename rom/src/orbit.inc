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
SCAN_PRICE_TICKS = 52           ; save orbit_zp + PoWorld + MkPrice + restore orbit_zp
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
        jmp OrbScanClr          ; clear previous Orbit SCAN display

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
        bne .scan
        jsr OrbInput
        lda odock               ; if DOCK was just pressed, skip P0 placement
        bne .x
        jsr OrbAnim
.scan   jsr OrbScanRd           ; active orbital price scan (1..5)?
        beq .text
        bmi .text
        TIME_LEFT SCAN_PRICE_TICKS
        bcc .x
        jsr OrbScanStep
        rts
.text   TIME_LEFT BUILD_TICKS
        bcc .x
        lda qldirty             ; if scan reading active on line 1 and build needed, build locally
        and #1
        beq .qtxt
        lda qlstate
        lsr
        bcs .qtxt
        jsr OrbScanRd
        bpl .qtxt
        jmp OrScanBuild
.qtxt   FAR QuadText, SL_TEXT   ; a line, or a page turned
.x      rts

; OrScanBuild: build Orbit SCAN line 1 directly into qbuf (keeps SL_TEXT small).
; A = EXT_SCAN_STEP ($81 need scanner, $82 market prices, $83 wild/rock signal).
        SUBROUTINE
OrScanBuild
        pha
        lda #0
        ldx qlstate
        beq .hl
        lda #12
.hl     sta lfrom
        clc
        adc #12
        sta lend
        lda #<[qbuf+12]
        sec
        sbc lend
        sta tptr
        lda #>qbuf
        sta tptr+1
        ldy #0
        pla
        cmp #$81
        beq .snosc
        cmp #$82
        beq .spric
        ldx #1                  ; default: "BARREN ROCK: NO SIGNAL"
        lda qr_flags
        and #8
        beq .swp
        lda qsel
        bne .swp
        ldx #2                  ; default written: "WILD SITE SIGNAL LOGGED"
        lda qr_wi
        cmp #18                 ; CINDER A-11
        beq .swc
        cmp #9                  ; LANTERN REACH L-6
        beq .swl
        cmp #14                 ; MARROW E-2
        beq .swm
        cmp #21                 ; LAST LIGHT N-6
        beq .swn
        cmp #20                 ; THRESHOLD L-3
        bne .swp
        ldx #7
        bne .swp
.swc    ldx #3
        bne .swp
.swl    ldx #4
        bne .swp
.swm    ldx #5
        bne .swp
.swn    ldx #6
.swp    jsr OrScanMsg
        jmp .done
.snosc  ldx #0
        jsr OrScanMsg
        jmp .done
.spric  lda #0                  ; print traded prices from EXT_SCAN_PRICES[0..4]
        sta ga
.spl    sty gx
        lda #<(EXT_SCAN_PRICES+$F000)
        sta mw
        lda #>(EXT_SCAN_PRICES+$F000)
        sta mw+1
        ldy ga
        lda #BANK_EXT
        jsr BankRd
        ldy gx
        cmp #0
        beq .spn
        pha
        ldx ga
        lda OrGoodC,x
        jsr TxtPut
        pla
        jsr TxtU8
        lda #' 
        jsr TxtPut
.spn    inc ga
        lda ga
        cmp #5
        bcc .spl
.done   lda #24
        jsr TxtPad
        ldy #TXT_LONG-SHIP      ; scan line is always 1 page (clear bit 0)
        jsr StGet
        and #$FE
        jsr StPut
        inc qlstate             ; mark built: next unit draws via QuadText
        rts

OrScanMsg
        lda OrMsgOff,x
        tax
        lda OrMsgTab,x
        sta t0
.l      inx
        lda OrMsgTab,x
        jsr TxtPut
        dec t0
        bne .l
        rts
OrGoodC .byte "GOPML"
OrMsgTab
OM0     .byte 18,"SCAN: NEED SCANNER"
OM1     .byte 22,"BARREN ROCK: NO SIGNAL"
OM2     .byte 23,"WILD SITE SIGNAL LOGGED"
OM3     .byte 20,"DARK BEACON: 2 PARTS"
OM4     .byte 19,"DARK RELAY: 2 PARTS"
OM5     .byte 19,"WRECK: NEED SHIELDS"
OM6     .byte 22,"DATED TOMORROW: READER"
OM7     .byte 21,"DRIVE DRAG: TOP DRIVE"
OrMsgOff .byte OM0-OrMsgTab, OM1-OrMsgTab, OM2-OrMsgTab, OM3-OrMsgTab
         .byte OM4-OrMsgTab, OM5-OrMsgTab, OM6-OrMsgTab, OM7-OrMsgTab

; OrbScanClr / OrbScanRd / OrbScanWr: read/write EXT_SCAN_STEP in BANK_EXT.
        SUBROUTINE
OrbScanClr
        ldx #0
OrbScanWr
        lda #<(EXT_SCAN_STEP+$F400)
        sta tptr
        lda #>(EXT_SCAN_STEP+$F400)
        sta tptr+1
        ldy #0
        lda #BANK_EXT
        jmp BankWr
OrbScanRd
        lda #<(EXT_SCAN_STEP+$F000)
        sta mw
        lda #>(EXT_SCAN_STEP+$F000)
        sta mw+1
        ldy #0
        lda #BANK_EXT
        jmp BankRd

; OrbScanStep: compute today's price for good (EXT_SCAN_STEP - 1) without
; clobbering orbit_zp (temporarily saved to BANK_EXT EXT_ORB_SAVE).
        SUBROUTINE
OrbScanStep
        ; Save orbit_zp (QRECZP_END..ORBITZP_END-1) into BANK_EXT EXT_ORB_SAVE
        lda #<QRECZP_END
        sta mw
        lda #0
        sta mw+1
        lda #<(EXT_ORB_SAVE+$F400)
        sta tptr
        lda #>(EXT_ORB_SAVE+$F400)
        sta tptr+1
        ldy #ORBITZP_END-QRECZP_END-1
        lda #BANK_EXT
        jsr BankCp
        ; Compute good index (0..4) and price via PoWorld + MkPrice
        jsr OrbScanRd
        sec
        sbc #1
        pha                     ; good index on stack
        FAR PoWorld, SL_JOBS
        pla
        pha
        sta mk_g
        FAR MkPrice, SL_MARKET
        tax                     ; X = price
        pla
        pha
        tay                     ; Y = good index 0..4
        lda #<(EXT_SCAN_PRICES+$F400)
        sta tptr
        lda #>(EXT_SCAN_PRICES+$F400)
        sta tptr+1
        lda #BANK_EXT
        jsr BankWr
        ; Restore orbit_zp from BANK_EXT EXT_ORB_SAVE
        lda #<(EXT_ORB_SAVE+$F000)
        sta mw
        lda #>(EXT_ORB_SAVE+$F000)
        sta mw+1
        lda #<QRECZP_END
        sta tptr
        lda #0
        sta tptr+1
        ldy #ORBITZP_END-QRECZP_END-1
        lda #BANK_EXT
        jsr BankCp
        ; Advance scan step: 1..5 -> $82 when all 5 done, then redraw line 1
        pla
        clc
        adc #2                  ; next step (2..6)
        cmp #6
        bcc .nxt
        lda #$82                ; all 5 prices ready!
        tax
        jsr OrbScanWr
        lda qldirty
        ora #1
        sta qldirty
        lda #0
        sta qlstate
        rts
.nxt    tax
        jmp OrbScanWr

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
        lsr                     ; RESET: back to Title (RESUME or NEW GAME)
        bcc .r
        lda #ROOM_TITLE
        sta nextroom
        rts
.r      lda btnNew
        bmi .fire
        jmp .stick
.fire   lda ochoice
        beq .dock
        cmp #1
        beq .leave
        jmp .doscan
.dock   ldy #SH_DOCK            ; DOCK: a day, unless docked here already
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
        lda qsel
        FAR LgDock, SL_LOG      ; and in the ledger
.port   lda #SFX_DOCK
        jsr OrSfx
        lda #ORB_HIDE           ; hide P0 while docking runs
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
.doscan lda ocan                ; SCAN (0 days, 0 fuel): market prices or wild signal
        beq .swild
        ldy #SH_SCANNER
        jsr StGet
        bne .shassc
        lda #SFX_ERR
        jsr OrSfx
        ldx #$81                ; no scanner: prompt player to buy one
        jsr OrbScanWr
        jmp .sred
.shassc lda #SFX_ORRY
        jsr OrSfx
        ldx #1                  ; start 5-step orbital price scan
        jsr OrbScanWr
        rts
.swild  FAR ScCheckWild, SL_SCENE ; M6: trigger ready wild/edge waypoint or dark beacon relight!
        bcc .sw1
        rts
.sw1    lda qr_flags            ; otherwise log written site in DISCOVERED and show ORRY hint
        and #8
        beq .sw2
        lda qsel
        bne .sw2
        lda qr_wi
        lsr
        lsr
        lsr
        tay
        lda #<(DISCOVERED+$F000)
        sta mw
        lda #>(DISCOVERED+$F000)
        sta mw+1
        lda #BANK_EXT
        jsr BankRd
        sta t0
        lda qr_wi
        and #7
        tax
        lda StBit,x
        ora t0
        tax
        lda #<(DISCOVERED+$F400)
        sta tptr
        lda #>(DISCOVERED+$F400)
        sta tptr+1
        lda #BANK_EXT
        jsr BankWr
.sw2    lda #SFX_ORRY
        jsr OrSfx
        ldx #$83
        jsr OrbScanWr
.sred   lda qldirty
        ora #1
        sta qldirty
        lda #0
        sta qlstate
        rts
.stick  lda joyNew
        and #$C0                ; right ($80) or left ($40)
        beq .x
        lda ocan
        bne .s3
        lda ochoice             ; non-market: toggle 1 (LEAVE) <-> 2 (SCAN)
        eor #3
        sta ochoice
        jmp Line2Again
.s3     lda joyNew              ; market: cycle 0 (DOCK) -> 1 (LEAVE) -> 2 (SCAN)
        bmi .sr
        dec ochoice
        bpl .sgo
        lda #2
        sta ochoice
        bne .sgo
.sr     inc ochoice
        lda ochoice
        cmp #3
        bcc .sgo
        lda #0
        sta ochoice
.sgo    lda #SFX_TICK
        jsr OrSfx
        jmp Line2Again
.x      rts

OrSfx   FAR AudioPlay, SL_AUDIO
        rts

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
        ldx #0                  ; scanlines: even place; flicker: alternate by frame
        lda flicker
        beq .opl
        lda frame
        and #1
        tax
.opl    ldy #2                  ; the lines 124-125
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
