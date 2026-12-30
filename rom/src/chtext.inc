; The chart's text, in a slice of its own (the words' slice is full): its two
; lines, with its own copies of the few text helpers and words it uses.

C_CALM = 0
C_CHARTED = 1
C_DANGER = 2
C_DAY = 3
C_FUEL = 4
C_HERE = 5
C_INRANGE = 6
C_J = 7
C_SEALED = 8
C_SLASH = 9
C_UNCHARTED = 10
C_WILD = 11
C_X = 12
C_OUTRANGE = 13
C_NOFUEL = 14
C_CONCORD = 15
C_CHART = 16
C_NEWS = 17
C_TODAY = 18
C_DAYOLD = 19
C_DAYSOLD = 20
C_MARKET = 21
C_NOBUYER = 22
C_HOLDEMPTY = 23
C_GOODS = 24                    ; 24-28: the goods, each with a space after
C_SCANNING = 29
C_AHEAD = 30
C_CHARTING = 31                  ; CTagTab's, since the table of words is full

; ChartText: a unit, as QuadText. Half a line of the chart's text, the line
; ldirty's lowest set bit asks for and the half lhalf names: built into buf
; when lstate says so, else drawn from it.
        SUBROUTINE
ChartText
        lda lstate
        and #1
        beq .build
        jmp ChLine
.build  jmp ChBuild

; ChBuild: half a line of text, the line ldirty's lowest set bit asks for and
; the half lhalf names, into buf: 12 characters.
        SUBROUTINE
ChBuild lda #0                  ; the window: lfrom to lend, tptr = buf - lfrom
        ldx lhalf
        beq .h
        lda #12
.h      sta lfrom
        clc
        adc #12
        sta lend
        lda #<[buf+12]
        sec
        sbc lend
        sta tptr
        lda #>buf
        sta tptr+1
.l      ldy #0
        lda ldirty
        lsr
        bcc .n1
        jmp .l1
.n1     lsr
        bcc .x
        jmp .l2
.x      rts

.l1     lda #ST_ROW
        sta lline
        lda msg
        beq .info
        sec
        sbc #1
        cmp #C_CHARTING
        beq .making
        jsr CTxtStr
        jmp .pad
.making ldx #18
        jsr CTag
        jmp .pad
.info   ldx ovl             ; the overlay's name
        lda COvl,x
        jsr CTxtStr
        lda #' 
        jsr TxtPut
        jsr ChQuad              ; the cursor's quadrant
        jsr CTxtCode
        lda #' 
        jsr TxtPut
        jsr ChQuad
        jsr GalBlindQ           ; in the fixed slice: it keeps Y
        bcc .notbl
        sty gx
        ldy #SH_FLAGS
        jsr StGet
        ldy gx
        and #$40
        bne .blopn
        lda #C_SEALED
        jsr CTxtStr
        jmp .pad
.blopn  ldx #13                 ; "OPEN"
        jsr CTag
        jmp .pad
.notbl  jsr ChQuad
        sty gx                  ; the column: these use Y, and a FarCall hands Y on
        jsr StCharted
        beq .unch
        ldy gx
        jmp .open
.unch   lda ovl                 ; on Chart overlay, signpost uncharted jobs & discovered sites
        bne .unchp
        jsr ChQuad
        jsr ChIsJob
        bcc .undisc
        ldy gx
        ldx #0                  ; "JOB"
        jsr CTag
        jmp .pad
.undisc jsr ChQuad
        jsr ChIsDisc
        bcc .unchp
        ldy gx
        ldx #4                  ; "SITE"
        jsr CTag
        jmp .pad
.unchp  ldy gx
        lda #C_UNCHARTED
        jsr CTxtStr
        jmp .pad
.open   lda ovl
        beq .inreach
        cmp #1
        bne .ndng
        jmp .danger
.ndng   cmp #3
        bne .news
        jmp .market
.news   jsr ChQuad              ; the news: how old (or $FF: 1 day ahead via Lantern Reach)
        sty gx
        jsr NwDelay
        ldy gx
        cmp #$FF
        bne .notah
        lda #C_AHEAD
        jsr CTxtStr
        jmp .pad
.notah  cmp #0
        bne .old
        lda #C_TODAY
        jsr CTxtStr
        jmp .pad
.old    sta ga
        jsr TxtU8
        lda #C_DAYSOLD
        ldx ga
        dex
        bne .s
        lda #C_DAYOLD
