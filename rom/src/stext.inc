; ------------------------------------------------------------------ cut scene text
; Slice SL_STEXT: formats the 4 text rows (0..3) of ROOM_SCENE into sbuf
; (window lfrom..lend at tptr), including narrative cut scenes 0..7 and the
; final Ending Stats summary page (smode == 1).

; ScBuildRow: A = row (0..3). Builds into sbuf and pads to 24 chars.
        SUBROUTINE
ScBuildRow
        sta ga                  ; row 0..3
        ldy #0
        lda smode
        beq .narr
        jmp .stats
.narr   lda scid
        cmp #SC_BLIND
        bne .plain
        ; Final choice inside Blind Spot (rows 2 & 3 show cursor arrow)
        lda ga
        cmp #2
        bcc .plain
        sbc #2                  ; 0 or 1
        cmp ssel
        beq .arr
        lda #' 
        bne .ap
.arr    lda #'>
.ap     jsr TxtPut
        lda #' 
        jsr TxtPut
        lda ga
        cmp #2
        bne .bc1
        lda #SS_CH_SEAL
        jsr ScStr
        jmp .pad
.bc1    lda #SS_CH_OPEN
        jsr ScStr
        jmp .pad
.plain  ; Plain 4-row narrative: index = scid * 4 + row
        lda scid
        asl
        asl
        clc
        adc ga
        jsr ScStr
        jmp .pad

; Ending stats summary page (smode == 1, scid = SC_END_SEAL or SC_END_OPEN)
.stats  lda ga
        beq .st0
        cmp #1
        beq .st1
        cmp #2
        beq .st2
        ; Row 3: MAP <schart>/252 BCN <b>/6
        lda #SS_MAP
        jsr ScStr
        lda schart
        jsr TxtU8
        lda #SS_OF252
        jsr ScStr
        ; Count lit beacons (bits 0..5 of LIT)
        sty r0
        ldy #LIT-SHIP
        jsr StGet
        sta t0
        ldx #6
        lda #0
.bl     lsr t0
        bcc .bn
        clc
        adc #1
.bn     dex
        bne .bl
        ldy r0
        jsr TxtU8
        lda #SS_OF6
        jsr ScStr
        jmp .pad

.st0    lda scid                ; Row 0: ending title
        cmp #SC_END_OPEN
        beq .st0o
        lda #SS_FIN_SEAL
        jsr ScStr
        jmp .pad
.st0o   lda #SS_FIN_OPEN
        jsr ScStr
        jmp .pad

.st1    lda #SS_DAYS            ; Row 1: DAYS <day>  CR <credit>
        jsr ScStr
        lda day
        sta mw
        lda day+1
        sta mw+1
        jsr TxtU16
        lda #SS_CR
        jsr ScStr
        sty r0
        ldy #SH_CREDIT
        jsr StGet
        sta mw
        iny
        jsr StGet
        sta mw+1
        ldy r0
        jsr TxtU16
        jmp .pad

.st2    lda #SS_RANK            ; Row 2: RANK <rank>  $<seed>
        jsr ScStr
        jsr ScRankStr
        lda #' 
        jsr TxtPut
        lda #'$
        jsr TxtPut
        jsr ScHexSeed
.pad    lda #24
        jmp TxtPad

; ScRankStr: print Concord rank name from SH_XP.
        SUBROUTINE
ScRankStr
        sty r0
        ldy #SH_XP
        jsr StGet
        sta t0
        iny
        jsr StGet
        sta mb
        ldx #5
.rl     lda t0
        cmp ScRkLo,x
        lda mb
        sbc ScRkHi,x
        bcs .hit
        dex
        bne .rl
.hit    ldy r0
        txa
        clc
        adc #SS_RK0
        jmp ScStr
ScRkLo  .byte <0, <20, <50, <100, <170, <260
ScRkHi  .byte >0, >20, >50, >100, >170, >260

; ScHexSeed: print seed as 4 uppercase hex digits.
        SUBROUTINE
ScHexSeed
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
        lda ScHex,x
        jmp TxtPut
ScHex   .byte "0123456789ABCDEF"

; ScStr: A = string index in ScStrLo/Hi -> writes via TxtPut.
        SUBROUTINE
ScStr   tax
        lda ScStrLo,x
        sta mw
        lda ScStrHi,x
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

