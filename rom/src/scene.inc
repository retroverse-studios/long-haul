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
        ldx scid
        lda ScPicMap,x
        sta spicid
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
        rts

ScPicMap
        .byte SPIC_WRECK        ; 0 MARROW
        .byte SPIC_BEACON       ; 1 LANTERN REACH
        .byte SPIC_BEACON       ; 2 CINDER
        .byte SPIC_WRECK        ; 3 LAST LIGHT
        .byte SPIC_EDGE         ; 4 THRESHOLD
        .byte SPIC_EDGE         ; 5 BLIND SPOT (final choice)
        .byte SPIC_SEAL         ; 6 SEAL ENDING
        .byte SPIC_OPEN         ; 7 OPEN ENDING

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
        FAR ScBuildRow, SL_STEXT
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
        bcs .ending
        ; Waypoint cut scenes 0..4: Fire continues back to Quadrant
        lda btnNew
        bpl .x
        lda #0                  ; reset qsel=0 (sbuf overwrote qrec_zp)
        sta arrive
        lda scret
        sta nextroom
.x      rts
.blind  ; Final choice inside the Blind Spot: 0 = SEAL, 1 = OPEN
        lda btnNew
        bmi .bpick
        lda joyNew
        and #$F0
        beq .x
        lda ssel
        eor #1
        sta ssel
        lda #8                  ; redraw rows 2 & 3
        sta sstep
        rts
.bpick  ; Switch to SEAL or OPEN ending scene (charted count runs in timed unit on summary)
        lda #SC_END_SEAL
        clc
        adc ssel
        sta scid
        tax
        lda ScPicMap,x
        sta spicid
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
.edone  lda #0
        sta hasgame             ; voyage finished: Title offers SET OUT
        lda #ROOM_TITLE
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
        bne .no0
        jmp .thresh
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
        pha
        lda #<(EXT_SCENE_ID+$F400)
        sta tptr
        lda #>(EXT_SCENE_ID+$F400)
        sta tptr+1
        ldy #0
        pla
        tax
        lda #BANK_EXT
        jsr BankWr
        iny
        ldx #ROOM_QUAD
        lda #BANK_EXT
        jsr BankWr
        lda #ROOM_SCENE
        sta nextroom
        sec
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
