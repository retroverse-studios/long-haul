; ------------------------------------------------------------------ the jobs board
; Slice SL_JOBS: the port's jobs, as model/market.py's board and game.Game's
; jobs. Each world with a market has a job on its board three days in four,
; a new one every JOB_DAYS days: units to carry, or a passenger, to a world
; within JOB_REACH quadrants, for pay, by a day. The ship holds MAX_JOBS at
; most; a job's units take room in the hold. Docking at its world by its day
; pays, and adds experience (3, or 5 for a passenger); after its day it is
; lost, wherever the ship is. One job a board, until the board turns over.
;
; In RAM bank 3: the jobs held (JOBS), the board here (BOARD) and the boards
; taken from this period (TAKEN_P, TAKEN). A job: flags (bit 7 held, or on
; the board; bit 6 the board worked out; bit 0 a passenger), units, pay (2),
; the day it is due (2), its world's place in the list (2), its wid (2). A
; held job whose day has passed counts as gone: nothing removes it.
;
; Its working variables lie over the market's, which are done with by then
; (the port works out its prices first).

jb_x    = shipx                 ; the quadrant docked in
jb_y    = shipy
jb_wl   = jb_n                  ; the found world's wid
jb_hi   = jb_n+1
jb_col  = jb_h                  ; the text's column, across a FarCall
jb_sx   = jb_h+1                ; JbStr's X
jb_k    = jb_n                  ; the line being made

JB_HELD  = $80                  ; the flags
JB_DONE  = $40
JB_PASS  = $01
JB_SIZE  = 10
JO_JOBS  = JOBS - SHIP          ; offsets for StGet and StPut
JO_BOARD = BOARD - SHIP
JO_TP    = TAKEN_P - SHIP
JO_TAKEN = TAKEN - SHIP
JO_UNITS = JB_UNITS - SHIP
JO_AVAIL = JB_AVAIL - SHIP
N_TAKEN  = 8

; The job lines, made while docking, 24 letters each in RAM bank 3 at
; JB_LINES: the port shows them as they are (PoJob).
L_BHELD  = 0                    ; the board's job as it will show held
L_FULL1  = 1                    ; the board's job in full: where
L_FULL2  = 2                    ;   what, pay, by when
L_NOROOM = 3                    ;   the same, with NO ROOM for the day
L_BOARD  = 4                    ; the board's job, the item's line
L_HELD   = 5                    ; the held jobs' lines, three: item PI_HELD + k is line 5 + k

; JbWid: the wid of the world chosen (qsel) into mw. Uses A, X.
        SUBROUTINE
JbWid   lda shipy               ; the quadrant * 4 + its index (3: a written world)
        asl
        asl
        asl
        asl
        ora shipx
        sta mw
        lda #0
        sta mw+1
        asl mw
        rol mw+1
        asl mw
        rol mw+1
        ldx qsel
        lda qr_flags
        and #8
        beq .g
        dex
        bpl .g
        ldx #3
.g      txa
        ora mw
        sta mw
        rts

; JbWork: a unit of the board's working out, from the step jb_st (0 to
; start). Carry set when it is done: BOARD holds the job, or none.
        SUBROUTINE
JbWork  lda jb_st
        beq .start
        cmp #1
        beq .count
        cmp #3
        bne .which
        jmp .found
.which  ldx #1                  ; 2: the world it goes to
        FAR JwScan, SL_JOBW
        bcc .x
        lda #3                  ; found: the rest next unit
        sta jb_st
        clc
        rts
.count  ldx #0                  ; 1: how many in reach
        FAR JwScan, SL_JOBW
        bcc .x
        lda jb_n
        ora jb_n+1
        bne .mod
        jmp .none
.mod    jsr JbWhich
        lda #0
        sta jb_i
        sta jb_i+1
        lda #2
        sta jb_st
        clc
.x      rts

.start  jsr JbWid
        lda mw
        sta jb_wid
        lda mw+1
        sta jb_wid+1
        jsr JbPeriod
        jsr JbHash
        lda jb_h
        and #3
        bne .some
        jmp .none               ; nothing on the board today
.some   lda #0
        sta jb_i
        sta jb_i+1
        sta jb_n
        sta jb_n+1
        lda #1
        sta jb_st
        clc
        rts

