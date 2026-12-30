; ------------------------------------------------------------------ the bridge
; Slice SL_BRIDGE (ROOM_BRIDGE = 5): Ship Status screen reachable from the
; quadrant without docking (SPEC.md, "Settled (2026-12-13)").
;
; Displays 10 rows of 24-column lab-kit text (zero custom kernel):
;   0: BRIDGE D<day> $<seed>
;   1: CR <credit> <rank>
;   2: FUEL <f>/<fm> HULL <h>/20
;   3: HOLD <u>/<hm> RNG <range>
;   4: UP T<t> H<h> S<s> G<g> D<d> C<c>
;   5: REP CONCORD <c> DRIFT <d>
;   6: CARGO G<g> O<o> P<p> M<m> L<l>
;   7: JOBS NONE  (or J <code/due> ...)
;   8: ORRY: <current 1-line lead from SH_FLAGS>
;   9: > BACK   FIRE RET SEL CH
;
; Controls: Fire or Left returns to bret (ROOM_QUAD with arrive=1, or ROOM_CHART);
; SELECT jumps straight to ROOM_CHART; RESET goes to ROOM_TITLE.

BRIDGE_TICKS = 34               ; build OR draw 12 chars (split into 2 units/half)
BRIDGE_STEPS = 40               ; 10 rows * 2 halves * (build + draw)

        SUBROUTINE
BridgeInit
        lda #0
        sta bstep
        sta bsel
        sta bsk
        sta bmsg
        lda #PAL_BRIDGE
        FAR PalLoad, SL_TPIC
        rts

; A = 0 in spell 1 (fresh input), 1 in spell 2.
        SUBROUTINE
BridgeWork
        tax
        bne .draw
        lda bsk
        beq .in
        jsr BrSaveStep          ; 1 SaveKey step per frame in VBLANK (16.6ms EEPROM settle!)
        jmp .draw
.in     jsr BrInput
.draw   lda bstep
        cmp #BRIDGE_STEPS
        bcs .x
        TIME_LEFT BRIDGE_TICKS
        bcc .x
        jsr BrDrawHalf
        inc bstep
.x      rts

; BrSaveStep: bsk 1..8 packs chunks 0..7; bsk 9..40 writes 4-byte blocks 0..31.
        SUBROUTINE
BrSaveStep
        TIME_LEFT 34
        bcc .x
        lda bsk
        cmp #9
        bcs .wr
        sec
        sbc #1
        ldx bsum
        FAR SkPackChunk, SL_SAVE
        stx bsum
        inc bsk
        rts
.wr     sec
        sbc #9                  ; block 0..31
        FAR SkWriteBlock, SL_SAVE
        bne .err
        inc bsk
        lda bsk
        cmp #41
        bcc .x
        lda #0
        sta bsk
        lda #2                  ; SAVED TO SAVEKEY!
        sta bmsg
        lda #SFX_SAVE
        jsr BrSfx
        lda #36                 ; redraw row 9
        sta bstep
        rts
.err    lda #0
        sta bsk
        lda #3                  ; NO SAVEKEY IN PORT 2
        sta bmsg
        lda #SFX_ERR
        jsr BrSfx
        lda #36
        sta bstep
.x      rts

BrSfx   FAR AudioPlay, SL_AUDIO
        rts

; ------------------------------------------------------------------ input
        SUBROUTINE
BrInput lda btnNew
        lsr                     ; RESET: back to Title
        bcc .nr
        lda #ROOM_TITLE
        sta nextroom
        rts
.nr     lda btnNew
        and #2                  ; SELECT: straight to Chart
        beq .nsel
        lda #ROOM_CHART
        sta nextroom
        rts
.nsel   lda btnNew
        bmi .fire               ; Fire: BACK or SAVE
        lda joyNew
        and #$C0                ; Left/Right: BACK, SAVE, REPORT
        beq .x
        asl                     ; carry: right
        lda bsel
        bcs .up
        sbc #0                  ; (one less: the carry is clear)
        bcs .sel
        lda #2
        bne .sel
.up     adc #0                  ; (one more: the carry is set)
        cmp #3
        bcc .sel
        lda #0
.sel    sta bsel
        lda #0
        sta bmsg
        lda #SFX_TICK
        jsr BrSfx
        lda #36                 ; redraw row 9
        sta bstep
.x      rts
.fire   ldx bsel
        dex
        beq .save
        bmi .back
        lda #ROOM_CODE          ; the voyage's report, as a QR code
        sta nextroom
        rts
.back
        lda bret
        cmp #ROOM_QUAD
        bne .ret
        lda #0                  ; returning to Quadrant: skip jump, reset qsel=0 (bbuf overwrote qrec_zp)
        sta arrive
        lda bret
.ret    sta nextroom
        rts
