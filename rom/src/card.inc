; ------------------------------------------------------------------ card room
; Slice SL_CARD (ROOM_CARD = 6): illustrated 96x48 encounter & bar card room.
; Top 48 rows: picture from SL_CPICS (Raid, Bar, or Orry) with animated light.
; Bottom 32 rows: 4 lines of 24-column text built by SL_CTEXT (rows 48,56,64,72).
;
; Also hosts CardCheckRaid (called from quad.inc on jump arrival, exact
; model/game.py:_jump + model/market.py:raiders + rng.Coin) and CardStartBar
; (called from port.inc on Bar RUMOUR / TALK).

CARD_PIC_TICKS  = 40            ; 1 column of 48 bytes (+14B palette on col 0, <=2,350 cyc)
CARD_TXT_TICKS  = 34            ; build OR draw 12 chars (split into 2 units/half)
CARD_STEPS      = 16            ; 4 rows * 2 halves * (build + draw)

CARD_RAID       = 0
CARD_RUMOUR     = 1
CARD_DEALER     = 2
CARD_NINEFOLD   = 3
CARD_SCHOLAR    = 4
CARD_DREADER    = 5
CARD_BRAWL      = 6
CARD_PATROL     = 7
CARD_WAGER      = 8
CARD_SALVAGER   = 9
CARD_QUIET      = 10

COUT_NONE       = 0
COUT_PAID       = 1
COUT_SHORT      = 2
COUT_WIN_RAID   = 3
COUT_HIT_HULL   = 4
COUT_DESTROYED  = 5
COUT_PINNED     = 6
COUT_NO_RUMOUR  = 7
COUT_NO_CR      = 8
COUT_LEFT_IT    = 9
COUT_LOG_BOUGHT = 10
COUT_NINEFOLD   = 11
COUT_DECODED    = 12
COUT_NEED_RANK  = 13
COUT_DRIFT_WIN  = 14
COUT_DRIFT_BUY  = 15
COUT_PATROL_OK  = 16
COUT_PATROL_FN  = 17
COUT_PATROL_EV  = 18
COUT_WAGER_WIN  = 19
COUT_WAGER_LOS  = 20
COUT_QUIET      = 21

RAID_FIND       = 160           ; model/game.py RAID_FIND (in 256)
RAID_DAYS       = 5             ; model/market.py RAID_DAYS

        SUBROUTINE
CardInit
        lda #<(EXT_CARD_ID+$F000)
        sta mw
        lda #>(EXT_CARD_ID+$F000)
        sta mw+1
        ldy #0
        lda #BANK_EXT
        jsr BankRd
        sta cid
        iny
        lda #BANK_EXT
        jsr BankRd
        sta carg
        iny
        lda #BANK_EXT
        jsr BankRd
        sta cret
        ldx cid
        lda CardPicMap,x
        sta cpicid
        lda #0
        sta cpic
        sta cstep
        sta cmode
        sta csel
        sta cout
        sta coutv
        sta cdest
        lda cid
        cmp #CARD_RAID
        bne .noal
        lda #SFX_ALARM
        jsr CaSfx
.noal   ; Quiet bar card starts directly in outcome mode
        lda cid
        cmp #CARD_QUIET
        bne .chk_rum
        lda #1
        sta cmode
        lda #COUT_QUIET
        sta cout
        rts
.chk_rum
        cmp #CARD_RUMOUR
        bne .x
        jsr CardFindSite        ; carry set -> A = undiscovered site 8..23
        bcs .has_s
        lda #1
        sta cmode
        lda #COUT_NO_RUMOUR
        sta cout
        rts
.has_s  sta carg
.x      rts

CardPicMap
        .byte CPIC_RAID         ; 0 RAID
        .byte CPIC_BAR          ; 1 RUMOUR
        .byte CPIC_BAR          ; 2 DEALER
        .byte CPIC_BAR          ; 3 NINEFOLD
        .byte CPIC_ORRY         ; 4 SCHOLAR
        .byte CPIC_BAR          ; 5 DREADER
        .byte CPIC_BAR          ; 6 BRAWL
        .byte CPIC_ORRY         ; 7 PATROL
        .byte CPIC_BAR          ; 8 WAGER
        .byte CPIC_ORRY         ; 9 SALVAGER
        .byte CPIC_BAR          ; 10 QUIET