.s      jsr CTxtStr
        jmp .pad
.inreach
        jsr CTxtDist
        beq .plain
        cmp crange1              ; the drive's range, + 1
        bcs .plain
        cmp fuel
        bcc .reach
        bne .plain
.reach  lda #C_INRANGE
        jsr CTxtStr
        jmp .tag
.plain  lda #C_CHARTED
        jsr CTxtStr
.tag    sty gx                  ; signpost active job or relay beacon on charted Chart quadrants
        jsr ChQuad
        jsr ChIsJob
        bcc .tbcn
        ldy gx
        lda #' 
        jsr TxtPut
        ldx #0                  ; "JOB"
        jsr CTag
        jmp .pad
.tbcn   jsr ChQuad
        jsr ChIsBcn
        ldy gx
        bcc .tpad
        lda #' 
        jsr TxtPut
        ldx #9                  ; "BCN"
        jsr CTag
.tpad   jmp .pad
.danger jsr ChQuad              ; danger 0-3 from RAM bank 3 DANGERS (2 bits per quadrant)
        sty gx
        txa
        lsr
        lsr
        tay
        lda #<(DANGERS+$F000)
        sta mw
        lda #>(DANGERS+$F000)
        sta mw+1
        jsr StRead
        pha
        txa
        and #3
        tax
        pla
        cpx #0
        beq .dm
.dl     lsr
        lsr
        dex
        bne .dl
.dm     and #3
        ldy gx
        cmp #2
        bcc .calm
        lda #C_WILD
        jsr CTxtStr
        jmp .pad
.calm   lda #C_CALM
        jsr CTxtStr
        jmp .pad

.market sty gx                  ; the market, as heard: the hold empty?
        ldy #SH_GOODS+4
.hold   jsr StGet
        bne .some
        dey
        cpy #SH_GOODS
        bcs .hold
        ldy gx
        lda #C_HOLDEMPTY
        jsr CTxtStr
        jmp .pad
.some   ldy gx
        bit nwi+1
        bmi .heard
        lda #C_SCANNING         ; scanning in progress: redraws when done
        jsr CTxtStr
        jmp .pad
.heard  jsr ChQuad
        clc
        adc #<(MKP + $F000)
        sta mw
        lda #>(MKP + $F000)
        adc #0
        sta mw+1
        ldy #0
        jsr StRead
        ldy gx
        cmp #0
        bne .buyer
        lda #C_NOBUYER
        jsr CTxtStr
.wait   jmp .pad
.buyer  sta ga                  ; the margin + 128
        tya
        pha                     ; the column
        jsr ChQuad
        lsr
        ora #<(MKG + $F000)
        sta mw
        lda #>(MKG + $F000)
        sta mw+1
        ldy #0
        jsr StRead
        sta gx+0                ; (the column is back in Y below)
        jsr ChQuad              ; (it uses X)
        lsr
        lda gx
        bcc .mlo
        lsr
        lsr
        lsr
        lsr
.mlo    and #15
        tax
        pla
        tay
        lda ga                  ; the price: the margin + the base
        sec
        sbc #128
        clc
        adc NwBase,x
        sta ga
        txa
        clc
        adc #C_GOODS
        jsr CTxtStr
        lda ga
        jsr TxtU8
        jmp .pad

.l2     lda #KN_ROW
        sta lline
        lda #C_FUEL
        jsr CTxtStr
        lda #' 
        jsr TxtPut
        lda fuel
        jsr CTxtU2
        lda #C_SLASH
        jsr CTxtStr
        sty gx
        ldy #SH_TANK
        jsr StGet
        beq .fmax
        lda #TANK_UP
.fmax   clc
        adc #FUEL_MAX
        ldy gx
        jsr CTxtU2
        lda #' 
        jsr TxtPut
        lda #C_DAY
        jsr CTxtStr
        lda #' 
        jsr TxtPut
        jsr CTxtDay
        lda #' 
        jsr TxtPut
        jsr CTxtDist
        sta ga                  ; the distance: the text routines use t0
        beq .there
        jsr ChQuad
        jsr GalBlindQ           ; in the fixed slice: it keeps Y
        bcc .chkr
        sty gx
        ldy #SH_FLAGS
        jsr StGet
        ldy gx
        and #$40
        beq .no
.chkr   lda ga
        cmp crange1              ; the drive's range, + 1
        bcs .no
        lda fuel                ; in reach if the fuel is at least the distance
        cmp ga
        bcc .no
        lda #C_J               ; in reach: J and the quadrants
        jsr CTxtStr
        lda ga
        jsr TxtU8
        jmp .pad
