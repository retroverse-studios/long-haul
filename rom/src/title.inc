; ------------------------------------------------------------------ title & options
; Slice SL_TITLE (ROOM_TITLE = 4): power-on Title screen and Options/Seed
; screen (SPEC.md, "Settled (2026-12-13)").
;
; Title (tmode = 0):
;   - First launch (hasgame = 0): SET OUT, OPTIONS.
;   - After RESET in play (hasgame != 0): RESUME, NEW GAME, OPTIONS.
;   - Pressing RESET on Title when hasgame = 0 starts immediately (Stella F2).
; Options (tmode = 1):
;   - SEED HEX $xxxx: Left/Right selects digit 0..3, Fire increments nibble.
;   - ROLL RANDOM SEED: Fire rolls a non-zero 16-bit seed from frame.
;   - ALMANAC SEED $ACE1: Fire restores canonical survey seed $ACE1.
;   - DISPLAY SCANLINES / FLICKER: Fire or Left/Right toggles live (synced with
;     left difficulty switch in kit_fixed.inc ReadInput).
;   - BACK TO TITLE: Fire or Left returns to Title.

TITLE_TICKS = 38                ; build + draw 12 chars (~1,800 cycles max)
TITLE_STEPS = 16                ; 8 rows * 2 halves

        SUBROUTINE
TitleInit
        lda seed                ; default to canonical Almanac survey seed $ACE1
        ora seed+1
        bne .hs
        lda #SEED_LO
        sta seed
        lda #SEED_HI
        sta seed+1
.hs     lda #0
        sta tmode
        sta tsel
        sta tdig
        sta tstep
        lda flicker
        sta tflick
        rts

; A = 0 in spell 1 (fresh input), 1 in spell 2.
        SUBROUTINE
TitleWork
        tax
        bne .draw
        lda flicker             ; left difficulty switch flipped live? Redraw!
        cmp tflick
        beq .in
        sta tflick
        lda #0
        sta tstep
.in     jsr TiInput
.draw   lda tstep
        cmp #TITLE_STEPS
        bcs .x
        TIME_LEFT TITLE_TICKS
        bcc .x
        jsr TiDrawHalf
        inc tstep
.x      rts

; ------------------------------------------------------------------ input
        SUBROUTINE
TiInput lda tmode
        bne .opt
        ; Title mode (tmode = 0)
        lda btnNew
        lsr                     ; RESET on fresh Title: start game immediately
        bcc .tnr
        lda hasgame
        bne .tresume
        jmp .tnew
.tnr    lda btnNew
        bmi .tfire
        lda joyNew
        and #$30                ; down ($20) or up ($10)
        beq .tx
        ldx #2                  ; 2 items (hasgame=0) or 3 items (hasgame!=0)
        lda hasgame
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
        sta tstep
.tx     rts
.tfire  lda tsel
        bne .tf1
        lda hasgame
        bne .tresume
.tnew   lda #$FF                ; SET OUT / NEW GAME
        sta newgame
        lda #ROOM_CHART
        sta nextroom
        rts
.tresume
        lda #0                  ; RESUME: keep ship/galaxy state intact
        sta newgame
        lda #ROOM_CHART
        sta nextroom
        rts
.tf1    cmp #1
        bne .topt
        lda hasgame
        bne .tnew               ; item 1 when hasgame!=0 is NEW GAME
.topt   lda #1                  ; OPTIONS
        sta tmode
        lda #0
        sta tsel
        sta tstep
        rts

        ; Options mode (tmode = 1)
.opt    lda btnNew
        bmi .ofire
        lda joyNew
        and #$20                ; down
        beq .onod
        inc tsel
        lda tsel
        cmp #5
        bcc .ored
        lda #0
        sta tsel
        beq .ored
.onod   lda joyNew
        and #$10                ; up
        beq .olr
        dec tsel
        bpl .ored
        lda #4
        sta tsel
        bne .ored
.olr    lda joyNew
        and #$C0                ; right ($80) or left ($40)
        beq .ox
        ldx tsel
        beq .odig               ; item 0: move hex digit cursor
        cpx #3
        beq .odisp              ; item 3: toggle display mode
        cpx #4
        bne .ox
        lda joyNew
        and #$40                ; left on BACK returns to Title
        bne .oback
.ox     rts
.odig   lda joyNew
        bmi .odigr
        dec tdig
        bpl .ored
        lda #3
        sta tdig
        bne .ored
.odigr  inc tdig
        lda tdig
        and #3
        sta tdig
        jmp .ored
.ofire  ldx tsel
        beq .oinc               ; 0: increment selected seed nibble
        dex
        beq .oroll              ; 1: roll random seed
        dex
        beq .oalm               ; 2: Almanac $ACE1
        dex
        beq .odisp              ; 3: toggle scanlines/flicker
.oback  lda #0                  ; 4: back to Title
        sta tmode
        sta tsel
.ored   lda #0
        sta tstep
        rts
.odisp  lda flicker
        eor #1
        sta flicker
        sta tflick
        jmp .ored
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
        ; nibble 3: low nibble of seed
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
.in2    lda seed                ; high nibble of seed
        clc
        adc #$10
        sta seed
        jmp .onz