.save   FAR SkProbe, SL_SAVE
        bcs .nosk
        lda #1                  ; start pack + 32-block write
        sta bsk
        sta bmsg
        lda #36
        sta bstep
        rts
.nosk   lda #3
        sta bmsg
        lda #SFX_ERR
        jsr BrSfx
        lda #36
        sta bstep
        rts

; ------------------------------------------------------------------ drawing
; BrDrawHalf: even bstep builds 12-char half into bbuf; odd bstep draws bbuf.
        SUBROUTINE
BrDrawHalf
        lda bstep
        lsr
        bcs .draw
        and #1
        beq .hl
        lda #12
.hl     sta lfrom
        clc
        adc #12
        sta lend
        lda #<[bbuf+12]
        sec
        sbc lend
        sta tptr
        lda #>bbuf
        sta tptr+1
        ldy #0
        lda bstep
        lsr
        lsr                     ; row 0..9
        tax
        jsr BrBuildRow
        lda #24
        jmp TxtPad
.draw   lda lfrom
        sta tcol
        lda #12
        sta tlen
        lda #<bbuf
        sta tptr
        lda #>bbuf
        sta tptr+1
        lda bstep
        lsr
        lsr                     ; row 0..9
        tax
        lda BrRowY,x
        sta trow
        jmp DrawStr

; BrBuildRow: X = row 0..9.
        SUBROUTINE
BrBuildRow
        lda BrRowHi,x
        pha
        lda BrRowLo,x
        pha
        rts
BrRowLo .byte <[.r0-1],<[.r1-1],<[.r2-1],<[.r3-1],<[.r4-1]
        .byte <[.r5-1],<[.r6-1],<[.r7-1],<[.r8-1],<[.r9-1]
BrRowHi .byte >[.r0-1],>[.r1-1],>[.r2-1],>[.r3-1],>[.r4-1]
        .byte >[.r5-1],>[.r6-1],>[.r7-1],>[.r8-1],>[.r9-1]

.r0     lda #BS_BRIDGE          ; BRIDGE D<day> $<seed>
        jsr BrStr
        lda day
        sta mw
        lda day+1
        sta mw+1
        jsr TxtU16
        lda #' 
        jsr TxtPut
        lda #'$
        jsr TxtPut
        jmp BrHexSeed

.r1     lda #BS_CR              ; CR <credit> <RANK>
        jsr BrStr
        ldx #SH_CREDIT
        jsr BrGet
        sta mw
        ldx #SH_CREDIT+1
        jsr BrGet
        sta mw+1
        jsr TxtU16
        lda #' 
        jsr TxtPut
        jmp BrRank

.r2     lda #BS_FUEL            ; FUEL <f>/<fm> HULL <h>/20
        jsr BrStr
        lda fuel
        jsr TxtU8
        lda #'/
        jsr TxtPut
        ldx #SH_TANK
        jsr BrGet
        beq .fm
        lda #TANK_UP
.fm     clc
        adc #FUEL_MAX
        jsr TxtU8
        lda #BS_HULL
        jsr BrStr
        ldx #SH_HULL
        jsr BrGet
        jsr TxtU8
        lda #'/
        jsr TxtPut
        lda #HULL_MAX
        jmp TxtU8

.r3     lda #BS_HOLD            ; HOLD <u>/<hm> RNG <r>
        jsr BrStr
        jsr BrHoldUsed
        jsr TxtU8
        lda #'/
        jsr TxtPut
        ldx #SH_HOLD
        jsr BrGet
        beq .hm
        lda #HOLD_UP
.hm     clc
        adc #HOLD_MAX
        jsr TxtU8
        lda #BS_RNG
        jsr BrStr
        ldx #SH_DRIVE
        jsr BrGet
        tax
        lda BrRange,x
        jmp TxtU8

.r4     lda #BS_UP              ; UP T0 H0 S0 G0 D0 C0
        jsr BrStr
        lda #0
        sta bcur
.upl    ldx bcur
        lda BrUpLbl,x
        jsr TxtPut
        lda bcur
        clc
        adc #SH_TANK
        tax
        jsr BrGet
        clc
        adc #'0
        jsr TxtPut
        inc bcur
        lda bcur
        cmp #6
        bcs .upx
        lda #' 
        jsr TxtPut
        bne .upl
.upx    rts

.r5     lda #BS_REPC            ; REP CONCORD <c> DRIFT <d>
        jsr BrStr
        ldx #SH_REPC
        jsr BrGet
        jsr TxtU8
        lda #BS_REPD
        jsr BrStr
        ldx #SH_REPD
        jsr BrGet
        jmp TxtU8

.r6     lda #BS_CARGO           ; CARGO G0 O0 P0 M0 L0
        jsr BrStr
        lda #0
        sta bcur
