; ------------------------------------------------------------------ card text
; Slice SL_CTEXT: formats the 4 text rows (0..3) of ROOM_CARD into cbuf
; (window lfrom..lend at tptr), called via FAR from card.inc CardDrawHalf.
; Uses 16-bit string pointers (no 255-byte table limit).

; CaBuildRow: A = row (0..3). Builds into cbuf and pads to 24 chars.
        SUBROUTINE
CaBuildRow
        sta ga                  ; row 0..3
        ldy #0
        lda cmode
        beq .choice
        jmp .outcome
.choice ; Choice mode (cmode == 0)
        lda ga
        beq .r0
        cmp #1
        beq .r1
        cmp #2
        beq .r2
        ; Row 3: choice 1
        lda #1
        jsr CaArrow
        ldx cid
        lda CaC1Id,x
        jsr CaStr
        jmp .pad
.r2     ; Row 2: choice 0
        lda #0
        jsr CaArrow
        lda cid
        bne .r2n
        ; Raiders choice 0: "PAY <40*S> CR"
        lda #CS_PAY
        jsr CaStr
        ldx carg
        lda CaRPay,x
        jsr TxtU8
        lda #CS_CR
        jsr CaStr
        jmp .pad
.r2n    tax
        lda CaC0Id,x
        jsr CaStr
        jmp .pad
.r0     ; Row 0: headline
        lda cid
        bne .r0n
        lda #CS_RAID_H
        jsr CaStr
        lda carg
        jsr TxtU8
        jmp .pad
.r0n    tax
        lda CaH0Id,x
        jsr CaStr
        jmp .pad
.r1     ; Row 1: prompt
        lda cid
        bne .r1n
        lda #CS_PAY
        jsr CaStr
        ldx carg
        lda CaRPay,x
        jsr TxtU8
        lda #CS_ORFIGHT
        jsr CaStr
        jmp .pad
.r1n    tax
        lda CaH1Id,x
        jsr CaStr
        jmp .pad

; Outcome mode (cmode == 1)
.outcome
        lda ga
        beq .r0                 ; row 0 keeps card headline
        cmp #1
        beq .o1
        cmp #2
        beq .o2
        lda #CS_CONT            ; row 3: "> CONTINUE"
        jsr CaStr
        jmp .pad
.o2     lda cdest
        bne .o2d
        jmp .pad
.o2d    lda #CS_GAMEOVER        ; row 2 when destroyed
        jsr CaStr
        jmp .pad
.o1     lda cout
        cmp #COUT_PAID
        beq .opaid
        cmp #COUT_SHORT
        beq .oshort
        cmp #COUT_WIN_RAID
        beq .owinr
        cmp #COUT_HIT_HULL
        beq .ohull
        cmp #COUT_PINNED
        beq .opinned
        tax
        lda CaOutId,x
        jsr CaStr
        jmp .pad
.opaid  lda #CS_PAID
        jsr CaStr
        lda coutv
        jsr TxtU8
        lda #CS_PASSED
        jsr CaStr
        jmp .pad
.oshort lda #CS_SHORT
        jsr CaStr
        lda coutv
        jsr TxtU8
        jmp .pad
.owinr  lda #CS_WIN1
        jsr CaStr
        ldx coutv
        lda CaRBnty,x
        jsr TxtU8
        lda #CS_WIN2
        jsr CaStr
        ldx coutv
        lda CaRXp,x
        jsr TxtU8
        lda #CS_XP
        jsr CaStr
        jmp .pad
.ohull  lda #CS_HULLHIT
        jsr CaStr
        lda coutv
        jsr TxtU8
        jmp .pad
.opinned
        lda #CS_PIN
        jsr CaStr
        lda coutv               ; written site index 8..23 -> site name + code
        sec
        sbc #8
        tax
        lda CaSiteId,x
        jsr CaStr
.pad    lda #24
        jmp TxtPad

; CaArrow: writes "> " if A == csel else "  ".
        SUBROUTINE
CaArrow cmp csel
        beq .on
        lda #' 
        bne .p
.on     lda #'>
.p      jsr TxtPut
        lda #' 
        jmp TxtPut

; CaStr: A = string index in CaStrLo/Hi -> writes via TxtPut.
        SUBROUTINE
CaStr   tax
        lda CaStrLo,x
        sta mw
        lda CaStrHi,x
        sta mw+1
        sty r0
        ldy #0
        lda (mw),y
        sta t0
        sty r1