.found  ldy #JO_BOARD+6         ; its place and its wid
        lda jb_pk
        jsr StPut
        iny
        lda jb_pk+1
        jsr StPut
        iny
        lda jb_wl
        jsr StPut
        iny
        lda jb_hi
        jsr StPut
        lda jb_h+1              ; a passenger: bit 14
        and #$40
        beq .cargo
        lda #0
        ldx #JB_HELD|JB_DONE|JB_PASS
        bne .units
.cargo  lda jb_h+1              ; 2 + bits 8-10 units
        and #7
        clc
        adc #2
        ldx #JB_HELD|JB_DONE
.units  ldy #JO_BOARD+1
        jsr StPut
        pha
        txa
        ldy #JO_BOARD
        jsr StPut
        pla                     ; the pay: 12 * d * (units + 4), halved for a passenger
        clc
        adc #4
        sta t0
        lda #0
        ldx jb_d                ; d * (units + 4): 78 at most
.p      clc
        adc t0
        dex
        bne .p
        sta mw                  ; * 4, kept; * 8; the two added
        lda #0
        asl mw
        rol
        asl mw
        rol
        sta mw+1
        lda mw
        sta t0
        lda mw+1
        asl t0
        rol
        tax
        lda t0
        clc
        adc mw
        sta mw
        txa
        adc mw+1
        sta mw+1
        ldy #JO_BOARD
        jsr StGet
        lsr
        bcc .pay
        lsr mw+1
        ror mw
.pay    ldy #JO_BOARD+2
        lda mw
        jsr StPut
        iny
        lda mw+1
        jsr StPut
        lda jb_pd               ; the day it is due: period * 6 + 6 + 3d + 2
        sta mw
        lda jb_pd+1
        sta mw+1
        asl mw                  ; period * 2
        rol mw+1
        lda mw
        ldx mw+1
        asl mw                  ; * 4
        rol mw+1
        clc
        adc mw
        sta mw
        txa
        adc mw+1
        sta mw+1                ; * 6
        lda jb_d
        asl
        adc jb_d
        adc #JOB_DAYS+2
        clc
        adc mw
        sta mw
        bcc .due
        inc mw+1
.due    ldy #JO_BOARD+4
        lda mw
        jsr StPut
        iny
        lda mw+1
        jsr StPut
        jsr JbTaken             ; taken from already this period: not offered
        bcc .done
        ldy #JO_BOARD
        jsr StGet
        and #$FF-JB_HELD
        jsr StPut
.done   sec
        rts
.none   lda #JB_DONE
        ldy #JO_BOARD
        jsr StPut
        sec
        rts

; JbWhich: jb_n = ((jb_h >> 2) mod jb_n): which world in reach. jb_n is
; 1-255 (at most 197 are in reach).
        SUBROUTINE
JbWhich lda jb_h
        sta mw
        lda jb_h+1
        lsr
        ror mw
        lsr
        ror mw
        sta mw+1                ; h >> 2
        lda #0
        ldx #16
.l      asl mw
        rol mw+1
        rol
        bcs .sub
        cmp jb_n
        bcc .n
.sub    sbc jb_n
.n      dex
        bne .l
        sta jb_n
        lda #0
        sta jb_n+1
        rts

; JbPeriod: jb_pd = day / JOB_DAYS.
        SUBROUTINE
JbPeriod
        lda day
        sta jb_pd
        lda day+1
        sta jb_pd+1
        lda #0
        ldx #16
.l      asl jb_pd
        rol jb_pd+1
        rol
        cmp #JOB_DAYS
        bcc .n
        sbc #JOB_DAYS
        inc jb_pd
.n      dex
        bne .l
        rts

; JbHash: jb_h = mix(seed, the world, the period, $30) (market.board).
        SUBROUTINE
JbHash  lda #RNG_START_LO
        sta jb_h
        lda #RNG_START_HI
        sta jb_h+1
        lda seed
        jsr JbMix
        lda seed+1
        jsr JbMix
        lda jb_wid
        jsr JbMix
        lda jb_wid+1
        jsr JbMix
        lda jb_pd
        jsr JbMix
        lda jb_pd+1
        jsr JbMix
        lda #$30
        jsr JbMix
        lda #0
JbMix   eor jb_h                ; A exclusive-or'd in, and eight steps
        sta jb_h
        ldy #8
.s      lsr jb_h+1
        ror jb_h
        bcc .n
        lda jb_h+1
        eor #$B4
        sta jb_h+1
.n      dey
        bne .s
        lda jb_h
        ora jb_h+1
        bne .ok
        lda #RNG_START_LO
        sta jb_h
        lda #RNG_START_HI
        sta jb_h+1
