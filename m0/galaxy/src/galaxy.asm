; Long Haul, M0 test ROM 2: walking a generated galaxy (SPEC.md, "M0").
;
; A plain 4K cartridge. The galaxy is 16 by 16 quadrants, A-1 to P-16, none
; of it stored. Quadrant q (y * 16 + x) is a 16-bit shift register stepped
; 8 * (q + 1) times from a seed (tools/galaxy.py): its two bytes say what is
; there. A step can be undone, so walking right steps the register 8 times
; on, left 8 back, down 128 on, up 128 back: Pitfall!'s trick.
;
;   the quadrant  its star (colour and size), up to three worlds, a station,
;                 sometimes a nebula; the stars round it. Under it, the code
;                 of where you are and of where the stick points, coloured by
;                 how dangerous the quadrant is
;   the stick     points at a neighbouring quadrant
;   fire          jumps there: the stars stream out, the grey rings, the
;                 flash, and the new quadrant grows in
;
; The background stars are missile 0, moved for each band of 8 lines, so
; they take the star's colour register: they are tinted by the quadrant's
; star. The star is player 0, the worlds player 1 (copies), the station the
; ball, the nebula and the codes the playfield.

        processor 6502
        include "vcs.h"

XFIX            = 8             ; the positioning loop lands 8 dots left (jump ROM)
BANDS           = 19            ; the quadrant: 19 bands of 8 lines
SEED_LO         = $E1           ; the galaxy's seed, $ACE1 (tools/galaxy.py)
SEED_HI         = $AC
TAPS_HI         = $B4           ; the register's taps, $B400
STEPS           = 8             ; steps a quadrant
START_X         = 7             ; H-8
START_Y         = 7

; The jump: the stars part and the star shrinks away (spin), deep space
; (the stars streaming at full speed, nothing in the middle), the flash, and
; the new star grows in as the stars slow (arrive). Build with -DRINGS for
; the grey rings in place of deep space, as the jump ROM has them.
DEEP_FRAMES     = 60
P_CRUISE        = 0
P_SPIN          = 1
P_TUNNEL        = 2
P_FLASH         = 3
P_ARRIVE        = 4

; ------------------------------------------------------------------ RAM
        SEG.U vars
        ORG $80
frame   ds 1
phase   ds 1
ptime   ds 1
rnd     ds 1
shift   ds 1                    ; the stars move (distance from the middle) >> shift; 6: still
width   ds 1                    ; the stars' width, NUSIZ0 bits 4-5
psize   ds 1                    ; the star: 0 small, 1, 2 large, 3 none
tsize   ds 1                    ; the size the quadrant's star grows to
pgfx    ds 2
sidx    ds 1                    ; the band's star
nextx   ds 1                    ; the next band's star's x, ready
trow    ds 1
tmp     ds 1
fire    ds 1
joy     ds 1                    ; the stick last frame
reg     ds 2                    ; the shift register: this quadrant's state
qx      ds 1                    ; where the ship is
qy      ds 1
tdx     ds 1                    ; where the stick points: -1, 0, 1 (0, 0: nowhere)
tdy     ds 1
steps   ds 1                    ; steps still to take for the jump
sdir    ds 1                    ; 0 on, 1 back
hue     ds 1                    ; the star's colour
wmask   ds 1                    ; $FF if there are worlds
smask   ds 1                    ; 2 if there is a station
nbase   ds 1                    ; the nebula's shape: 0 none, 19, 38
danger  ds 1
starx   ds 1
worldx  ds 1
wnusiz  ds 1                    ; NUSIZ1: how many worlds
stationx ds 1
m       ds 1                    ; the tunnel (as the jump ROM)
dy      ds 1
p0      ds 1
p1      ds 1
p2      ds 1
pc      ds 1
rx      ds 5
ry      ds 6
pre0    ds 6
pre1    ds 6
pre2    ds 6
ed0     ds 5
ed1     ds 5
ed2     ds 5
sx      ds BANDS                ; the background stars' x
        ECHO "RAM used:", [* - $80]d, "of 128"
hud     = rx                    ; the codes' playfield, 5 rows x (PF1, PF2) x 2 sides: 20
                                ; bytes, built outside the tunnel, over its bytes
gl      = ed0                   ; four glyphs, for Hud (clear of hud)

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
        bne .clr
        lda #1
        sta rnd
        lda #6
        sta shift
        lda #$FF
        sta fire
        sta joy
        ldx #BANDS-1
