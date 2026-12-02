; Long Haul, M0 test ROM 1: the jump (SPEC.md, "M0: three test ROMs first").
;
; A plain 4K cartridge. It shows the jump the way mocks/jump.gif does, at 60
; frames a second, to be judged by eye in Stella and on a television:
;
;   cruise   stars drift out from the middle; a planet sits in it. Fire (or
;            three seconds) starts a jump
;   spin     the stars stream out faster and longer; the planet shrinks away
;   tunnel   rings of playfield open out from the middle, each line its own
;            colour, cycling
;   flash    the whole screen white, fading
;   arrive   the stars slow; a new planet grows; then cruise again
;
; The stars are missile 1, moved to a new place for each band of 8 lines
; (24 bands, one star each, two sets of 24 shown on alternate frames). The
; planet is player 0, 8 dots stretched single, double or quad, a colour a
; line. The tunnel is the playfield, reflected, two lines a row.

        processor 6502
        include "vcs.h"

; ------------------------------------------------------------------ RAM
        SEG.U vars
        ORG $80
frame   ds 1
phase   ds 1                    ; P_ below
ptime   ds 1                    ; frames in this phase
rnd     ds 1
shift   ds 1                    ; the stars move (distance from the middle) >> shift; 6: still
width   ds 1                    ; NUSIZ1: the stars' width
psize   ds 1                    ; the planet: 0 small, 1, 2 large, 3 none
pcolor  ds 1                    ; the planet's hue
pgfx    ds 2
set     ds 1                    ; 0 or 24: which stars show this frame
band    ds 1
trow    ds 1
tmp     ds 1
fire    ds 1                    ; the button last frame
m       ds 1                    ; the tunnel: rings met so far
dy      ds 1
p0      ds 1
p1      ds 1
p2      ds 1
pc      ds 1
rx      ds 5                    ; the rings' half-widths, largest first
ry      ds 6                    ; and half-heights in rows; ry+5 is $FF
pre0    ds 6                    ; the sides of rings 0..i-1, as PF0, PF1, PF2
pre1    ds 6
pre2    ds 6
ed0     ds 5                    ; ring i's top or bottom edge, with the sides outside it
ed1     ds 5
ed2     ds 5
sx      ds 48                   ; the stars' x
style   ds 1                    ; the tunnel's look: 0 rings, 1 grey rings, 2 grid, 3 rays (SELECT)
coff    ds 1                    ; the rings' colours: 0 the rainbow, 16 the greys
zph     ds 1                    ; the grid's and rays' movement
prev    ds 1                    ; the grid: the last row's depth band
n0      ds 1                    ; the grid: the next row's background
sel     ds 1                    ; SELECT last frame
        ECHO "RAM used:", [* - $80]d, "of 128"

XFIX            = 8             ; measured: the positioning loop lands 8 dots left
P_CRUISE        = 0
P_SPIN          = 1
P_TUNNEL        = 2
P_FLASH         = 3
P_ARRIVE        = 4

; ------------------------------------------------------------------ code
        SEG code
        ORG $F000

Start   sei
        cld
        ldx #0
        txa
.clr    dex
        txs
        pha
        bne .clr                ; RAM and TIA cleared, SP = $FF
        lda #1
        sta CTRLPF              ; the playfield reflected
        sta rnd
        lda #$C0
        sta pcolor
        lda #2
        sta psize
        lda #6
        sta shift
        ldx #47                 ; the stars, scattered
.s      jsr Rand
        and #$7F
        clc
        adc #16
        sta sx,x
        dex
        bpl .s
        lda #$FF
        sta fire
        sta sel
        lda #1                  ; grey rings to start
        sta style
        IFCONST START_STYLE     ; dasm -DSTART_STYLE=n: start in that look (for the checker)
        lda #START_STYLE
        sta style
        ENDIF