.ok     rts

; JbTaken: carry set if this world's board (jb_wid) has been taken from in
; this period (jb_pd). Uses X, Y.
        SUBROUTINE
JbTaken ldy #JO_TP
        jsr StGet
        cmp jb_pd
        bne .no
        iny
        jsr StGet
        cmp jb_pd+1
        bne .no
        ldy #JO_TAKEN
.l      jsr StGet
        cmp jb_wid
        bne .n
        iny
        jsr StGet
        dey
        cmp jb_wid+1
        beq .yes
.n      iny
        iny
        cpy #JO_TAKEN+2*N_TAKEN
        bne .l
.no     clc
        rts
.yes    sec
        rts

; JbHeld: X = the place of a job just taken (JbTake): its line, the
; board's as held, both pages.
        SUBROUTINE
JbHeld
        lda tptr                ; its line: the board's, as held
        pha
        lda tptr+1
        pha
        lda #<[JB_LINES+$F000+L_BHELD*48]
        sta mw
        lda #>[JB_LINES+$F000+L_BHELD*48]
        sta mw+1
        lda JbHeldLo,x
        sta tptr
        lda JbHeldHi,x
        sta tptr+1
        ldy #47
        jsr StCopy
        pla
        sta tptr+1
        pla
        sta tptr
        rts

; JbValid: Y = a held job's offset: carry set if it is held and not past its
; day. Keeps Y. Uses t0.
        SUBROUTINE
JbValid jsr StGet
        bpl .no
        iny
        iny
        iny
        iny                     ; its day
        lda day
        sta t0
        jsr StGet
        cmp t0                  ; due lo - day lo, for the borrow
        iny
        jsr StGet
        sbc day+1               ; carry set if due >= day
        dey
        dey
        dey
        dey
        dey
        rts
.no     clc
        rts

; JbSum: the jobs held still to do: their units (JB_UNITS) and a bit each
; (JB_AVAIL). Uses X, Y, ga, t0.
        SUBROUTINE
JbSum   lda #0
        sta jb_k
        ldx #0
        ldy #JO_JOBS
.l      jsr JbValid
        bcc .n
        lda JbBit,x
        ora jb_k
        sta jb_k
        iny
        jsr StGet
        dey
        clc
        adc ga
        sta ga
.n      tya
        clc
        adc #JB_SIZE
        tay
        inx
        cpx #MAX_JOBS
        bne .l
        rts
JbBit   .byte 1, 2, 4
JbHeldLo .byte <[JB_LINES+$F400+L_HELD*48], <[JB_LINES+$F400+L_HELD*48+48], <[JB_LINES+$F400+L_HELD*48+96]
JbHeldHi .byte >[JB_LINES+$F400+L_HELD*48], >[JB_LINES+$F400+L_HELD*48+48], >[JB_LINES+$F400+L_HELD*48+96]
JbOff   .byte JO_JOBS, JO_JOBS+JB_SIZE, JO_JOBS+2*JB_SIZE

; JbDock: a unit of docking's work, for the orbit: the board (JbWork), then
; the job lines, each in two halves (jb_i the step), then the sums. Carry
; set when it is all done.
        SUBROUTINE
JbDock  ldy #JO_BOARD
        jsr StGet
        and #JB_DONE
        bne .lines
        jsr JbWork
        bcc .x
        lda #0                  ; done: the lines next
        sta jb_i
.x      clc
        rts
.lines  lda jb_i
        cmp #32
        bcs .sum
        inc jb_i
        jmp JbLine
.sum    lda #0
        sta ga
        jsr JbSum
        lda ga
        ldy #JO_UNITS
        jsr StPut
        lda jb_k
        ldy #JO_AVAIL
        jsr StPut
        sec
        rts

; JbLine: A = the step: half (bit 0) of line k (the rest) made in qbuf and
; put in RAM bank 3; nothing for a line with no job. Carry clear.
        SUBROUTINE
JbLine  pha                     ; a quarter: its first column, 12 * (step & 3)
        and #3
        sta t0
        asl
        adc t0
        asl
        asl
        sta lfrom
        adc #12                 ; (the carry is clear)
        sta lend
        pla
        lsr
        lsr
        sta jb_k
        tax
        beq .board
        cpx #L_HELD
        bcs .held
