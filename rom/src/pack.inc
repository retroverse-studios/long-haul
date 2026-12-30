; The report of the voyage, for code.inc: tools/report.py (pack) makes the same one. message.inc makes
; it a QR code's message. In the ledger's slice, after log.inc.
;
; How many bits the stops take is counted. If that is too many, quadrants that were only passed
; through are left out, and then the stops that made or lost least, until the rest fit. Then it is
; written, to RAM_QR.
        SUBROUTINE
PackWork
        ldx QST
        lda INTIM
        bmi .out
        cpx #QS_OPEN
        bcs .hop
        cmp PkNeed-QS_INIT,x
        bcc .out
        jsr .do
        jmp PackWork
.hop    lda #SL_MESS
        jmp PkHop
.out    rts
.do     lda PkHi-QS_INIT,x
        pha
        lda PkLo-QS_INIT,x
        pha
        rts
PkNeed  .byte 16, 11, 13, 24, 34        ; the timer ticks for a piece of each kind: tests/test_report.py measures them
PkLo    .byte <(PkInit-1), <(PkCount-1), <(PkFit-1), <(PkTop-1), <(PkRecs-1)
PkHi    .byte >(PkInit-1), >(PkCount-1), >(PkFit-1), >(PkTop-1), >(PkRecs-1)
        RPRDWR Pk

; ---------------------------------------------------------------- how long
        SUBROUTINE
PkInit  jsr LgClose
        jsr LgOpen
        ldy #LH_N
        jsr LhRd
        sta PNUM
        sta PLIVE
        ldy #LH_NEXT
        jsr LhRd
        sec
        sbc PNUM
        and #LG_RING-1
        sta PFIRST
        lda #0
        sta QI
        sta PTOT
        sta PTOT+1
        sta PLEVEL
        lda #UNIT
        sta PTHR
        lda #0
        sta PTHR+1
        lda #<(PK_ROOM+1)
        ldx #>(PK_ROOM+1)
        sta PROOM
        stx PROOM+1
        ldy #LH_LOADED
        jsr LhRd
        beq .n
        lda #<(PK_ROOM-PK_LOADED+1)
        ldx #>(PK_ROOM-PK_LOADED+1)
        sta PROOM
        stx PROOM+1
.n      ldy #SH_XP              ; 511 at most
        jsr StGet
        sta PXP
        iny
        jsr StGet
        sta PXP+1
        cmp #2
        bcc .x
        lda #$FF
        sta PXP
        sta PXP+1
.x      inc QST                 ; QS_COUNT
        rts
UNIT    = 8                     ; credits: a stop's money is in eights

; PkStop: the pointers on stop QI, the oldest 0. PkCost: A = its bits, PV what was made or lost there,
; PNEG which, and PFLAG its flags.
PkStop  lda QI
        clc
        adc PFIRST
        and #LG_RING-1
        jmp LgStop
        SUBROUTINE
PkCost  jsr PkStop
        ldy #LS_FLAG
        jsr SrRd
        sta PFLAG
        ldy #LS_MADE
        jsr SrRd
        sta PV
        iny
        jsr SrRd
        sta PV+1
        sta PNEG
        bpl .p
        sec
        lda #0
        sbc PV
        sta PV
        lda #0
        sbc PV+1
        sta PV+1
.p      lda #10
        bit PFLAG
        bpl .d
        lda #12
.d      ldx PV+1
        bne .paid
        ldx PV
        cpx #UNIT
        bcc .n
.paid   clc
        adc #10
.n      rts

        SUBROUTINE
PkCount jsr PkCost
        clc
        adc PTOT
        sta PTOT
        bcc .c
        inc PTOT+1
.c      ldy #LS_FLAG            ; none left out yet
        lda PFLAG
        and #$BF
        jsr SrWr
        inc QI
        lda QI
        cmp PNUM
        bne .out
        inc QST                 ; QS_FIT. QI is past the last: a new level first, if it is needed
.out    rts

; ---------------------------------------------------------------- made to fit
        SUBROUTINE
PkFit   lda PLIVE
        cmp #64
        bcs .over
        lda PTOT
        cmp PROOM
        lda PTOT+1
        sbc PROOM+1
        bcs .over
        lda #0
        sta QI
        sta PKJ
        lda #1
        sta PKACC
        inc QST                 ; QS_HEAD
        rts
