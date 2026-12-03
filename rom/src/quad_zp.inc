; The quadrant room's variables. The kernel reads the first block on every line.
pgfx    ds 2                    ; the star's picture
sidx    ds 1                    ; the band's background star
nextx   ds 1                    ; the next band's star's x, ready
qtrow   ds 1                    ; the line the band's star is on
hue     ds 1                    ; the star's colour
wmask   ds 1                    ; $FF if there are worlds
smask   ds 1                    ; 2 if there is a station
nbase   ds 1                    ; the nebula's shape: 0 none, 15, 30
sx      ds 15                   ; the background stars' x
; the room's own
phase   ds 1                    ; the jump's phase
ptime   ds 1                    ; frames in it
shift   ds 1                    ; the stars move (their distance from the middle) >> shift; 6: still
width   ds 1                    ; the stars' width, NUSIZ0 bits 4-5
psize   ds 1                    ; the star: 0 small, 1, 2 large, 3 none
tsize   ds 1                    ; the size the quadrant's star grows to
wnusiz  ds 1                    ; NUSIZ1: how many worlds
rnd     ds 1                    ; the background stars' coin
qstep   ds 1                    ; the set-up: seek, decode, text; 0 when done
qldirty ds 1                    ; bit 0 line 1, bit 1 line 2, to draw again
qlstate ds 1                    ; bit 1: the right half; bit 0: built, to draw
qj      ds 1                    ; the world being decoded, or named
; the quadrant, as the generator decodes it (galaxy.inc)
qr_star ds 1                    ; 0-3
qr_danger ds 1                  ; 0-3
qr_flags ds 1                   ; bit 0 a station, 1 a nebula, 2 the blind spot; bits 4-5 the tier
qr_n    ds 1                    ; worlds, 0-3
qr_wi   ds 1                    ; a written world's number, when the tier is not 0
qr_kt   ds 3                    ; a world: bits 0-2 its kind + 1 (0: barren rock), bits 3-5 tech - 1
qr_syl  ds 6                    ; a world: s0 | (third << 5), then s1 | (s2 << 5)
qbuf    ds 12                   ; half a line of text
