; The chart: the galaxy's 16 by 16 quadrants (SPEC.md, "The galaxy chart").
;
; The kernel is ck_image.inc: it runs from RAM banks 1 and 2 and colours each
; quadrant through the opcode of its own store. This room copies it there the
; first time it starts, and draws the chart into it a row at a time:
; GalScan2, in the galaxy's slice, walks the shift register along the row
; and leaves each quadrant's opcode in buf; CkPatch, in the fixed slice, puts
; them into the row's block, with the row's dots (its charted quadrants).
;
; The stick moves the cursor a quadrant a push. SELECT steps the overlays:
; chart (the quadrants seen, and those in reach of the ship) and danger. Fire
; jumps to the cursor's quadrant if the drive and the fuel allow, which is the
; model's jump: a day and a fuel a quadrant, and the quadrant charted on
; arrival. On the ship's own quadrant, fire looks at it.
;
; Everything is done in units that finish, each started only if the timer has
; room for it (KIT.md, "Work in units").

CK_READY        = 32            ; ckstep 0-31: the kernel's image, 64 bytes a unit, into each bank
SCAN_ROW        = 1             ; scan: a row to scan, then
SCAN_WRITE      = 2             ; one scanned, to write into the kernel
MSG_RANGE       = C_OUTRANGE+1  ; line 1 shows a message by its string's number, plus one
MSG_FUEL        = C_NOFUEL+1
MSG_SEALED      = C_CONCORD+1
MSG_CHARTING    = C_CHARTING+1  ; while a new game is made
COPY_TICKS      = 38            ; 64 bytes: 35.4 measured in Collateral
NEW_TICKS       = 36            ; a stage of a new game: clear, ship or row charted;
NEWW_TICKS      = 34            ; the galaxy's build: a world, 1,904 cycles measured at most and 140 round it,
NEWQ_TICKS      = 19            ; or a quadrant's start, 993 and the same
BUSY_TICKS      = 127           ; the timer for the work done behind the black picture (ChBusy), and
BUSY_LINES      = 20            ; the lines after it
SCAN_TICKS      = 31            ; two quadrants of a row: GalScan2, 25.1 measured at most, and its FarCall
WRITE_TICKS     = 24            ; a row written into the kernel: 21 measured
BUILD_TICKS     = 46            ; half a line of text, built or drawn
N_OVL           = 4             ; the overlays: chart, danger, news, market
NW_TICKS        = 18            ; the market overlay's next step (NwUnit): a world's goods looked
                                ; at, a quadrant's news, or one done (NwFlush)
MKT_TICKS       = 37            ; and a price heard: MkPrice (2,300 cycles at most, test_market),
                                ; its FarCall and NwTake
MKP_CLR_TICKS   = 41            ; StClearMkp: 256 bytes (~2,560 cycles) when hold is empty
CK_X0           = 16            ; the chart's left edge, in colour clocks

        SUBROUTINE
ChartInit
        lda #<CkStart
        sta ckvec
        lda #>CkStart
        sta ckvec+1
        lda #>CkR2              ; the tails are in one page
        sta ckret+1
        lda #0
        sta scan
        sta lstate
        sta lhalf
        sta msg
        lda #3
        sta ldirty
        jsr ChRange
        lda shipx               ; the cursor starts on the ship
        sta curx
        lda shipy
        sta cury
        lda newgame
        bmi .deal               ; a new game is asked for: its stages start at nought
        lda ckok
        cmp #$A5                ; the kernel is in its banks already: back from the quadrant
        bne .copy
        lda #CK_READY
        sta ckstep
        jsr CkFrame             ; the kit draws this frame's picture straight after
        jmp .back               ; a room's start, before its work: the kernel's pointers now
.deal   lda #MSG_CHARTING
        sta msg
        lda newgame
        cmp #$FE
        bne .dealn
        lda #18                 ; SaveKey load: rebuild BANK_GAL/NAMES only!
        sta nstage
        FAR GalSeed, SL_RULES
        lda #0
        sta scol
        sta nwq
        sta nwi
        sta nwi+1
        jsr ChColours
        jsr ChRange
        jmp .copy