; A = 0 in spell 1 (fresh input), 1 in spell 2.
        SUBROUTINE
CardWork
        tax
        bne .spell2
        lda cpic
        cmp #12
        bcc .units
        lda cstep
        cmp #CARD_STEPS
        bcc .units
        jsr CardInput
        jmp .units
.spell2 lda cpic
        cmp #12
        bcc .units
        FAR CaLight, SL_CPICS
.units  lda cpic
        cmp #12
        bcs .text
        TIME_LEFT CARD_PIC_TICKS
        bcc .y
        FAR CaPic, SL_CPICS
.y      rts
.text   lda cstep
        cmp #CARD_STEPS
        bcs .y
        TIME_LEFT CARD_TXT_TICKS
        bcc .y
        jsr CardDrawHalf
        inc cstep
        rts

; ------------------------------------------------------------------ drawing
; CardDrawHalf: even cstep builds 12-char half in SL_CTEXT; odd draws via DrawStr.
        SUBROUTINE
CardDrawHalf
        lda cstep
        lsr
        bcs .draw
        and #1
        beq .hl
        lda #12
.hl     sta lfrom
        clc
        adc #12
        sta lend
        lda #<[cbuf+12]
        sec
        sbc lend
        sta tptr
        lda #>cbuf
        sta tptr+1
        lda cstep
        lsr
        lsr                     ; row 0..3
        FAR CaBuildRow, SL_CTEXT
        rts
.draw   lda lfrom
        sta tcol
        lda #12
        sta tlen
        lda #<cbuf
        sta tptr
        lda #>cbuf
        sta tptr+1
        lda cstep
        lsr
        lsr
        tax
        lda CardRowY,x
        sta trow
        jmp DrawStr
CardRowY .byte 48, 56, 64, 72

; ------------------------------------------------------------------ input
        SUBROUTINE
CardInput
        lda btnNew
        lsr                     ; RESET -> Title
        bcc .nr
        lda #ROOM_TITLE
        sta nextroom
        rts
.nr     lda cmode
        bne .outmode
        lda btnNew
        bmi .pick               ; Fire -> resolve choice csel
        lda joyNew
        and #$F0                ; any stick press toggles 0 <-> 1
        beq .x
        lda csel
        eor #1
        sta csel
        lda #8                  ; redraw rows 2 & 3 only (cstep 8..15)
        sta cstep
.x      rts
.pick   jsr CardResolve
        lda cout
        cmp #COUT_SHORT
        beq .perr
        cmp #COUT_HIT_HULL
        beq .perr
        cmp #COUT_DESTROYED
        beq .perr
        cmp #COUT_NO_CR
        beq .perr
        cmp #COUT_WAGER_LOS
        beq .perr
        lda #SFX_TRADE
        bne .psfx
.perr   lda #SFX_ERR
.psfx   jsr CaSfx
        lda #1
        sta cmode
        lda #0
        sta cstep
        rts
.outmode
        lda btnNew
        bpl .x
        lda cdest
        beq .ret
        lda #0                  ; ship destroyed: its report, and then the title
        sta hasgame
        lda #ROOM_CODE
        sta nextroom
        rts
.ret    lda cret
        cmp #ROOM_QUAD
        bne .go
        lda #0                  ; returning to Quadrant: skip jump, reset qsel=0 (cbuf overwrote qrec_zp)
        sta arrive
        lda cret
.go     sta nextroom
        rts

; ------------------------------------------------------------------ resolution
        SUBROUTINE
CardResolve
        ldx cid
        lda ResHi,x
        pha
        lda ResLo,x
        pha
        rts
ResLo   .byte <[.r_raid-1], <[.r_rumour-1], <[.r_dealer-1], <[.r_nine-1]
        .byte <[.r_scholar-1], <[.r_dreader-1], <[.r_brawl-1], <[.r_patrol-1]
        .byte <[.r_wager-1], <[.r_salv-1], <[.r_quiet-1]
ResHi   .byte >[.r_raid-1], >[.r_rumour-1], >[.r_dealer-1], >[.r_nine-1]
        .byte >[.r_scholar-1], >[.r_dreader-1], >[.r_brawl-1], >[.r_patrol-1]
        .byte >[.r_wager-1], >[.r_salv-1], >[.r_quiet-1]