.no     lda #C_X               ; out of reach: X and the quadrants
        jsr CTxtStr
        lda ga
        jsr TxtU8
        jmp .pad
.there  lda #C_HERE
        jsr CTxtStr
.pad    lda #24
        jsr TxtPad
        lda #1
        sta lstate
        rts

; CTxtDist: A = Chebyshev quadrants from ship to cursor. Uses t0; keeps Y.
        SUBROUTINE
CTxtDist
        lda curx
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

; ChLine: the half line built in buf.
        SUBROUTINE
ChLine  lda lhalf
        beq .l
        lda #12
.l      sta tcol
        lda #12                ; the half's twelve characters
        sta tlen
        lda #<buf
        sta tptr
        lda #>buf
        sta tptr+1
        lda lline
        sta trow
        jsr DrawStr
        lda #0
        sta lstate
        inc lhalf
        lda lhalf
        cmp #2
        bne .x
        lda #0
        sta lhalf              ; the line is whole: its bit goes
        lda ldirty
        ldx lline
        cpx #ST_ROW
        bne .b1
        and #$FE
        sta ldirty
        rts
.b1     and #$FD
        sta ldirty
.x      rts

        SUBROUTINE
CTxtStr  tax
        lda CStrOff,x
        tax
        lda CStrTab,x            ; its length
        sta t0
.l      inx
        lda CStrTab,x
        jsr TxtPut
        dec t0
        bne .l
        rts

; TxtCode: A = a quadrant, as its code: A-1 to P-16: the letter is its
; column (galaxy.code) and the number its row, from one.
        SUBROUTINE
CTxtCode sta t0
        and #15
        clc
        adc #'A
        jsr TxtPut
        lda #'-
        jsr TxtPut
        lda t0
        lsr
        lsr
        lsr
        lsr
        clc
        adc #1
        jmp TxtU8


; TxtU2: A = 0-99 as two digits.
        SUBROUTINE
CTxtU2   ldx #0
.t      cmp #10
        bcc .d
        sec
        sbc #10
        inx
        bne .t
.d      sta mb                  ; the ones digit
        txa
        clc
        adc #'0
        jsr TxtPut
        lda mb
        clc
        adc #'0
        jmp TxtPut

; TxtDay: the day, in decimal.
        SUBROUTINE
CTxtDay  lda day                 ; as TxtU16 writes it (cart_fixed.inc)
        sta mw
        lda day+1
        sta mw+1
        jmp TxtU16


COvl    .byte C_CHART, C_DANGER, C_NEWS, C_MARKET
CStrOff .byte CS0-CStrTab, CS1-CStrTab, CS2-CStrTab, CS3-CStrTab, CS4-CStrTab, CS5-CStrTab, CS6-CStrTab, CS7-CStrTab, CS8-CStrTab, CS9-CStrTab, CS10-CStrTab, CS11-CStrTab, CS12-CStrTab, CS13-CStrTab, CS14-CStrTab, CS15-CStrTab, CS16-CStrTab
        .byte CS17-CStrTab, CS18-CStrTab, CS19-CStrTab, CS20-CStrTab, CS21-CStrTab, CS22-CStrTab
        .byte CS23-CStrTab, CS24-CStrTab, CS25-CStrTab, CS26-CStrTab, CS27-CStrTab, CS28-CStrTab, CS29-CStrTab, CS30-CStrTab
CStrTab
CS0     .byte 4
        .byte "CALM"
CS1     .byte 7
        .byte "CHARTED"
CS2     .byte 6
        .byte "DANGER"
CS3     .byte 3
        .byte "DAY"
CS4     .byte 4
        .byte "FUEL"
CS5     .byte 4
        .byte "HERE"
CS6     .byte 8
        .byte "IN RANGE"
CS7     .byte 1
        .byte "J"
CS8     .byte 6
        .byte "SEALED"
CS9     .byte 1
        .byte "/"
CS10     .byte 9
        .byte "UNCHARTED"
CS11     .byte 4
        .byte "WILD"
CS12     .byte 1
        .byte "X"
CS13     .byte 12
        .byte "OUT OF RANGE"
CS14     .byte 15
        .byte "NOT ENOUGH FUEL"
CS15     .byte 21
        .byte "SEALED BY THE CONCORD"
CS16     .byte 5
        .byte "CHART"