.dealn  lda #0
        sta nstage
.copy   lda #0
        sta ckstep
        sta ckok
        lda day
        ora day+1
        bne .back
        lda #$FF
        sta newgame             ; power on: nothing is dealt
        rts
.back   jsr ChColours
        jsr MkStart
        lda #SCAN_ROW           ; the overlay depends on where the ship is
        sta scan
        lda #0
        sta scanrow
        sta scol
        rts

; A = 0 in the frame's first spell (input is fresh), 1 in the second.
        SUBROUTINE
ChartWork
        sta ckspell
        bne .units
        lda ckstep
        cmp #CK_READY
        bcc .units
        bit newgame             ; a new game: ChBusy has the picture
        bmi .in
        jsr CkFrame             ; before the picture, while the time is sure
.in     jsr ChInput
.units
ChUnits lda ckstep
        cmp #CK_READY
        bcc .copy
        bit newgame             ; $FF: a new game is being dealt
        bmi .new
        lda scan
        bne .scan
        jmp .text
.scan   cmp #SCAN_WRITE
        bcs .write
        TIME_LEFT SCAN_TICKS
        bcc .k
        FAR GalScan2, SL_RULES  ; two quadrants of the row
        bcc .units
        lda #SCAN_WRITE         ; the row is scanned: write it
        sta scan
        jmp .units
.write  TIME_LEFT WRITE_TICKS
        bcc .k
        jsr ChWriteRow
        jmp .units
.copy   lda ckstep              ; the last piece sets the kernel up inside the unit
        cmp #CK_READY-1
        bcc .c1
        TIME_LEFT 54
        bcs .c2
        jmp .out
.c1     TIME_LEFT COPY_TICKS
        bcc .k
.c2     jsr CkChunk
        jmp .units
.new    ldy nstage              ; the ship is there: what is being done, in words
        cpy #2
        bcc .n36
        lda ldirty
        bne .words
.n36    ldx #NEW_TICKS
        cpy #18
        bne .need
        ldx #NEWW_TICKS         ; the galaxy: a world,
        lda scol
        bne .need
        ldx #NEWQ_TICKS         ; or the start of a quadrant, which is quicker
.need   stx t0
        lda INTIM
        bmi .k
        cmp t0
        bcc .k
        jsr ChNewGame
        jmp .units
.k      jmp .out
.text   lda ldirty
        beq .mkt
.words  TIME_LEFT BUILD_TICKS
        bcc .k
        FAR ChartText, SL_CHTEXT ; the chart's words are that slice's
.out    rts
.mkt    lda ovl                 ; the market overlay: a price heard, while all else is idle
        cmp #3
        bne .idle
        bit nwi+1
        bmi .idle
        lda nwi                 ; start of scan: skip scanning if the hold is empty
        ora nwi+1
        bne .mstep
        ldy #SH_GOODS+4
.mhold  jsr StGet
        bne .mstep
        dey
        cpy #SH_GOODS
        bcs .mhold
        TIME_LEFT MKP_CLR_TICKS
        bcc .out
        jsr StClearMkp
        lda #$80
        sta nwi+1
        rts
.idle   lda shipy               ; nothing to do: the register to the ship's quadrant,
        asl                     ; so that a jump knows the star it leaves
        asl
        asl
        asl
        ora shipx
        sta seekq
        cmp regq
        beq .out2
        TIME_LEFT SEEK_TICKS
        bcc .out2
        FAR GalSeek, SL_RULES
.out2   rts
.mstep  TIME_LEFT NW_TICKS
        bcc .out2
        FAR NwUnit, SL_CHTEXT   ; chtext.inc
        bcs .fl
        beq .u
        TIME_LEFT MKT_TICKS     ; a price to hear: if not now, NwUnit finds it again
        bcc .out2
        FAR MkPrice, SL_MARKET  ; the price, with the ship's own trades
        jsr NwTake
        jmp ChUnits
