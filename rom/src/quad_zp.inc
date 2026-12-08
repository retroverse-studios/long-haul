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
rnd     ds 1                    ; the background stars' coin
qstep   ds 1                    ; the set-up: seek, decode, text; 0 when done
