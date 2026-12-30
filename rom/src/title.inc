; ------------------------------------------------------------------ title & options
; Slice SL_TITLE (ROOM_TITLE = 4): Illustrated Title Screen (96x40 banner in
; SL_TPIC + 5-row menu with SaveKey Load) and full-screen Options/Seed screen
; (4-digit hex seed editor, random roll, Almanac $ACE1, live SCANLINES/FLICKER,
; live SOUND ON/OFF).
;
; Title (tmode = 0):
;   Top 40 rows: illustrated freighter/horizon/LONG HAUL banner + twinkling beacon.
;   Bottom 40 rows (Y = 42, 50, 58, 66, 74):
;     Fresh launch (hasgame = 0): a status strip ($ACE1 SCAN SFX ON), then
;     SET OUT, LOAD GAME, OPTIONS, HOW TO PLAY.
;     After RESET (hasgame != 0): RESUME, NEW GAME, LOAD GAME, OPTIONS, HOW TO PLAY.
;     How a load goes is said in the LOAD GAME row itself.
;
; Options (tmode = 1):
;   Full-screen 8 rows (Y = 4, 14, 24, 34, 44, 54, 64, 72):
;     0: SEED HEX $xxxx (Left/Right digit, Fire increment)
;     1: ROLL RANDOM SEED
;     2: ALMANAC SEED $ACE1
;     3: DISPLAY SCANLINES / FLICKER (synced live with left difficulty switch)
;     4: SOUND ON / OFF (EXT_MUTE in BANK_EXT)
;     5: BACK TO TITLE

TITLE_PIC_TICKS = 32            ; 40-byte column copy or clear (~1,450 cycles)
TITLE_TXT_TICKS = 34            ; build OR draw 12 chars (split into 2 units/half)
TITLE_STEPS_T   = 20            ; 5 rows * 2 halves * (build + draw)
TITLE_STEPS_O   = 32            ; 8 rows * 2 halves * (build + draw)

        SUBROUTINE
TitleInit
        lda seed                ; cold boot: seed is 0 -> init audio BANK_EXT + default $ACE1
        ora seed+1
        bne .hs
        FAR AudioColdInit, SL_AUDIO
        lda #SEED_LO
        sta seed
        lda #SEED_HI
        sta seed+1
.hs     lda #0                  ; the last voyage's report, if there is one and no other under way
        sta trep
        sta mw
        lda #>$F000
        sta mw+1
        lda hasgame
        bne .nr
        ldy #LH_OK
        lda #RAM_LGH
        jsr BankRd
        cmp #$A5
        bne .nr
        ldy #LH_END
        lda #RAM_LGH
        jsr BankRd
        beq .nr
        inc trep
.nr     lda trep                ; and SET OUT chosen, all the same
        sta tsel
        lda #0
        sta tmode
        sta tdig
        sta tstep
        sta tpic                ; copy 12 columns of TitlePic (kit already cleared RAM_PIC)
        sta tsk
        sta tmsg
        lda flicker
        sta tflick
        lda #PAL_TITLE
        FAR PalLoad, SL_TPIC
        FAR PalTitleHi, SL_TPIC
        rts

; A = 0 in spell 1 (fresh input), 1 in spell 2.
        SUBROUTINE
TitleWork
        tax
        bne .spell2
        lda tsk
        beq .chkfl
        jsr TiLoadStep          ; 1 SaveKey load step per frame in VBLANK
        jmp .units
.chkfl  lda flicker             ; left difficulty switch flipped live? Redraw!
        cmp tflick
        beq .in
        sta tflick
        lda #0
        sta tstep
.in     lda tpic
        cmp #24
        bcc .units              ; wait until banner/clear finishes before input
        jsr TiInput
        jmp .units
.spell2 lda tmode               ; twinkle beacon star on Title banner once drawn
        bne .units
        lda tpic
        cmp #12
        bcc .units
        FAR TiLight, SL_TPIC
.units  lda tpic
        cmp #12
        bcs .clrbot
        TIME_LEFT TITLE_PIC_TICKS
        bcc .x
        lda tmode
        bne .clrt
        FAR TiPic, SL_TPIC
        rts
.clrt   FAR TiClrCol, SL_TPIC
        rts
.clrbot cmp #24                 ; tpic 12..23 clears rows 40..79 when switching Title <-> Options
        bcs .text
        TIME_LEFT TITLE_PIC_TICKS
        bcc .x
        jsr TiClrBot
        rts
.text   lda tmode
        bne .txo
        lda tstep
        cmp #TITLE_STEPS_T
        bcs .x
        bcc .txgo