.fl     tax
        jsr NwFlush
        txa
        bne .u
        lda nwi+1               ; all heard: show it
        ora #$80
        sta nwi+1
        jsr ChRescan
        lda #1
        ora ldirty
        sta ldirty
.u      jmp ChUnits

; ChBusy: the chart's picture until there is a chart: 128 black lines, and the
; galaxy made behind them. It is most of the frame, so a new game takes about
; two seconds, not seven. Entered and left as any kernel of the kit's rooms.
        SUBROUTINE
ChBusy  lda #1
        sta ckspell
        lda #BUSY_TICKS
        sta TIM64T
        jsr ChUnits
        WAIT_TIMER
        ldx #BUSY_LINES
.l      sta WSYNC
        dex
        bne .l
        jmp HiTail

; ChRescan: the chart drawn again from its first row, and a line of text from its left half.
        SUBROUTINE
ChRescan
        lda #0
        sta scanrow
        sta scol
        sta lstate
        sta lhalf
        lda #SCAN_ROW
        sta scan
        rts

; CkChunk: ckstep 0-31: 64 bytes of the kernel's image into its bank.
        SUBROUTINE
CkChunk ldx ckstep
        lda #BANK_A
        cpx #16
        bcc .a
        lda #BANK_B
.a      sta ckcb
        lda #SL_CKA
        sta ckcs
        txa
        and #3
        asl
        asl
        asl
        asl
        asl
        asl                     ; the piece's low byte: 0, 64, 128 or 192
        sta ckcsrc
        sta ckcdst
        txa
        and #15
        lsr
        lsr                     ; which page of the image
        clc
        adc #$F0
        sta ckcsrc+1
        adc #4
        sta ckcdst+1
        lda #64
        sta ckcn
        jsr CkCopy
        inc ckstep
        lda ckstep
        cmp #CK_READY
        bne .x
        lda #$A5
        sta ckok
        lda ckspell             ; before the picture: its pointers now, or it runs
        bne .x                  ; into them; after it, the next frame sets them
        jsr CkFrame
.x      rts

; ChNewGame: a stage of a new game. 0 clears RAM and sets seed; 1 copies
; ShipNew and coin; 2-17 chart the Concord (row nstage-2); 18 builds
; multi-seed BANK_GAL and BANK_NAMES (1 step/unit); 19 starts the scan.
        SUBROUTINE
ChNewGame
        ldx nstage
        beq .deal0
        dex
        bne .n1
        jmp .deal1
.n1     cpx #17
        bcc .jchart             ; X = 1..16 -> row X-1 (0..15)
        beq .galb
.dealt  lda ckspell             ; not before the picture: CkFrame has not set the kernel up
        beq .gx
        jsr MkStart
        lda #1                  ; game dealt: RESUME now available on Title
        sta hasgame
        lda #0                  ; dealt: the chart can be drawn
        sta nstage
        sta newgame
        sta msg
        jsr ChRescan
        lda #3
        sta ldirty
        rts
.jchart jmp .chart
.galb   FAR GalBuild1, SL_RULES ; 1 step into BANK_GAL / BANK_NAMES
        bcc .gx
        inc nstage              ; all 256 quadrants built -> stage 19 (.dealt)
.gx     rts
.deal0  lda seed                ; keep seed if already chosen; default to $ACE1 on power-on
        ora seed+1
        bne .hasseed
        lda #SEED_LO
        sta seed
        lda #SEED_HI
        sta seed+1
.hasseed
        FAR GalSeed, SL_RULES   ; the register at quadrant 0
        lda #START_X
        sta shipx
        sta curx
        lda #START_Y
        sta shipy
        sta cury
        lda #FUEL_MAX
        sta fuel
        lda #1
        sta day
        lda #0
        sta day+1
        sta ovl
        sta scol                ; GalBuild1 step: 0 = start quadrant
        sta nwq                 ; multi-seed build cursor & count
        sta nwi
        sta nwi+1
        jsr ChColours
        jsr StClear
        inc nstage
        rts
