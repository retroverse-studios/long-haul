; ------------------------------------------------------------------ the text
; The words: every string the screens write, and the routines that write
; them. Its own slice, SL_TEXT: the rooms reach it by FarCall, and the
; quadrant's two lines, built here, call it straight.
;
; A room's line is built at (tptr),y: tptr the buffer, y the column, lfrom
; the first column the buffer holds (0, or 12 for a right half). Every
; character goes through TxtPut, so one builder serves both halves.
; SYLPUT: A = a syllable, 0-31: its two or three letters. Changes X and t0.
; A macro, not a routine: the text is deep in the stack already.
        MAC SYLPUT
        sta t0
        asl
        adc t0                  ; times three: the carry is clear after the asl
        tax
        lda Syl,x
        jsr TxtPut
        lda Syl+1,x
        jsr TxtPut
        lda Syl+2,x
        beq .sy
        jsr TxtPut
.sy
        ENDM

        SUBROUTINE
TxtPut  cpy lfrom
        bcc .s
        pha                     ; only the twelve columns the buffer holds
        tya
        sec
        sbc lfrom
        cmp #12
        pla
        bcs .s
        sta (tptr),y
.s      iny
        rts

; TxtStr: A = a string's number (text_const.inc).
        SUBROUTINE
TxtStr  tax
        lda StrOff,x
        tax
        lda StrTab,x            ; its length
        sta t0
.l      inx
        lda StrTab,x
        jsr TxtPut
        dec t0
        bne .l
        rts

; TxtU8: A = 0-255 in decimal, no leading zeros.
        SUBROUTINE
TxtU8   ldx #0
        stx t0                  ; the hundreds, and so whether a digit is down already
.h      cmp #100
        bcc .hd
        sec
        sbc #100
        inx
        bne .h
.hd     cpx #0
        beq .t
        stx t0
        txa
        clc
        adc #'0
        jsr TxtPut
.t      ldx #0
.t0     cmp #10
        bcc .td
        sec
        sbc #10
        inx
        bne .t0
.td     cpx #0
        bne .tn
        bit t0
        beq .o                  ; less than ten, and nothing before it: the digit alone
.tn     sta mb                  ; the ones digit, over the tens (not on the stack:
        txa                     ; the text is deep in it already)
        clc
        adc #'0
        jsr TxtPut
        lda mb
.o      clc
        adc #'0
        jmp TxtPut

; TxtU2: A = 0-99 as two digits.
        SUBROUTINE
TxtU2   ldx #0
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

; TxtDay: the day, in decimal, 9,999 at the most.
        SUBROUTINE
TxtDay  lda day
        sta mw
        lda day+1
        sta mw+1
        ldx #0                  ; the thousands
.k      lda mw+1
        cmp #>1000
        bcc .kd
        bne .ks
        lda mw
        cmp #<1000
        bcc .kd
.ks     cpx #9
        beq .kd
        lda mw
        sec
        sbc #<1000
        sta mw
        lda mw+1
        sbc #>1000
        sta mw+1
        inx
        bne .k
.kd     txa
        beq .h
        clc
        adc #'0
        jsr TxtPut
        jsr .hund
        jmp .pd                 ; after a thousand, the hundreds even when 0
.h      jsr .hund
        cpx #0
        beq .t
.pd     txa
        clc
        adc #'0
        jsr TxtPut
        lda mw
        jmp TxtU2
.t      lda mw
        jmp TxtU8

.hund   ldx #0                  ; X = the hundreds, mw the rest
.hl     cpx #9
        beq .hx
        lda mw+1
        bne .sub
        lda mw
        cmp #100
        bcc .hx
.sub    lda mw
        sec
        sbc #100
        sta mw
        lda mw+1
        sbc #0
        sta mw+1
        inx
        bne .hl
.hx     rts

; TxtCode: A = a quadrant, as its code: A-1 to P-16: the letter is its
; column (galaxy.code) and the number its row, from one.
        SUBROUTINE
TxtCode sta t0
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

; TxtKind: A = a kind + 1, 7 a wild world, 8 an edge world: its three letters.
        SUBROUTINE
TxtKind sta t0
        asl
        adc t0                  ; times three
        tax
        lda KindTab-3,x
        jsr TxtPut
        lda KindTab-2,x
        jsr TxtPut
        lda KindTab-1,x
        jmp TxtPut

; TxtName: A = a world's number: its name, as galaxy.name_from has it. A
; written world's from the table; a generated one's from its syllables
; (each two or three letters: Syl, three bytes a syllable). Y is the column,
; so the tables are read through X; gx keeps the world's syllable bytes.
        SUBROUTINE