.s      jsr Rand
        and #$7F
        clc
        adc #16
        sta sx,x
        dex
        bpl .s
        lda #SEED_LO            ; the start quadrant: 8 * (q + 1) steps on
        sta reg
        lda #SEED_HI
        sta reg+1
        lda #START_X
        sta qx
        lda #START_Y
        sta qy
        lda #START_Y*16+START_X+1
        sta tmp                 ; quadrants' worth of steps
.sq     ldx #STEPS
.sq1    jsr Step
        dex
        bne .sq1
        dec tmp
        bne .sq
        jsr Decode
        lda tsize
        sta psize

Frame   lda #2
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
        jsr Stars
        jsr Walk
        IFCONST RINGS
        lda phase
        cmp #P_TUNNEL
        bne .q
        jsr Rings
        jmp .w
        ENDIF
.q      jsr Place
.w      lda INTIM
        bne .w
        sta WSYNC
        sta HMCLR
        lda #0
        sta VBLANK

        ; -------------------------------------------------- the picture
        lda phase
        IFCONST RINGS
        cmp #P_TUNNEL
        bne .nt
        jsr Tunnel
        jmp Over
        ENDIF
.nt     cmp #P_FLASH
        bne .nf
        jsr Flash
        jmp Over
.nf     jsr Quad
        jsr Codes

