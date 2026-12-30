; ------------------------------------------------------------------ cut scene theater
; Slice SL_SCENE (ROOM_SCENE = 7): M6 illustrated 96x48 cut scenes for wild/edge
; waypoints (Marrow, Lantern Reach, Cinder, Last Light, Threshold), the Blind Spot
; final choice (SEAL vs OPEN), and both endings with voyage summary stats.
;
; Also hosts ScCheckWild (called via FAR from orbit.inc when scanning a wild/edge
; written world) and ScEnterBlind (called via FAR from chart.inc when jumping
; into M-4..N-5 with SH_FLAGS bit 6 'edge' set).

SCENE_PIC_TICKS = 38            ; 1 column of 48 bytes (~1,730 cycles + margin)
SCENE_TXT_TICKS = 38            ; build OR draw 12 chars (2 units/half)
SCENE_STEPS     = 16            ; 4 rows * 2 halves * (build + draw)

SC_MARROW       = 0
SC_LANTERN      = 1
SC_CINDER       = 2
SC_LASTLIGHT    = 3
SC_THRESHOLD    = 4
SC_BLIND        = 5
SC_END_SEAL     = 6
SC_END_OPEN     = 7
SC_WILD_SITE    = 8
SC_TOW          = 9
SC_STRANDED     = 10

        SUBROUTINE
SceneInit
        lda #<(EXT_SCENE_ID+$F000)
        sta mw
        lda #>(EXT_SCENE_ID+$F000)
        sta mw+1
        ldy #0
        lda #BANK_EXT
        jsr BankRd
        sta scid
        iny
        lda #BANK_EXT
        jsr BankRd
        sta scret
        ldy #EXT_SCENE_ARG-EXT_SCENE_ID
        lda #BANK_EXT
        jsr BankRd
        sta scarg
        ldx scid
        cpx #SC_WILD_SITE
        bne .spn
        ldx scarg
        lda WildPicTab,x
        jmp .spst
.spn    lda ScPicMap,x
.spst   sta spicid
        tax
        lda ScPalMap,x
        FAR PalLoad, SL_TPIC
        lda #0
        sta spic
        sta sstep
        sta smode
        sta ssel
        lda #0
        ldx scid
        cpx #SC_LANTERN
        bne .ni1
        lda #6                  ; pending 5-row chart for Lantern Reach (11, 5): schart 6..10
        bne .nis
.ni1    cpx #SC_CINDER
        bne .nis
        lda #1                  ; pending 5-row chart for Cinder (0, 10): schart 1..5
.nis    sta schart
        ldx scid                ; play scene's arrival SFX cleanly at top-level stack
        lda ScSfxMap,x
        beq .nix
        jmp ScSfx
.nix    rts

ScSfxMap
        .byte SFX_ORRY          ; 0 MARROW
        .byte SFX_BEACON        ; 1 LANTERN REACH
        .byte SFX_BEACON        ; 2 CINDER
        .byte SFX_ORRY          ; 3 LAST LIGHT
        .byte SFX_ORRY          ; 4 THRESHOLD
        .byte SFX_ORRY          ; 5 BLIND SPOT
        .byte SFX_FANFARE       ; 6 SEAL ENDING
        .byte SFX_FANFARE       ; 7 OPEN ENDING
        .byte SFX_ORRY          ; 8 WILD SITE
        .byte SFX_ALARM         ; 9 EMERGENCY TOW
        .byte SFX_ERR           ; 10 STRANDED

ScPicMap
        .byte SPIC_WRECK        ; 0 MARROW
        .byte SPIC_BEACON       ; 1 LANTERN REACH
        .byte SPIC_BEACON       ; 2 CINDER
        .byte SPIC_WRECK        ; 3 LAST LIGHT
        .byte SPIC_EDGE         ; 4 THRESHOLD
        .byte SPIC_EDGE         ; 5 BLIND SPOT (final choice)
        .byte SPIC_SEAL         ; 6 SEAL ENDING
        .byte SPIC_OPEN         ; 7 OPEN ENDING
        .byte SPIC_WRECK        ; 8 WILD SITE (overridden by WildPicTab)
        .byte SPIC_BEACON       ; 9 EMERGENCY TOW
        .byte SPIC_WRECK        ; 10 STRANDED