TxtName tax
        lda qr_flags
        and #8
        beq .g
        cpx #0
        bne .g
        ldx qr_wi               ; the written world: its name from the table
        lda WnOff,x
        tax
        lda Names,x             ; its length
        sta t0
.w      inx
        lda Names,x
        jsr TxtPut
        dec t0
        bne .w
        rts
.g      txa
        asl
        sta gx                  ; its two bytes, qr_syl+2j
        tax
        lda qr_syl,x
        and #31                 ; s0
        SYLPUT
        ldx gx
        lda qr_syl+1,x
        and #31                 ; s1
        SYLPUT
        ldx gx
        lda qr_syl,x
        and #$20                ; the third, if it fits (the decode says)
        beq .d
        lda qr_syl+1,x
        lsr
        lsr
        lsr
        lsr
        lsr                     ; s2
        SYLPUT
.d      rts

; TxtPad: A = the line's length. Spaces from y up to it.
        SUBROUTINE
TxtPad  sta t0
        lda #' 
.l      cpy t0
        bcs .d
        jsr TxtPut
        jmp .l
.d      rts

; ------------------------------------------------------------------ the words
StrTab
Str0    .byte 5
        .byte "CHART"
Str1    .byte 6
        .byte "DANGER"
Str2    .byte 7
        .byte "CHARTED"
Str3    .byte 8
        .byte "IN RANGE"
Str4    .byte 9
        .byte "UNCHARTED"
Str5    .byte 4
        .byte "CALM"
Str6    .byte 4
        .byte "WILD"
Str7    .byte 6
        .byte "SEALED"
Str8    .byte 12
        .byte "OUT OF RANGE"
Str9    .byte 15
        .byte "NOT ENOUGH FUEL"
Str10    .byte 21
        .byte "SEALED BY THE CONCORD"
Str11    .byte 4
        .byte "FUEL"
Str12    .byte 1
        .byte "/"
Str13    .byte 3
        .byte "DAY"
Str14    .byte 1
        .byte "J"
Str15    .byte 1
        .byte "X"
Str16    .byte 4
        .byte "HERE"
Str17    .byte 6
        .byte "STATIC"
Str18    .byte 5
        .byte "EMPTY"
Str19    .byte 1
        .byte "D"
Str20    .byte 4
        .byte "ROCK"
Str21    .byte 4
        .byte "DOCK"
Str22    .byte 5
        .byte "LEAVE"
Str23    .byte 5
        .byte "ORBIT"
Str24    .byte 6
        .byte "DOCKED"
Str25    .byte 7
        .byte "NO PORT"
StrOff  .byte Str0-StrTab,Str1-StrTab,Str2-StrTab,Str3-StrTab,Str4-StrTab
        .byte Str5-StrTab,Str6-StrTab,Str7-StrTab,Str8-StrTab,Str9-StrTab
        .byte Str10-StrTab,Str11-StrTab,Str12-StrTab,Str13-StrTab,Str14-StrTab
        .byte Str15-StrTab,Str16-StrTab,Str17-StrTab,Str18-StrTab,Str19-StrTab
        .byte Str20-StrTab,Str21-StrTab,Str22-StrTab,Str23-StrTab,Str24-StrTab
        .byte Str25-StrTab

; ------------------------------------------------------------------ the quadrant's text
; QuadText: a unit. Half a line of the quadrant's text, the one qldirty's
; lowest set bit asks for and the half qlstate names: built into qbuf when
; qlstate says so, else drawn from it. The quadrant's room calls it by FarCall.
        SUBROUTINE
QuadText
        lda qlstate
        and #1
        beq .build
        jmp QuLine
.build  jmp QuBuild

; QuBuild: half a line into qbuf, 12 characters: the line ldirty's lowest set
; bit asks for and the half qlstate's bit 1 names.
        SUBROUTINE
QuBuild lda #<qbuf
        sta tptr
        lda #>qbuf
        sta tptr+1
        lda #0
        sta lfrom
        lda qlstate
        and #2
        beq .l                 ; the right half: only its columns land in qbuf
        lda #12
        sta lfrom
        lda tptr
        sec
        sbc #12
        sta tptr
.l      ldy #0
        lda room
        cmp #ROOM_QUAD
        beq .q
        jmp OrBuild             ; the orbit's and the port's lines
.q      lda qldirty
        lsr
        bcc .n1
        jmp .l1
.n1     lsr
        bcc .x
        jmp .l2
.x      rts

.l1     lda qr_flags
        and #4
        beq .n
        jmp .static
