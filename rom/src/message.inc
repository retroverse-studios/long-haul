; The report as the message of a QR code and its correction, in slice SL_MESS,
; for code.inc. tools/send.py makes the same message.
;
; First the page's address, the letters after it, six bits of the report each,
; and filler to 156 bytes. Then 20 bytes for each half of the message, from
; which a phone can mend squares it misreads.
        SUBROUTINE
MessWork
        ldx QST
        lda INTIM
        bmi .out
        cpx #QS_WALK            ; the rest is code.inc's, in the next picture-off part
        bcs .out
        cmp MsNeed-QS_OPEN,x
        bcc .out
        cpx #QS_TEXT
        bcc .open
        cpx #QS_FIX
        beq .fix
        jsr PkText
        jmp MessWork
.fix    jsr PkFix
        jmp MessWork
.open   jsr PkOpen
        jmp MessWork
.out    rts
MsNeed  .byte 10, 10, 24            ; the timer ticks for a piece of each kind: tests/test_report.py measures them

; ---------------------------------------------------------------- the message
; PkOpen: the report is all there. Its letters are counted, and the message is begun.
        SUBROUTINE
PkOpen  lda PKJ                 ; the check goes here. So many bytes and it make
        sta PKEND               ; four letters for every three, and two or three for what is over
        clc
        adc #1
        ldx #2                  ; the # and the game's letter
        sec
.three  sbc #3
        bcc .over
        inx
        inx
        inx
        inx
        bcs .three
.over   adc #3                  ; (carry clear) 0, 1 or 2 over
        beq .len
        inx
        inx
        cmp #2
        bcc .len
        inx
.len    stx PKLEN
        lda #PK_CHECK
        sta PKSUM
        lda #0
        sta QI
        sta PKJ
        sta PKBITS
        lda #$40                ; the mark of a piece of any letters, before their count
        sta PKCAR
        inc QST                 ; QS_TEXT
        rts

; PkText: the next byte. After the address, which is whole bytes, come four
; bits of a mark, so every letter has its halves in two bytes.
        SUBROUTINE
PkText  ldx QI
        cpx #PK_HEAD
        bcs .text
        lda PkHead,x
        jmp .put
.text   txa
        sbc #PK_HEAD            ; carry is set
        bne .notlen
        lda PKLEN
        bne .letter
.notlen cmp #2
        bcc .hash
        beq .game
        cmp PKLEN
        beq .bits
        bcc .bits
        sbc #1                  ; carry is set
        cmp PKLEN
        beq .last
        sbc PKLEN               ; filler, two bytes by turns: carry is set, and this is 1 for the first
        lsr
        lda #$EC
        bcs .put
        lda #$11
        bne .put
.last   lda #0                  ; four noughts end it
        beq .letter
.hash   lda #"#"
        bne .letter
.game   lda #PK_GAME
        bne .letter
.bits   lda #6                  ; six bits of the report
        sta QCNT
        lda #0
        sta QT
.bit    dec PKBITS
        bpl .have
        jsr PkNext
        sta PKBUF
        lda #7
        sta PKBITS
.have   asl PKBUF
        rol QT
        dec QCNT
        bne .bit
        ldx QT
        lda PkSafe,x
.letter tax
        lsr
        lsr
        lsr
        lsr
        ora PKCAR
        sta QT
        txa
        asl
        asl
        asl
        asl
        sta PKCAR
        lda QT
.put    pha
        lda QI
        jsr PkMsg
        pla
        jsr MsgWr
        inc QI
        lda QI
        cmp #2*QR_BLOCK
        bcc .out
        lda #0
        sta QI
        sta QK
        inc QST                 ; QS_FIX
.out    rts

; PkNext: the report's next byte, then the check, then noughts.
PkNext  ldx PKJ
        inc PKJ
        cpx PKEND
        beq .check
        bcs .nought
        txa
        jsr MsRep
        jsr MsRd
        tax
        clc
        adc PKSUM
        sta PKSUM
        txa
        rts
.check  lda PKSUM
        rts
.nought lda #0
        rts

; MsRep: rp, X and Y on byte A of the report, for MsRd.
MsRep   sta rp
        lda #>$F000
        sta rp+1
        ldx #RAM_QR
        ldy #0
        rts

; PkMsg: rp on byte A of the message. MsgRd: A = it. MsgWr: A to it.
PkMsg   sta rp
        lda #MSG_PAGE
        sta rp+1
        rts
MsgRd   ldx #RAM_QR
        ldy #0
        jmp MsRd
MsgWr   ldx #RAM_QR
        ldy #0
        jmp MsWr
        RPRDWR Ms

; ---------------------------------------------------------------- the correction
; PkFix: one byte of the message into QEC, or, after a block's last, QEC to
; the RAM. Reed and Solomon's sum: what falls off the top, with the byte,
; times each number of QGen, is added in, all in the field of 256 numbers
; where adding is eor and multiplying is adding logarithms.
        SUBROUTINE
PkFix   ldx QI
        bne .on
        lda #0
        ldx #QR_EC-1
.c      sta QEC,x
        dex
        bpl .c
        ldx QI
.on     cpx #QR_BLOCK
        bcs .keep
        txa
        ldx QK
        beq .a
        adc #QR_BLOCK           ; carry is clear
.a      jsr PkMsg
        jsr MsgRd
        inc QI
        eor QEC
        beq .shift
        tax
        lda QLog,x
        sta QT
        ldx #0
.r      lda QT
        clc
        adc QGen,x
        adc #0                  ; less 255, if it is over
        tay
        lda QExp,y
        cpx #QR_EC-1
        beq .top
        eor QEC+1,x
        sta QEC,x
        inx
        bne .r
.shift  ldx #0
.s      lda QEC+1,x
        sta QEC,x
        inx
        cpx #QR_EC-1
        bne .s
        lda #0
.top    sta QEC,x
        rts
.keep   lda QI                  ; QEC to the RAM, half of it a piece
        inc QI
        sec
        sbc #QR_BLOCK
        tax
        lda QEC,x
        pha
        txa
        ldx QK
        beq .b
        clc
        adc #QR_EC
.b      clc
        adc #2*QR_BLOCK
        jsr PkMsg
        pla
        jsr MsgWr
        lda QI
        cmp #QR_BLOCK+QR_EC/2
        beq .out
        cmp #QR_BLOCK+QR_EC
        bne .keep
        lda #0
        sta QI
        inc QK
        lda QK
        cmp #2
        bcc .out
        lda #0                  ; the walk starts at the bottom right, going up
        sta QK
        sta QCNT
        sta QROW
        sta QS
        sta QDIR
        lda #QR_N-1
        sta QC
        inc QST                 ; QS_WALK
.out    rts

        PK_TABLE
        ALIGN 256
        QR_SUMS_TABLE

        ECHO "the message:", [$F7F9 - *]d, "bytes free"
        ds [$F7F9 - *], $FF
MsHop   sta curslice            ; to slice A: the three slices of the code's page have this at one address
        sta $3F
        jmp MessWork
        SUBROUTINE