.l      inc r1
        ldy r1
        lda (mw),y
        ldy r0
        jsr TxtPut
        sty r0
        dec t0
        bne .l
        ldy r0
        rts

CaRPay  .byte 0, 40, 80, 120
CaRBnty .byte 0, 30, 60, 90
CaRXp   .byte 0, 5, 10, 15

; Per-card headline (row 0), prompt (row 1), choice 0 (row 2), choice 1 (row 3)
CaH0Id  .byte CS_RAID_H, CS_RUM_H, CS_DLR_H, CS_NIN_H, CS_SCH_H, CS_DRD_H
        .byte CS_BWL_H, CS_PAT_H, CS_WGR_H, CS_SLV_H, CS_QUI_H
CaH1Id  .byte CS_RAID_H, CS_RUM_P, CS_DLR_P, CS_NIN_P, CS_SCH_P, CS_DRD_P
        .byte CS_BWL_P, CS_PAT_P, CS_WGR_P, CS_SLV_P, CS_QUI_P
CaC0Id  .byte CS_PAY, CS_RUM_0, CS_DLR_0, CS_NIN_0, CS_SCH_0, CS_DRD_0
        .byte CS_BWL_0, CS_PAT_0, CS_WGR_0, CS_SLV_0, CS_CONT
CaC1Id  .byte CS_FIGHT, CS_LEAVE, CS_NOTODAY, CS_LEAVE, CS_STEPBK, CS_LEAVE
        .byte CS_BWL_1, CS_PAT_1, CS_PASS, CS_IGNORE, CS_CONT

; Static outcome strings indexed by COUT_* (0..21)
CaOutId .byte CS_QUI_P          ; 0 NONE
        .byte CS_PAID           ; 1 PAID (handled)
        .byte CS_SHORT          ; 2 SHORT (handled)
        .byte CS_WIN1           ; 3 WIN_RAID (handled)
        .byte CS_HULLHIT        ; 4 HIT_HULL (handled)
        .byte CS_DEST           ; 5 DESTROYED
        .byte CS_PIN            ; 6 PINNED (handled)
        .byte CS_NORUM          ; 7 NO_RUMOUR
        .byte CS_NOCR           ; 8 NO_CR
        .byte CS_WALKED         ; 9 LEFT_IT
        .byte CS_LOGOK          ; 10 LOG_BOUGHT
        .byte CS_NINOK          ; 11 NINEFOLD
        .byte CS_DECOK          ; 12 DECODED
        .byte CS_NEEDRK         ; 13 NEED_RANK
        .byte CS_DRWIN          ; 14 DRIFT_WIN
        .byte CS_DRBUY          ; 15 DRIFT_BUY
        .byte CS_PATOK          ; 16 PATROL_OK
        .byte CS_PATFN          ; 17 PATROL_FN
        .byte CS_PATEV          ; 18 PATROL_EV
        .byte CS_WGRWIN         ; 19 WAGER_WIN
        .byte CS_WGRLOS         ; 20 WAGER_LOS
        .byte CS_QUI_P          ; 21 QUIET

; Written non-port sites 8..23 (for COUT_PINNED: "PINNED: <site>")
CaSiteId
        .byte CS_S8, CS_S9, CS_S10, CS_S11, CS_S12, CS_S13, CS_S14, CS_S15
        .byte CS_S16, CS_S17, CS_S18, CS_S19, CS_S20, CS_S21, CS_S22, CS_S23