.deal1  FAR ChShip, SL_JUMP      ; the beacons, the ship and the coin
        jsr ChRange
        inc nstage
        rts

.chart  dex                     ; the row
        stx ga                  ; the row: a FarCall changes X
        FAR GalChartRow, SL_RULES
        lda #<buf               ; its two bytes from buf
        sta ckcsrc
        lda #0
        sta ckcsrc+1
        sta ckcs
        lda #STATE              ; into the charted map
        sta ckcb
        lda ga
        asl
        clc
        adc #<($F400+CHARTED)
        sta ckcdst
        lda #>($F400+CHARTED)
        sta ckcdst+1
        lda #2
        sta ckcn
        jsr CkCopy
        inc nstage
        rts

; ChColours: the overlay's three colours: black for the uncharted, in A.
        SUBROUTINE
ChColours
        ldx ovl
        lda #0
        sta ckc0
        lda OvlCol1,x
        sta ckc1
        lda OvlCol2,x
        sta ckc2
        rts

OvlCol1 .byte $96,$C4,$04,$F4   ; chart: blue-grey; danger: calm, green; news: old, dark grey;
                                ; market: brown
OvlCol2 .byte $8E,$38,$0E,$1E   ; chart: in reach, light blue; danger: wild, red; news: fresh,
                                ; white; market: pays well, yellow

; ChWriteRow: the row scanned into buf, with its dots, into the kernel.
        SUBROUTINE
ChWriteRow
        lda #<(CHARTED+$F000)   ; CHARTED and GAL_PORTMAP share offset $000 in banks 3 & 4
        sta mw
        lda #>(CHARTED+$F000)
        sta mw+1
        lda scanrow
        asl
        tay
        jsr StRead              ; charted left 8
        sta t0
        lda #BANK_GAL
        jsr BankRd              ; ports left 8 (multi-seed BANK_GAL)
        and t0
        sta t0
        iny
        jsr StRead              ; charted right 8
        sta mb
        lda #BANK_GAL
        jsr BankRd              ; ports right 8
        and mb
        sta mb
        lda #0
        ldx #5
.z      sta buf+16,x
        dex
        bpl .z
        ldx #0
.l      txa
        and #7
        tay
        lda StBit,y             ; the quadrant's bit, in its byte
        cpx #8
        bcs .hi
        bit t0
        jmp .t
.hi     bit mb
.t      beq .off
        lda CellByte,x
        tay
        lda CellBit,x
        ora buf+16,y
        sta buf+16,y
.off    inx
        cpx #16
        bne .l
        ldx scanrow
        cpx #BLIND_Y            ; blind spot: always show static dots in M-4..N-5
        bcc .nb
        cpx #BLIND_Y+BLIND_H
        bcs .nb
        lda buf+16+4
        ora #$05
        sta buf+16+4
.nb     lda #BANK_A
        cpx #8
        bcc .ba
        lda #BANK_B
.ba     sta ckcb
        txa
        and #7
        tay
        lda PatLo,y
        sta ckcdst
        lda PatHi,y
        clc
        adc #4                  ; the write half
        sta ckcdst+1
        tya
        asl
        asl
        asl
        clc
        adc #<(CkDots+2+$400)
        sta tptr
        lda #>(CkDots+2+$400)
        adc #0
        sta tptr+1
        jsr CkPatch
        inc scanrow
        lda #0
        sta scol
        lda scanrow
        cmp #16
        beq .done
        lda #SCAN_ROW
        sta scan
        rts
.done   lda #0
        sta scan
        rts

PatLo   .byte <CkBlk0,<CkBlk1,<CkBlk2,<CkBlk3,<CkBlk4,<CkBlk5,<CkBlk6,<CkBlk7
PatHi   .byte >CkBlk0,>CkBlk1,>CkBlk2,>CkBlk3,>CkBlk4,>CkBlk5,>CkBlk6,>CkBlk7