ScPalMap
        .byte PAL_SC_WRECK      ; SPIC_WRECK (0)
        .byte PAL_SC_BEACON     ; SPIC_BEACON (1)
        .byte PAL_SC_EDGE       ; SPIC_EDGE (2)
        .byte PAL_SC_END        ; SPIC_SEAL (3)
        .byte PAL_SC_END        ; SPIC_OPEN (4)

; A = 0 in spell 1 (fresh input), 1 in spell 2.
        SUBROUTINE
SceneWork
        tax
        bne .spell2
        lda spic
        cmp #12
        bcc .units
        lda sstep
        cmp #SCENE_STEPS
        bcc .units
        jsr ScInput
        jmp .units
.spell2 lda spic
        cmp #12
        bcc .units
        lda spicid
        cmp #3
        bcs .lt2
        FAR ScLight1, SL_SPICS1
        jmp .units
.lt2    FAR ScLight2, SL_SPICS2
.units  lda smode               ; pending beacon radius-2 chart runs 1 row per unit (~350 cycles)
        bne .pic
        lda schart
        beq .pic
        TIME_LEFT 16
        bcc .y
        lda schart              ; reload schart (TIME_LEFT clobbers A!)
        cmp #6
        bcs .chl
        ; schart 1..5: Cinder (0, 10), dy = schart - 1
        sec
        sbc #1
        sta ga
        lda #0
        ldx #10
        jsr ScChartRow
        inc schart
        lda schart
        cmp #6
        bcc .y
        lda #0
        sta schart
        rts
.chl    ; schart 6..10: Lantern Reach (11, 5), dy = schart - 6
        sec
        sbc #6
        sta ga
        lda #11
        ldx #5
        jsr ScChartRow
        inc schart
        lda schart
        cmp #11
        bcc .y
        lda #0
        sta schart
        rts
.pic    lda spic
        cmp #12
        bcs .text
        TIME_LEFT SCENE_PIC_TICKS
        bcc .y
        lda spicid
        cmp #3
        bcs .pc2
        FAR ScPic1, SL_SPICS1
        rts
.pc2    FAR ScPic2, SL_SPICS2
.y      rts
.text   lda smode               ; on ending stats page, count charted quadrants in its own timed unit
        beq .txgo
        lda schart
        bne .txgo
        TIME_LEFT 36
        bcc .y
        jsr ScCountCharted
        rts
.txgo   lda sstep
        cmp #SCENE_STEPS
        bcs .y
        TIME_LEFT SCENE_TXT_TICKS
        bcc .y
        jsr ScDrawHalf
        inc sstep
        rts

; ------------------------------------------------------------------ drawing
        SUBROUTINE
ScDrawHalf
        lda sstep
        lsr
        bcs .draw
        and #1
        beq .hl
        lda #12
.hl     sta lfrom
        clc
        adc #12
        sta lend
        lda #<[sbuf+12]
        sec
        sbc lend
        sta tptr
        lda #>sbuf
        sta tptr+1
        lda sstep
        lsr
        lsr                     ; row 0..3
        ldx scid
        cpx #SC_WILD_SITE
        bne .regb
        cmp #2
        bcs .regb
        FAR ScWildRow, SL_SPICS2
        rts
.regb   FAR ScBuildRow, SL_STEXT
        rts
.draw   lda lfrom
        sta tcol
        lda #12
        sta tlen
        lda #<sbuf
        sta tptr
        lda #>sbuf
        sta tptr+1
        lda sstep
        lsr
        lsr
        tax
        lda ScRowY,x
        sta trow
        jmp DrawStr
ScRowY  .byte 48, 56, 64, 72

; ------------------------------------------------------------------ input
        SUBROUTINE