.board  ldy #JO_BOARD               ; the board's lines: if it has a job to take
        jsr StGet
        bpl .x
        bmi .make
.held   lda JbOff-L_HELD,x
        tay
        jsr JbValid
        bcc .x
.make   lda #<qbuf
        sec
        sbc lfrom
        sta tptr
        lda #>qbuf
        sta tptr+1
        lda #0
        sta jb_col
        lda jb_k
        jsr JbBuild
        lda jb_k                ; tptr: its place in RAM bank 3, to write
        asl
        asl
        asl
        asl
        sta t0
        asl
        adc t0                  ; 48k
        php
        clc
        adc lfrom
        sta tptr
        lda #>[JB_LINES+$F400]
        adc #0
        plp
        adc #0
        sta tptr+1
        lda #<qbuf              ; from qbuf
        sta mw
        lda #>qbuf
        sta mw+1
        ldy #11
        jsr StCopy
.x      clc
        rts

; JbTake: the board's job into the first free place, and the board marked
; taken from (game.Game._port "take"). The board's job must be takeable.
        SUBROUTINE
JbTake  ldy #JO_JOBS
        ldx #0
.l      jsr JbValid
        bcc .free
        tya
        clc
        adc #JB_SIZE
        tay
        inx
        bne .l                  ; one is free: the port said so
.free   sty ga
        stx gx
        txa                     ; its line is copied in the next frame (JbHeld),
        clc                     ; for time
        adc #3
        sta pmode
        ldy #JO_AVAIL           ; held, and its units in the hold
        jsr StGet
        ora JbBit,x
        jsr StPut
        ldy #JO_BOARD+1
        jsr StGet
        ldy #JO_UNITS
        sta t0
        jsr StGet
        clc
        adc t0
        jsr StPut
        ldx #0
.c      txa                     ; copy the ten bytes
        clc
        adc #JO_BOARD
        tay
        jsr StGet
        pha
        txa
        clc
        adc ga
        tay
        pla
        jsr StPut
        inx
        cpx #JB_SIZE
        bne .c
        ldy #JO_BOARD           ; the board: taken
        jsr StGet
        and #$FF-JB_HELD
        jsr StPut
        jsr JbWid               ; and remembered, for this period
        jsr JbPeriod
        ldy #JO_TP
        jsr StGet
        cmp jb_pd
        bne .new
        iny
        jsr StGet
        cmp jb_pd+1
        beq .add
.new    ldy #JO_TP              ; a new period: the list starts again
        lda jb_pd
        jsr StPut
        iny
        lda jb_pd+1
        jsr StPut
        lda #$FF
.z      iny
        jsr StPut
        cpy #JO_TAKEN+2*N_TAKEN-1
        bne .z
.add    ldy #JO_TAKEN           ; the first place free (a high byte of $FF), or the last
.f      iny
        jsr StGet
        dey
        cmp #$FF
        beq .put
        iny
        iny
        cpy #JO_TAKEN+2*N_TAKEN-2
        bne .f
.put    lda mw
        jsr StPut
        iny
        lda mw+1
        jmp StPut

; JbDeliver: docked, a day on: the jobs for this world paid, by their day
; (game.Game._dock). For the orbit, so it keeps to mw, ga, gx, t0.
        SUBROUTINE
JbDeliver
        jsr JbWid
        ldy #JO_JOBS
.l      jsr JbValid
        bcc .n
        tya
        clc
        adc #8
        tay
        jsr StGet
        cmp mw
        bne .back
        iny
        jsr StGet
        dey
        cmp mw+1
        bne .back
        tya                     ; this world's: paid
        sec
        sbc #8
        tay
        sty gx
        jsr StGet
        and #JB_PASS
        tax                     ; 1 for a passenger
        lda #0
        jsr StPut               ; done
        lda JbXp,x
        ldy #SH_XP
        jsr JbAdd8
        ldy gx
        iny
        iny
        jsr StGet
        sta ga
        iny
        jsr StGet
        tax                     ; the pay: ga, X
        jsr JbPay
        ldy gx
        jmp .n
.back   tya
        sec
        sbc #8
        tay
.n      tya
        clc
        adc #JB_SIZE
        tay
        cpy #JO_JOBS+MAX_JOBS*JB_SIZE
        bne .l
        rts
JbXp    .byte 3, 5

; JbAdd8: A added to the two bytes at offset Y. Uses t0.
        SUBROUTINE