; Where a quadrant's dot goes: 4 clocks wide, in the middle of its 9, so at
; the pixels 5, 7, 9, 11, 14, 16, 18, 20, 23, 25, 27, 29, 32, 34, 36 and 38 of
; the playfield's 40. The six bytes are PF1, PF2, PF0, PF1, PF2 (the right
; half's last three) and a spare. PF1's bit 7 is its left pixel; PF2's bit 0
; and PF0's bit 4 are theirs.
CellByte .byte 0,0,0,0,1,1,1,2,2,3,3,3,4,4,4,4
CellBit  .byte $40,$10,$04,$01,$04,$10,$40,$10,$80,$40,$10,$04,$01,$04,$10,$40

; ------------------------------------------------------------------ input
        SUBROUTINE
ChInput lda btnNew
        lsr                     ; RESET: back to Title (RESUME or NEW GAME)
        bcc .r
        lda #ROOM_TITLE
        sta nextroom
        rts
.r      lda newgame
        bne .x                  ; nothing while a new game is dealt
        lda btnNew
        and #2                  ; SELECT: the next overlay
        beq .nsel
        ldx ovl
        inx
        cpx #N_OVL
        bcc .o
        ldx #0
.o      stx ovl
        lda #SFX_TICK
        jsr ChSfx
        jsr ChColours
        jsr MkStart
        jsr ChRescan
        lda #3
        sta ldirty
.nsel   lda joyNew
        and #$F0
        beq .fire
        jsr ChMove
.fire   lda btnNew
        bpl .x
        jmp ChFire
.x      rts

; ChMove: one direction a push: right, left, down, up.
        SUBROUTINE
ChMove  lda joyNew
        asl
        bcc .l
        ldx curx
        cpx #15
        beq .x
        inx                     ; never 0
        stx curx
        bne .go
.l      asl
        bcc .d
        ldx curx
        beq .x
        dex
        stx curx
        jmp .go
.d      asl
        bcc .u
        ldx cury
        cpx #15
        beq .x
        inx                     ; never 0
        stx cury
        bne .go
.u      asl
        bcc .x
        ldx cury
        beq .x
        dex
        stx cury
.go     lda #SFX_TICK
        jsr ChSfx
        lda #0
        sta msg
        sta lstate
        sta lhalf               ; both lines from their left half: the second
        lda #3                  ; says how far the cursor is
        sta ldirty
.x      rts

; ChFire: the cursor's quadrant is the ship's: look at it. In reach: jump, as
; the model does. Else say why not. ChDist, ChQuad and GalBlindQ are in the
; fixed slice, which the text's slice uses too.
        SUBROUTINE
ChFire  lda #1
        sta ldirty
        lda curx
        cmp shipx
        bne .away
        lda cury
        cmp shipy
        bne .away
        lda #0
        sta arrive
        lda #ROOM_QUAD
        sta nextroom
        rts
.away  jsr ChDist
        sta t0
        jsr ChQuad
        jsr GalBlindQ
        bcc .open
        ldy #SH_FLAGS           ; edge flag (bit 6) unseals the Blind Spot!
        jsr StGet
        and #$40
        bne .open
        lda #MSG_SEALED
        jmp .msg
.open   lda t0
        cmp crange1              ; the drive's range, + 1
        bcc .inrn
        jmp .far
.inrn   cmp fuel
        bcc .go
        beq .go
        jmp .fuel
.go     lda fuel                ; a fuel a quadrant
        sec
        sbc t0
        sta fuel
        lda day                 ; and a day
        clc
        adc t0
        sta day
        bcc .d
        inc day+1
.d      lda curx
        sta shipx
        lda cury
        sta shipy
        lda #0
        sta msg
        jsr ChQuad              ; entering unsealed Blind Spot -> Finale cut scene!
        jsr GalBlindQ
        bcc .normj
        lda #SFX_WARP           ; through the rings (rings.inc), to the scene
        jsr ChSfx
        lda #ROOM_RINGS
        sta nextroom
        rts