Frame   lda #2                  ; three lines of VSYNC
        sta VBLANK
        sta VSYNC
        sta WSYNC
        sta WSYNC
        sta WSYNC
        lda #0
        sta VSYNC
        lda #43
        sta TIM64T

        ; -------------------------------------------------- above the picture
        inc frame
        lda frame
        and #1
        beq .s0
        lda #24
.s0     sta set
        jsr Stars
        jsr Planet
        lda phase
        cmp #P_TUNNEL
        bne .w
        lda style
        cmp #2
        bcs .ps
        jsr Rings
        jmp .w
.ps     jsr PerspPrep
.w      lda INTIM
        bne .w
        sta WSYNC
        sta HMCLR
        lda #0
        sta VBLANK

        ; -------------------------------------------------- the picture
        lda phase
        cmp #P_TUNNEL
        bne .nt
        ldx style
        cpx #2
        bcc .rg
        beq .gr
        jsr Rays
        jmp Over
.gr     jsr Grid
        jmp Over
.rg     jsr Tunnel
        jmp Over
.nt     cmp #P_FLASH
        bne .nf
        jsr Flash
        jmp Over
.nf     jsr Bands

        ; -------------------------------------------------- below the picture
Over    lda #2
        sta VBLANK
        lda #0
        sta GRP0
        sta ENAM1
        sta PF0
        sta PF1
        sta PF2
        sta COLUBK
        lda #36
        sta TIM64T
        jsr Phase
        jsr Sound
.o      lda INTIM
        bne .o
        sta WSYNC
        jmp Frame

; ------------------------------------------------------------------ the stars
; Stars: the set showing this frame moves: each star away from the middle by
; its distance >> shift, at least a dot; one that leaves is born again near
; the middle. shift 6: they stay still.
        SUBROUTINE
Stars   lda shift
        cmp #6
        beq .x
        ldx set
        lda #24
        sta band
.l      lda sx,x
        sec
        sbc #80                 ; the distance from the middle, signed
        ldy shift
        beq .d
.sh     cmp #$80                ; >> shift, keeping the sign
        ror
        dey
        bne .sh
.d      cmp #0
        bne .m
        lda sx,x                ; at least a dot, outward
        cmp #80
        lda #1
        bcs .m
        lda #$FF
.m      clc
        adc sx,x
        cmp #4
        bcc .born
        cmp #156
        bcc .put
.born   jsr Rand
        and #31
        adc #64                 ; 64 to 96
.put    sta sx,x
        inx
        dec band
        bne .l
.x      rts

        SUBROUTINE
Rand    lda rnd
        lsr
        bcc .n
        eor #$B8
.n      sta rnd
        rts

; Planet: player 0 in the middle, its size and table.
        SUBROUTINE
Planet  ldx psize
        lda PSizeN,x
        sta NUSIZ0
        lda PGfxLo,x
        sta pgfx
        lda PGfxHi,x
        sta pgfx+1
        lda PSizeX,x
        sec
        sta WSYNC
.d      sbc #15
        bcs .d
        eor #7
        asl
        asl
        asl
        asl
        sta HMP0
        sta RESP0
        sta WSYNC
        sta HMOVE
        lda width
        sta NUSIZ1
        lda #$0E
        sta COLUP1
        rts

PSizeN  .byte $00, $05, $07, $00
PSizeX  .byte 76+XFIX, 72+XFIX, 64+XFIX, 64+XFIX
PGfxLo  .byte <Planet0, <Planet1, <Planet2, <Planet3
PGfxHi  .byte >Planet0, >Planet1, >Planet2, >Planet3

; Bands: 24 bands of 8 lines. Line 0 moves missile 1 to the band's star,
; line 1 strobes HMOVE, lines 2-7 draw; the star is on on one of them.
        SUBROUTINE
Bands   ldy #0                  ; the line, 0-191, for the planet's tables
        ldx set
        lda #24
        sta band
.band   lda sx,x
        clc
        adc #XFIX               ; the routine puts an object 8 dots left
        sec
        sta WSYNC               ; line 0