; --- 0: RAIDERS (exact model/game.py:_answer) ---
.r_raid lda csel
        bne .rfight
        ; Pay 40 * strength
        ldx carg
        lda RaidPay,x
        sta coutv
        lda #0
        ldx coutv
        jsr CardSubCr           ; carry set if paid
        bcc .rshort
        lda #COUT_PAID
        sta cout
        rts
.rshort ldy #SH_CREDIT          ; short on credits: credit = 0, hull -= 2 * strength
        lda #0
        jsr StPut
        iny
        jsr StPut
        lda carg
        asl
        sta coutv
        jsr CardDmgHull
        lda cdest
        bne .xret
        lda #COUT_SHORT
        sta cout
.xret   rts

.rfight ; odds = clamp(96 + 40*gun + 30*shield + 10*rank - 60*strength, 16, 240)
        ; Computed in signed 16-bit (r0 lo, r1 hi) so intermediate values never wrap.
        lda #96
        sta r0
        lda #0
        sta r1
        ldy #SH_GUN
        jsr StGet
        tax
        lda GunBonus,x          ; 0, 40, 80, 120
        jsr .add16
        ldy #SH_SHIELD
        jsr StGet
        tax
        lda ShdBonus,x          ; 0, 30, 60, 90
        jsr .add16
        jsr CardRank            ; A = rank 0..5
        tax
        lda RnkBonus,x          ; 0, 10, 20, 30, 40, 50
        jsr .add16
        ldx carg                ; subtract 60 * strength (60, 120, 180)
        lda r0
        sec
        sbc StrPen,x
        sta r0
        lda r1
        sbc #0
        sta r1
        bmi .cllo               ; negative -> clamp to 16
        bne .clhi               ; >= 256 -> clamp to 240
        lda r0
        cmp #16
        bcc .cllo
        cmp #240
        bcc .roll
.clhi   lda #240
        bne .roll
.cllo   lda #16
.roll   sta t0                  ; odds in t0
        jsr CardCoin            ; rand8 < odds -> win
        cmp t0
        bcs .rlose
        ; Win: credit += 30 * strength, xp += 5 * strength
        ldx carg
        stx coutv
        lda RaidBnty,x
        jsr CardAddCr
        ldx carg
        lda RaidXp,x
        jsr CardAddXp
        lda #COUT_WIN_RAID
        sta cout
        rts
.rlose  ; Lose: hull -= max(1, 3 * strength - shield)
        lda carg
        asl
        clc
        adc carg                ; 3 * strength
        sta t0
        ldy #SH_SHIELD
        jsr StGet
        sta mb
        lda t0
        sec
        sbc mb
        beq .d1
        bpl .dgo
.d1     lda #1
.dgo    sta coutv
        jsr CardDmgHull
        lda cdest
        bne .xret2
        lda #COUT_HIT_HULL
        sta cout
.xret2  rts

.add16  clc
        adc r0
        sta r0
        bcc .a16x
        inc r1
.a16x   rts

RaidPay  .byte 0, 40, 80, 120
RaidBnty .byte 0, 30, 60, 90
RaidXp   .byte 0, 5, 10, 15
GunBonus .byte 0, 40, 80, 120
ShdBonus .byte 0, 30, 60, 90
RnkBonus .byte 0, 10, 20, 30, 40, 50
StrPen   .byte 0, 60, 120, 180

; --- 1: RUMOUR (30 CR -> pin undiscovered written site 8..23) ---
.r_rumour
        lda csel
        bne .rleave
        lda #0
        ldx #30
        jsr CardSubCr
        bcc .rnocr
        lda carg
        jsr CardPinSite
        lda carg
        sta coutv
        lda #2
        jsr CardAddXp
        lda #COUT_PINNED
        sta cout
        rts
.rnocr  lda #COUT_NO_CR
        sta cout
        rts
.rleave lda #COUT_LEFT_IT
        sta cout
        rts

; --- 2: DEALER at Kestrel Station (150 CR -> flag bit 0 log, +10 XP) ---
.r_dealer
        lda csel
        bne .rleave
        lda #0
        ldx #150
        jsr CardSubCr
        bcc .rnocr
        ldy #SH_FLAGS
        jsr StGet
        ora #$01
        jsr StPut
        lda #10
        jsr CardAddXp
        lda #COUT_LOG_BOUGHT
        sta cout
        rts