.n      lda shipy               ; the code
        asl
        asl
        asl
        asl
        ora shipx
        jsr TxtCode
        lda #' 
        jsr TxtPut
        lda qr_n
        beq .empty
        lda #0
        sta qj
.names  lda qj                  ; the worlds' names
        jsr TxtName
        lda #' 
        jsr TxtPut
        inc qj
        lda qj
        cmp qr_n
        bne .names
        jmp .pad
.static
        lda #S_STATIC
        jsr TxtStr
        jmp .pad
.empty  lda #S_EMPTY
        jsr TxtStr
        jmp .pad

.l2     lda qr_flags        ; the world chosen, or the chart; then the danger
        and #4
        beq .m
        jmp .pad                ; static: nothing to say of it, a blank line
.m      lda #'>
        jsr TxtPut
        lda #' 
        jsr TxtPut
        lda qsel
        cmp qr_n
        bcc .wld
        lda #S_CHART
        jsr TxtStr
        jmp .sp
.wld    sta qj
        jsr TxtName
        lda #' 
        jsr TxtPut
        jsr QuKindText          ; its kind and tech, or a rock
.sp     lda #' 
        jsr TxtPut
.dng    lda #S_D               ; the danger, a station, a nebula
        jsr TxtStr
        lda qr_danger
        jsr TxtU8
        lda qr_flags
        lsr
        bcc .nb
        lda #'S
        jsr TxtPut
.nb     lda qr_flags
        and #2
        beq .pad
        lda #'N
        jsr TxtPut
.pad    lda #24
        jsr TxtPad
        lda qlstate
        ora #1                  ; built
        sta qlstate
        rts

; QuKindText: the world qj's kind and tech, or ROCK.
        SUBROUTINE
QuKindText
        jsr QuKind
        cmp #0
        bne .kd
        lda #S_ROCK
        jmp TxtStr
.kd     stx gx                  ; the tech: the text routines use t0
        sta t0                  ; the kind's three letters (TxtKind's, here
        asl                     ; so the stack goes no deeper)
        adc t0
        tax
        lda KindTab-3,x
        jsr TxtPut
        lda KindTab-2,x
        jsr TxtPut
        lda KindTab-1,x
        jsr TxtPut
        ldx gx
        cpx #$FF
        beq .x
        lda #' 
        jsr TxtPut
        ldx gx
        inx
        txa
        jmp TxtU8
.x      rts

; OrBuild: half a line of the orbit's or the port's text, as QuBuild's.
; Orbit: ORBIT, the world, its kind; then DOCK and LEAVE, the choice marked.
; Port: DOCKED, the world; then the credits and LEAVE.
        SUBROUTINE
OrBuild lda qldirty
        lsr
        bcc .l2
        lda #S_ORBIT
        ldx room
        cpx #ROOM_ORBIT
        beq .o
        lda #S_DOCKED
.o      jsr TxtStr
        lda #' 
        jsr TxtPut
        lda qsel
        sta qj
        jsr TxtName
        lda #' 
        jsr TxtPut
        jsr QuKindText
        jmp .pad
.l2     lda room
        cmp #ROOM_ORBIT
        bne .port
        lda ocan
        beq .noport
        ldx #'>                 ; DOCK, marked if chosen
        lda ochoice
        beq .d
        ldx #' 
.d      txa
        jsr TxtPut
        lda #S_DOCK
        jsr TxtStr
        lda #' 
        jsr TxtPut
        jsr TxtPut
        ldx #'>
        lda ochoice
        bne .lv
        ldx #' 
.lv     txa
        jsr TxtPut
        jmp .leave
.noport lda #S_NOPORT
        jsr TxtStr
        lda #' 
        jsr TxtPut
        jsr TxtPut
        lda #'>
        jsr TxtPut
.leave  lda #S_LEAVE
        jsr TxtStr
        jmp .pad
.port   lda #'>
        jsr TxtPut
        lda #S_LEAVE
        jsr TxtStr
.pad    lda #24
        jsr TxtPad
        lda qlstate
        ora #1
        sta qlstate
        rts

; QuKind: the world qj's code for TxtKind in A (0: a barren rock's), and its
; tech less one in X, or $FF if it has none. A written world is the first.
        SUBROUTINE
QuKind  ldx qj
        lda qr_flags
        and #8
        beq .gen
        cpx #0
        bne .gen
        lda qr_flags            ; a port by its kind; wild or edge by its tier
        lsr
        lsr
        lsr
        lsr
        and #3
        cmp #1
        bne .tier
        lda qr_kt
        and #7
        pha
        lda qr_kt
        lsr
        lsr
        lsr
        and #7
        tax
        pla
        rts