.div    sbc #15
        bcs .div
        eor #7
        asl
        asl
        asl
        asl
        sta HMM1
        sta RESM1
        iny
        sta WSYNC               ; line 1
        sta HMOVE
        lda (pgfx),y
        sta GRP0
        lda Lum,y
        ora pcolor
        sta COLUP0
        tya
        clc
        adc StarRow,x
        sta trow
        iny
        lda #6
        sta tmp
.draw   sta WSYNC               ; lines 2-7
        lda (pgfx),y
        sta GRP0
        lda Lum,y
        ora pcolor
        sta COLUP0
        lda #0
        cpy trow
        bne .off
        lda #2
.off    sta ENAM1
        iny
        dec tmp
        bne .draw
        inx
        dec band
        bne .band
        rts

; ------------------------------------------------------------------ the tunnel
; Rings: five rings, their half-widths a+17, a+13, ... a+1 playfield dots
; (a counts 0-3 and round again, so they open out), half-heights 3 rows a
; dot. Then each ring's sides, and its edge row, as playfield bytes.
        SUBROUTINE
Rings   lda ptime
        lsr
        and #3
        clc
        adc #17
        ldx #0
        stx pre0
        stx pre1
        stx pre2
        stx m
.r      sta rx,x
        sta tmp
        asl
        adc tmp                 ; * 3 rows
        sta ry,x
        cmp #48                 ; too tall to meet in the top half
        bcc .in
        inc m
.in     lda #20
        sec
        sbc rx,x
        tay                     ; the ring's leftmost pixel
        lda pre0,x
        ora Span0,y
        sta ed0,x
        lda pre1,x
        ora Span1,y
        sta ed1,x
        lda pre2,x
        ora Span2,y
        sta ed2,x
        lda pre0,x
        ora Side0,y
        sta pre0+1,x
        lda pre1,x
        ora Side1,y
        sta pre1+1,x
        lda pre2,x
        ora Side2,y
        sta pre2+1,x
        lda rx,x
        sec
        sbc #4
        inx
        cpx #5
        bne .r
        lda #$FF
        sta ry+5
        lda #47                 ; the first row's bytes
        sta dy
        jsr TopRow
        lda style               ; the rainbow, or the greys after it
        asl
        asl
        asl
        asl
        sta coff
        lda frame
        and #15
        ora coff
        tax
        lda Rainbow,x
        sta pc
        rts

; TopRow: the bytes for the row dy above the middle: ring m's edge if this
; is its row (and m moves on), else the sides of the rings outside.
        SUBROUTINE
TopRow  ldx m
        lda dy
        cmp ry,x
        bne .side
        lda ed0,x
        sta p0
        lda ed1,x
        sta p1
        lda ed2,x
        sta p2
        inc m
        rts
.side   lda pre0,x
        sta p0
        lda pre1,x
        sta p1
        lda pre2,x
        sta p2
        rts

; Tunnel: 96 rows of 2 lines. The first line of a row shows it and works
; out the next row's colour; the second works out the next row's bytes.
; Rows 0-47 are above the middle (dy 47 down to 0), 48-95 below (0 up to 47).
        SUBROUTINE
Tunnel  ldy #0
.row    sta WSYNC               ; show the row
        lda pc
        sta COLUPF
        lda p0
        sta PF0
        lda p1
        sta PF1
        lda p2
        sta PF2
        iny                     ; the next row's colour
        tya
        clc
        adc frame
        and #15
        ora coff
        tax
        lda Rainbow,x
        sta pc
        cpy #96
        beq .done
        sta WSYNC               ; the next row's bytes
        cpy #48
        bcs .bot
        dec dy                  ; above: ring m's edge, or the sides outside it
        ldx m
        lda dy
        cmp ry,x
        bne .tside
        lda ed0,x
        sta p0
        lda ed1,x
        sta p1
        lda ed2,x
        sta p2
        inc m
        jmp .row
.tside  lda pre0,x
        sta p0
        lda pre1,x
        sta p1
        lda pre2,x
        sta p2
        jmp .row
