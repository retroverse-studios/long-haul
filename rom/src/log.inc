; The ledger of a voyage, for its report (tools/report.py: Log is this one in
; Python), and in this slice too the packing of it for the code (pack.inc).
;
;   LgNew     a new voyage's ledger
;   LgLoad    a ledger for a voyage just loaded; LgGoods, what the goods aboard are worth
;   LgArrive  in a quadrant: what changed since was found, or paid; a stop, if it is another quadrant
;   LgDock    docked, A = the world: the jobs paid
;   LgTrade   at a port, A = the item (port.inc's PI_), pn of them
;   LgClose   the report is wanted, after an LgArrive: the day, the seed and how the voyage ended
;
; Nothing here is told what a thing cost. It looks at the credits, which are
; not what they were, and is told only what for.
;
; It uses ga, gx, r0-r2, t0, mb, mw, tptr, tcol, trow and tlen, which no room
; keeps anything in between two pieces of work.
RAM_LOG = 7                     ; RAM bank: the stops, LG_RING of 8 bytes, the oldest written over
LS_AT   = 0                     ; the quadrant
LS_FLAG = 1                     ; bits 0-2 what made the most, 3-4 the world, 6 left out of the code, 7 docked
LS_MADE = 2                     ; 2: what was made here, less than 0 if lost
LS_BIG  = 4                     ; 2: the most of it that came at once

RAM_LGH = 8                     ; RAM bank: the accounts, from 0
LH_OK   = 0                     ; $A5: there is a ledger, and a report of it has been asked for
LH_END  = 1                     ; how it ended, in the order of report.py's ENDINGS; 0 flying
LH_COUNT = 2                    ; stops so far, 255 at most
LH_N    = 3                     ; those in the ring
LH_NEXT = 4                     ; and where the next goes
LH_LOADED = 5                   ; 1: the voyage was loaded
LH_NUM  = 6                     ; its number, by chance
LH_DAY0 = 7                     ; 2: the day and
LH_CR0  = 9                     ; 2: the credits the ledger starts from
LH_CR   = 11                    ; 2: the credits when last looked at
LH_SEED = 13                    ; 2
LH_DAY  = 15                    ; 2: the day, when the report was last asked for
LH_COST = 17                    ; 5 x 2: what the goods in the hold cost
LH_TOT  = 27                    ; 11 x 3: the accounts, signed: the five goods, and
LH_LONG = 60
AC_JOBS = 5
AC_FOUND = 6
AC_FUEL = 7
AC_REPAIR = 8
AC_UPGR = 9
AC_PAID = 10
END_SEAL = 1
END_OPEN = 2
END_STRANDED = 3
END_DESTROYED = 4

lgAcc   = ga                    ; the account, and
lgIt    = gx                    ; the item, the world or the good
lgD     = r0                    ; 3 bytes, r0-r2: the credits more, or less

; LgNew: a new voyage: the accounts at 0, and the first stop, docked at home. From the title, as SET OUT
; is chosen: there is no time for it while the galaxy is dealt, so what the ship sets out with is known here.
        SUBROUTINE
LgNew   jsr LgBlank
        lda #<CREDIT_START
        ldy #LH_CR
        jsr LhWr
        iny
        lda #>CREDIT_START
        jsr LhWr
        ldy #LH_COUNT           ; and LH_N and LH_NEXT
.o      lda #1
        jsr LhWr
        iny
        cpy #LH_NEXT+1
        bne .o
        ldy #LS_BIG+1
.z      ldx LgHome,y
        lda #RAM_LOG            ; stop 0
        jsr BankWr
        dey
        bpl .z
        rts
LgHome  .byte START_Y*16+START_X, $80, 0, 0, 0, 0

; LgBlank: the accounts at 0, and a number for the voyage. The pointers are left on them.
LgBlank jsr LgOpen
        ldy #LH_LONG
        lda #0
        jsr LhWr
        inc mw                  ; each byte copied from the one after it, from the top: all 0
        dey
        lda #RAM_LGH
        jsr BankCp
        dec mw
        lda frame
        eor INTIM
        ldy #LH_NUM
        jmp LhWr

; LgLoad: a voyage read from a SaveKey, which has no ledger. It starts from here. Then LgGoods: the goods
; aboard, at their usual price.
        SUBROUTINE
LgLoad  jsr LgBlank
        ldx #5
.b      stx t0                  ; the day and the credits
        ldy LgLoadAt,x
        cpx #4
        bcc .cr
        lda day-4,x
        bcs .w
.cr     sty mb
        txa
        and #1
        ora #SH_CREDIT
        tay
        jsr StGet
        ldy mb
.w      jsr LhWr
        ldx t0
        dex
        bpl .b
        ldy #LH_LOADED
        lda #1
        jsr LhWr
        jmp LgStopNew
LgLoadAt .byte LH_CR0, LH_CR0+1, LH_CR, LH_CR+1, LH_DAY0, LH_DAY0+1

        SUBROUTINE
LgGoods jsr LgOpen
        lda #4
        sta lgIt
.g      lda #0
        sta t0
        sta mb
        lda lgIt
        clc
        adc #SH_GOODS
        tay
        jsr StGet
        tax
        beq .n
        ldy lgIt
.a      lda t0
        clc
        adc LgBase,y
        sta t0
        bcc .c
        inc mb
.c      dex
        bne .a
        jsr LgCostAt
        lda t0
        jsr LhWr
        iny
        lda mb
        jsr LhWr
.n      dec lgIt
        bpl .g
        rts
        LG_BASE_TABLE

; ---------------------------------------------------------------- reaching it
; LgOpen: the pointers on the accounts. LhRd, LhWr: a byte of them, at Y. SrRd, SrWr: of the stop the
; pointers are on. They keep Y and the carry; the writes change X.
LgOpen  lda #0
        sta mw
        sta tptr
        lda #>$F000
        sta mw+1
        lda #>$F400
        sta tptr+1
        rts
LhRd    lda #RAM_LGH
        jmp BankRd
LhWr    tax
        lda #RAM_LGH
        jmp BankWr
SrRd    lda #RAM_LOG
        jmp BankRd
SrWr    tax
        lda #RAM_LOG
        jmp BankWr

; LgCostAt: Y = where the cost of the good lgIt is.
LgCostAt
        lda lgIt
        asl
        clc
        adc #LH_COST
        tay
        rts

; LgHere: the pointers on the last stop, from the accounts. LgStop: on stop A.
LgHere  ldy #LH_NEXT
        jsr LhRd
        sec
        sbc #1
        and #LG_RING-1
LgStop  pha
        asl
        asl
        asl
        sta mw
        sta tptr
        pla
        lsr
        lsr
        lsr
        lsr
        lsr
        ora #>$F000
        sta mw+1
        ora #>$0400
        sta tptr+1
        rts

; LgQuad: A = the ship's quadrant.
LgQuad  lda shipy
        asl
        asl
        asl
        asl
        ora shipx
        rts

; LgStopNew: another stop, here. The pointers are left on it.
        SUBROUTINE
LgStopNew
        ldy #LH_COUNT
        jsr LhRd
        clc
        adc #1
        bcs .c
        jsr LhWr
.c      ldy #LH_N
        jsr LhRd
        cmp #LG_RING
        bcs .n
        adc #1
        jsr LhWr
.n      ldy #LH_NEXT
        jsr LhRd
        pha
        clc
        adc #1
        and #LG_RING-1
        jsr LhWr
        pla
        jsr LgStop
        ldy #LS_BIG+1
.z      lda #0
        jsr SrWr
        dey
        bne .z
        jsr LgQuad
        jmp SrWr                ; Y is 0

; LgDiff: lgD = how many more credits there are than last time, and this time is the last now.
        SUBROUTINE
LgDiff  ldy #SH_CREDIT+1
        jsr StGet
        sta lgD+1
        dey
        jsr StGet
        sta lgD
        ldy #LH_CR
        jsr LhRd
        sta t0
        iny
        jsr LhRd
        sta mb
        lda lgD+1
        jsr LhWr
        dey
        lda lgD
        jsr LhWr
        lda lgD
        sec
        sbc t0
        sta lgD
        lda lgD+1
        sbc mb
        sta lgD+1
        lda #0
        sbc #0
        sta lgD+2
        rts

; LgAdd: lgD to the account lgAcc, and to this stop if it is one of those that make money. The
; pointers are on the accounts, before and after.
        SUBROUTINE
LgAdd   lda lgAcc
        asl
        clc
        adc lgAcc
        adc #LH_TOT
        tay
        clc
        jsr LhRd
        adc lgD
        jsr LhWr
        iny
        jsr LhRd
        adc lgD+1
        jsr LhWr
        iny
        jsr LhRd
        adc lgD+2
        jsr LhWr
        lda lgAcc
        cmp #AC_FOUND+1
        bcs .out
        lda lgD
        ora lgD+1
        beq .out
        jsr LgHere
        ldy #LS_MADE
        clc
        jsr SrRd
        adc lgD
        jsr SrWr
        iny
        jsr SrRd
        adc lgD+1
        jsr SrWr
        lda lgD                 ; how much it is, whichever way
        sta t0
        lda lgD+1
        sta mb
        bit lgD+2
        bpl .p
        sec
        lda #0
        sbc t0
        sta t0
        lda #0
        sbc mb
        sta mb
.p      ldy #LS_BIG             ; the most yet?
        jsr SrRd
        sta tcol
        iny
        jsr SrRd
        sta tlen
        lda t0
        cmp tcol
        lda mb
        sbc tlen
        bcc .end
        lda mb
        jsr SrWr
        dey
        lda t0
        jsr SrWr
        ldy #LS_FLAG
        jsr SrRd
        and #$F8
        ora lgAcc
        jsr SrWr
.end    jmp LgOpen
.out    rts

; ---------------------------------------------------------------- what happens
        SUBROUTINE
LgArrive
        jsr LgOpen
        jsr LgDiff
        ldx #AC_FOUND
        lda lgD+2
        bpl .f
        ldx #AC_PAID
.f      stx lgAcc
        jsr LgAdd
        jsr LgHere              ; another quadrant?
        ldy #LS_AT
        jsr SrRd
        sta t0
        jsr LgQuad
        cmp t0
        beq .r
        jsr LgOpen
        jmp LgStopNew
.r      rts

; LgTidy: goods that went some other way than a sale (given to a beacon, or taken): what they cost was
; paid. LgGone: that, for the good lgIt, if there is none of it left.
        SUBROUTINE
LgTidy  lda #4
        sta lgIt
.g      lda lgIt
        clc
        adc #SH_GOODS
        tay
        jsr StGet
        bne .n
        jsr LgGone
.n      dec lgIt
        bpl .g
        rts
LgGone  jsr LgCostAt
        jsr LhRd
        sta t0
        iny
        jsr LhRd
        sta mb
        ora t0
        beq .r
        lda #0
        jsr LhWr
        dey
        lda #0
        jsr LhWr
        sec
        lda #0
        sbc t0
        sta lgD
        lda #0
        sbc mb
        sta lgD+1
        lda #$FF
        sta lgD+2
        lda #AC_PAID
        sta lgAcc
        jmp LgAdd
.r      rts

        SUBROUTINE
LgDock  sta lgIt
        jsr LgOpen
        jsr LgHere
        ldy #LS_FLAG
        jsr SrRd
        bpl .free
        lsr                     ; docked in this quadrant already: at this world?
        lsr
        lsr
        and #3
        cmp lgIt
        beq .same
        jsr LgOpen
        jsr LgStopNew
.free   ldy #LS_FLAG
        jsr SrRd
        and #7
        sta t0
        lda lgIt
        asl
        asl
        asl
        ora t0
        ora #$80
        jsr SrWr
.same   jsr LgOpen
        jsr LgDiff
        lda #AC_JOBS
        sta lgAcc
        jmp LgAdd

        SUBROUTINE
LgTrade sta lgIt
        jsr LgOpen
        lda lgIt
        cmp #PI_FUEL
        bcs .diff
        adc #SH_GOODS           ; if there was none of it before, nothing is left of what others cost
        tay
        jsr StGet
        cmp pn
        bne .diff
        jsr LgGone
.diff   jsr LgDiff
        lda lgIt
        cmp #PI_FUEL
        bcc .good
        cmp #PI_TANK            ; fuel, repairs, or any upgrade
        bcc .k
        lda #PI_TANK
.k      clc
        adc #AC_FUEL-PI_FUEL
        sta lgAcc
        jmp LgAdd
.good   jsr LgCostAt
        jsr LhRd
        sta t0
        iny
        jsr LhRd
        sta mb
        bit lgD+2
        bpl .sold
        dey                     ; bought: what they cost is more by what was paid
        sec
        lda t0
        sbc lgD
        jsr LhWr
        iny
        lda mb
        sbc lgD+1
        jmp LhWr
.sold   lda lgIt                ; sold: pn of the tlen there were, so that part of what they cost
        sta lgAcc
        clc
        adc #SH_GOODS
        tay
        jsr StGet
        clc
        adc pn
        sta tlen
        cmp pn
        beq .all
        ldx #16                 ; what one cost, and what is over
        lda #0
.d      asl t0
        rol mb
        rol
        cmp tlen
        bcc .z
        sbc tlen
        inc t0
.z      dex
        bne .d
        sta tcol
        ldx pn                  ; what is over, times pn, divided: Y
        ldy #0
        tya
.m      clc
        adc tcol
        cmp tlen
        bcc .y
        sbc tlen
        iny
.y      dex
        bne .m
        sty tcol                ; and pn times what one cost
        stx trow                ; 0
        ldx pn
.t      lda tcol
        clc
        adc t0
        sta tcol
        lda trow
        adc mb
        sta trow
        dex
        bne .t
        beq .less
.all    lda t0
        sta tcol
        lda mb
        sta trow
.less   jsr LgCostAt
        sec
        jsr LhRd
        sbc tcol
        jsr LhWr
        iny
        jsr LhRd
        sbc trow
        jsr LhWr
        sec
        lda lgD
        sbc tcol
        sta lgD
        lda lgD+1
        sbc trow
        sta lgD+1
        lda lgD+2
        sbc #0
        sta lgD+2
        jmp LgAdd

; LgClose: called as the report's page starts. A voyage that has ended is closed the first time: the
; hull says it was destroyed, or else the last scene says how it ended.
        SUBROUTINE
LgClose jsr LgOpen
        lda hasgame
        bne .go
        ldy #LH_END
        jsr LhRd
        beq .end
        rts
.end    ldy #SH_HULL
        jsr StGet
        ldy #END_DESTROYED
        cmp #0
        beq .put
        ldy #EXT_SCENE_ID
        lda #BANK_EXT
        jsr BankRd
        ldy #END_STRANDED
        cmp #SC_STRANDED
        beq .put
        ldy #END_SEAL
        cmp #SC_END_OPEN
        bne .put
        ldy #END_OPEN
.put    tya
        ldy #LH_END
        jsr LhWr
.go     jsr LgTidy
        lda seed
        ldy #LH_SEED
        jsr LhWr
        iny
        lda seed+1
        jsr LhWr
        ldx day
        ldy day+1               ; 2047 at most
        cpy #8
        bcc .d
        ldx #$FF
        ldy #7
.d      sty t0
        ldy #LH_DAY
        txa
        jsr LhWr
        iny
        lda t0
        jsr LhWr
        ldy #LH_OK
        lda #$A5
        jmp LhWr
