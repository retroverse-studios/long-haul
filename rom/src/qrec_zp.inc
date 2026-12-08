; The quadrant's record, at the start of the rooms that show a world: the
; quadrant room decodes it, and saves it with the world chosen into RAM bank 3
; (WREC) for the orbit and the port, which load it back to the same place, so
; the text's routines read it the same in all three.
; the quadrant, as the generator decodes it (galaxy.inc)
qr_star ds 1                    ; 0-3
qr_danger ds 1                  ; 0-3
qr_flags ds 1                   ; bit 0 a station, 1 a nebula, 2 the blind spot; bits 4-5 the tier
qr_n    ds 1                    ; worlds, 0-3
qr_wi   ds 1                    ; a written world's number, when the tier is not 0
qr_kt   ds 3                    ; a world: bits 0-2 its kind + 1 (0: barren rock), bits 3-5 tech - 1
qr_syl  ds 6                    ; a world: s0 | (third << 5), then s1 | (s2 << 5)
qsel    ds 1                    ; the world chosen, 0 to qr_n - 1; qr_n: the chart
QREC_N  = 16                    ; the bytes above
; the two lines of text, built and drawn by QuadText for whichever room it is
qldirty ds 1                    ; bit 0 line 1, bit 1 line 2, to draw again
qlstate ds 1                    ; bit 1: the right half; bit 0: built, to draw
qbuf    ds 12                   ; half a line of text
qj      ds 1                    ; the world being decoded, or named