.bot    bne .on                 ; below: from the middle out
        lda #0
        sta dy
        lda #5
        sta m
        bne .calc
.on     inc dy
.calc   ldx m                   ; the innermost ring still met: its edge on its row
        beq .bside
        dex
        lda dy
        cmp ry,x
        bne .bin
        lda ed0,x
        sta p0
        lda ed1,x
        sta p1
        lda ed2,x
        sta p2
        stx m
        jmp .row
.bin    inx
.bside  lda pre0,x
        sta p0
        lda pre1,x
        sta p1
        lda pre2,x
        sta p2
        jmp .row
.done   sta WSYNC               ; the last row's second line
        rts

; ------------------------------------------------------------------ the grid and the rays
; PerspPrep: the movement, faster as the tunnel goes on, and the first row.
        SUBROUTINE
PerspPrep
        lda ptime
        lsr
        lsr
        lsr
        lsr
        clc
        adc #1
        ldx style
        cpx #3
        bne .g
        asl                     ; the rays move twice as fast
.g      clc
        adc zph
        sta zph
        lda #48                 ; row 0 is 48 rows above the middle
        sta dy
        tax
        lda Depth,x
        clc
        adc zph
        and #$F8
        sta prev
        lda #0
        sta n0
        lda style
        cmp #3
        beq .r
        lda GridPC,x
        sta pc
        lda GridP0,x
        sta p0
        lda GridP1,x
        sta p1
        lda GridP2,x
        sta p2
        rts
.r      lda RayP0,x
        sta p0
        lda RayP1,x
        sta p1
        lda RayP2,x
        sta p2
        lda DepthR,x
        clc
        adc zph
        lsr
        and #15
        tax
        lda GradC,x
        sta pc
        rts

; Grid: a floor and a ceiling. Rays from the middle in the playfield, and
; lines across in the background where the depth crosses a multiple of 8,
; so they rush toward the viewer as zph grows. 96 rows of 2 lines; the
; first line shows a row and finds the next row's colour, the second its
; bytes and its line across.
        SUBROUTINE
Grid    ldy #0
.row    sta WSYNC
        lda n0
        sta COLUBK              ; 6
        lda p0
        sta PF0                 ; 12
        lda pc
        sta COLUPF              ; 18
        lda p1
        sta PF1                 ; 24
        lda p2
        sta PF2                 ; 30
        iny
        cpy #96
        beq .done
        lda DRow,y
        sta dy
        tax
        lda GridPC,x
        sta pc
        sta WSYNC
        lda #0                  ; a line across is one line thick: dark
        sta COLUBK              ; on the row's second
        lda Depth,x
        clc
        adc zph
        and #$F8
        cmp prev
        sta prev
        beq .no
        lda GridBK,x
        jmp .s
.no     lda #0
.s      sta n0
        lda GridP0,x
        sta p0
        lda GridP1,x
        sta p1
        lda GridP2,x
        sta p2
        jmp .row
.done   sta WSYNC
        lda #0
        sta COLUBK
        rts

; Rays: rays from the middle, dark but for streaks: each row's colour comes
; from its depth, so a bright head with a tail runs out along every ray.
        SUBROUTINE
Rays    ldy #0
.row    sta WSYNC
        lda p0
        sta PF0                 ; 6
        lda pc
        sta COLUPF              ; 12
        lda p1
        sta PF1                 ; 18
        lda p2
        sta PF2                 ; 24
        iny
        cpy #96
        beq .done
        lda DRow,y
        sta dy
        tax
        lda DepthR,x
        clc
        adc zph
        lsr
        and #15
        tax
        lda GradC,x
        sta pc
        sta WSYNC
        ldx dy
        lda RayP0,x
        sta p0
        lda RayP1,x
        sta p1
        lda RayP2,x
        sta p2
        jmp .row
.done   sta WSYNC
        rts

; Flash: 192 lines of one colour, fading from white.
        SUBROUTINE