ScInput lda btnNew
        lsr                     ; RESET -> Title
        bcc .nr
        lda #ROOM_TITLE
        sta nextroom
        rts
.nr     lda scid
        cmp #SC_BLIND
        beq .blind
        cmp #SC_END_SEAL
        beq .ending
        cmp #SC_END_OPEN
        beq .ending
        cmp #SC_STRANDED
        beq .strnd
        ; Waypoint, wild site, or tow cut scenes: Fire continues back to scret
        lda btnNew
        bpl .x
        lda #SFX_TICK
        jsr ScSfx
        lda #0                  ; reset qsel=0 (sbuf overwrote qrec_zp)
        sta arrive
        lda scret
        sta nextroom
.x      rts
.strnd  lda btnNew
        bpl .x
        bmi .edone              ; stranded: the report, and then the title
.blind  ; Final choice inside the Blind Spot: 0 = SEAL, 1 = OPEN
        lda btnNew
        bmi .bpick
        lda joyNew
        and #$F0
        beq .x
        lda ssel
        eor #1
        sta ssel
        lda #SFX_TICK
        jsr ScSfx
        lda #8                  ; redraw rows 2 & 3
        sta sstep
        rts
.bpick  ; Switch to SEAL or OPEN ending scene (charted count runs in timed unit on summary)
        lda #SFX_FANFARE
        jsr ScSfx
        lda #SC_END_SEAL
        clc
        adc ssel
        sta scid
        tax
        lda ScPicMap,x
        sta spicid
        lda #PAL_SC_END
        FAR PalLoad, SL_TPIC
        lda #0
        sta spic                ; draw ending 96x48 illustration!
        sta sstep
        sta smode
        sta schart
        rts
.ending ; Ending scenes 6..7: Fire once -> stats summary (smode=1); Fire again -> Title
        lda btnNew
        bpl .x
        lda smode
        bne .edone
        lda #1
        sta smode
        lda #0
        sta sstep
        rts
.edone  lda #<(EXT_SCENE_ID+$F400)      ; how it ended, for the report (log.inc)
        sta tptr
        lda #>(EXT_SCENE_ID+$F400)
        sta tptr+1
        ldy #0
        sty hasgame             ; voyage finished: Title offers SET OUT
        ldx scid
        lda #BANK_EXT
        jsr BankWr
        lda #ROOM_CODE
        sta nextroom
        rts

; ScCountCharted: count set bits across CHARTED (32 bytes in STATE) -> schart.
; Uses 16-byte nibble popcount table (~1,500 cycles = 24 ticks total).
        SUBROUTINE
ScCountCharted
        lda #0
        sta schart
        lda #<(CHARTED+$F000)
        sta mw
        lda #>(CHARTED+$F000)
        sta mw+1
        ldy #31
.bl     jsr StRead
        sta t0
        and #$0F
        tax
        lda PopNib,x
        clc
        adc schart
        sta schart
        lda t0
        lsr
        lsr
        lsr
        lsr
        tax
        lda PopNib,x
        clc
        adc schart
        sta schart
        dey
        bpl .bl
        rts
PopNib  .byte 0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4

; ------------------------------------------------------------------ wild & beacon hooks
; ScCheckWild: called via FAR from orbit.inc (.swild) when scanning a wild/edge
; written world (qr_flags & 8, qsel == 0). If the waypoint or dark beacon is ready,
; applies exact model/game.py state mutation, launches ROOM_SCENE, returns Carry set.
; Otherwise returns Carry clear so Orbit shows the ORRY scan hint.
        SUBROUTINE
ScCheckWild
        lda qr_flags
        and #8
        bne .wr
        clc
        rts
.wr     lda qsel
        beq .w0
        clc
        rts
.w0     lda qr_wi
        cmp #18                 ; CINDER A-11 (beacon bit 5 = $20)
        beq .cinder
        cmp #9                  ; LANTERN REACH L-6 (beacon bit 4 = $10, WP 4)
        beq .lantern
        cmp #14                 ; MARROW E-2 (WP 3: follower1)
        bne .w1
        jmp .marrow
