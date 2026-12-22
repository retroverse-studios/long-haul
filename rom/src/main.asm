; Long Haul, the game cartridge. A lab kit cartridge of 32K, 3E, with two
; rooms so far: the chart (room 0, the galaxy's 16 by 16 quadrants) and the
; quadrant (room 1: its star, its worlds, a station and a nebula, and the jump
; that brings the ship there). The rules are the Python model's (../model/),
; and tests/ drives this ROM beside it. M2 (SPEC.md, "Milestones"); it grows
; a screen at a time, to 128 slices.
;
; The chart's kernel runs from RAM banks 1 and 2, since it rewrites its own
; store opcodes to colour a quadrant (ck_image.inc). The game's state is in
; zero page from ROOMZP, before either room's own variables, so it lasts
; while the player moves between the rooms.

        processor 6502

SLICES          = 32            ; 64K (32 slices of 2K, 3E)
SL_CHART        = 0             ; the chart room, room 0, and the table of rooms
SL_CKA          = 1             ; the chart kernel's image, for RAM banks 1 and 2
SL_QUAD         = 3             ; the quadrant room
SL_RULES        = 4             ; the galaxy: the register, the mix, the decode, the chart's scan
SL_TEXT         = 5             ; the words, and the quadrant's two lines
SL_MARKET       = 6             ; the market: prices, as model/market.py
SL_ORBIT        = 7             ; the orbit room
SL_PORT         = 8             ; the port room
SL_JOBS         = 9             ; the jobs board, and the port's picture code
SL_JOBW         = 10            ; the market worlds, for the board, and their names
SL_CHTEXT       = 11            ; the chart's text
SL_PTEXT        = 12            ; the port's strings
SL_TITLE        = 13            ; the title & options/seed room
SL_BRIDGE       = 14            ; the bridge (ship status) room
SL_MENU         = SL_TITLE      ; power-on boots into the title room
SL_SQUARES      = SL_RULES      ; unused: the kit's multiply is left out
SL_DATA         = SL_RULES      ; unused: no help pages
ROOMTAB_SLICE   = SL_CHART

; Text only, so the dots, the help pages and the multiply are left out of
; the fixed slice. SELECT stays in the rooms: it steps the chart's overlays.
KIT_NO_MULTIPLY = 1
KIT_NO_MULSA    = 1
KIT_NO_CELLS    = 1
KIT_NO_HELP     = 1
KIT_NO_DOTS     = 1
KIT_KEEP_SELECT = 1
KIT_DISPLAY_SWITCH = 1

ROOM_MENU       = 4             ; power-on room: ROOM_TITLE
        include "kit_defs.inc"
        include "text_const.inc"
        include "news_tables.inc"       ; the news's constants and tables, as macros (tools/news.py)
        include "news.inc"              ; NDELAY, how old the news is

ROOM_CHART      = 0
ROOM_QUAD       = 1
ROOM_ORBIT      = 2
ROOM_PORT       = 3
ROOM_TITLE      = 4
ROOM_BRIDGE     = 5
BANK_A          = 1             ; RAM banks: 0 is the kit's picture,
BANK_B          = 2             ; 1 and 2 the chart's kernel,
STATE           = 3             ; 3 the charted quadrants (32 bytes) and their danger (64)
BANK_GAL        = 4             ; 4 multi-seed galaxy tables: PORTMAP (32), NW_N (2), MKT (495*2)
BANK_NAMES      = 5             ; 5 multi-seed market world names: SYL (495*2)
BANK_EXT        = 6             ; 6 extended state: DISCOVERED sites (3 bytes), M5+ state

; RAM bank 6 (BANK_EXT), offsets from $F000 (read) / $F400 (write).
DISCOVERED      = $000          ; 3: 24 bits, one per written world discovered via rumour/visit

; RAM bank 4 (BANK_GAL) and bank 5 (BANK_NAMES), offsets from $F000 (read) / $F400 (write).
GAL_PORTMAP     = $000          ; 32: a bit per quadrant (1 = has a world with a market)
GAL_NW_N        = $020          ; 2: count of market worlds in this seed (LE, 0..495)
GAL_MKT         = $022          ; 990: 2 bytes per market world (quadrant, index|kind<<2|(tech-1)<<5)
GAL_SYL         = $000          ; 990 (in BANK_NAMES): 2 bytes per market world (syllables or $80|port)

; RAM bank 3, offsets from $F000 (read) and $F400 (write).
CHARTED         = $00           ; 32: a bit a quadrant, y * 16 + x
DANGERS         = $20           ; 64: two bits a quadrant, the model's danger
SHIP            = $60           ; 24: the ship, as below; a room copies it in (StLoad) and out (StSave)
WREC            = $78           ; 16: the quadrant's record and the world chosen (qrec_zp.inc)
IMPACTS         = $88           ; 48: the ship's last 8 trades (game.Game.impacts), 6 bytes each:
                                ; the world (2), the good, the units (+ sold, - bought), the day (2)
IMP_NEXT        = $B8           ; the entry the next trade goes into, 0-7
IMP_N           = 49            ; the bytes above, with IMP_NEXT
PRICES          = $B9           ; 5: the port's prices today, each good (0: not traded here)
JOBS            = $C0           ; 30: the jobs held, three of 10 bytes (jobs.inc)
BOARD           = $DE           ; 10: the job on this port's board
TAKEN_P         = $E8           ; 2: the board period of the list below
TAKEN           = $EA           ; 16: the boards taken from in it, 8 wids
JB_UNITS        = $FA           ; the units the jobs held take in the hold
JB_AVAIL        = $FB           ; a bit for each job held still to do
TXT_LONG        = $FC           ; the room's lines with a second page: bit 0 the first, bit 1 the second
TXT_PAGE        = $FD           ; the page each shows (text.inc, "Pages")
STATE_END       = $FE           ; StClear clears from IMPACTS to here
LIT             = $FE           ; the relay beacons lit, a bit each in model.galaxy.BEACONS's order
MKP             = $280          ; 256: the market overlay, each quadrant's best price heard for the
                                ; hold (0: none) (chtext.inc, "The market as heard")
MKG             = $380          ; 128: and the good it is for, a nibble a quadrant (the low one even)
JB_LINES        = $100          ; 384: the job lines, 8 of two 24-letter pages (jobs.inc)

; The ship's block, offsets in it: what game.Game keeps that M2's zero page does not.
SH_CREDIT       = 0             ; 2: credits, 0-65,000
SH_GOODS        = 2             ; 5: units of each good
SH_HULL         = 7
SH_TANK         = 8             ; the upgrades: 0 or 1, 0-3, 0-3, 0-2, 0 or 1
SH_HOLD         = 9
SH_SHIELD       = 10
SH_GUN          = 11
SH_DRIVE        = 12
SH_SCANNER      = 13
SH_XP           = 14            ; 2
SH_REPC         = 16            ; reputation with the Concord and the Drift, 0-3
SH_REPD         = 17
SH_FLAGS        = 18            ; 3: the story's flags
SH_COIN         = 21            ; 2: the coin (rng.Coin)
SH_DOCK         = 23            ; the world docked at, its index in the quadrant; $FF in space
SHIP_N          = 24

; ------------------------------------------------------------------ zero page
        org ROOMZP
; The game: kept while the player moves between the rooms.
seed    ds 2                    ; the galaxy's seed
shipx   ds 1                    ; the ship's quadrant
shipy   ds 1
curx    ds 1                    ; the chart's cursor
cury    ds 1
fuel    ds 1
day     ds 2
ovl     ds 1                    ; the chart's overlay: 0 chart, 1 danger, 2 news
newgame ds 1                    ; 0: dealt; $FF: deal a new game
arrive  ds 1                    ; $FF: the quadrant room starts with the jump
reg     ds 2                    ; the shift register, and the quadrant whose state it is
regq    ds 1                    ; (always a quadrant, 0-255: GalSeed puts it at 0)
seekq   ds 1                    ; the quadrant it is being walked to
fvec    ds 2                    ; FarCall: the routine
fsave   ds 1                    ; FarCall: A for a moment (the slice to go back to is on the stack)
lfrom   ds 1                    ; text: the first column a room's buffer holds (12 for a right half)
lend    = trow                  ; and lfrom + 12, while a line is built (trow is set
                                ; only to draw one)
ckok    ds 1                    ; $A5 once the chart's kernel is in its RAM banks
ga      ds 1                    ; the galaxy's two: whatever a rule has in hand
gx      ds 1
diffprev ds 1                   ; left difficulty switch (SWCHB & $40) for live display toggle
hasgame ds 1                    ; non-zero once a game has been dealt (enables RESUME on Title)
bret    ds 1                    ; room to return to from Bridge (ROOM_QUAD or ROOM_CHART)
GAMEZP_END
; Each room's variables start here, over one another's.
        org GAMEZP_END
        include "chart_zp.inc"
CHARTZP_END
        org GAMEZP_END          ; the record the quadrant, the orbit and the port share
        include "qrec_zp.inc"
QRECZP_END
        include "quad_zp.inc"
QUADZP_END
        org QRECZP_END
        include "orbit_zp.inc"
ORBITZP_END
        org QRECZP_END          ; the port: the market's variables first
        include "market_zp.inc"
        include "port_zp.inc"
PORTZP_END
        org GAMEZP_END
        include "title_zp.inc"
TITLEZP_END
        org GAMEZP_END
        include "bridge_zp.inc"
BRIDGEZP_END
        IF mk_wid < buf || mk_h + 2 > buf + 22
            ECHO "the market's variables must fall on the chart's buf:", mk_wid, buf
            ERR
        ENDIF
        IF jb_pd + 2 > pitem
            ECHO "jb_pd overlaps port variables (JbTake writes jb_pd in the port):", jb_pd, pitem
            ERR
        ENDIF
        IF CHARTZP_END > $F4 || QUADZP_END > $F4 || PORTZP_END > $F4 || ORBITZP_END > $F4 || TITLEZP_END > $F4 || BRIDGEZP_END > $F4
            ECHO "a room's variables run into the stack:", CHARTZP_END, QUADZP_END
            ERR
        ENDIF
ZPEND   SET CHARTZP_END
        IF QUADZP_END > ZPEND
ZPEND   SET QUADZP_END
        ENDIF
        IF ORBITZP_END > ZPEND
ZPEND   SET ORBITZP_END
        ENDIF
        IF PORTZP_END > ZPEND
ZPEND   SET PORTZP_END
        ENDIF
        ECHO "zero page left: chart", [$F4 - CHARTZP_END]d, "quadrant", [$F4 - QUADZP_END]d, "orbit", [$F4 - ORBITZP_END]d, "port", [$F4 - PORTZP_END]d

; FAR Label, Slice: jsr to Label in another slice, through the fixed slice,
; with A kept for it and the slice in Y.
        MAC FAR
        pha
        lda #<{1}
        sta fvec
        lda #>{1}
        sta fvec+1
        ldy #{2}
        pla
        jsr FarCall
        ENDM

        seg code

        org SL_CHART * $800
        rorg $F000
        include "chart.inc"
        include "cart_rooms.inc"
        ECHO "slice 0, the chart:", [$F800 - *]d, "bytes free"

        org SL_CKA * $800
        rorg $F000
        include "ck_image.inc"
        ECHO "slice 1, the chart's kernel:", [$F400 - *]d, "bytes free of the image"

        org SL_QUAD * $800
        rorg $F000
        include "q_tables.inc"
        include "quad.inc"
        ECHO "slice 3, the quadrant:", [$F800 - *]d, "bytes free"

        org SL_RULES * $800
        rorg $F000
        include "galaxy_const.inc"
GalNear NEAR_TABLE                      ; the news (news.inc): its tables here, for the scan
GalBcn  BCN_TABLES
GalWell GOOD_WELL                       ; the market overlay: a margin that pays well
        include "galaxy.inc"
        ECHO "slice 4, the galaxy:", [$F800 - *]d, "bytes free"

        org SL_TEXT * $800
        rorg $F000
        include "galaxy_text.inc"       ; the names and syllables: the text reads them here
        include "text.inc"
        ECHO "slice 5, the words:", [$F800 - *]d, "bytes free"

        org SL_MARKET * $800
        rorg $F000
        include "market_tables.inc"
        include "market.inc"
        ECHO "slice 6, the market:", [$F800 - *]d, "bytes free"

        org SL_ORBIT * $800
        rorg $F000
        include "orbit_tables.inc"
        include "orbit.inc"
        include "port_pic.inc"          ; the port's picture: PicCol reads it here
        ECHO "slice 7, the orbit:", [$F800 - *]d, "bytes free"

        org SL_PORT * $800
        rorg $F000
        include "port.inc"
        ECHO "slice 8, the port:", [$F800 - *]d, "bytes free"

        org SL_JOBS * $800
        rorg $F000
        include "jobs.inc"
        ECHO "slice 9, the jobs:", [$F800 - *]d, "bytes free"

        org SL_JOBW * $800
        rorg $F000
        include "jobw.inc"
        ECHO "slice 10, the market worlds:", [$F800 - *]d, "bytes free"

        org SL_CHTEXT * $800
        rorg $F000
        include "chtext.inc"
        ECHO "slice 11, the chart's words:", [$F800 - *]d, "bytes free"

        org SL_PTEXT * $800
        rorg $F000
        include "ptext.inc"
        ECHO "slice 12, the port's words:", [$F800 - *]d, "bytes free"

        org SL_TITLE * $800
        rorg $F000
        include "title.inc"
        ECHO "slice 13, the title:", [$F800 - *]d, "bytes free"

        org SL_BRIDGE * $800
        rorg $F000
        include "bridge.inc"
        ECHO "slice 14, the bridge:", [$F800 - *]d, "bytes free"

        org (SL_BRIDGE + 1) * $800
        rorg $F000
        ds (SLICES - 2 - SL_BRIDGE) * $800, $FF

        SUBROUTINE              ; the kit's local labels start a scope of their own
        include "kit_fixed.inc"