.txo    lda tstep
        cmp #TITLE_STEPS_O
        bcs .x
.txgo   TIME_LEFT TITLE_TXT_TICKS
        bcc .x
        jsr TiDrawHalf
        inc tstep
.x      rts

; TiClrBot: clear 40 bytes of rows 40..79 (indices 0..39) of column (tpic - 12).
        SUBROUTINE
TiClrBot
        lda tpic
        sec
        sbc #12
        tax
        lda ColWLo,x
        sta wp
        lda ColWHi,x
        sta wp+1
        ldy #39
.l      lda #0
        jsr PicPut
        dey
        bpl .l
        inc tpic
        rts

; TiLoadStep: tsk 1..32 reads blocks 0..31; 33..40 verifies; 41..48 unpacks -> ROOM_CHART.
        SUBROUTINE
TiLoadStep
        TIME_LEFT 34
        bcc .x
        lda tsk
        cmp #33
        bcs .ver
        sec
        sbc #1                  ; block 0..31
        FAR SkReadBlock, SL_SAVE
        bne .errnk
        inc tsk
        rts
.ver    cmp #41
        bcs .unp
        sec
        sbc #33                 ; chunk 0..7
        ldx tsum
        FAR SkVerifyChunk, SL_SAVE
        stx tsum
        cmp #0
        bne .errbd
        inc tsk
        rts
.unp    cmp #50
        bcs .ledger
        sec
        sbc #41                 ; 0 = StClear, 1..8 = chunks 0..7
        FAR SkUnpackChunk, SL_SAVE
        inc tsk
.x      rts
.ledger bne .goods
        inc tsk
        FAR LgLoad, SL_LOG      ; and a ledger from here on
        rts
.goods  lda #0
        sta tsk
        FAR LgGoods, SL_LOG
        lda #SFX_SAVE
        jsr TiSfx
        lda #ROOM_CHART
        sta nextroom
        rts
.errnk  lda #2                  ; NO SAVEKEY IN PORT 2
        bne .errm
.errbd  lda #3                  ; NO VALID SAVE FOUND
.errm   sta tmsg
        lda #0
        sta tsk
        sta tstep               ; redraw row 0..4
        lda #SFX_ERR
        jmp TiSfx

TiSfx   FAR AudioPlay, SL_AUDIO
        rts

; ------------------------------------------------------------------ input
        SUBROUTINE
TiInput lda tmode
        beq .title
        jmp .opt
.title  ; Title mode (tmode = 0)
        lda btnNew
        lsr                     ; RESET on Title: start or resume immediately
        bcc .tnr
        lda hasgame
        beq .tnew1
        jmp .tresume
.tnew1  jmp .tnew
.tnr    lda btnNew
        bmi .tfire
        lda joyNew
        and #$30                ; down ($20) or up ($10)
        beq .tx
        ldx #4                  ; 4 items, or 5 with RESUME, or the last voyage's report
        lda hasgame
        ora trep
        beq .tmax
        inx
.tmax   stx t0
        lda joyNew
        and #$20                ; down
        beq .tup
        inc tsel
        lda tsel
        cmp t0
        bcc .tred
        lda #0
        sta tsel
        beq .tred
.tup    dec tsel
        bpl .tred
        ldx t0
        dex
        stx tsel
.tred   lda #0
        sta tmsg
        sta tstep
        FAR PalTitleHi, SL_TPIC
        lda #SFX_TICK
        jmp TiSfx
.tx     rts
.tfire  jsr TiRow               ; the row chosen: 0 RESUME, 1 SET OUT or NEW GAME, 2 LOAD GAME,
        tax                     ; 3 OPTIONS, 4 HOW TO PLAY
        beq .tresume
        dex
        beq .tnew
        dex
        beq .tload
        dex
        beq .topt
        lda #SFX_TICK
        jsr TiSfx
        lda #ROOM_HOW
        sta nextroom
        rts
.tnew   FAR LgNew, SL_LOG       ; an empty ledger (log.inc)
        lda #SFX_TRADE
        jsr TiSfx
        lda #$FF                ; SET OUT / NEW GAME
        sta newgame
        lda #ROOM_CHART
        sta nextroom
        rts
.treport
        lda #SFX_TICK
        jsr TiSfx
        lda #ROOM_CODE
        sta nextroom
        rts
.tresume
        lda hasgame
        beq .treport
        lda #SFX_TRADE
        jsr TiSfx
        lda #0                  ; RESUME: keep ship/galaxy state intact
        sta newgame
        lda #ROOM_CHART
        sta nextroom
        rts