; Narrative strings: 4 per scene (scid 0..7 -> indices 0..31)
; 0: SC_MARROW (E-2)
ST0  .byte 21,"MARROW E-2: THE WRECK"
ST1  .byte 24,"FIRST FOLLOWER LOG FOUND"
ST2  .byte 24,"PINNED LANTERN REACH L-6"
ST3  .byte 18,"> CONTINUE  +25 XP"
; 1: SC_LANTERN (L-6)
ST4  .byte 24,"LANTERN REACH L-6 RELIT!"
ST5  .byte 24,"NEWS HERE IS 1 DAY AHEAD"
ST6  .byte 24,"CHECK MERIDIAN/SALTMARCH"
ST7  .byte 19,"> CONTINUE  CONC -1"
; 2: SC_CINDER (A-11)
ST8  .byte 22,"CINDER A-11: BEACON ON"
ST9  .byte 24,"DRIFT RELAY CHARTS SPACE"
ST10 .byte 24,"NEWS REACHES THE DRIFT! "
ST11 .byte 23,"> CONTINUE  +15XP DRT-1"
; 3: SC_LASTLIGHT (N-6)
ST12 .byte 23,"LAST LIGHT N-6: MESSAGE"
ST13 .byte 24,"IT IS DATED FOR TOMORROW"
ST14 .byte 24,"ORRY REMEMBERS: GO TO L3"
ST15 .byte 18,"> CONTINUE  +30 XP"
; 4: SC_THRESHOLD (L-3)
ST16 .byte 24,"THRESHOLD L-3: THE KEY! "
ST17 .byte 24,"THIS SHIP IS THE KEY TO "
ST18 .byte 23,"BLIND SPOT M-4 UNSEALED"
ST19 .byte 18,"> CONTINUE  +30 XP"
; 5: SC_BLIND (Inside M-4..N-5)
ST20 .byte 24,"INSIDE: CARTOGRAPHER LOG"
ST21 .byte 24,"ORRY: SEAL IT, OR OPEN? "
ST22 .byte 15,"SEAL THE SECTOR"
ST23 .byte 15,"OPEN THE SECTOR"
; 6: SC_END_SEAL
ST24 .byte 22,"YOU TAKE THE VIGIL ON."
ST25 .byte 24,"THE SHIP DRIFTS OUT WITH"
ST26 .byte 24,"ORRY ASLEEP FOR ANOTHER."
ST27 .byte 17,"> VOYAGE SUMMARY "
; 7: SC_END_OPEN
ST28 .byte 22,"THE SEAL BREAKS APART."
ST29 .byte 24,"TOMORROW'S NEWS FLOODS  "
ST30 .byte 24,"ACROSS ALL 256 SECTORS. "
ST31 .byte 17,"> VOYAGE SUMMARY "

; Extra choice & summary strings (32..46)
SS_CH_SEAL  = 22
SS_CH_OPEN  = 23
SS_FIN_SEAL = 32
SS_FIN_OPEN = 33
SS_DAYS     = 34
SS_CR       = 35
SS_RANK     = 36
SS_MAP      = 37
SS_OF252    = 38
SS_OF6      = 39
SS_RK0      = 40

ST32 .byte 20,"THE SEAL HOLDS - FIN"
ST33 .byte 22,"TOMORROW IS OPEN - FIN"
ST34 .byte 5,"DAYS "
ST35 .byte 5,"  CR "
ST36 .byte 5,"RANK "
ST37 .byte 4,"MAP "
ST38 .byte 10,"/252  BCN "
ST39 .byte 2,"/6"
ST40 .byte 6,"ROOKIE"
ST41 .byte 6,"HAULER"
ST42 .byte 5,"PILOT"
ST43 .byte 7,"CAPTAIN"
ST44 .byte 9,"COMMANDER"
ST45 .byte 6,"LEGEND"

ScStrLo
        .byte <ST0,<ST1,<ST2,<ST3,<ST4,<ST5,<ST6,<ST7
        .byte <ST8,<ST9,<ST10,<ST11,<ST12,<ST13,<ST14,<ST15
        .byte <ST16,<ST17,<ST18,<ST19,<ST20,<ST21,<ST22,<ST23
        .byte <ST24,<ST25,<ST26,<ST27,<ST28,<ST29,<ST30,<ST31
        .byte <ST32,<ST33,<ST34,<ST35,<ST36,<ST37,<ST38,<ST39
        .byte <ST40,<ST41,<ST42,<ST43,<ST44,<ST45
ScStrHi
        .byte >ST0,>ST1,>ST2,>ST3,>ST4,>ST5,>ST6,>ST7
        .byte >ST8,>ST9,>ST10,>ST11,>ST12,>ST13,>ST14,>ST15
        .byte >ST16,>ST17,>ST18,>ST19,>ST20,>ST21,>ST22,>ST23
        .byte >ST24,>ST25,>ST26,>ST27,>ST28,>ST29,>ST30,>ST31
        .byte >ST32,>ST33,>ST34,>ST35,>ST36,>ST37,>ST38,>ST39
        .byte >ST40,>ST41,>ST42,>ST43,>ST44,>ST45