JbAdd8  sta t0
        jsr StGet
        clc
        adc t0
        jsr StPut
        iny
        jsr StGet
        adc #0
        jmp StPut

; JbPay: ga (low), X (high) added to the credits, at most CREDIT_MAX.
        SUBROUTINE
JbPay   ldy #SH_CREDIT
        jsr StGet
        clc
        adc ga
        sta ga
        iny
        jsr StGet
        stx t0
        adc t0
        tax
        bcs .max
        cpx #>CREDIT_MAX
        bcc .ok
        bne .max
        lda ga
        cmp #<[CREDIT_MAX+1]
        bcc .ok
.max    lda #<CREDIT_MAX
        sta ga
        ldx #>CREDIT_MAX
.ok     txa
        jsr StPut
        dey
        lda ga
        jmp StPut

; ------------------------------------------------------------------ the jobs' text
; JbBuild: A = a line (L_BHELD and so on): it at (tptr),y from column 0,
; padded to 24. Each half has one long number at most, so a half is quick
; to make; the name goes last, where a long one may be cut short.
;   L_BOARD  > JOB TO F-6 CR 144     L_BHELD, L_HELD  > TO F-6 BY 23 NAME
;   L_FULL1  TO F-6 BY 23 KESTREL STATION
;   L_FULL2  6 UNITS CR 144          L_NOROOM  PASSENGER CR 72 NO ROOM
        SUBROUTINE
JbBuild ldy #0
        tax
        beq .held
        cpx #L_HELD
        bcs .held
        cpx #L_BOARD
        beq .board
        cpx #L_FULL1
        beq .one
        ldx #JO_BOARD           ; L_FULL2, L_NOROOM: 6 UNITS CR 144 ...
        jsr JbGet
        lsr
        bcc .cargo
        lda #J_PASS
        jsr JbStr
        jmp .pay
.cargo  inx
        jsr JbGet
        jsr TxtU8
        lda #J_UNITS
        jsr JbStr
.pay    ldx #JO_BOARD+2
        jsr JbCr
        lda jb_k
        cmp #L_NOROOM
        bne .pad
        lda #J_NOROOM
        jsr JbStr
        jmp .pad
.board  jsr .arrow              ; > JOB TO F-6 CR 144
        lda #J_JOB
        jsr JbStr
        ldx #JO_BOARD
        jsr JbCode
        ldx #JO_BOARD+2
        jsr JbCr
        jmp .pad
.held   lda #JO_BOARD           ; > TO F-6 BY 23 NAME
        cpx #L_HELD
        bcc .h
        lda JbOff-L_HELD,x
.h      tax
        jsr .arrow
        bne .where              ; (A is a space)
.one    ldx #JO_BOARD           ; TO F-6 BY 23 NAME
.where  lda #J_TO
        jsr JbStr
        jsr JbCodeOnly
        txa
        pha
        clc
        adc #4
        tax
        jsr JbBy
        sty tcol                ; the name, whole on one page, worked out once:
        pla
        tax
        lda lfrom
        cmp #24
        bcc .p1
        ldy #24                 ; page two's window: written at 24, its start if it
        jsr JbName              ; crosses; if not, page one's end, and so
        tya                     ; page two is blank
        sec
        sbc #24                 ; its length
        adc tcol                ; and the space: where it ends on page one
        cmp #25
        bcs .pad
        tay
        bcc .pad
.p1     lda #' 
        jsr TxtPut
        jsr JbName              ; page one's window: if it crossed, spaces from
        cpy #25                 ; the space to 24 (the name is on page two)
        bcc .pad
        ldy tcol
        iny
        lda #24
        jsr TxtPad
        jmp .pad
.arrow  lda #'>
        jsr TxtPut
        lda #' 
        jmp TxtPut
.pad    cpy lend                ; spaces to the quarter's end, if it is not full
        bcs .x
        lda lend
        jmp TxtPad
.x      rts
JbBy    lda #J_BY               ; " BY " and the day at offset X
        jsr JbStr
        jmp JbU16
JbCr    lda #J_CR               ; " CR " and the pay at offset X
        jsr JbStr
        jmp JbU16

; JbGet: X = an offset in the ship's block: A = that byte. Keeps X and Y.
        SUBROUTINE
JbGet   sty t0
        txa
        tay
        jsr StGet
        ldy t0
        rts

; JbU16: the two bytes at offset X, in decimal. A half is made at a time,
; so a number past its end is not worked out, and one wholly before its
; start only moves Y on by its length.
        SUBROUTINE