; --- 3: DOCK HAND at Ninefold (flag bit 1 lastport, +20 XP, pin Marrow E-2) ---
.r_nine lda csel
        bne .rleave
        ldy #SH_FLAGS
        jsr StGet
        ora #$02
        jsr StPut
        lda #20
        jsr CardAddXp
        lda #14                 ; MARROW E-2
        jsr CardPinSite
        lda #COUT_NINEFOLD
        sta cout
        rts

; --- 4: CONCORD SCHOLAR at Meridian (rank >= 3 CAPTAIN -> flag bit 4, +30 XP, pin N-6) ---
.r_scholar
        lda csel
        bne .rleave
        jsr CardRank
        cmp #3
        bcs .schok
        lda #COUT_NEED_RANK
        sta cout
        rts
.schok  ldy #SH_FLAGS
        jsr StGet
        ora #$10
        jsr StPut
        lda #30
        jsr CardAddXp
        lda #21                 ; LAST LIGHT N-6
        jsr CardPinSite
        lda #COUT_DECODED
        sta cout
        rts

; --- 5: DRIFT READER at Saltmarch (300 CR -> flag bit 4, +30 XP, pin N-6) ---
.r_dreader
        lda csel
        bne .rleave
        lda #>300
        ldx #<300
        jsr CardSubCr
        bcc .rnocr
        jmp .schok

; --- 6: DRIFT STANDOFF / BRAWL ---
.r_brawl
        lda csel
        bne .bbuy
        ; Stand ground: odds = clamp(112 + 20*rank + 25*gun, 48, 224)
        lda #112
        sta r0
        lda #0
        sta r1
        jsr CardRank
        tax
        lda BwlRnk,x
        jsr .add16
        ldy #SH_GUN
        jsr StGet
        tax
        lda BwlGun,x
        jsr .add16
        lda r1
        bne .bhi
        lda r0
        cmp #224
        bcc .broll
.bhi    lda #224
.broll  sta t0
        jsr CardCoin
        cmp t0
        bcs .blose
        jsr CardIncRepD
        lda #5
        jsr CardAddXp
        jsr CardFindSite
        bcc .bw1
        jsr CardPinSite
.bw1    lda #COUT_DRIFT_WIN
        sta cout
        rts
.blose  lda #2
        sta coutv
        ldy #SH_HULL            ; bar bruise never kills (clamped to min 1 hull)
        jsr StGet
        cmp #3
        bcc .bh1
        sec
        sbc #2
        jmp .bh2
.bh1    lda #1
.bh2    jsr StPut
        lda #COUT_HIT_HULL
        sta cout
        rts
.bbuy   lda #0                  ; buy a round: 25 CR -> Drift rep +1, +2 XP
        ldx #25
        jsr CardSubCr
        bcc .rnocr2
        jsr CardIncRepD
        lda #2
        jsr CardAddXp
        lda #COUT_DRIFT_BUY
        sta cout
        rts
.rnocr2 lda #COUT_NO_CR
        sta cout
        rts
BwlRnk  .byte 0, 20, 40, 60, 80, 100
BwlGun  .byte 0, 25, 50, 75

; --- 7: CONCORD MARSHAL CHECK ---
.r_patrol
        lda csel
        bne .pevade
        ldy #SH_REPC
        jsr StGet
        cmp #2
        bcs .pok
        jsr CardRank
        cmp #2
        bcs .pok
        ; Fined up to 35 CR
        lda #0
        ldx #35
        jsr CardSubCr
        bcs .pfn
        ldy #SH_CREDIT
        lda #0
        jsr StPut
        iny
        jsr StPut
.pfn    lda #COUT_PATROL_FN
        sta cout
        rts
.pok    ldy #SH_REPC
        jsr StGet
        cmp #3
        bcs .pok2
        clc
        adc #1
        jsr StPut
.pok2   lda #4
        jsr CardAddXp
        lda #COUT_PATROL_OK
        sta cout
        rts
.pevade ldy #SH_REPC
        jsr StGet
        beq .pev2
        sec
        sbc #1
        jsr StPut
.pev2   jsr CardIncRepD
        lda #COUT_PATROL_EV
        sta cout
        rts