; String IDs
CS_RAID_H   = 0
CS_PAY      = 1
CS_CR       = 2
CS_ORFIGHT  = 3
CS_FIGHT    = 4
CS_RUM_H    = 5
CS_RUM_P    = 6
CS_RUM_0    = 7
CS_DLR_H    = 8
CS_DLR_P    = 9
CS_DLR_0    = 10
CS_NIN_H    = 11
CS_NIN_P    = 12
CS_NIN_0    = 13
CS_SCH_H    = 14
CS_SCH_P    = 15
CS_SCH_0    = 16
CS_DRD_H    = 17
CS_DRD_P    = 18
CS_DRD_0    = 19
CS_BWL_H    = 20
CS_BWL_P    = 21
CS_BWL_0    = 22
CS_BWL_1    = 23
CS_PAT_H    = 24
CS_PAT_P    = 25
CS_PAT_0    = 26
CS_PAT_1    = 27
CS_WGR_H    = 28
CS_WGR_P    = 29
CS_WGR_0    = 30
CS_SLV_H    = 31
CS_SLV_P    = 32
CS_SLV_0    = 33
CS_QUI_H    = 34
CS_QUI_P    = 35
CS_LEAVE    = 36
CS_NOTODAY  = 37
CS_STEPBK   = 38
CS_PASS     = 39
CS_IGNORE   = 40
CS_CONT     = 41
CS_GAMEOVER = 42
CS_PAID     = 43
CS_PASSED   = 44
CS_SHORT    = 45
CS_WIN1     = 46
CS_WIN2     = 47
CS_XP       = 48
CS_HULLHIT  = 49
CS_DEST     = 50
CS_PIN      = 51
CS_NORUM    = 52
CS_NOCR     = 53
CS_WALKED   = 54
CS_LOGOK    = 55
CS_NINOK    = 56
CS_DECOK    = 57
CS_NEEDRK   = 58
CS_DRWIN    = 59
CS_DRBUY    = 60
CS_PATOK    = 61
CS_PATFN    = 62
CS_PATEV    = 63
CS_WGRWIN   = 64
CS_WGRLOS   = 65
CS_S8       = 66
CS_S9       = 67
CS_S10      = 68
CS_S11      = 69
CS_S12      = 70
CS_S13      = 71
CS_S14      = 72
CS_S15      = 73
CS_S16      = 74
CS_S17      = 75
CS_S18      = 76
CS_S19      = 77
CS_S20      = 78
CS_S21      = 79
CS_S22      = 80
CS_S23      = 81

CT0  .byte 18,"RAIDERS! STRENGTH "
CT1  .byte 4,"PAY "
CT2  .byte 3," CR"
CT3  .byte 12," CR OR FIGHT"
CT4  .byte 18,"FIGHT (GUN/SHIELD)"
CT5  .byte 14,"BAR RUMOUR TIP"
CT6  .byte 21,"PIN A WILD SITE: 30CR"
CT7  .byte 16,"BUY RUMOUR 30 CR"
CT8  .byte 21,"DEALER: TORN LOG PAGE"
CT9  .byte 24,"CARTOGRAPHER TRAIL 150CR"
CT10 .byte 19,"BUY TORN LOG 150 CR"
CT11 .byte 21,"DOCK HAND AT NINEFOLD"
CT12 .byte 22,"REMEMBERS THE OLD SHIP"
CT13 .byte 19,"ASK ABOUT THE ROUTE"
CT14 .byte 15,"CONCORD SCHOLAR"
CT15 .byte 22,"READS LOG FOR CAPTAIN+"
CT16 .byte 15,"SHOW LOG & RANK"
CT17 .byte 22,"SALTMARCH DRIFT READER"
CT18 .byte 22,"DECODES LOG FOR 300 CR"
CT19 .byte 20,"PAY 300 CR TO DECODE"
CT20 .byte 21,"DRIFT STANDOFF AT BAR"
CT21 .byte 24,"A TOUGH BLOCKS YOUR SEAT"
CT22 .byte 17,"STAND YOUR GROUND"
CT23 .byte 17,"BUY A ROUND 25 CR"
CT24 .byte 21,"CONCORD MARSHAL CHECK"
CT25 .byte 21,"DEMANDS YOUR MANIFEST"
CT26 .byte 11,"SHOW PAPERS"
CT27 .byte 13,"SLIP OUT BACK"
CT28 .byte 19,"SPACER'S DICE WAGER"
CT29 .byte 24,"BET 50 CR ON A HIGH ROLL"
CT30 .byte 11,"WAGER 50 CR"
CT31 .byte 19,"SHAKY SALVAGE PILOT"
CT32 .byte 22,"MUTTERS ABOUT THE EDGE"
CT33 .byte 15,"BUY DRINK 20 CR"
CT34 .byte 16,"THE BAR IS QUIET"
CT35 .byte 16,"NOBODY NEW TODAY"
CT36 .byte 8,"LEAVE IT"
CT37 .byte 9,"NOT TODAY"
CT38 .byte 9,"STEP BACK"
CT39 .byte 4,"PASS"
CT40 .byte 6,"IGNORE"
CT41 .byte 10,"> CONTINUE"
CT42 .byte 20,"FIRE FOR TITLE SCRN "
CT43 .byte 5,"PAID "
CT44 .byte 12," CR - PASSED"
CT45 .byte 13,"SHORT! HULL -"
CT46 .byte 10,"VICTORY! +"
CT47 .byte 5,"CR  +"
CT48 .byte 3," XP"
CT49 .byte 10,"HULL HIT -"
CT50 .byte 15,"SHIP DESTROYED!"
CT51 .byte 8,"PINNED: "
CT52 .byte 20,"ALL WILD SITES KNOWN"
CT53 .byte 18,"NOT ENOUGH CREDITS"
CT54 .byte 11,"WALKED AWAY"
CT55 .byte 21,"LOG BOUGHT! CHECK I-4"
CT56 .byte 21,"PINNED MARROW AT E-2!"
CT57 .byte 18,"DECODED! CHECK N-6"
CT58 .byte 23,"NEED CAPTAIN RANK 100XP"
CT59 .byte 21,"RESPECT! DRIFT REP +1"
CT60 .byte 21,"ROUND BOUGHT DRIFT +1"
CT61 .byte 19,"CLEARED! CONCORD +1"
CT62 .byte 21,"FINED 35 CR - PASSED "
CT63 .byte 21,"EVADED CONC-1 DRIFT+1"
CT64 .byte 22,"WON +60 CR + SITE TIP!"
CT65 .byte 23,"LOST 50 CR ON THE DICE "
CT66 .byte 13,"CHANDLERY C-8"
CT67 .byte 11,"LANTERN L-6"
CT68 .byte 13,"COLDWELL G-14"
CT69 .byte 10,"SHALE N-12"
CT70 .byte 12,"ORCHARD B-15"
CT71 .byte 11,"PILGRIM O-8"
CT72 .byte 10,"MARROW E-2"
CT73 .byte 15,"GLASSHOUSE J-14"
CT74 .byte 11,"TINDER P-15"
CT75 .byte 10,"HOLLOW K-2"
CT76 .byte 11,"CINDER A-11"
CT77 .byte 11,"DROVER H-1 "
CT78 .byte 13,"THRESHOLD L-3"
CT79 .byte 14,"LAST LIGHT N-6"
CT80 .byte 9,"QUIET O-3"
CT81 .byte 11,"THE LEE P-5"