.tier   clc
        adc #5                  ; 2: wild, 3: edge
        pha
        ldx #$FF
        pla
        rts
.gen    lda qr_kt,x
        pha
        and #7
        sta t0
        pla
        lsr
        lsr
        lsr
        and #7
        tax
        lda t0
        rts
        SUBROUTINE
QuLine  lda qlstate
        and #2                  ; which half: column 0 or 12
        beq .l
        lda #12
.l      sta tcol
        lda #12                ; the half's twelve characters
        sta tlen
        lda #<qbuf
        sta tptr
        lda #>qbuf
        sta tptr+1
        lda qldirty             ; the line: the lowest bit still set
        lsr
        lda #KN_ROW
        bcc .r
        lda #ST_ROW
.r      sta trow
        jsr DrawStr
        lda qlstate
        and #2                  ; drawn: the next half, to build
        clc
        adc #2                  ; past the right half: the line is whole
        sta qlstate
        cmp #4
        bne .x
        lda #0
        sta qlstate
        lda qldirty
        ldx trow
        cpx #ST_ROW
        bne .b1
        and #$FE
        sta qldirty
        rts
.b1     and #$FD
        sta qldirty
.x      rts


; ------------------------------------------------------------------ the chart's text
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
ChBuild lda #<buf
        sta tptr
        lda #>buf
        sta tptr+1
        lda #0
        sta lfrom
        ldx lhalf
        beq .l
        lda #12
        sta lfrom              ; the right half: only its columns land in buf
        lda tptr
        sec
        sbc #12
        sta tptr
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
        jsr TxtStr
        jmp .pad
.info   lda ovl
        beq .c
        lda #S_DANGER
.c      jsr TxtStr
        lda #' 
        jsr TxtPut
        jsr ChQuad              ; the cursor's quadrant
        jsr TxtCode
        lda #' 
        jsr TxtPut
        jsr ChQuad
        sty gx                  ; the column: these use Y, and a FarCall hands Y on
        jsr StCharted
        beq .unch
        ldy gx
        jmp .charted
.unch   ldy gx
        lda #S_UNCHARTED
        jsr TxtStr
        jmp .pad
.charted
        jsr ChQuad
        jsr GalBlindQ           ; in the fixed slice: it keeps Y
        bcc .open
        lda #S_SEALED
        jsr TxtStr
        jmp .pad
.open   lda ovl
        bne .danger
        jsr ChDist
        beq .plain
        cmp crange1              ; the drive's range, + 1
        bcs .plain
        cmp fuel
        bcc .reach
        bne .plain
.reach  lda #S_INRANGE
        jsr TxtStr
        jmp .pad
.plain  lda #S_CHARTED
        jsr TxtStr
        jmp .pad
.danger jsr ChQuad
        sty gx                  ; the column: these use Y, and a FarCall hands Y on
        jsr StDangerGet
        ldy gx
        cmp #2
        bcc .calm
        lda #S_WILD
        jsr TxtStr
        jmp .pad
.calm   lda #S_CALM
        jsr TxtStr
        jmp .pad

.l2     lda #KN_ROW
        sta lline
        lda #S_FUEL
        jsr TxtStr
        lda #' 
        jsr TxtPut
        lda fuel
        jsr TxtU2
        lda #S_SLASH
        jsr TxtStr
        lda #FUEL_MAX
        jsr TxtU2
        lda #' 
        jsr TxtPut
        lda #S_DAY
        jsr TxtStr
        lda #' 
        jsr TxtPut
        jsr TxtDay
        lda #' 
        jsr TxtPut
        jsr ChDist
        sta ga                  ; the distance: the text routines use t0
        beq .there
        jsr ChQuad
        jsr GalBlindQ           ; in the fixed slice: it keeps Y
        bcs .no
        lda ga
        cmp crange1              ; the drive's range, + 1
        bcs .no
        lda fuel                ; in reach if the fuel is at least the distance
        cmp ga
        bcc .no
        lda #S_J               ; in reach: J and the quadrants
        jsr TxtStr
        lda ga
        jsr TxtU8
        jmp .pad
.no     lda #S_X               ; out of reach: X and the quadrants
        jsr TxtStr
        lda ga
        jsr TxtU8
        jmp .pad
.there  lda #S_HERE
        jsr TxtStr
.pad    lda #24
        jsr TxtPad
        lda #1
        sta lstate
        rts

; ChQuad and ChDist are in the fixed slice (cart_fixed.inc): the chart's slice uses them too.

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