CS17     .byte 4
        .byte "NEWS"
CS18     .byte 5
        .byte "TODAY"
CS19     .byte 8
        .byte " DAY OLD"
CS20     .byte 9
        .byte " DAYS OLD"
CS21     .byte 6
        .byte "MARKET"
CS22     .byte 8
        .byte "NO BUYER"
CS23     .byte 10
        .byte "HOLD EMPTY"
CS24     .byte 6
        .byte "GRAIN "
CS25     .byte 4
        .byte "ORE "
CS26     .byte 6
        .byte "PARTS "
CS27     .byte 9
        .byte "MEDICINE "
CS28     .byte 9
        .byte "LUXURIES "
CS29     .byte 8
        .byte "SCANNING"
CS30     .byte 11
        .byte "1 DAY AHEAD"
        IF (* - CStrTab) > 255
            ECHO "CStrTab exceeds 255 bytes"
            ERR
        ENDIF

; CTag: X = offset into CTagTab (0="JOB", 4="SITE", 9="BCN", 13="OPEN", 18 a new game's).
        SUBROUTINE
CTag    lda CTagTab,x
        sta t0
.l      inx
        lda CTagTab,x
        jsr TxtPut
        dec t0
        bne .l
        rts
CTagTab .byte 3,"JOB", 4,"SITE", 3,"BCN", 4,"OPEN", 19,"CHARTING THE GALAXY"

; NwDelay: A = a quadrant: A = the days its news is old (news.inc).
        SUBROUTINE
NwDelay
        NDELAY NwNear, NwBcn
NwNear  NEAR_TABLE
NwBcn   BCN_TABLES

; The market as heard: the market overlay's work, a price a unit while the
; chart is idle, from the first world with a market to the last (NW_TABLE,
; in quadrant order). Each quadrant's best margin for a good in the hold, as
; the news has it (game.Game.heard_market: the price as heard less the
; good's base, the first of the largest), goes into RAM bank 3: MKP, + 128,
; 0 if no world there buys any; and the good, a nibble in MKG. When the last
; world is heard the chart is scanned again to show it. Uncharted quadrants
; are passed by. MkPrice's variables lie on buf, which is idle meanwhile.

; NwUnit: a unit of it (from chart.inc's ChartWork). Reads multi-seed market
; worlds from RAM bank 4 (BANK_GAL: GAL_NW_N, GAL_MKT). Carry set: quadrant
; done, A the next (0: all are). Carry clear: A = 1 if MkPrice should run.
        SUBROUTINE
NwUnit
.w      lda #<(GAL_NW_N+$F000)  ; read 16-bit market world count from BANK_GAL
        sta mw
        lda #>(GAL_NW_N+$F000)
        sta mw+1
        ldy #0
        lda #BANK_GAL
        jsr BankRd
        sta r0                  ; NW_N lo
        iny
        lda #BANK_GAL
        jsr BankRd
        sta r1                  ; NW_N hi
        lda nwi+1
        and #1
        cmp r1
        bcc .in
        bne .all
        lda nwi
        cmp r0
        bcc .in
.all    lda #0                  ; all heard: chart.inc's NwFlush to P-16, then the end
        sec
        rts
.in     lda nwi+1               ; mw = GAL_MKT + $F000 + 2 * (nwi & $1FF)
        and #1
        sta mw+1
        lda nwi
        asl
        rol mw+1
        clc
        adc #<(GAL_MKT+$F000)
        sta mw
        lda mw+1
        adc #>(GAL_MKT+$F000)
        sta mw+1
        ldy #0
        lda #BANK_GAL
        jsr BankRd              ; byte 0: quadrant
        cmp nwq
        beq .same
        sec                     ; a new quadrant: chart.inc's NwFlush, the last one's best
        rts
.same   lda nwdly
        cmp #$FE
        bne .ready
        ldx nwq                 ; a quadrant not looked at: charted?
        jsr StCharted
        beq .unch
        lda nwq
        jsr NwDelay
        sta nwdly
        lda #0
        clc
        rts
.unch   lda #$FD                ; $FD = uncharted ($FF is -1 day ahead!)
        sta nwdly
.ready  cmp #$FD
        beq .next               ; uncharted: passed by
        ldy #1
        lda #BANK_GAL
        jsr BankRd              ; byte 1: index | kind<<2 | (tech-1)<<5
        sta r0                  ; keep meta byte
        lsr
        lsr
        and #7
        tax
        lda NwBuys,x
        sta mk_buys
.g      lda nwi+1               ; the good
        lsr
        and #7
        cmp #N_GOODS
        bcs .next
        tax
        lda mk_buys
        and NwBit,x
        beq .gn
        txa
        clc
        adc #SH_GOODS
        tay
        jsr StGet               ; in the hold?
        bne .price
.gn     lda nwi+1
        clc
        adc #2
        sta nwi+1
        bne .g
.next   inc nwi                 ; the next world, its first good, in the next unit
        bne .n
        inc nwi+1
.n      lda nwi+1
        and #$F1
        sta nwi+1
        lda #0
        clc
        rts
.price  stx mk_g                ; the world, as MkPrice has it: quadrant * 4 + index
        ldy #0
        sty mk_wid+1
        lda nwq
        asl
        rol mk_wid+1
        asl
        rol mk_wid+1
        sta mk_wid
        lda r0
        tax
        and #3
        ora mk_wid
        sta mk_wid
        txa
        lsr
        lsr
        pha
        and #7
        sta mk_kind
        pla
        lsr
        lsr
        lsr
        clc
        adc #1
        sta mk_tech
        lda nwdly               ; $FF = -1 day ahead (tomorrow: day + 1)
        bpl .subd
        lda day
        clc
        adc #1
        sta mk_day
        lda day+1
        adc #0
        sta mk_day+1
        jmp .d
.subd   lda day                 ; the day the news is of: never before the first
        sec
        sbc nwdly
        sta mk_day
        lda day+1
        sbc #0
        sta mk_day+1
        bcs .d
        lda #0
        sta mk_day
        sta mk_day+1
.d      lda #1                  ; a price to hear: chart.inc's ChartWork asks it
        clc
        rts

        IF ((MKG + $F000) & $FF) != $80
            ECHO "NwFlush takes MKG at $x80"
            ERR
        ENDIF
NwBuys  BUYS_TABLE
NwBase  GOOD_BASE
NwBit   .byte 1, 2, 4, 8, 16

; ------------------------------------------------------------------ chart signposting
; ChIsJob: A = quadrant. Carry set if an active held job goes there.
; Clobbers A, X, Y, r0, r1, ga, t0 (keeps gx, tptr).
        SUBROUTINE
ChIsJob sta r1
        lda #JOBS-SHIP
        sta ga
.jl     ldy ga
        jsr StGet               ; flags
        bpl .jn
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
        bcc .jn                 ; expired
        iny                     ; +6
        iny                     ; +7
        iny                     ; +8 (wid lo)
        jsr StGet
        sta r0
        iny                     ; +9 (wid hi)
        jsr StGet
        lsr
        ror r0
        lsr
        ror r0                  ; r0 = wid >> 2 = destination quadrant
        lda r0
        cmp r1
        beq .hit
.jn     lda ga
        clc
        adc #10
        sta ga
        cmp #[JOBS-SHIP]+30
        bne .jl
        clc
        rts
.hit    sec
        rts

; ChIsDisc: A = quadrant. Carry set if it is a discovered written site (BANK_EXT).
; Clobbers A, X, Y, mw, r0 (keeps gx, tptr).
        SUBROUTINE
ChIsDisc
        ldx #N_WRITTEN-1
.l      cmp CkSiteQ,x
        beq .f
        dex
        bpl .l
        clc
        rts
.f      txa
        lsr
        lsr
        lsr
        tay                     ; byte 0..2
        lda #<(DISCOVERED+$F000)
        sta mw
        lda #>(DISCOVERED+$F000)
        sta mw+1
        lda #BANK_EXT
        jsr BankRd
        sta r0
        txa
        and #7
        tax
        lda StBit,x
        and r0
        beq .no
        sec
        rts
.no     clc
        rts

; ChIsBcn: A = quadrant. Carry set if it is one of the 6 relay beacons.
; Clobbers A, X, r0, r1 (keeps Y, gx, tptr).
        SUBROUTINE
ChIsBcn sta r0
        and #15
        sta r1                  ; x
        lda r0
        lsr
        lsr
        lsr
        lsr
        sta r0                  ; y
        ldx #N_BEACONS-1
.l      lda NwBcn,x
        cmp r1
        bne .n
        lda NwBcn+N_BEACONS,x
        cmp r0
        beq .hit
.n      dex
        bpl .l
        clc
        rts
.hit    sec
        rts

CkSiteQ WRITTEN_QUADS