JbU16   cpy lend                ; nothing past the quarter's end
        bcs .x
        jsr JbGet
        sta mw
        inx
        jsr JbGet
        sta mw+1
        cpy lfrom
        bcs .put
        sty t0                  ; before the half: its length, 1-5
        ldx #3
.l      lda mw+1
        cmp JbTenHi,x
        bcc .n
        bne .ge
        lda mw
        cmp JbTenLo,x
        bcc .n
.ge     inc t0
.n      dex
        bpl .l
        ldx t0                  ; Y + the length: past the half's start?
        inx
        cpx lfrom
        bcc .skip
        beq .skip
.put    jmp TxtU16
.skip   txa
        tay
.x      rts
JbTenLo .byte <10, <100, <1000, <10000
JbTenHi .byte >10, >100, >1000, >10000

; JbCode: " TO " and the quadrant code of the job at X; JbCodeOnly: the code.
        SUBROUTINE
JbCode  lda #J_TOS
        jsr JbStr
JbCodeOnly
        stx gx
        txa
        clc
        adc #8
        tax
        jsr JbGet               ; its wid: x in bits 2-5, y in 6-7 and the high byte
        sta ga
        lsr
        lsr
        and #15
        clc
        adc #'A
        jsr TxtPut
        lda #'-
        jsr TxtPut
        inx
        jsr JbGet
        asl
        asl
        sta mw
        lda ga
        rol
        rol
        rol
        and #3
        ora mw
        clc
        adc #1
        jsr TxtU8
        ldx gx
        rts

; JbName: the name of the job at X's world.
        SUBROUTINE
JbName  cpy lend                 ; nothing past the quarter's end
        bcc .go
        rts
.go     txa
        clc
        adc #6
        tax
        jsr JbGet
        sta mw
        inx
        jsr JbGet
        sta mw+1
        sty jb_col
        FAR JwName, SL_JOBW
        rts

; JbStr: A = one of the words below, at column Y.
        SUBROUTINE
JbStr   stx jb_sx               ; keeps X
        tax
        lda JStrOff,x
        tax
        lda JStrTab,x
        sta t0
.l      inx
        lda JStrTab,x
        jsr TxtPut
        dec t0
        bne .l
        ldx jb_sx
        rts

J_JOB    = 0
J_TOS    = 1
J_CR     = 2
J_TO     = 3
J_BY     = 4
J_PASS   = 5
J_UNITS  = 6
J_NOROOM = 7
JStrTab
JS0     .byte 3,"JOB"
JS1     .byte 4," TO "
JS2     .byte 4," CR "
JS3     .byte 3,"TO "
JS4     .byte 4," BY "
JS5     .byte 9,"PASSENGER"
JS6     .byte 6," UNITS"
JS7     .byte 8," NO ROOM"
JStrOff .byte JS0-JStrTab, JS1-JStrTab, JS2-JStrTab, JS3-JStrTab
        .byte JS4-JStrTab, JS5-JStrTab, JS6-JStrTab, JS7-JStrTab

; The port's picture (port.inc's, here for room): PoPic copies column ppic
; in, PoLight blinks the beacon.
; PoPic: column ppic of the picture into the picture's RAM.
        SUBROUTINE
PoPic   ldx ppic
        lda PoColLo,x
        sta wp
        lda PoColHi,x
        sta wp+1
        lda PoSrcLo,x
        sta tptr
        lda PoSrcHi,x
        sta tptr+1
        ldx #SL_ORBIT
        jsr PicCol
        inc ppic
        rts

; PoLight: the beacon, lit or out by the frame.
        SUBROUTINE
PoLight lda #<(COL0+WOFF+LIGHT_COL/3*$100+LIGHT_COL%3*81)
        sta wp
        lda #>(COL0+WOFF+LIGHT_COL/3*$100+LIGHT_COL%3*81)
        sta wp+1
        lda frame
        and #BLINK
        beq .out
        lda #LIGHT_BITS
.out    ldy #79-LIGHT_TOP
.l      jsr PicPut
        dey
        cpy #79-LIGHT_TOP-LIGHT_ROWS
        bne .l
        rts