.w1     cmp #21                 ; LAST LIGHT N-6 (WP 6: follower2)
        bne .w2
        jmp .lastl
.w2     cmp #20                 ; THRESHOLD L-3 (WP 7: edge)
        bne .wild
        jmp .thresh
.wild   jmp ScWildSite          ; check 11 non-spine written wild/edge sites
.no0    clc
        rts

; --- CINDER A-11: dark Drift beacon (2 parts -> LIT |= $20, rep_d-1, chart r<=2, +15 XP) ---
.cinder ldy #LIT-SHIP
        jsr StGet
        and #$20
        bne .no0                ; already lit
        ldy #SH_GOODS+2         ; PARTS
        jsr StGet
        cmp #2
        bcc .no0
        sec
        sbc #2
        jsr StPut
        ldy #LIT-SHIP
        jsr StGet
        ora #$20
        jsr StPut
        ldy #SH_REPD
        jsr StGet
        beq .cd1
        sec
        sbc #1
        jsr StPut
.cd1    lda #15
        jsr ScAddXp
        lda #SC_CINDER
        jmp .launch

; --- LANTERN REACH L-6: dark Concord beacon (2 parts) OR WP 4 if already lit early ---
.lantern
        ldy #LIT-SHIP
        jsr StGet
        and #$10
        bne .l_already
        ; Dark: need 2 parts to relight
        ldy #SH_GOODS+2         ; PARTS
        jsr StGet
        cmp #2
        bcc .no
        sec
        sbc #2
        jsr StPut
        ldy #LIT-SHIP
        jsr StGet
        ora #$10
        jsr StPut
        ldy #SH_REPC
        jsr StGet
        beq .lr1
        sec
        sbc #1
        jsr StPut
.lr1    lda #15
        jsr ScAddXp
        ; If follower1 (bit 2) already set and beacon (bit 3) unset: complete WP 4 (+10 XP more = 25 total!)
        ldy #SH_FLAGS
        jsr StGet
        and #$0C
        cmp #$04
        bne .lr2
        ldy #SH_FLAGS
        jsr StGet
        ora #$08
        jsr StPut
        lda #10
        jsr ScAddXp
.lr2    lda #SC_LANTERN
        jmp .launch
.l_already
        ; Already relit early: if follower1 (bit 2) set and beacon (bit 3) unset -> complete WP 4 for 0 parts!
        ldy #SH_FLAGS
        jsr StGet
        and #$0C
        cmp #$04
        bne .no
        ldy #SH_FLAGS
        jsr StGet
        ora #$08
        jsr StPut
        lda #25
        jsr ScAddXp
        lda #SC_LANTERN
        jmp .launch

.no     clc
        rts

; --- MARROW E-2 (WP 3: needs lastport bit 1 + shield >= 1 -> sets bit 2, +25 XP, pins L-6) ---
.marrow ldy #SH_FLAGS
        jsr StGet
        and #$06                ; bit 1 (lastport) set, bit 2 (follower1) clear
        cmp #$02
        bne .no
        ldy #SH_SHIELD
        jsr StGet
        beq .no
        ldy #SH_FLAGS
        jsr StGet
        ora #$04
        jsr StPut
        lda #25
        jsr ScAddXp
        lda #9                  ; pin LANTERN REACH L-6
        jsr ScPinSite
        lda #SC_MARROW
        jmp .launch

; --- LAST LIGHT N-6 (WP 6: needs scholar bit 4 -> sets bit 5, +30 XP, pins L-3) ---
.lastl  ldy #SH_FLAGS
        jsr StGet
        and #$30                ; bit 4 (scholar) set, bit 5 (follower2) clear
        cmp #$10
        bne .no
        ldy #SH_FLAGS
        jsr StGet
        ora #$20
        jsr StPut
        lda #30
        jsr ScAddXp
        lda #20                 ; pin THRESHOLD L-3
        jsr ScPinSite
        lda #SC_LASTLIGHT
        jmp .launch