CaStrLo
        .byte <CT0,<CT1,<CT2,<CT3,<CT4,<CT5,<CT6,<CT7,<CT8,<CT9
        .byte <CT10,<CT11,<CT12,<CT13,<CT14,<CT15,<CT16,<CT17,<CT18,<CT19
        .byte <CT20,<CT21,<CT22,<CT23,<CT24,<CT25,<CT26,<CT27,<CT28,<CT29
        .byte <CT30,<CT31,<CT32,<CT33,<CT34,<CT35,<CT36,<CT37,<CT38,<CT39
        .byte <CT40,<CT41,<CT42,<CT43,<CT44,<CT45,<CT46,<CT47,<CT48,<CT49
        .byte <CT50,<CT51,<CT52,<CT53,<CT54,<CT55,<CT56,<CT57,<CT58,<CT59
        .byte <CT60,<CT61,<CT62,<CT63,<CT64,<CT65,<CT66,<CT67,<CT68,<CT69
        .byte <CT70,<CT71,<CT72,<CT73,<CT74,<CT75,<CT76,<CT77,<CT78,<CT79
        .byte <CT80,<CT81
CaStrHi
        .byte >CT0,>CT1,>CT2,>CT3,>CT4,>CT5,>CT6,>CT7,>CT8,>CT9
        .byte >CT10,>CT11,>CT12,>CT13,>CT14,>CT15,>CT16,>CT17,>CT18,>CT19
        .byte >CT20,>CT21,>CT22,>CT23,>CT24,>CT25,>CT26,>CT27,>CT28,>CT29
        .byte >CT30,>CT31,>CT32,>CT33,>CT34,>CT35,>CT36,>CT37,>CT38,>CT39
        .byte >CT40,>CT41,>CT42,>CT43,>CT44,>CT45,>CT46,>CT47,>CT48,>CT49
        .byte >CT50,>CT51,>CT52,>CT53,>CT54,>CT55,>CT56,>CT57,>CT58,>CT59
        .byte >CT60,>CT61,>CT62,>CT63,>CT64,>CT65,>CT66,>CT67,>CT68,>CT69
        .byte >CT70,>CT71,>CT72,>CT73,>CT74,>CT75,>CT76,>CT77,>CT78,>CT79
        .byte >CT80,>CT81