; The picture's columns: where each goes (rows 0-63 are indices 16-79) and
; where it comes from.
PoColLo .byte <(COL0+WOFF+16), <(COL1+WOFF+16), <(COL2+WOFF+16), <(COL3+WOFF+16)
        .byte <(COL4+WOFF+16), <(COL5+WOFF+16), <(COL6+WOFF+16), <(COL7+WOFF+16)
        .byte <(COL8+WOFF+16), <(COL9+WOFF+16), <(COL10+WOFF+16), <(COL11+WOFF+16)
PoColHi .byte >(COL0+WOFF+16), >(COL1+WOFF+16), >(COL2+WOFF+16), >(COL3+WOFF+16)
        .byte >(COL4+WOFF+16), >(COL5+WOFF+16), >(COL6+WOFF+16), >(COL7+WOFF+16)
        .byte >(COL8+WOFF+16), >(COL9+WOFF+16), >(COL10+WOFF+16), >(COL11+WOFF+16)
PoSrcLo .byte <(PortPic), <(PortPic+64), <(PortPic+128), <(PortPic+192), <(PortPic+256), <(PortPic+320)
        .byte <(PortPic+384), <(PortPic+448), <(PortPic+512), <(PortPic+576), <(PortPic+640), <(PortPic+704)
PoSrcHi .byte >(PortPic), >(PortPic+64), >(PortPic+128), >(PortPic+192), >(PortPic+256), >(PortPic+320)
        .byte >(PortPic+384), >(PortPic+448), >(PortPic+512), >(PortPic+576), >(PortPic+640), >(PortPic+704)


; The port's world and its trades (port.inc's, here for room).
; PoWorld: the market's inputs for the world docked at: mk_wid, mk_kind,
; mk_tech and mk_day (today). Uses A, X and pt.
        SUBROUTINE
PoWorld lda shipy               ; the world: the quadrant * 4 + its index
        asl
        asl
        asl
        asl
        ora shipx
        sta pt
        lda #0
        sta mk_wid+1
        lda pt
        asl
        rol mk_wid+1
        asl
        rol mk_wid+1
        sta mk_wid
        ldx qsel
        lda qr_flags
        and #8
        beq .g
        dex                     ; a written world is first, and its index 3
        bpl .g
        ldx #3
.g      txa
        ora mk_wid
        sta mk_wid
        ldx qsel
        lda qr_kt,x
        and #7
        sec
        sbc #1
        sta mk_kind
        lda qr_kt,x
        lsr
        lsr
        lsr
        and #7
        clc
        adc #1
        sta mk_tech
        lda day
        sta mk_day
        lda day+1
        sta mk_day+1
        rts

; PoImpact: A = the units (+ sold, - bought) of good pitem, today, here: into
; the next of the 8 entries (game.Game._impact).
        SUBROUTINE
PoImpact
        sta mk_x
        jsr PoWorld
        ldy #PO_NEXT
        jsr StGet
        sta mk_t
        asl
        adc mk_t
        asl                     ; * 6
        adc #PO_IMP
        tay
        lda mk_wid
        jsr StPut
        iny
        lda mk_wid+1
        jsr StPut
        iny
        lda pitem
        jsr StPut
        iny
        lda mk_x
        jsr StPut
        iny
        lda mk_day
        jsr StPut
        iny
        lda mk_day+1
        jsr StPut
        lda mk_t
        clc
        adc #1
        and #7
        ldy #PO_NEXT
        jmp StPut


; PoStart: the port's start (PortInit's, here for room): the world's record,
; the port's variables, and whether it is a yard, or Halcyon Yard.
        SUBROUTINE
PoStart
        lda #<(WREC+$F000)
        sta mw
        lda #>(WREC+$F000)
        sta mw+1
        lda #<qr_star
        sta tptr
        lda #0
        sta tptr+1
        ldy #QREC_N-1
        jsr StCopy
        lda #0
        sta ppic                ; the picture first, then the prices, a unit each
        sta pstep
        sta pitem
        sta pmode
        sta qlstate
        sta qldirty
        sta pyard
        ldx qsel
        lda qr_kt,x
        and #7
        cmp #YARD_KT
        bne .x
        lda qr_kt,x
        and #$38
        cmp #4 << 3             ; tech - 1 at least 4
        bcc .x
        inc pyard
.x      lda qr_flags            ; Halcyon Yard: the written world, chosen
        and #8
        beq .h
        lda qsel
        bne .h
        lda qr_wi
        cmp #WRITTEN_HALCYON
        beq .drv
        cmp #WRITTEN_LOWHARB
        bne .h
.drv    lda pyard
        ora #2
        sta pyard
.h      rts