.topt   lda #SFX_TICK
        jsr TiSfx
        lda #PAL_OPTIONS
        FAR PalLoad, SL_TPIC
        lda #1                  ; OPTIONS: clear all 80 rows (tpic 0..23) then draw 8 rows
        sta tmode
        lda #0
        sta tsel
        sta tstep
        sta tpic
        sta tmsg
        rts
.tload  FAR SkProbe, SL_SAVE
        bcs .tnosk
        lda #1
        sta tsk
        sta tmsg
        lda #0
        sta tstep
        rts
.tnosk  lda #2
        sta tmsg
        lda #0
        sta tstep
        lda #SFX_ERR
        jmp TiSfx

        ; Options mode (tmode = 1): 6 items (0..5)
.opt    lda btnNew
        bmi .ofire
        lda joyNew
        and #$20                ; down
        beq .onod
        inc tsel
        lda tsel
        cmp #6
        bcc .oredt
        lda #0
        sta tsel
        beq .oredt
.onod   lda joyNew
        and #$10                ; up
        beq .olr
        dec tsel
        bpl .oredt
        lda #5
        sta tsel
        bne .oredt
.olr    lda joyNew
        and #$C0                ; right ($80) or left ($40)
        beq .ox
        ldx tsel
        beq .odig               ; item 0: move hex digit cursor
        cpx #3
        bne .ol4
        jmp .odisp              ; item 3: toggle display mode
.ol4    cpx #4
        bne .ol5
        jmp .osnd               ; item 4: toggle sound ON/OFF
.ol5    cpx #5
        bne .ox
        lda joyNew
        and #$40                ; left on BACK returns to Title
        beq .ox
        jmp .oback
.ox     rts
.odig   lda joyNew
        bmi .odigr
        dec tdig
        bpl .oredt
        lda #3
        sta tdig
        bne .oredt
.odigr  inc tdig
        lda tdig
        and #3
        sta tdig
.oredt  lda #SFX_TICK
        jsr TiSfx
.ored   lda #0
        sta tstep
        rts
.ofire  ldx tsel
        bne .of1
        jmp .oinc               ; 0: increment selected seed nibble
.of1    dex
        bne .of2
        jmp .oroll              ; 1: roll random seed
.of2    dex
        beq .oalm               ; 2: Almanac $ACE1
        dex
        beq .odisp              ; 3: toggle scanlines/flicker
        dex
        beq .osnd               ; 4: toggle sound ON/OFF
.oback  lda #SFX_TICK           ; 5: back to Title (redraw banner + clear bottom!)
        jsr TiSfx
        lda #0
        sta tmode
        sta tsel
        sta tstep
        sta tpic
        sta tmsg
        lda #PAL_TITLE
        FAR PalLoad, SL_TPIC
        FAR PalTitleHi, SL_TPIC
        rts
.odisp  lda flicker
        eor #1
        sta flicker
        sta tflick
        jmp .oredt
.osnd   jsr TiGetMute
        eor #1
        tax
        lda #<(EXT_MUTE+$F400)
        sta tptr
        lda #>(EXT_MUTE+$F400)
        sta tptr+1
        ldy #0
        lda #BANK_EXT
        jsr BankWr
        jmp .oredt
.oalm   lda #SEED_LO
        sta seed
        lda #SEED_HI
        sta seed+1
        jmp .oseedchg
.oroll  lda seed                ; stir seed with frame counter (non-zero 16-bit)
        eor frame
        lsr
        rol seed+1
        eor #$B4
        sta seed
        lda seed+1
        adc frame
        eor #$5A
        sta seed+1
        ora seed
        bne .oseedchg
        inc seed
        bne .oseedchg
.oinc   ldx tdig                ; increment nibble tdig (0=hi-hi, 1=hi-lo, 2=lo-hi, 3=lo-lo)
        beq .in0
        dex
        beq .in1
        dex
        beq .in2
        lda seed
        tax
        and #$F0
        sta t0
        inx
        txa
        and #$0F
        ora t0
        sta seed
        jmp .onz
.in2    lda seed
        clc
        adc #$10
        sta seed
        jmp .onz
.in1    lda seed+1
        tax
        and #$F0
        sta t0
        inx
        txa
        and #$0F
        ora t0
        sta seed+1
        jmp .onz
.in0    lda seed+1
        clc
        adc #$10
        sta seed+1
.onz    lda seed                ; seed $0000 is invalid: bump to $0001
        ora seed+1
        bne .oseedchg
        inc seed
.oseedchg
        lda #0
        sta hasgame             ; new seed invalidates RESUME
        jmp .oredt

; TiGetMute: A = EXT_MUTE (0 = ON, 1 = OFF). Keeps X and Y.
        SUBROUTINE