.normj  jsr ChQuad              ; charted on arrival: new, it is a point of experience
        tax
        jsr StCharted
        bne .old
        ldy #SH_XP
        jsr StGet
        clc
        adc #1
        jsr StPut
        bcc .old
        iny
        jsr StGet
        adc #0
        jsr StPut
.old    jsr ChQuad              ; chart quadrant X in RAM bank 3 (CHARTED)
        txa
        lsr
        lsr
        lsr
        tay
        txa
        and #7
        tax
        lda #<(CHARTED+$F000)
        sta mw
        lda #>(CHARTED+$F000)
        sta mw+1
        lda #<(CHARTED+$F400)
        sta tptr
        lda #>(CHARTED+$F400)
        sta tptr+1
        jsr StRead
        ora StBit,x
        tax
        lda #STATE
        jsr BankWr
        ldy #SH_DOCK            ; in space
        lda #$FF
        jsr StPut
        lda #$FF
        sta arrive
        lda #SFX_WARP
        jsr ChSfx
        lda #ROOM_QUAD
        sta nextroom
        rts
.far   lda #MSG_RANGE
        jmp .msg
.fuel  lda fuel
        bne .fmsg
        FAR ScStranded, SL_SCENE ; fuel == 0: a tow or the end, if there is no port here
        bcc .fmsg
        rts
.fmsg   lda #MSG_FUEL
.msg    sta msg
        lda #SFX_ERR
        jsr ChSfx
        lda #0
        sta lstate
        sta lhalf
        lda ldirty
        ora #1
        sta ldirty
        rts

ChSfx   FAR AudioPlay, SL_AUDIO
        rts

; ChDist: A = quadrants from the ship to the cursor. Uses t0; keeps Y.
        SUBROUTINE
ChDist  lda curx
        sec
        sbc shipx
        bpl .x
        eor #$FF
        clc
        adc #1
.x      sta t0
        lda cury
        sec
        sbc shipy
        bpl .y
        eor #$FF
        clc
        adc #1
.y      cmp t0
        bcs .d
        lda t0
.d      cmp #0
        rts

; ------------------------------------------------------------------ the frame
; CkFrame: once before the picture, when the kernel is ready. The TIA as the
; kernel wants it, its pointers at the first row, and the markers placed.
        SUBROUTINE
CkFrame lda #$30                ; the missiles: one copy, 8 clocks wide
        sta NUSIZ0
        sta NUSIZ1
        lda #$0E                ; the ship's marker: white
        sta COLUP0
        lda #$1E                ; the cursor's: gold
        sta COLUP1
        lda #0
        sta COLUPF
        sta COLUBK
        sta PF0
        sta PF1
        sta PF2
        sta ckrow
        sta ckrow8
        sta ENAM0               ; the first row's markers: no grid line before it
        sta ENAM1
        lda frame
        and #$10                ; the cursor blinks with the frame's bit 4
        beq .d
        lda #2
.d      sta cblink
        ldx shipy
        bne .s
        lda #2
        sta ENAM0
.s      ldx cury
        bne .c
        lda cblink
        sta ENAM1
.c      lda #<CkBlk0            ; the first row's block
        sta ckptr
        lda #>CkBlk0
        sta ckptr+1
        lda #0
        sta HMP0                ; the players stay where the kit put them
        sta HMP1
        sta HMBL
        lda shipx               ; missile 0: the ship
        ldx #2
        jsr CkMark
        lda curx                ; missile 1: the cursor
        ldx #3
        jsr CkMark
        sta WSYNC
        sta HMOVE
        sta HMCLR
        lda frame               ; blind spot: shimmer static dots on M-4..N-5 via BankRd/BankWr
        lsr
        lsr
        and #3
        tax
        lda BlindPat,x
        sta t0
        lda #<(CkDots+BLIND_Y*8+6)
        sta mw
        lda #>(CkDots+BLIND_Y*8+6)
        sta mw+1
        lda #<(CkDots+BLIND_Y*8+6+$400)
        sta tptr
        lda #>(CkDots+BLIND_Y*8+6+$400)
        sta tptr+1
        ldy #0
        lda #BANK_A
        jsr BankRd
        and #$F0
        ora t0
        tax
        lda #BANK_A
        jsr BankWr
        lda frame
        lsr
        lsr
        eor #2
        and #3
        tax
        lda BlindPat,x
        sta t0
        ldy #8
        lda #BANK_A
        jsr BankRd
        and #$F0
        ora t0
        tax
        lda #BANK_A
        jsr BankWr
        FAR CkMarkers, SL_JOBW
        rts