; --- 8: SPACER'S DICE WAGER (50 CR) ---
.r_wager
        lda csel
        bne .rleave2
        lda #0
        ldx #50
        jsr CardSubCr
        bcc .rnocr2
        jsr CardCoin
        bmi .wlos               ; < 128 wins (50%)
        lda #110                ; return 50 stake + 60 winnings
        jsr CardAddCr
        lda #3
        jsr CardAddXp
        jsr CardFindSite
        bcc .ww1
        jsr CardPinSite
.ww1    lda #COUT_WAGER_WIN
        sta cout
        rts
.wlos   lda #COUT_WAGER_LOS
        sta cout
        rts
.rleave2
        lda #COUT_LEFT_IT
        sta cout
        rts

; --- 9: SHAKY SALVAGE PILOT (20 CR -> pin undiscovered site + 4 XP) ---
.r_salv lda csel
        bne .rleave2
        lda #0
        ldx #20
        jsr CardSubCr
        bcs .spaid
        jmp .rnocr2
.spaid  lda #4
        jsr CardAddXp
        jsr CardFindSite
        bcc .snos
        sta coutv
        jsr CardPinSite
        lda #COUT_PINNED
        sta cout
        rts
.snos   lda #COUT_NO_RUMOUR
        sta cout
        rts

.r_quiet
        rts

; ------------------------------------------------------------------ helpers
; CardCoin: step SH_COIN (RAM bank 3) 8 times with Galois LFSR $B400 -> A (low byte).
        SUBROUTINE
CardCoin
        ldy #SH_COIN
        jsr StGet
        sta r0
        iny
        jsr StGet
        sta r1
        ldx #8
.l      lsr r1
        ror r0
        bcc .n
        lda r1
        eor #$B4
        sta r1
.n      dex
        bne .l
        ldy #SH_COIN
        lda r0
        jsr StPut
        iny
        lda r1
        jsr StPut
        lda r0
        rts

; CardRank: A = Concord rank 0..5 from 16-bit SH_XP (model.game.RANK_XP).
        SUBROUTINE
CardRank
        ldy #SH_XP
        jsr StGet
        sta t0
        iny
        jsr StGet
        sta mb
        ldx #5
.l      lda t0
        cmp CaRkLo,x
        lda mb
        sbc CaRkHi,x
        bcs .hit
        dex
        bne .l
.hit    txa
        rts
CaRkLo  .byte <0, <20, <50, <100, <170, <260
CaRkHi  .byte >0, >20, >50, >100, >170, >260

; CardSubCr: subtract 16-bit (A hi, X lo) from SH_CREDIT. Carry set if affordable.
        SUBROUTINE
CardSubCr
        sta t0                  ; cost hi
        stx mb                  ; cost lo
        ldy #SH_CREDIT
        jsr StGet
        sec
        sbc mb
        sta r0
        iny
        jsr StGet
        sbc t0
        bcc .no
        jsr StPut               ; write hi
        dey
        lda r0
        jsr StPut               ; write lo
        sec
        rts
.no     clc
        rts

; CardAddCr: add 8-bit A to SH_CREDIT, capped at CREDIT_MAX (65000).
        SUBROUTINE
CardAddCr
        sta mb
        ldy #SH_CREDIT
        jsr StGet
        clc
        adc mb
        sta r0
        iny
        jsr StGet
        adc #0
        sta r1
        cmp #>CREDIT_MAX
        bcc .ok
        bne .cap
        lda r0
        cmp #<CREDIT_MAX
        bcc .ok
.cap    lda #<CREDIT_MAX
        sta r0
        lda #>CREDIT_MAX
        sta r1
.ok     ldy #SH_CREDIT
        lda r0
        jsr StPut
        iny
        lda r1
        jmp StPut

; CardAddXp: add 8-bit A to 16-bit SH_XP.
        SUBROUTINE
CardAddXp
        sta mb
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

; CardIncRepD: increment SH_REPD up to 3.
        SUBROUTINE
CardIncRepD
        ldy #SH_REPD
        jsr StGet
        cmp #3
        bcs .x
        clc
        adc #1
        jsr StPut
.x      rts

; CardDmgHull: subtract A from SH_HULL; sets cdest=1 & COUT_DESTROYED if <= 0.
        SUBROUTINE
CardDmgHull
        sta mb
        ldy #SH_HULL
        jsr StGet
        sec
        sbc mb
        beq .dead
        bcs .alive
.dead   lda #0
        jsr StPut
        lda #1
        sta cdest
        lda #COUT_DESTROYED
        sta cout
        rts