.cgl    ldx bcur
        lda BrGoodLbl,x
        jsr TxtPut
        lda bcur
        clc
        adc #SH_GOODS
        tax
        jsr BrGet
        jsr TxtU8
        inc bcur
        lda bcur
        cmp #5
        bcs .cgx
        lda #' 
        jsr TxtPut
        bne .cgl
.cgx    rts

.r7     lda #0                  ; JOBS NONE  or  J D-13/128 F-6/20
        sta bjobc
        lda #JOBS-SHIP
        sta bcur
.jl     jsr BrJobValid
        bcc .jn
        lda bjobc
        bne .jsep
        lda #'J
        jsr TxtPut
.jsep   lda #' 
        jsr TxtPut
        inc bjobc
        ; Destination code from job+8..9 (wid = quad*4 + idx)
        lda bcur
        clc
        adc #8
        tax
        jsr BrGet               ; wid lo
        sta r0
        lsr
        lsr
        and #15
        clc
        adc #'A
        jsr TxtPut
        lda #'-
        jsr TxtPut
        inx
        jsr BrGet               ; wid hi
        asl
        asl
        sta mw
        lda r0
        rol
        rol
        rol
        and #3
        ora mw
        clc
        adc #1
        jsr TxtU8
        lda #'/
        jsr TxtPut
        lda bcur
        clc
        adc #4
        tax
        jsr BrGet               ; due lo
        sta mw
        inx
        jsr BrGet               ; due hi
        sta mw+1
        jsr TxtU16
.jn     lda bcur
        clc
        adc #10                 ; JB_SIZE
        sta bcur
        cmp #[JOBS-SHIP]+30
        bne .jl
        lda bjobc
        bne .jx
        lda #BS_JOBNONE
        jmp BrStr
.jx     rts

.r8     ldx #SH_FLAGS           ; ORRY's 1-line lead: first unset bit of 0..6
        jsr BrGet
        sta ga
        ldx #0
.fl     lsr ga
        bcc .fhit
        inx
        cpx #7
        bcc .fl
.fhit   lda OrryLo,x
        sta mw
        lda OrryHi,x
        sta mw+1
        sty bcur
        ldy #0
.ol     lda (mw),y
        sty ga
        ldy bcur
        jsr TxtPut
        sty bcur
        ldy ga
        iny
        cpy #24
        bne .ol
        ldy bcur
        rts

.r9     lda bmsg
        beq .r9m
        clc
        adc #BS_SAVING-1
        jmp BrStr
.r9m    ldx bsel
        lda BrSelStr,x
        jmp BrStr
BrSelStr .byte BS_BACK, BS_SAVE, BS_REPORT

; ------------------------------------------------------------------ helpers
; BrGet: X = offset from SHIP in RAM bank 3 -> A (sets N/Z). Keeps X and Y.
        SUBROUTINE
BrGet   sty ga
        txa
        tay
        jsr StGet
        ldy ga
        cmp #0
        rts

; BrJobValid: bcur = job offset from SHIP. Carry set if held & due >= day. Keeps Y.
        SUBROUTINE
BrJobValid
        sty ga
        ldy bcur
        jsr StGet
        bpl .no
        iny
        iny
        iny
        iny                     ; due lo
        lda day
        sta t0
        jsr StGet
        cmp t0
        iny
        jsr StGet
        sbc day+1
        ldy ga
        rts
.no     ldy ga
        clc
        rts

; BrHoldUsed: A = total goods + active job units in hold. Keeps Y.
        SUBROUTINE
BrHoldUsed
        sty bcur
        lda #0
        sta gx
        ldy #SH_GOODS
.gl     jsr StGet
        clc
        adc gx
        sta gx
        iny
        cpy #SH_GOODS+5
        bne .gl
        lda #JOBS-SHIP
        sta r0
.jl     ldy r0
        jsr StGet
        bpl .jn
        iny
        iny
        iny
        iny
        lda day
        sta t0
        jsr StGet
        cmp t0
        iny
        jsr StGet
        sbc day+1
        bcc .jn
        ldy r0
        iny                     ; job units
        jsr StGet
        clc
        adc gx
        sta gx
.jn     lda r0
        clc
        adc #10
        sta r0
        cmp #[JOBS-SHIP]+30
        bne .jl
        ldy bcur
        lda gx
        rts

; BrRank: print Concord rank name from 16-bit SH_XP (model.game.RANK_XP).
        SUBROUTINE
BrRank  ldx #SH_XP
        jsr BrGet
        sta r0
        ldx #SH_XP+1
        jsr BrGet
        sta r1
        ldx #5                  ; check LEGEND (260) down to ROOKIE (0)
.rl     lda r0
        cmp RankXpLo,x
        lda r1
        sbc RankXpHi,x
        bcs .rgot
        dex
        bne .rl