BlindPat .byte $05,$02,$06,$03  ; pixels 32-34 (inside M and N only)

; CkMark: A = a quadrant's x, X = the object. At the quadrant's left clock,
; CK_X0 + nine clocks a quadrant; PosObject lands an object a clock left of
; its number.
        SUBROUTINE
CkMark  sta t0
        asl
        asl
        asl
        clc
        adc t0
        adc #CK_X0+1
        jmp PosObject

; ChRange: the drive's range + 1, from the ship's block.
        SUBROUTINE
ChRange ldy #SH_DRIVE
        jsr StGet
        tax
        lda DriveRange1,x
        sta crange1
        rts

DriveRange1 .byte DRIVE_RANGE_0+1, DRIVE_RANGE_1+1, DRIVE_RANGE_2+1

; The market overlay's work is chtext.inc's NwUnit ("The market as heard").
; MkStart: the work from the start (the room's start, SELECT, a new game).
        SUBROUTINE
MkStart lda #0
        sta nwi
        sta nwi+1
        sta nwbest
        sta nwq
        lda #$FE
        sta nwdly
        rts

; NwFlush: A = the next quadrant with a world: the best heard in nwq into
; RAM bank 3, none in those between, and nwq the next, not looked at.
        SUBROUTINE
NwFlush pha
        lda nwbest
        jsr NwPut
        lda nwq                 ; its good, a nibble: the low one an even quadrant's
        lsr
        ora #<(MKG + $F000)
        sta mw
        lda #>(MKG + $F000)
        sta mw+1
        ldy #0
        jsr StRead
        sta mk_t
        lda nwi+1
        lsr
        lsr
        lsr
        lsr
        and #7
        sta mk_h
        lda nwq
        lsr
        bcs .odd
        lda mk_t
        and #$F0
        ora mk_h
        bcc .put
.odd    asl mk_h
        asl mk_h
        asl mk_h
        asl mk_h
        lda mk_t
        and #$0F
        ora mk_h
.put    sta mk_t
        lda mw
        sta tptr
        lda #>(MKG + $F400)
        sta tptr+1
        lda #<mk_t
        sta mw
        lda #0
        sta mw+1
        ldy #0
        jsr StCopy
.z      inc nwq                 ; those between: none
        pla
        pha
        cmp nwq
        beq .x
        lda #0
        jsr NwPut
        jmp .z
.x      pla
        lda #0
        sta nwbest
        lda nwi+1
        and #$8F
        sta nwi+1
        lda #$FE
        sta nwdly
        rts

; NwPut: A into MKP at quadrant nwq.
        SUBROUTINE
NwPut   sta mk_t
        lda nwq
        clc
        adc #<(MKP + $F400)
        sta tptr
        lda #>(MKP + $F400)
        adc #0
        sta tptr+1
        lda #<mk_t
        sta mw
        lda #0
        sta mw+1
        tay
        jmp StCopy

; NwTake: A = the price MkPrice heard for good mk_g: the best yet in the
; quadrant (the first of the largest margin)? Then the next good.
        SUBROUTINE
NwTake  ldx mk_g
        sec
        sbc NwBase0,x           ; the margin, + 128: 39-251
        eor #$80
        cmp nwbest
        bcc .n
        beq .n
        sta nwbest
        lda nwi+1
        and #$8F
        sta nwi+1
        txa
        asl
        asl
        asl
        asl
        ora nwi+1
        sta nwi+1
.n      lda nwi+1
        clc
        adc #2
        sta nwi+1
        rts
NwBase0 GOOD_BASE