; --- THRESHOLD L-3 (WP 7: needs follower2 bit 5 + drive >= 2 -> sets bit 6 unsealing Blind Spot!, +30 XP) ---
.thresh ldy #SH_FLAGS
        jsr StGet
        and #$60                ; bit 5 set, bit 6 clear
        cmp #$20
        bne .no
        ldy #SH_DRIVE
        jsr StGet
        cmp #2
        bcc .no
        ldy #SH_FLAGS
        jsr StGet
        ora #$40
        jsr StPut
        lda #30
        jsr ScAddXp
        lda #SC_THRESHOLD

.launch ; A = SC_* id -> write EXT_SCENE_ID, EXT_SCENE_RET=ROOM_QUAD, set nextroom=ROOM_SCENE
        ldx #ROOM_QUAD
ScLaunch2 ; A = SC_* id, X = return room
        pha
        txa
        pha
        lda #<(EXT_SCENE_ID+$F400)
        sta tptr
        lda #>(EXT_SCENE_ID+$F400)
        sta tptr+1
        ldy #1
        pla
        tax
        lda #BANK_EXT
        jsr BankWr              ; EXT_SCENE_RET
        dey
        pla
        tax
        lda #BANK_EXT
        jsr BankWr              ; EXT_SCENE_ID
        lda #ROOM_SCENE
        sta nextroom
        sec
        rts

; ScWildSite: one-time discovery reward for the 11 non-spine written wild/edge worlds.
; qr_wi = written world index (8..23). Sets bit in EXT_VISITED + DISCOVERED, grants
; reward, stores wild index (0..10) in EXT_SCENE_ARG, launches SC_WILD_SITE.
        SUBROUTINE
ScWildSite
        lda qr_wi
        ldx #10
.find   cmp WildWiTab,x
        beq .hit
        dex
        bpl .find
        clc
        rts
.hit    stx r2                  ; wild index 0..10
        ; Check EXT_VISITED bit qr_wi
        lsr
        lsr
        lsr
        tay
        lda #<(EXT_VISITED+$F000)
        sta mw
        lda #>(EXT_VISITED+$F000)
        sta mw+1
        lda #BANK_EXT
        jsr BankRd
        sta t0
        lda qr_wi
        and #7
        tax
        lda StBit,x
        and t0
        beq .fresh
        clc                     ; already claimed once
        rts
.fresh  ; Mark bit qr_wi in EXT_VISITED and DISCOVERED
        lda StBit,x
        ora t0
        tax
        lda #<(EXT_VISITED+$F400)
        sta tptr
        lda #>(EXT_VISITED+$F400)
        sta tptr+1
        lda #BANK_EXT
        jsr BankWr
        lda qr_wi
        jsr ScPinSite
        ; Store r2 (0..10) into EXT_SCENE_ARG
        lda #<(EXT_SCENE_ARG+$F400)
        sta tptr
        lda #>(EXT_SCENE_ARG+$F400)
        sta tptr+1
        ldy #0
        ldx r2
        lda #BANK_EXT
        jsr BankWr
        ; Grant reward by WildType[r2] and WildAmt[r2]
        ldx r2
        lda WildAmt,x
        sta r1                  ; amount
        lda WildType,x
        cmp #5
        bcc .cargo
        bne .n5
        jmp .cred
.n5     cmp #6
        bne .n6
        jmp .rfuel
.n6     cmp #7
        bne .n7
        jmp .rhull
.n7     cmp #8
        bne .n8
        jmp .rrep
.n8     ; type 9: XP memory (+15 XP)
        lda r1
        jsr ScAddXp
        jmp .wgo
.cargo  pha                     ; good index 0..4
        jsr ScFreeHold          ; A = free cargo units
        cmp r1
        bcs .cok
        sta r1                  ; clamp to free hold
.cok    pla
        clc
        adc #SH_GOODS
        tay
        jsr StGet
        clc
        adc r1
        jsr StPut
        jmp .wxp5