.over   ldx QI                  ; the last stop is always sent, and the first
        inx
        cpx PNUM
        bcc .do
        lda #1                  ; the next level
        sta QI
        inc PLEVEL
        lda PLEVEL
        cmp #2
        bcc .out
        asl PTHR
        rol PTHR+1
.out    rts
.do     jsr PkCost
        tax
        bit PFLAG
        bvs .next               ; it went already
        lda PLEVEL
        cmp #2
        bcs .least
        cpx #10                 ; not docked, and nothing made
        beq .go
        bne .next
.least  lda PV
        cmp PTHR
        lda PV+1
        sbc PTHR+1
        bcs .next
.go     stx QT
        lda PTOT
        sec
        sbc QT
        sta PTOT
        bcs .b
        dec PTOT+1
.b      dec PLIVE
        lda PFLAG
        ora #$40
        ldy #LS_FLAG
        jsr SrWr
.next   inc QI
        rts

; ---------------------------------------------------------------- written
; PkLow: the low Y bits of A to the report.
PkLow   sty QT2
        cpy #8
        beq .s
.a      asl
        iny
        cpy #8
        bne .a
.s      ldy QT2
        jmp PkBits
; PkBits: the top Y bits of A to the report. PkByte: all eight.
        SUBROUTINE
PkByte  ldy #8
PkBits  sta QT
        sty QT2
.b      asl QT
        rol PKACC
        bcc .n
        lda PKJ                 ; eight, and the 1 has come out: a byte
        inc PKJ
        jsr PkRep
        lda PKACC
        jsr PkWr
        lda #1
        sta PKACC
.n      dec QT2
        bne .b
        rts

; PkRep: rp, X and Y on byte A of the report, for PkWr.
PkRep   sta rp
        lda #>$F000
        sta rp+1
        ldx #RAM_QR
        ldy #0
        rts

; PkFloat: PV as a small floating number: X bits of exponent, and a mantissa of as many as PMOST says
; (twice that is the most it can be, and one more).
        SUBROUTINE
PkFloat stx PNEG                ; (the sign has been written)
        ldx #0
        lda PV+2
        ora PV+1
        bne .big
        lda PV
        cmp PMOST
        bcc .put                ; as it is: the exponent is 0
.big    ldx #1
.t      lda PV+2
        ora PV+1
        bne .half
        lda PV
        lsr
        cmp PMOST
        bcc .put
.half   lsr PV+2
        ror PV+1
        ror PV
        inx
        bne .t
.put    stx QT                  ; the exponent
        ldy PNEG
        lda PkFull,y            ; more than it can say: all ones
        cmp QT
        bcs .ok
        sta QT
        lda #$FF
        sta PV
.ok     lda QT
        jsr PkLow
        lda PMOST
        cmp #8
        bne .six
        ldy #3
        lda PV
        jmp PkLow
.six    ldy #6
        lda PV
        jmp PkLow
PkFull  .byte 0, 1, 3, 7, 15

; PkTop: the next of PkRows: one of the facts before the stops.
        SUBROUTINE
PkTop   jsr LgOpen
        ldx QI
        inc QI
        lda PkRows,x            ; the kind, and how many bits
        bmi .end
        pha
        ldy PkRowAt,x
        lsr
        lsr
        lsr
        lsr
        tax
        beq .ledger
        dex
        beq .ship
        dex
        beq .page
        dex
        beq .load
        dex
        beq .cost
        lda #0                  ; an account
        sta PNEG
        cpy #LH_TOT+5*3
        php                     ; the carry: one that is always paid, or always made
        jsr LhRd
        sta PV
        iny
        jsr LhRd
        sta PV+1
        iny
        jsr LhRd
        sta PV+2
        bpl .plus
        inc PNEG
        sec
        lda #0
        sbc PV
        sta PV
        lda #0
        sbc PV+1
        sta PV+1
        lda #0
        sbc PV+2
        sta PV+2
.plus   plp
        bcs .fl
        lda PNEG
        ldy #1
        jsr PkLow
.fl     pla
        lda #64
        sta PMOST
        ldx #4
        jmp PkFloat
.end    lda #0
        sta QI
        inc QST                 ; QS_RECS
        rts
.ledger jsr LhRd
        jmp .bits
.ship   jsr StGet
        jmp .bits
.page   lda 0,y                 ; one of this page's own, or a number that never changes
        cpy #EDITION_AT
        bne .bits
        lda #PK_EDITION