Over    lda #2
        sta VBLANK
        lda #0
        sta GRP0
        sta GRP1
        sta ENAM0
        sta ENABL
        sta PF0
        sta PF1
        sta PF2
        sta COLUBK
        lda #36
        sta TIM64T
        jsr Phase
        jsr Sound
        IFCONST RINGS
        lda phase               ; the codes for the next frame (the tunnel's bytes
        cmp #P_TUNNEL           ; lie over them while it runs)
        beq .o
        ENDIF
        jsr Hud
.o      lda INTIM
        bne .o
        sta WSYNC
        jmp Frame

; ------------------------------------------------------------------ the galaxy
; Step: the register one on. Back: one back. Keep X and Y.
        SUBROUTINE
Step    lsr reg+1
        ror reg
        bcc .x
        lda reg+1
        eor #TAPS_HI
        sta reg+1
.x      rts

        SUBROUTINE
Back    lda reg+1
        bpl .z                  ; the top bit set only if the taps went in
        eor #TAPS_HI
        sta reg+1
        sec
        bcs .r
.z      clc
.r      rol reg
        rol reg+1
        rts

; Walk: during a jump, up to 8 of the steps still to take, each frame.
        SUBROUTINE
Walk    ldx #8
.l      lda steps
        beq .x
        dec steps
        lda sdir
        bne .b
        jsr Step
        jmp .n
.b      jsr Back
.n      dex
        bne .l
.x      rts

; Decode: what the register says is in this quadrant (tools/galaxy.py).
        SUBROUTINE
Decode  lda reg
        and #3                  ; the star
        tax
        lda StarHue,x
        sta hue
        lda StarSize,x
        sta tsize
        lda reg                 ; worlds
        lsr
        lsr
        and #3
        tax
        lda WorldN,x
        sta wnusiz
        lda #0
        cpx #0
        beq .w
        lda #$FF
.w      sta wmask
        lda reg+1               ; where they start
        and #31
        clc
        adc #12
        sta worldx
        lda #0                  ; a station
        tax
        lda reg
        and #$10
        beq .s
        ldx #2
.s      stx smask
        lda reg+1
        and #$60
        lsr
        lsr
        lsr
        clc
        adc #112
        sta stationx
        ldx #0                  ; a nebula, of one shape or the other
        lda reg
        and #$20
        beq .n
        ldx #BANDS
        lda reg+1
        bpl .n
        ldx #BANDS*2
.n      stx nbase
        lda reg                 ; danger
        rol
        rol
        rol
        and #3
        sta danger
        lda reg+1               ; the star a little off the middle
        lsr
        lsr
        lsr
        lsr
        and #7
        sec
        sbc #4
        sta starx
        rts

StarHue  .byte $40, $10, $00, $80      ; red dwarf, yellow, white, blue giant
StarSize .byte 0, 1, 1, 2
WorldN   .byte 0, $00, $02, $06        ; NUSIZ1: none, one, two medium, three medium
DangerC  .byte $0E, $1C, $3A, $46      ; the codes' colour: safe to dangerous

; Place: the objects for this frame: the star, the worlds, the station.
        SUBROUTINE
Place   ldx psize
        lda PGfxLo,x
        sta pgfx
        lda PGfxHi,x
        sta pgfx+1
        lda PSizeN,x
        ora width
        sta NUSIZ0
        lda PSizeX,x
        clc
        adc starx
        ldx #0                  ; player 0
        jsr Pos
        lda worldx
        ldx #1                  ; player 1
        jsr Pos
        lda stationx
        ldx #4                  ; the ball
        jsr Pos
        sta WSYNC
        sta HMOVE
        lda wnusiz
        sta NUSIZ1
        lda #$0A                ; the worlds
        sta COLUP1
        lda #$62                ; the nebula: a dim violet
        ldx nbase
        bne .c
        lda #$0E                ; else the station's colour
.c      sta COLUPF
        lda #$20                ; the ball 4 wide
        ldx phase
        beq .b
        lda #0                  ; no worlds, station or nebula while jumping
        sta wmask
        sta smask
        sta nbase
.b      ora #1                  ; the nebula reflected
        sta CTRLPF
        rts

PSizeN  .byte $00, $05, $07, $00
PSizeX  .byte 76, 72, 64, 64      ; Pos adds XFIX
PGfxLo  .byte <Star0, <Star1, <Star2, <Star3
PGfxHi  .byte >Star0, >Star1, >Star2, >Star3

; Pos: A = x, X = the object (0 P0, 1 P1, 2 M0, 3 M1, 4 BL). One line.
        SUBROUTINE
Pos     clc
        adc #XFIX
        sec
        sta WSYNC
.d      sbc #15
        bcs .d
        IF >.d != >*
            ECHO "Pos's loop crosses a page: objects would land 3 dots out each time round"
            ERR
        ENDIF
        eor #7
        asl
        asl
        asl
        asl
        sta HMP0,x
        sta RESP0,x
        rts

; ------------------------------------------------------------------ the quadrant
; Quad: 19 bands of 8 lines. Line 0 moves missile 0 to the band's star;
; line 1 strobes HMOVE, sets the band's nebula and readies the next band;
; lines 2-7 draw the star, the worlds, the station and the band's star.
        SUBROUTINE
        ALIGN 64                ; the positioning loop below must not cross a page
Quad    ldy #0
        sty sidx
        lda sx
        clc
        adc #XFIX
        sta nextx
.band   lda nextx
        sec
        sta WSYNC               ; line 0
.div    sbc #15
        bcs .div
        IF >.div != >*
            ECHO "Quad's positioning loop crosses a page: a cycle more each time round"
            ERR
        ENDIF
        eor #7
        asl
        asl
        asl
        asl
        sta HMM0
        sta RESM0
        iny
        sta WSYNC               ; line 1
        sta HMOVE               ; 3
        tya                     ; the band, y / 8 (y is 8k + 1: carry ends clear)
        lsr
        lsr
        lsr
        adc nbase
        tax
        lda NebL,x
        sta PF1                 ; by 28
        lda NebR,x
        sta PF2                 ; by 38
        ldx sidx
        tya
        clc
        adc StarRow,x
        sta trow
        inc sidx
        ldx sidx
        lda sx,x
        clc
        adc #XFIX
        sta nextx
        iny
.draw   sta WSYNC               ; lines 2-7, in the order the beam needs them:
        lda #0                  ; the band's star first, as it may be far left
        cpy trow
        bne .off
        lda #2
.off    sta ENAM0               ; by 12
        lda WorldRow,y          ; the worlds start at x 12 or more: by 26
        and wmask
        sta GRP1
        lda (pgfx),y            ; the star, x 60 or more: by 42
        sta GRP0
        lda Lum,y
        ora hue
        sta COLUP0
        lda StRow,y
        and smask
        sta ENABL
        iny
        tya
        and #7
        bne .draw
        cpy #BANDS*8
        bne .band
        rts

; Codes: 40 lines under the quadrant: where you are on the left, where the
; stick points on the right, in 3 by 5 letters of playfield, 4 lines a row,
; coloured by the quadrant's danger. The playfield is not reflected here, so
; the right half's PF1 and PF2 are written again in the middle of each line.
        SUBROUTINE
Codes   sta WSYNC
        lda #0
        sta PF0
        sta PF1
        sta PF2
        sta GRP0
        sta GRP1
        sta ENAM0
        sta ENABL
        sta CTRLPF
        ldx danger
        lda DangerC,x
        sta COLUPF
        ldy #8
.gap    sta WSYNC
        dey
        bne .gap
        ldy #0                  ; the line, 0-19: 4 a row of letters
.line   sta WSYNC
        tya                     ; 2
        and #$FC                ; 4: the row's 4 bytes in hud
        tax                     ; 6
        lda hud,x               ; 10
        sta PF1                 ; 13: the left half
        lda hud+1,x             ; 17
        sta PF2                 ; 20
        lda hud+2,x             ; 24
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop                     ; 40
        sta PF1                 ; 43: the right half's PF1, 39 to 54
        lda hud+3,x             ; 47
        nop                     ; 49
        sta PF2                 ; 52: its PF2, 50 to 65
        iny
        cpy #20
        bne .line
        ldy #11
.tail   sta WSYNC
        lda #0
        sta PF1
        sta PF2
        dey
        bne .tail
        rts

; Hud: the codes' playfield bytes. Left: where you are; right: where the
; stick points, or nothing.
        SUBROUTINE
Hud     lda qx
        ldx qy
        jsr CodeGlyphs
        ldx #0
        jsr HudSide
        lda tdx
        ora tdy
        bne .t
        lda #G_SPACE            ; nowhere
        sta gl
        sta gl+1
        sta gl+2
        sta gl+3
        jmp .rt
.t      lda qx
        clc
        adc tdx
        pha
        lda qy
        clc
        adc tdy
        tax
        pla
        jsr CodeGlyphs
.rt     ldx #2
        ; fall into HudSide

; HudSide: the four glyphs in gl into hud, 5 rows, at offset X (0 left, 2 right).
HudSide stx tmp
        ldy #0                  ; the row
.row    lda FontLo,y
        sta pgfx
        lda FontHi,y
        sta pgfx+1
        tya
        pha
        ldy gl                  ; PF1: glyph 0 in bits 7-4, glyph 1 in 3-0
        lda (pgfx),y
        asl
        asl
        asl
        asl
        sta p0
        ldy gl+1
        lda (pgfx),y
        ora p0
        sta p0
        ldy gl+2                ; PF2 runs the other way: glyph 2 reversed in
        lda (pgfx),y            ; bits 0-3, glyph 3 reversed in 4-7
        tax
        lda Rev4,x
        sta p1
        ldy gl+3
        lda (pgfx),y
        tax
        lda Rev4,x
        asl
        asl
        asl
        asl
        ora p1
        sta p1
        pla
        tay
        asl
        asl                     ; row * 4 + the side's offset
        adc tmp
        tax
        lda p0
        sta hud,x
        lda p1
        sta hud+1,x
        iny
        cpy #5
        bne .row
        rts

FontLo  .byte <Font0, <Font1, <Font2, <Font3, <Font4
FontHi  .byte >Font0, >Font1, >Font2, >Font3, >Font4

; CodeGlyphs: A = x, X = y: the code, as A-12 or B-3, into gl (4 glyphs).
        SUBROUTINE
CodeGlyphs
        clc
        adc #G_A
        sta gl
        lda #G_DASH
        sta gl+1
        inx                     ; rows are numbered from 1
        txa
        cmp #10
        bcs .two
        sta gl+2
        lda #G_SPACE
        sta gl+3
        rts
.two    sbc #10                 ; carry set
        sta gl+3
        lda #1
        sta gl+2
        rts

; ------------------------------------------------------------------ the stars
        SUBROUTINE
Stars   lda shift
        cmp #6
        beq .x
        ldx #BANDS-1
.l      lda sx,x
        sec
        sbc #80
        ldy shift
        beq .d
.sh     cmp #$80
        ror
        dey
        bne .sh
.d      cmp #0
        bne .m
        lda sx,x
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
        adc #64
.put    sta sx,x
        dex
        bpl .l
.x      rts

        SUBROUTINE
Rand    lda rnd
        lsr
        bcc .n
        eor #$B8
.n      sta rnd
        rts

; ------------------------------------------------------------------ the tunnel
; As the jump ROM's grey rings.
        SUBROUTINE
Rings   lda #1
        sta CTRLPF
        lda ptime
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
        adc tmp
        sta ry,x
        cmp #48
        bcc .in
        inc m
.in     lda #20
        sec
        sbc rx,x
        tay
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
        lda #47
        sta dy
        ldx m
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
        jmp .c
.side   lda pre0,x
        sta p0
        lda pre1,x
        sta p1
        lda pre2,x
        sta p2
.c      lda frame
        and #15
        tax
        lda Grey,x
        sta pc
        rts

        SUBROUTINE
Tunnel  ldy #0
.row    sta WSYNC
        lda pc
        sta COLUPF
        lda p0
        sta PF0
        lda p1
        sta PF1
        lda p2
        sta PF2
        iny
        tya
        clc
        adc frame
        and #15
        tax
        lda Grey,x
        sta pc
        cpy #96
        beq .done
        sta WSYNC
        cpy #48
        bcs .bot
        dec dy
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
.bot    bne .on
        lda #0
        sta dy
        lda #5
        sta m
        bne .calc
.on     inc dy
.calc   ldx m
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
.done   sta WSYNC
        rts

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
Phase   inc ptime
        lda INPT4
        tax
        eor #$80
        and fire
        stx fire
        sta tmp                 ; bit 7: fire pressed this frame
        lda phase
        beq .cruise
        jmp .spin
.cruise lda #6
        sta shift
        lda frame
        and #7
        bne .c1
        lda #5
        sta shift
.c1     lda #0
        sta width
        lda SWCHA               ; the stick: bits 7-4 right, left, down, up, 0 pushed
        tax
        eor #$FF
        and joy                 ; pushed now, not last frame
        stx joy
        ldx #0
        ldy #0
        asl
        bcc .nr
        inx
.nr     asl
        bcc .nl
        dex
.nl     asl
        bcc .nd
        iny
.nd     asl
        bcc .nu
        dey
.nu     txa                     ; a push: point that way, if the galaxy goes on;
        beq .v                  ; across before up or down
        ldy #0
.v      txa
        bne .p
        tya
        beq .f
.p      txa
        clc
        adc qx
        cmp #16
        bcs .f                  ; off the edge (or below 0)
        tya
        clc
        adc qy
        cmp #16
        bcs .f
        stx tdx
        sty tdy
.f      lda tmp                 ; fire, pointing somewhere: jump
        bpl .x
        lda tdx
        ora tdy
        beq .x
        lda tdy                 ; the steps: 8 a quadrant across, 128 down
        beq .h
        lda #STEPS*16
        bne .st
.h      lda #STEPS
.st     sta steps
        lda #0
        ldx tdx
        bmi .bk
        ldx tdy
        bpl .d
.bk     lda #1
.d      sta sdir
        lda #P_SPIN
        jmp .next
.x      rts
.spin   cmp #P_SPIN
        bne .tun
        lda ptime
        lsr
        lsr
        lsr
        lsr
        lsr
        eor #$FF
        clc
        adc #5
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
        ldx #3
        lda ptime
        cmp #24
        bcs .ps
        lsr
        lsr
        lsr                     ; 0-2: shrink from the size it has
        sta tmp
        lda tsize
        sec
        sbc tmp
        bcs .ok
        lda #3
.ok     tax
.ps     stx psize
        lda ptime
        cmp #90
        bcc .x2
        lda #P_TUNNEL
        jmp .next
.tun    cmp #P_TUNNEL
        bne .fl
        IFCONST RINGS
        lda ptime
        cmp #90
        ELSE
        lda #1                  ; deep space: the stars at full speed, long,
        sta shift               ; and nothing in the middle
        lda #$20
        sta width
        lda #3
        sta psize
        lda ptime
        cmp #DEEP_FRAMES
        ENDIF
        bcc .x2
        lda #P_FLASH
        jmp .next
.fl     cmp #P_FLASH
        bne .arr
        lda ptime
        cmp #8
        bcc .x2
        lda qx                  ; arrived: the new quadrant
        clc
        adc tdx
        sta qx
        lda qy
        clc
        adc tdy
        sta qy
        lda #0
        sta tdx
        sta tdy
        jsr Decode
        lda #3
        sta psize
        lda #P_ARRIVE
        jmp .next
.x2     rts
.arr    lda ptime
        lsr
        lsr
        lsr
        lsr
        lsr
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
        ldx #3                  ; the star grows to its size
        lda ptime
        cmp #12
        bcc .p2
        ldx #0
        cmp #24
        bcc .p2
        cpx tsize
        beq .p2
        inx
        cmp #36
        bcc .p2
        cpx tsize
        beq .p2
        inx
.p2     stx psize
        lda ptime
        cmp #120
        bcc .x2
        jsr Decode              ; Place hid the worlds while jumping: back
        lda #P_CRUISE
.next   sta phase
        lda #0
        sta ptime
        rts

Wide    .byte $00, $10, $20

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