.cred   ldy #SH_CREDIT
        jsr StGet
        clc
        adc r1
        sta t0
        iny
        jsr StGet
        adc #0
        sta mb
        cmp #>CREDIT_MAX
        bcc .crw
        bne .crcap
        lda t0
        cmp #<CREDIT_MAX
        bcc .crw
.crcap  lda #<CREDIT_MAX
        sta t0
        lda #>CREDIT_MAX
        sta mb
.crw    ldy #SH_CREDIT
        lda t0
        jsr StPut
        iny
        lda mb
        jsr StPut
        jmp .wxp5
.rfuel  ldy #SH_TANK
        jsr StGet
        beq .fm
        lda #TANK_UP
.fm     clc
        adc #FUEL_MAX
        sta t0                  ; fuel max
        lda fuel
        clc
        adc r1
        cmp t0
        bcc .fok
        lda t0
.fok    sta fuel
        jmp .wxp5
.rhull  ldy #SH_HULL
        jsr StGet
        clc
        adc r1
        cmp #HULL_MAX
        bcc .hok
        lda #HULL_MAX
.hok    jsr StPut
        jmp .wxp5
.rrep   ldy #SH_REPD
        jsr StGet
        cmp #3
        bcs .wxp5
        clc
        adc #1
        jsr StPut
.wxp5   lda #5
        jsr ScAddXp
.wgo    lda #SC_WILD_SITE
        ldx #ROOM_QUAD
        jmp ScLaunch2

; ScFreeHold: A = free cargo units in hold (hold_max - goods - JB_UNITS).
        SUBROUTINE
ScFreeHold
        lda #0
        sta t0
        ldy #SH_GOODS
.gl     jsr StGet
        clc
        adc t0
        sta t0
        iny
        cpy #SH_GOODS+5
        bne .gl
        ldy #JB_UNITS-SHIP
        jsr StGet
        clc
        adc t0
        sta t0
        ldy #SH_HOLD
        jsr StGet
        beq .hm
        lda #HOLD_UP
.hm     clc
        adc #HOLD_MAX
        sec
        sbc t0
        bcs .ok
        lda #0
.ok     rts

WildWiTab  .byte 8, 10, 11, 12, 13, 15, 16, 17, 19, 22, 23
WildType   .byte 2,  5,  1,  0,  9,  3,  6,  4,  8,  9,  7
WildAmt    .byte 2, 60,  3,  3, 15,  2,  4,  1,  1, 15,  5
WildPicTab .byte SPIC_WRECK, SPIC_WRECK, SPIC_WRECK, SPIC_WRECK, SPIC_EDGE
           .byte SPIC_WRECK, SPIC_WRECK, SPIC_WRECK, SPIC_BEACON, SPIC_EDGE, SPIC_EDGE

; ScStranded: called via FAR from chart.inc when fuel == 0 in a portless quadrant.
; If credit >= 50: Concord Emergency Tow (-50 CR, +5 days, H-9, 6 fuel) -> SC_TOW.
; Else: Stranded game over -> SC_STRANDED.
; The carry clear, and nothing done, if the ship's quadrant has a port.
        SUBROUTINE
ScStranded
        lda shipy
        asl
        asl
        asl
        asl
        ora shipx
        pha
        lsr
        lsr
        lsr
        tay
        lda #<(GAL_PORTMAP+$F000)
        sta mw
        lda #>(GAL_PORTMAP+$F000)
        sta mw+1
        lda #BANK_GAL
        jsr BankRd
        sta t0
        pla
        and #7
        tax
        lda StBit,x
        and t0
        beq .none
        clc
        rts
.none
        ldy #SH_CREDIT
        jsr StGet
        sec
        sbc #50
        sta r0
        iny
        jsr StGet
        sbc #0
        bcc .dead
        jsr StPut               ; credit -= 50
        dey
        lda r0
        jsr StPut
        lda day                 ; day += 5
        clc
        adc #5
        sta day
        bcc .d0
        inc day+1