.bits   sta QT
        pla
        and #15
        tay
        iny
        lda QT
        jmp PkLow
.load   sty QT                  ; only if the voyage was loaded
        ldy #LH_LOADED
        jsr LhRd
        beq .skip
        ldy QT
        bne .ledger
.skip   pla
        rts
.cost   lda #0                  ; what the goods in the hold cost, all of them
        sta PV
        sta PV+1
        sta PV+2
        ldy #LH_COST
.c      jsr LhRd
        clc
        adc PV
        sta PV
        iny
        jsr LhRd
        adc PV+1
        sta PV+1
        bcc .cc
        inc PV+2
.cc     iny
        cpy #LH_COST+10
        bne .c
        beq .fl
EDITION_AT = 0
PKL     = $00                   ; from the ledger,
PKS     = $10                   ; the ship,
PKP     = $20                   ; this page's variables,
PKO     = $30                   ; the ledger, if it was loaded,
PKC     = $40                   ; the goods' cost,
PKA     = $50                   ; an account. And the bits, less one
PkRows  .byte PKP+2, PKL+0, PKP+3, PKL+2, PKL+7, PKL+7, PKL+7, PKL+2, PKL+7
        .byte PKS+7, PKS+7, PKP+0, PKP+7
        .byte PKS+0, PKS+0, PKS+1, PKS+1, PKS+1, PKS+0
        .byte PKS+6, PKS+5, PKP+7
        .byte PKO+2, PKO+7, PKO+7, PKO+7
        .byte PKC, PKA, PKA, PKA, PKA, PKA, PKA, PKA, PKA, PKA, PKA, PKA
        .byte PKL+7, PKP+5, $FF
PkRowAt .byte EDITION_AT, LH_LOADED, PLEVEL, LH_END, LH_NUM, LH_SEED+1, LH_SEED, LH_DAY+1, LH_DAY
        .byte SH_CREDIT+1, SH_CREDIT, PXP+1, PXP
        .byte SH_TANK, SH_HOLD, SH_SHIELD, SH_GUN, SH_DRIVE, SH_SCANNER
        .byte SH_FLAGS, LIT-SHIP, PCHART
        .byte LH_DAY0+1, LH_DAY0, LH_CR0+1, LH_CR0
        .byte 0, LH_TOT, LH_TOT+3, LH_TOT+6, LH_TOT+9, LH_TOT+12
        .byte LH_TOT+3*AC_JOBS, LH_TOT+3*AC_FOUND, LH_TOT+3*AC_FUEL, LH_TOT+3*AC_REPAIR, LH_TOT+3*AC_UPGR, LH_TOT+3*AC_PAID
        .byte LH_COUNT, PLIVE

; PkRecs: a stop.
        SUBROUTINE
PkRecs  lda QI
        cmp PNUM
        bne .rec
        jmp PkEnd
.rec    jsr PkCost
        bit PFLAG
        bvs .next
        cmp #20                 ; carry: with money
        php
        ldy #LS_AT
        jsr SrRd
        jsr PkByte
        lda PFLAG               ; docked, and at which world
        ldy #1
        asl
        bcc .sea
        lda PFLAG
        lsr
        lsr
        lsr
        and #3
        ora #4
        ldy #3
        jsr PkLow
        jmp .money
.sea    lda #0
        jsr PkLow
.money  plp
        bcs .paid
        lda #0
        ldy #1
        jsr PkLow
        jmp .next
.paid   lda PFLAG               ; what made the most, and whether it was lost
        and #7
        ora #8
        asl PNEG
        rol
        ldy #5
        jsr PkLow
        ldx #3                  ; in eights
.e      lsr PV+1
        ror PV
        dex
        bne .e
        stx PV+2
        lda #8
        sta PMOST
        ldx #3
        jsr PkFloat
.next   inc QI
        rts

; PkEnd: noughts to the end of a byte.
        SUBROUTINE
PkEnd   lda PKACC
        cmp #1
        beq .full
        lda #0
        ldy #1
        jsr PkBits
        jmp PkEnd
.full   inc QST                 ; QS_OPEN
        rts

        ECHO "the ledger and the report:", [$F7F9 - *]d, "bytes free"
        ds [$F7F9 - *], $FF
PkHop   sta curslice            ; to slice A: the three slices of the code's page have this at one address
        sta $3F
        jmp PackWork
        SUBROUTINE              ; (the next file starts its own labels)