TiGetMute
        sty r0
        lda #<(EXT_MUTE+$F000)
        sta mw
        lda #>(EXT_MUTE+$F000)
        sta mw+1
        ldy #0
        lda #BANK_EXT
        jsr BankRd
        ldy r0
        cmp #0
        rts

; ------------------------------------------------------------------ drawing
; TiDrawHalf: split build (even tstep) and draw (odd tstep) for 12 chars.
        SUBROUTINE
TiDrawHalf
        lda tstep
        lsr
        bcs .draw
        and #1
        beq .hl
        lda #12
.hl     sta lfrom
        clc
        adc #12
        sta lend
        lda #<[tbuf+12]
        sec
        sbc lend
        sta tptr
        lda #>tbuf
        sta tptr+1
        ldy #0
        lda tstep
        lsr
        lsr                     ; row 0..4 (title) or 0..7 (options)
        tax
        lda tmode
        beq .trow
        jsr TiBuildOpt
        jmp .pad
.trow   jsr TiBuildTitle
.pad    lda #24
        jmp TxtPad
.draw   lda lfrom
        sta tcol
        lda #12
        sta tlen
        lda #<tbuf
        sta tptr
        lda #>tbuf
        sta tptr+1
        lda tstep
        lsr
        lsr
        tax
        lda tmode
        bne .yo
        lda TiRowYT,x
        jmp .yd
.yo     lda TiRowYO,x
.yd     sta trow
        jmp DrawStr

; TiRow: A = the title's row that is chosen, 0-4: with no game to go back to
; there is no RESUME, and row 0 is the status strip, or VOYAGE REPORT.
        SUBROUTINE
TiRow   lda hasgame
        ora trep
        cmp #1                  ; the carry: a game
        lda tsel
        bcs .g
        adc #1
.g      rts

; TiBuildTitle: X = row 0..4 (below the 96x40 illustrated banner).
        SUBROUTINE
TiBuildTitle
        stx r2
        txa
        ora hasgame
        ora trep
        beq .strip              ; the first row, and no game to go back to
        jsr TiRow
        ldx #' 
        cmp r2
        bne .sp
        ldx #'>
.sp     txa
        jsr TxtPut
        lda #' 
        jsr TxtPut
        ldx r2
        cpx #2                  ; LOAD GAME: or how the loading goes
        bne .word
        lda tmsg
        beq .word
        clc
        adc #TS_LOADING-1
        jmp TiStr
.word   lda hasgame
        beq .none
        txa
        clc
        adc #5
        tax
.none   lda TiRowStr,x
        jmp TiStr
.strip  lda #'$                 ; "$ACE1  SCAN  SFX ON"
        jsr TxtPut
        jsr TiHexSeed
        lda #' 
        jsr TxtPut
        lda #' 
        jsr TxtPut
        lda flicker
        bne .r0f
        lda #TS_SHSCAN
        bne .r0d
.r0f    lda #TS_SHFLCK
.r0d    jsr TiStr
        lda #TS_SHSFX
        jsr TiStr
        jmp TiSndWord
TiRowStr .byte TS_REPORT, TS_SETOUT, TS_LOAD, TS_OPTIONS, TS_HOW
        .byte TS_RESUME, TS_NEWGAME, TS_LOAD, TS_OPTIONS, TS_HOW

; TiBuildOpt: X = row 0..7.
        SUBROUTINE
TiBuildOpt
        txa
        beq .o0
        dex
        beq .o1
        dex
        beq .o2
        dex
        beq .o3
        dex
        beq .o4
        dex
        beq .o5
        dex
        beq .o6
        ; Row 7: item 5 BACK TO TITLE
        lda #5
        jsr TiArrow
        lda #TS_BACK
        jmp TiStr
.o0     lda #TS_OPTHDR
        jmp TiStr
.o1     lda #0                  ; item 0: SEED HEX $xxxx
        jsr TiArrow
        lda #TS_SEEDHEX
        jsr TiStr
        jmp TiHexSeed
.o2     lda tsel                ; caret under selected hex digit when item 0 active
        bne .o2x
        lda #13                 ; column of first hex digit in "> SEED HEX  $xxxx" (col 13..16)
        clc
        adc tdig
        jsr TxtPad
        lda #'^
        jmp TxtPut
.o2x    rts
.o3     lda #1                  ; item 1: ROLL RANDOM SEED
        jsr TiArrow
        lda #TS_ROLL
        jmp TiStr
.o4     lda #2                  ; item 2: ALMANAC SEED $ACE1
        jsr TiArrow
        lda #TS_ALMANAC
        jmp TiStr