.alive  jmp StPut

; CardFindSite: find first undiscovered written wild/edge site (indices 8..23).
; Carry set -> A = index (8..23); carry clear -> all discovered.
        SUBROUTINE
CardFindSite
        lda #8
        sta ga
.l      lda ga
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
        lda ga
        and #7
        tax
        lda StBit,x
        and t0
        beq .hit
        inc ga
        lda ga
        cmp #N_WRITTEN
        bcc .l
        clc
        rts
.hit    lda ga
        sec
        rts

; CardPinSite: mark written site A (0..23) in BANK_EXT DISCOVERED.
        SUBROUTINE
CardPinSite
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

; ------------------------------------------------------------------ external hooks
; CardCheckRaid: called via FAR from quad.inc right after a jump arrives
; (arrive == $FF, phase == P_CRUISE). Exact model/game.py:_jump + market.raiders.
; Clears arrive; if raided, sets nextroom = ROOM_CARD and returns Carry set.
        SUBROUTINE
CardCheckRaid
        lda #0
        sta arrive
        lda qr_danger
        bne .hasd
        clc
        rts
.hasd   ldy #SH_REPD            ; Drift rep 3: raiders leave the ship alone
        jsr StGet
        cmp #3
        bcc .chk
        clc
        rts
.chk    ; 16-bit quotient = day // 5 (RAID_DAYS) into (ga lo, gx hi)
        lda day
        sta r0
        lda day+1
        sta r1
        lda #0
        sta ga
        sta gx
        ldx #16
        lda #0                  ; remainder in A
.div    asl r0
        rol r1
        rol
        cmp #RAID_DAYS
        bcc .dn
        sbc #RAID_DAYS
        inc r0                  ; shift 1 into quotient bit 0 (r0 holds quotient!)
