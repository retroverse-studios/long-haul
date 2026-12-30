; The variables of the report's page (code.inc, pack.inc, message.inc).
QST     ds 1                    ; what is being done: QS_WORDS on
QI      ds 1                    ; how far it has got
QK      ds 1                    ; the byte of the code, 0 to 195, or the block of the message
QB      ds 1                    ; its bits, as they go
QROW    ds 1                    ; the walk: the row of squares, from the bottom,
QS      ds 1                    ; 0 the right of its two columns, 1 the left,
QDIR    ds 1                    ; 0 up, 1 down,
PCHART  ds 1                    ; (the quadrants charted: where ScCountCharted leaves them)
QC      ds 1                    ; and which the right one is
QCNT    ds 1
QT      ds 1                    ; short-lived
QT2     ds 1
QF0     ds 2                    ; where the right column's fixed squares are listed,
QF1     ds 2                    ; and the left one's,
QM0     ds 1                    ; and the dot of each in its strip
QM1     ds 1
QLINE   ds 1                    ; the kernel's
QHOLD   ds 1
QBANK   ds 1                    ; the RAM bank, for RpWr
PKJ     ds 1                    ; the next byte of the report
PKSUM   ds 1                    ; the check, as the bytes go by,
PKEND   ds 1                    ; and where it goes
PKBUF   ds 1                    ; the report's byte being read, a bit at a time,
PKBITS  ds 1                    ; and the bits left in it
PKCAR   ds 1                    ; the low half of the last letter, at the top of the byte
PKLEN   ds 1                    ; letters after the address, with the #
PKACC   ds 1                    ; bits on their way to a byte. The 1 put in first comes out when it is full
QEC     ds 21                   ; the 20 bytes that correct a block, while they are worked out, and one more
; pack.inc's own, over QEC's: it is done with them before that begins
PTOT    = QEC                   ; 2 bytes: the bits of the stops,
PROOM   = QEC+2                 ; 2 bytes: and those there is room for
PNUM    = QEC+4                 ; how many stops the ring has,
PLIVE   = QEC+5                 ; how many will be sent,
PFIRST  = QEC+6                 ; and the place of the oldest
PLEVEL  = QEC+7                 ; what is left out (tools/report.py)
PTHR    = QEC+8                 ; 2 bytes: stops that made less than this go
PV      = QEC+10                ; 3 bytes: a number to be written, less by powers of two
PNEG    = QEC+13                ; bit 7: it was less than 0
PFLAG   = QEC+14                ; the stop's flags
PMOST   = QEC+15                ; the most a mantissa can be, and one more
PXP     = QEC+16                ; 2 bytes
        IF PCHART != schart
            ECHO "ScCountCharted leaves its count in schart"
            ERR
        ENDIF
rp      = mw                    ; the RAM byte in hand
RAM_QR  = 9                     ; RAM bank: the report's bytes from 0, and
MSG_PAGE = $F1                  ; from $100 the code's message, 156 bytes, and its correction, 40

QS_WORDS = 0                    ; the two lines of text
QS_COPY = 1                     ; the kernel and the empty code to the RAM (code.inc)
QS_CLOSE = 2                    ; the ledger as it is now (log.inc),
QS_CHART = 3                    ; the quadrants charted (scene.inc)
QS_INIT = 4                     ; the report (pack.inc, to QS_RECS): how the voyage ended, and how long it would be,
QS_COUNT = 5
QS_FIT  = 6                     ; made to fit,
QS_HEAD = 7                     ; and written: its first bytes,
QS_RECS = 8                     ; and the stops
QS_OPEN = 9                     ; its letters counted (message.inc),
QS_TEXT = 10                    ; the message
QS_FIX  = 11                    ; its correction
QS_WALK = 12                    ; the message's squares, a byte at a time (code.inc)
QS_DONE = 13