.d0     lda #START_X
        sta shipx
        sta curx
        lda #START_Y
        sta shipy
        sta cury
        lda #6
        sta fuel
        ldy #SH_DOCK
        lda #$FF
        jsr StPut
        ldx #ROOM_CHART
        lda #SC_TOW
        bne .go                 ; (it is not 0)
.dead   lda #SC_STRANDED
        ldx #ROOM_TITLE
.go     jsr ScLaunch2
        sec
        rts

; ScSfx: play SFX A via SL_AUDIO.
        SUBROUTINE
ScSfx   FAR AudioPlay, SL_AUDIO
        rts

; ScEnterBlind: called via FAR from chart.inc when jumping into Blind Spot M-4..N-5
; with edge flag (SH_FLAGS bit 6) set. Launches SC_BLIND finale!
        SUBROUTINE
ScEnterBlind
        lda #<(EXT_SCENE_ID+$F400)
        sta tptr
        lda #>(EXT_SCENE_ID+$F400)
        sta tptr+1
        ldy #0
        ldx #SC_BLIND
        lda #BANK_EXT
        jsr BankWr
        iny
        ldx #ROOM_TITLE
        lda #BANK_EXT
        jsr BankWr
        lda #ROOM_SCENE
        sta nextroom
        rts

; ScChartRow: chart 1 row (dy = ga in 0..4) of the 5x5 radius-2 box around
; (A = cx, X = cy), skipping blind-spot quadrants. (~350 cycles = 6 ticks).
        SUBROUTINE
ScChartRow
        sta r0                  ; cx
        stx r1                  ; cy
        lda r1
        sec
        sbc #2
        clc
        adc ga
        bpl .yok1               ; y < 0
        rts
.yok1   cmp #16
        bcc .yok2               ; y >= 16
        rts
.yok2   sta r2                  ; valid y (0..15)
        lda #0
        sta t0                  ; left 8 bits (x=0..7)
        sta mb                  ; right 8 bits (x=8..15)
        sta gx                  ; dx index 0..4 -> x = cx - 2 + gx
.xl     lda r0
        sec
        sbc #2
        clc
        adc gx
        bmi .xn                 ; x < 0
        cmp #16
        bcs .xn                 ; x >= 16
        pha                     ; save x
        lda r2
        asl
        asl
        asl
        asl
        sta mw                  ; y << 4
        pla
        pha
        ora mw                  ; q = y*16 + x
        jsr GalBlindQ
        pla                     ; x
        bcs .xn                 ; never chart the Blind Spot
        cmp #8
        bcs .xhi
        tax
        lda StBit,x
        ora t0
        sta t0
        jmp .xn
.xhi    and #7
        tax
        lda StBit,x
        ora mb
        sta mb
.xn     inc gx
        lda gx
        cmp #5
        bcc .xl
        ; Commit the row's 2 bytes into CHARTED (RAM bank 3)
        lda #<(CHARTED+$F000)
        sta mw
        lda #>(CHARTED+$F000)
        sta mw+1
        lda #<(CHARTED+$F400)
        sta tptr
        lda #>(CHARTED+$F400)
        sta tptr+1
        lda r2
        asl
        tay                     ; y * 2
        lda t0
        beq .wrhi
        jsr StRead
        ora t0
        tax
        lda #STATE
        jsr BankWr
.wrhi   lda mb
        beq .ydone
        iny
        jsr StRead
        ora mb
        tax
        lda #STATE
        jsr BankWr
.ydone  rts

; ScAddXp: add 8-bit A to 16-bit SH_XP.
        SUBROUTINE
ScAddXp sta mb
        ldy #SH_XP
        jsr StGet
        clc
        adc mb
        jsr StPut
        bcc .x
        iny
        jsr StGet
        adc #0
        jsr StPut
.x      rts

; ScPinSite: set bit A (0..23) in BANK_EXT DISCOVERED.
        SUBROUTINE
ScPinSite
        pha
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
        pla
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
        jmp BankWr