.o5     lda #3                  ; item 3: DISPLAY SCANLINES/FLICKER
        jsr TiArrow
        lda #TS_DISPLBL
        jsr TiStr
        jmp TiDispWord
.o6     lda #4                  ; item 4: SOUND ON / OFF
        jsr TiArrow
        lda #TS_SNDLBL
        jsr TiStr
        jmp TiSndWord

; TiArrow: A = item index. Writes "> " if tsel == A, else "  ".
        SUBROUTINE
TiArrow cmp tsel
        bne .sp
        lda #'>
        jsr TxtPut
        lda #' 
        jmp TxtPut
.sp     lda #' 
        jsr TxtPut
        lda #' 
        jmp TxtPut

; TiDispWord / TiSndWord
        SUBROUTINE
TiDispWord
        lda flicker
        bne .fl
        lda #TS_SCAN
        jmp TiStr
.fl     lda #TS_FLICK
        jmp TiStr

TiSndWord
        jsr TiGetMute
        bne .off
        lda #TS_ON
        jmp TiStr
.off    lda #TS_OFF
        jmp TiStr

; TiHexSeed: write seed as 4 uppercase hex digits (high byte first).
        SUBROUTINE
TiHexSeed
        lda seed+1
        jsr .byte
        lda seed
.byte   pha
        lsr
        lsr
        lsr
        lsr
        jsr .nib
        pla
        and #$0F
.nib    tax
        lda TiHex,x
        jmp TxtPut
TiHex   .byte "0123456789ABCDEF"

; TiStr: A = string index, writes to (tptr),y via TxtPut (16-bit ptr: no 255B limit).
        SUBROUTINE
TiStr   tax
        lda TiStrLo,x
        sta mw
        lda TiStrHi,x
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

TiRowYT .byte 42, 50, 58, 66, 74
TiRowYO .byte 4, 14, 24, 34, 44, 54, 64, 72

TS_SETOUT  = 0
TS_RESUME  = 1
TS_NEWGAME = 2
TS_LOAD    = 3
TS_OPTIONS = 4
TS_HOW     = 5
TS_OPTHDR  = 6
TS_SEEDHEX = 7
TS_ROLL    = 8
TS_ALMANAC = 9
TS_DISPLBL = 10
TS_SNDLBL  = 11
TS_BACK    = 12
TS_SCAN    = 13
TS_FLICK   = 14
TS_ON      = 15
TS_OFF     = 16
TS_SHSCAN  = 17
TS_SHFLCK  = 18
TS_SHSFX   = 19
TS_LOADING = 20
TS_NOSK    = 21
TS_NOSAVE  = 22
TS_REPORT  = 23

TS0     .byte 7,"SET OUT"
TS1     .byte 6,"RESUME"
TS2     .byte 8,"NEW GAME"
TS3     .byte 9,"LOAD GAME"
TS4     .byte 7,"OPTIONS"
TS5     .byte 11,"HOW TO PLAY"
TS6     .byte 20,"    OPTIONS AND SEED"
TS7     .byte 11,"SEED HEX  $"
TS8     .byte 16,"ROLL RANDOM SEED"
TS9     .byte 18,"ALMANAC SEED $ACE1"
TS10    .byte 10,"DISPLAY   "
TS11    .byte 10,"SOUND     "
TS12    .byte 13,"BACK TO TITLE"
TS13    .byte 9,"SCANLINES"
TS14    .byte 7,"FLICKER"
TS15    .byte 2,"ON"
TS16    .byte 3,"OFF"
TS17    .byte 4,"SCAN"
TS18    .byte 4,"FLCK"
TS19    .byte 6,"  SFX "
TS20    .byte 18,"LOADING SAVEKEY..."
TS21    .byte 20,"NO SAVEKEY IN PORT 2"
TS22    .byte 19,"NO VALID SAVE FOUND"
TS23    .byte 13,"VOYAGE REPORT"

TiStrLo
        .byte <TS0, <TS1, <TS2, <TS3, <TS4, <TS5, <TS6, <TS7
        .byte <TS8, <TS9, <TS10, <TS11, <TS12, <TS13, <TS14, <TS15
        .byte <TS16, <TS17, <TS18, <TS19, <TS20, <TS21, <TS22, <TS23, <TS23
TiStrHi
        .byte >TS0, >TS1, >TS2, >TS3, >TS4, >TS5, >TS6, >TS7
        .byte >TS8, >TS9, >TS10, >TS11, >TS12, >TS13, >TS14, >TS15
        .byte >TS16, >TS17, >TS18, >TS19, >TS20, >TS21, >TS22, >TS23, >TS23