.rgot   lda RankOff,x
        tax
        lda RankTab,x
        sta t0
.rp     inx
        lda RankTab,x
        jsr TxtPut
        dec t0
        bne .rp
        rts

; BrHexSeed: write seed as 4 uppercase hex digits.
        SUBROUTINE
BrHexSeed
        lda seed+1
        jsr .b
        lda seed
.b      pha
        lsr
        lsr
        lsr
        lsr
        jsr .n
        pla
        and #$0F
.n      tax
        lda BrHex,x
        jmp TxtPut
BrHex   .byte "0123456789ABCDEF"

; BrStr: A = string index in BrStrTab.
        SUBROUTINE
BrStr   tax
        lda BrStrOff,x
        tax
        lda BrStrTab,x
        sta t0
.l      inx
        lda BrStrTab,x
        jsr TxtPut
        dec t0
        bne .l
        rts

BrRowY    .byte 0, 8, 16, 24, 32, 40, 48, 56, 64, 72
BrRange   .byte DRIVE_RANGE_0, DRIVE_RANGE_1, DRIVE_RANGE_2
BrUpLbl   .byte "THSGDC"
BrGoodLbl .byte "GOPML"
RankXpLo  .byte <0, <20, <50, <100, <170, <260
RankXpHi  .byte >0, >20, >50, >100, >170, >260

RankTab
RK0     .byte 6,"ROOKIE"
RK1     .byte 6,"HAULER"
RK2     .byte 5,"PILOT"
RK3     .byte 7,"CAPTAIN"
RK4     .byte 9,"COMMANDER"
RK5     .byte 6,"LEGEND"
RankOff .byte RK0-RankTab, RK1-RankTab, RK2-RankTab, RK3-RankTab, RK4-RankTab, RK5-RankTab

BS_BRIDGE  = 0
BS_CR      = 1
BS_FUEL    = 2
BS_HULL    = 3
BS_HOLD    = 4
BS_RNG     = 5
BS_UP      = 6
BS_REPC    = 7
BS_REPD    = 8
BS_CARGO   = 9
BS_JOBNONE = 10
BS_BACK    = 11
BS_SAVE    = 12
BS_SAVING  = 13
BS_SAVED   = 14
BS_NOSK    = 15
BS_REPORT  = 16

BrStrTab
BS0     .byte 8,"BRIDGE D"
BS1     .byte 3,"CR "
BS2     .byte 5,"FUEL "
BS3     .byte 6," HULL "
BS4     .byte 5,"HOLD "
BS5     .byte 5," RNG "
BS6     .byte 3,"UP "
BS7     .byte 12,"REP CONCORD "
BS8     .byte 7," DRIFT "
BS9     .byte 6,"CARGO "
BS10    .byte 9,"JOBS NONE"
BS11    .byte 24,"> BACK    SAVE    REPORT"
BS12    .byte 24,"  BACK  > SAVE    REPORT"
BS13    .byte 20,"SAVING TO SAVEKEY..."
BS14    .byte 17,"SAVED TO SAVEKEY!"
BS15    .byte 20,"NO SAVEKEY IN PORT 2"
BS16    .byte 24,"  BACK    SAVE  > REPORT"
        IF (* - BrStrTab) > 255
            ECHO "BrStrTab exceeds 255 bytes"
            ERR
        ENDIF
BrStrOff
        .byte BS0-BrStrTab, BS1-BrStrTab, BS2-BrStrTab, BS3-BrStrTab
        .byte BS4-BrStrTab, BS5-BrStrTab, BS6-BrStrTab, BS7-BrStrTab
        .byte BS8-BrStrTab, BS9-BrStrTab, BS10-BrStrTab, BS11-BrStrTab
        .byte BS12-BrStrTab, BS13-BrStrTab, BS14-BrStrTab, BS15-BrStrTab, BS16-BrStrTab

; ORRY's 1-line leads (24 bytes each, indexed by first unset spine flag 0..7)
Orry0   .byte "ORRY: KESTREL E-10 LOG  "
Orry1   .byte "ORRY: NINEFOLD I-4 FUEL "
Orry2   .byte "ORRY: MARROW E-2 SHIELDS"
Orry3   .byte "ORRY: LANTERN L-6 2PARTS"
Orry4   .byte "ORRY: MERIDIAN J-7/D-13 "
Orry5   .byte "ORRY: LAST LIGHT N-6    "
Orry6   .byte "ORRY: THRESHOLD L-3 DRV2"
Orry7   .byte "ORRY: ENTER M-4 BLIND   "
OrryLo  .byte <Orry0, <Orry1, <Orry2, <Orry3, <Orry4, <Orry5, <Orry6, <Orry7
OrryHi  .byte >Orry0, >Orry1, >Orry2, >Orry3, >Orry4, >Orry5, >Orry6, >Orry7