.dn     dex
        bne .div
        ; r0 = (day // 5) lo, r1 = (day // 5) hi!
        ; Compute h = mix(seed, quad, day // 5, $007A) into (mw lo, mw+1 hi)
        lda #RNG_START_LO
        sta mw
        lda #RNG_START_HI
        sta mw+1
        lda seed
        jsr CaMixB
        lda seed+1
        jsr CaMixB
        lda shipy
        asl
        asl
        asl
        asl
        ora shipx
        jsr CaMixB
        lda #0
        jsr CaMixB
        lda r0
        jsr CaMixB
        lda r1
        jsr CaMixB
        lda #$7A
        jsr CaMixB
        lda #0
        jsr CaMixB
        lda mw
        and #3
        cmp qr_danger           ; (h & 3) < base_danger?
        bcc .about
        clc
        rts
.about  jsr CardCoin            ; Coin.chance(RAID_FIND = 160)
        cmp #RAID_FIND
        bcc .hit
        clc
        rts
.hit    lda #CARD_RAID
        ldx qr_danger
        ldy #ROOM_QUAD
        jsr CaWriteExt
        lda #ROOM_CARD
        sta nextroom
        sec
        rts

CaSfx   FAR AudioPlay, SL_AUDIO
        rts

; CaMixB: stir byte A into 16-bit (mw, mw+1) via 8 Galois LFSR steps ($B400),
; resetting to $ACE1 if state hits 0 (exact model/rng.py:mix).
        SUBROUTINE
CaMixB  eor mw
        sta mw
        ldx #8
.l      lsr mw+1
        ror mw
        bcc .n
        lda mw+1
        eor #$B4
        sta mw+1
.n      dex
        bne .l
        lda mw
        ora mw+1
        bne .x
        lda #RNG_START_LO
        sta mw
        lda #RNG_START_HI
        sta mw+1
.x      rts

; CardStartBar: called via FAR from port.inc on Bar RUMOUR (A=0) or TALK (A=1).
; Writes EXT_CARD_ID, EXT_CARD_ARG, EXT_CARD_RET=ROOM_PORT, EXT_PORT_PLACE=3.
        SUBROUTINE
CardStartBar
        pha
        lda #<(EXT_PORT_PLACE+$F400)
        sta tptr
        lda #>(EXT_PORT_PLACE+$F400)
        sta tptr+1
        ldy #0
        ldx #3                  ; return to Bar (pplace 3)
        lda #BANK_EXT
        jsr BankWr
        pla
        bne .talk
        lda #CARD_RUMOUR
        ldx #0
        ldy #ROOM_PORT
        jmp CaWriteExt
.talk   ; Check active story contacts at written ports first
        lda qr_flags
        and #8
        beq .dyn
        lda qsel
        bne .dyn
        ldy #SH_FLAGS
        jsr StGet
        sta t0
        lda qr_wi
        cmp #4                  ; KESTREL STATION E-10 -> Dealer (log)
        bne .c2
        lda t0
        and #$01
        bne .dyn
        lda #CARD_DEALER
        jmp .go
.c2     cmp #5                  ; NINEFOLD I-4 -> Dock Hand (lastport)
        bne .c3
        lda t0
        and #$03
        cmp #$01
        bne .dyn
        lda #CARD_NINEFOLD
        jmp .go
.c3     cmp #1                  ; MERIDIAN J-7 -> Concord Scholar
        bne .c4
        lda t0
        and #$18
        cmp #$08
        bne .dyn
        lda #CARD_SCHOLAR
        jmp .go
.c4     cmp #6                  ; SALTMARCH D-13 -> Drift Reader
        bne .dyn
        lda t0
        and #$18
        cmp #$08
        bne .dyn
        lda #CARD_DREADER
        jmp .go
.dyn    ; Dynamic Bar encounter: 1 per port per day (checked via EXT_BAR_DAY/WID)
        lda shipy
        asl
        asl
        asl
        asl
        ora shipx
        sta r0                  ; quad
        lda qsel
        sta r1                  ; world index
        lda #<(EXT_BAR_DAY+$F000)
        sta mw
        lda #>(EXT_BAR_DAY+$F000)
        sta mw+1
        ldy #0
        lda #BANK_EXT
        jsr BankRd
        cmp day
        bne .fresh
        iny
        lda #BANK_EXT
        jsr BankRd
        cmp day+1
        bne .fresh
        iny
        lda #BANK_EXT
        jsr BankRd
        cmp r0
        bne .fresh
        iny
        lda #BANK_EXT
        jsr BankRd
        cmp r1
        bne .fresh
        lda #CARD_QUIET
        jmp .go
.fresh  ; Record today's bar visit (day lo/hi, quad, qsel)
        lda #<(EXT_BAR_DAY+$F400)
        sta tptr
        lda #>(EXT_BAR_DAY+$F400)
        sta tptr+1
        ldy #0
        ldx day
        lda #BANK_EXT
        jsr BankWr
        iny
        ldx day+1
        lda #BANK_EXT
        jsr BankWr
        iny
        ldx r0
        lda #BANK_EXT
        jsr BankWr
        iny
        ldx r1
        lda #BANK_EXT
        jsr BankWr
        ; Pick encounter by region (Concord vs Drift) + CardCoin
        jsr CardCoin
        and #3
        cmp #2
        beq .wgr
        cmp #3
        beq .slv
        ; 0 or 1: Concord -> Patrol, Drift -> Brawl
        lda shipx
        sec
        sbc #CONCORD_X
        bcs .dx
        eor #$FF
        adc #1
.dx     sta t0
        lda shipy
        sec
        sbc #CONCORD_Y
        bcs .dy
        eor #$FF
        adc #1
.dy     cmp t0
        bcs .dm
        lda t0
.dm     cmp #CONCORD_REACH+1
        bcs .bwl
        lda #CARD_PATROL
        bne .go
.bwl    lda #CARD_BRAWL
        bne .go
.wgr    lda #CARD_WAGER
        bne .go
.slv    lda #CARD_SALVAGER
.go     ldx #0
        ldy #ROOM_PORT
        ; fall through to CaWriteExt

; CaWriteExt: write A -> EXT_CARD_ID, X -> EXT_CARD_ARG, Y -> EXT_CARD_RET.
        SUBROUTINE
CaWriteExt
        pha
        txa
        pha
        tya
        pha
        lda #<(EXT_CARD_ID+$F400)
        sta tptr
        lda #>(EXT_CARD_ID+$F400)
        sta tptr+1
        ldy #2
        pla
        tax
        lda #BANK_EXT
        jsr BankWr              ; EXT_CARD_RET
        dey
        pla
        tax
        lda #BANK_EXT
        jsr BankWr              ; EXT_CARD_ARG
        dey
        pla
        tax
        lda #BANK_EXT
        jmp BankWr              ; EXT_CARD_ID