.in1    lda seed+1              ; low nibble of seed+1
        tax
        and #$F0
        sta t0
        inx
        txa
        and #$0F
        ora t0
        sta seed+1
        jmp .onz
.in0    lda seed+1              ; high nibble of seed+1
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
        jmp .ored

; ------------------------------------------------------------------ drawing
; TiDrawHalf: build and draw half-line tstep (row = tstep>>1, half = tstep&1).
        SUBROUTINE
TiDrawHalf
        lda tstep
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
        lsr                     ; row 0..7
        tax
        lda tmode
        beq .trow
        jsr TiBuildOpt
        jmp .pad
.trow   jsr TiBuildTitle
.pad    lda #24
        jsr TxtPad
        lda lfrom
        sta tcol
        lda #12
        sta tlen
        lda #<tbuf
        sta tptr
        lda #>tbuf
        sta tptr+1
        lda tstep
        lsr
        tax
        lda TiRowY,x
        sta trow
        jmp DrawStr

; TiBuildTitle: X = row 0..7.
        SUBROUTINE
TiBuildTitle
        txa
        beq .r0
        dex
        beq .r1
        dex
        beq .r2
        dex
        beq .r3
        dex
        beq .r4
        dex
        beq .r5
        dex
        beq .r6
        lda #TS_HELP1           ; row 7
        jmp TiStr
.r0     lda #TS_TITLE
        jmp TiStr
.r1     lda #TS_SUB
        jmp TiStr
.r2     lda #TS_SEEDHDR
        jsr TiStr
        jmp TiHexSeed
.r3     lda #TS_DISPHDR
        jsr TiStr
        jmp TiDispWord
.r4     lda #0                  ; item 0: SET OUT or RESUME
        jsr TiArrow
        lda hasgame
        bne .res
        lda #TS_SETOUT
        jmp TiStr
.res    lda #TS_RESUME
        jmp TiStr
.r5     lda #1                  ; item 1: OPTIONS or NEW GAME
        jsr TiArrow
        lda hasgame
        bne .ng
        lda #TS_OPTIONS
        jmp TiStr
.ng     lda #TS_NEWGAME
        jmp TiStr
.r6     lda hasgame             ; item 2: blank or OPTIONS
        beq .r6x
        lda #2
        jsr TiArrow
        lda #TS_OPTIONS
        jmp TiStr
.r6x    rts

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
        lda #TS_HELP2           ; row 7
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
.o6     lda #4                  ; item 4: BACK TO TITLE
        jsr TiArrow
        lda #TS_BACK
        jmp TiStr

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

; TiDispWord: writes SCANLINES (flicker=0) or FLICKER (flicker!=0).
        SUBROUTINE
TiDispWord
        lda flicker
        bne .fl
        lda #TS_SCAN
        jmp TiStr
.fl     lda #TS_FLICK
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
        sty r0                  ; save output column
        ldy #0
        lda (mw),y
        sta t0                  ; length
        sty r1                  ; read index (incremented before each read)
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

TiRowY  .byte 4, 14, 24, 34, 44, 54, 64, 72

TS_TITLE   = 0
TS_SUB     = 1
TS_SEEDHDR = 2
TS_DISPHDR = 3
TS_SETOUT  = 4
TS_RESUME  = 5
TS_NEWGAME = 6
TS_OPTIONS = 7
TS_HELP1   = 8
TS_OPTHDR  = 9
TS_SEEDHEX = 10
TS_ROLL    = 11
TS_ALMANAC = 12
TS_DISPLBL = 13
TS_BACK    = 14
TS_HELP2   = 15
TS_SCAN    = 16
TS_FLICK   = 17

TiStrTab
TS0     .byte 16,"       LONG HAUL"
TS1     .byte 21,"   NEWS AT SHIP SPEED"
TS2     .byte 13,"      SEED  $"
TS3     .byte 12,"   DISPLAY  "
TS4     .byte 7,"SET OUT"
TS5     .byte 6,"RESUME"
TS6     .byte 8,"NEW GAME"
TS7     .byte 7,"OPTIONS"
TS8     .byte 24,"UP/DOWN MOVE     FIRE OK"
TS9     .byte 20,"    OPTIONS AND SEED"
TS10    .byte 11,"SEED HEX  $"
TS11    .byte 16,"ROLL RANDOM SEED"
TS12    .byte 18,"ALMANAC SEED $ACE1"
TS13    .byte 10,"DISPLAY   "
TS14    .byte 13,"BACK TO TITLE"
TS15    .byte 24,"FIRE ACT   LEFT/RT DIGIT"
TS16    .byte 9,"SCANLINES"
TS17    .byte 7,"FLICKER"
TiStrLo
        .byte <TS0, <TS1, <TS2, <TS3, <TS4, <TS5, <TS6, <TS7
        .byte <TS8, <TS9, <TS10, <TS11, <TS12, <TS13, <TS14, <TS15
        .byte <TS16, <TS17
TiStrHi
        .byte >TS0, >TS1, >TS2, >TS3, >TS4, >TS5, >TS6, >TS7
        .byte >TS8, >TS9, >TS10, >TS11, >TS12, >TS13, >TS14, >TS15
        .byte >TS16, >TS17