Flash   lda ptime
        asl
        eor #$0E
        and #$0E
        sta COLUBK
        ldy #192
.l      sta WSYNC
        dey
        bne .l
        rts

; ------------------------------------------------------------------ the phases
        SUBROUTINE
Phase   lda SWCHB               ; SELECT (bit 1, 0 while pressed): the next look
        and #2
        tax
        eor #2
        and sel
        stx sel
        beq .ns
        inc style
        lda style
        cmp #4
        bcc .ns
        lda #0
        sta style
.ns     inc ptime
        lda INPT4               ; fire: bit 7 clear while pressed
        tax
        eor #$80
        and fire                ; pressed now, not last frame
        stx fire
        sta tmp
        lda phase
        bne .spin
        lda #6                  ; cruise: still but for a drift every 8 frames
        sta shift
        lda frame
        and #7
        bne .c1
        lda #5
        sta shift
.c1     lda #0
        sta width
        lda tmp
        bmi .go
        lda ptime
        cmp #180
        bcs .go
        rts
.go     lda #P_SPIN
        jmp .next
.spin   cmp #P_SPIN
        bne .tun
        lda ptime               ; 90 frames: shift 4 down to 1, wider
        lsr
        lsr
        lsr
        lsr
        lsr                     ; 0-2
        eor #$FF
        clc
        adc #5                  ; 4, 3, 2
        sta shift
        lda ptime
        lsr
        lsr
        lsr
        lsr
        lsr
        cmp #3
        bcc .w
        lda #2
.w      tax
        lda Wide,x
        sta width
        ldx #3                  ; the planet shrinks away
        lda ptime
        cmp #24
        bcs .p
        lsr
        lsr
        lsr
        eor #3
        tax
        dex
.p      stx psize
        lda ptime
        cmp #90
        bcc .x
        lda #P_TUNNEL
        jmp .next
.tun    cmp #P_TUNNEL
        bne .fl
        lda ptime
        cmp #90
        bcc .x
        lda #P_FLASH
        jmp .next
.fl     cmp #P_FLASH
        bne .arr
        lda ptime
        cmp #8
        bcc .x
        lda pcolor              ; a new world
        clc
        adc #$50
        and #$F0
        bne .pc
        lda #$40
.pc     sta pcolor
        lda #3
        sta psize
        lda #P_ARRIVE
        jmp .next
.arr    lda ptime               ; 120 frames: the stars slow, the world grows
        lsr
        lsr
        lsr
        lsr
        lsr                     ; 0-3
        clc
        adc #2
        sta shift
        lda ptime
        cmp #64
        bcs .w0
        lda #$10
        bne .w1
.w0     lda #0
.w1     sta width
        ldx #3
        lda ptime
        cmp #12
        bcc .p2
        ldx #0
        cmp #24
        bcc .p2
        inx
        cmp #36
        bcc .p2
        inx
.p2     stx psize
        lda ptime
        cmp #120
        bcc .x
        lda #P_CRUISE
.next   sta phase
        lda #0
        sta ptime
.x      rts

Wide    .byte $00, $10, $20

; Sound: a rush of noise that climbs through the spin, a low roar in the
; tunnel, a crack at the flash, quiet after.
        SUBROUTINE
Sound   lda #8
        sta AUDC0
        ldx phase
        lda #0
        cpx #P_SPIN
        bne .t
        lda ptime
        lsr
        lsr
        eor #31
        sta AUDF0
        lda ptime
        lsr
        lsr
        lsr
        lsr
        clc
        adc #3
        jmp .v
.t      cpx #P_TUNNEL
        bne .f
        lda frame
        and #3
        adc #18
        sta AUDF0
        lda #8
        jmp .v
.f      cpx #P_FLASH
        bne .v
        lda #2
        sta AUDF0
        lda #15
        sec
        sbc ptime
.v      sta AUDV0
        rts

        include "tables.inc"

        ORG $FFFA
        .word Start, Start, Start
