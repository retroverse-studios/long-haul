; ------------------------------------------------------------------ SaveKey / AtariVox
; Slice SL_SAVE (25): Port 2 24LC256 I2C EEPROM driver for Long Haul.
;
; Hardware interface (Atari 2600/7800 Port 2 & Stella `-rc savekey`):
;   SWCHA ($0280) output latch kept at $00; open-drain lines driven via SWACNT ($0281):
;     Bit 2 ($04) = SDA (Right Port Left / Pin 3)
;     Bit 3 ($08) = SCL (Right Port Right / Pin 4)
;     Bits 4..7   = Left Joystick (always 0 = input)
;     Bits 0..1   = AtariVox SpeakJet (always 0 = input)
;
; EEPROM slot: $3100..$317F (128 bytes = two aligned 64-byte pages; distinct from
; Last Spur's $3000..$309F so both cartridges coexist on one physical SaveKey).
;
; Staging layout in BANK_EXT EXT_SK_BUF ($100..$17F), processed in 8 chunks of 16 B:
;   $00..$03 : "LH1!" magic
;   $04..$0B : 8 ZP bytes (seed lo/hi, shipx, shipy, fuel, day lo/hi, ovl)
;   $0C..$23 : 24 bytes SHIP (RAM bank 3 $60..$77)
;   $24..$43 : 32 bytes CHARTED (RAM bank 3 $00..$1F)
;   $44..$61 : 30 bytes JOBS (RAM bank 3 $C0..$DD)
;   $62..$64 : JB_UNITS ($FA), JB_AVAIL ($FB), LIT ($FE)
;   $65..$67 : 3 bytes DISCOVERED (BANK_EXT $000..$002)
;   $68..$6A : 3 bytes EXT_VISITED (BANK_EXT $014..$016)
;   $6B..$7E : 0 (reserved)
;   $7F      : rotl-xor checksum of $00..$7E (seeded with $5A)
;
; Every routine finishes in <= 1,800 cycles (< 29 TIM64T ticks) to lock 262 scanlines.

SK_ADDR_HI      = $31
SK_ADDR_LO      = $00
SK_DEV_WR       = $A0           ; 24LC256 I2C Write control byte
SK_DEV_RD       = $A1           ; 24LC256 I2C Read control byte

BUS_H_H         = $00           ; SCL=H, SDA=H (idle / released)
BUS_H_L         = $04           ; SCL=H, SDA=L (Start / Stop)
BUS_L_H         = $08           ; SCL=L, SDA=H (clock low, release SDA)
BUS_L_L         = $0C           ; SCL=L, SDA=L (clock low, drive SDA low)

; ================================================================== Low-Level I2C Bit-Bang
        SUBROUTINE
I2cStart
        lda #0
        sta SWCHA
        lda #BUS_H_H
        sta SWACNT
        lda #BUS_H_L            ; SDA 1->0 while SCL=1 = START
        sta SWACNT
        lda #BUS_L_L            ; SCL 1->0
        sta SWACNT
        rts

        SUBROUTINE
I2cStop
        lda #BUS_L_L
        sta SWACNT
        lda #BUS_H_L            ; SCL 0->1 while SDA=0
        sta SWACNT
        lda #BUS_H_H            ; SDA 0->1 while SCL=1 = STOP
        sta SWACNT
        rts

; I2cTxByte: sends A (MSB first). Carry=0 on ACK, Carry=1 on NACK. Preserves Y.
        SUBROUTINE
I2cTxByte
        sta r0
        ldx #8
.bit    asl r0
        bcc .s0
        lda #BUS_L_H
        sta SWACNT
        lda #BUS_H_H
        sta SWACNT
        lda #BUS_L_H
        sta SWACNT
        jmp .nx
.s0     lda #BUS_L_L
        sta SWACNT
        lda #BUS_H_L
        sta SWACNT
        lda #BUS_L_L
        sta SWACNT
.nx     dex
        bne .bit
        lda #BUS_L_H
        sta SWACNT
        lda #BUS_H_H
        sta SWACNT
        lda SWCHA
        and #$04
        cmp #$04                ; C=0 ACK, C=1 NACK
        lda #BUS_L_H            ; preserves Carry
        sta SWACNT
        rts

; I2cRxByte: reads 1 byte from slave. A=0 sends ACK, A!=0 sends NACK. Preserves Y.
        SUBROUTINE
I2cRxByte
        sta r1
        lda #BUS_L_H
        sta SWACNT
        lda #0
        sta r0
        ldx #8
.bit    lda #BUS_H_H
        sta SWACNT
        lda SWCHA
        and #$04
        cmp #$04
        rol r0
        lda #BUS_L_H
        sta SWACNT
        dex
        bne .bit
        lda r1
        bne .nack
        lda #BUS_L_L            ; ACK
        sta SWACNT
        lda #BUS_H_L
        sta SWACNT
        lda #BUS_L_L
        sta SWACNT
        lda #BUS_L_H
        sta SWACNT
        lda r0
        rts
.nack   lda #BUS_L_H            ; NACK
        sta SWACNT
        lda #BUS_H_H
        sta SWACNT
        lda #BUS_L_H
        sta SWACNT
        lda r0
        rts

; SkProbe: Carry CLEAR if a SaveKey / AtariVox answers at $A0, Carry SET if absent.
        SUBROUTINE
SkProbe
        jsr I2cStart
        lda #SK_DEV_WR
        jsr I2cTxByte
        jmp I2cStop             ; preserves Carry

; ================================================================== Staging Buffer Helpers
; SkBufRd: Y = 0..127 -> A = BANK_EXT[EXT_SK_BUF + Y]. Preserves X and Y.
        SUBROUTINE
SkBufRd lda #<(EXT_SK_BUF+$F000)
        sta mw
        lda #>(EXT_SK_BUF+$F000)
        sta mw+1
        lda #BANK_EXT
        jmp BankRd

; SkBufWr: Y = 0..127, A = byte -> BANK_EXT[EXT_SK_BUF + Y] = A. Preserves A and Y.
        SUBROUTINE
SkBufWr pha
        tax
        lda #<(EXT_SK_BUF+$F400)
        sta tptr
        lda #>(EXT_SK_BUF+$F400)
        sta tptr+1
        lda #BANK_EXT
        jsr BankWr
        pla
        rts

; ================================================================== 4-Byte Block I/O
; SkWriteBlock: A = block (0..31). Writes 4 bytes to EEPROM $3100 + A*4.
; Returns A = 0 (OK) or A = 1 (NACK / error). Runs in <= 1,600 cycles.
        SUBROUTINE
SkWriteBlock
        asl
        asl
        sta r2
        jsr I2cStart
        lda #SK_DEV_WR
        jsr I2cTxByte
        bcs .err
        lda #SK_ADDR_HI
        jsr I2cTxByte
        bcs .err
        lda r2
        clc
        adc #SK_ADDR_LO
        jsr I2cTxByte
        bcs .err
        ldy r2
        lda #4
        sta t0
.wlp    jsr SkBufRd
        jsr I2cTxByte
        bcs .err
        iny
        dec t0
        bne .wlp
        jsr I2cStop
        lda #0
        rts
.err    jsr I2cStop
        lda #1
        rts

; SkReadBlock: A = block (0..31). Reads 4 bytes from EEPROM $3100 + A*4 into EXT_SK_BUF.
; Returns A = 0 (OK) or A = 1 (NACK / error). Runs in <= 1,750 cycles.
        SUBROUTINE
SkReadBlock
        asl
        asl
        sta r2
        jsr I2cStart
        lda #SK_DEV_WR
        jsr I2cTxByte
        bcs .err
        lda #SK_ADDR_HI
        jsr I2cTxByte
        bcs .err
        lda r2
        clc
        adc #SK_ADDR_LO
        jsr I2cTxByte
        bcs .err
        jsr I2cStart            ; repeated start for read
        lda #SK_DEV_RD
        jsr I2cTxByte
        bcs .err
        ldy r2
        lda #4
        sta t0
.rlp    lda t0
        cmp #1
        beq .last
        lda #0                  ; ACK
        beq .rx
.last   lda #1                  ; NACK on 4th byte
.rx     jsr I2cRxByte
        jsr SkBufWr
        iny
        dec t0
        bne .rlp
        jsr I2cStop
        lda #0
        rts
.err    jsr I2cStop
        lda #1
        rts

; ================================================================== Pack / Verify / Unpack (8x16 B)
SkMagic .byte "LH1!"
SkExtraOff .byte JB_UNITS-SHIP, JB_AVAIL-SHIP, LIT-SHIP

; SkPutChk: write A to EXT_SK_BUF[Y] and fold A into rotl-xor checksum in ga.
        SUBROUTINE
SkPutChk
        jsr SkBufWr
        sta r1
        lda ga
        cmp #$80
        rol
        eor r1
        sta ga
        rts

; SkGetByte: fetch save-byte at buffer index Y (0..126) from live ZP/RAM -> A. Preserves Y.
        SUBROUTINE
SkGetByte
        cpy #4
        bcs .g1
        lda SkMagic,y
        rts
.g1     cpy #12
        bcs .g2
        lda SkZpOff-4,y
        tax
        lda seed,x
        rts
.g2     cpy #$24                ; $0C..$23: SHIP[0..23]
        bcs .g3
        tya
        pha
        sec
        sbc #$0C
        tay
        jsr StGet
        sta r0
        pla
        tay
        lda r0
        rts
.g3     cpy #$44                ; $24..$43: CHARTED[0..31]
        bcs .g4
        tya
        pha
        sec
        sbc #$24
        tay
        lda #<(CHARTED+$F000)
        sta mw
        lda #>(CHARTED+$F000)
        sta mw+1
        jsr StRead
        sta r0
        pla
        tay
        lda r0
        rts
.g4     cpy #$62                ; $44..$61: JOBS[0..29]
        bcs .g5
        tya
        pha
        clc
        adc #[JOBS-SHIP]-$44
        tay
        jsr StGet
        sta r0
        pla
        tay
        lda r0
        rts
.g5     cpy #$65                ; $62..$64: JB_UNITS, JB_AVAIL, LIT
        bcs .g6
        tya
        pha
        lda SkExtraOff-$62,y
        tay
        jsr StGet
        sta r0
        pla
        tay
        lda r0
        rts
.g6     cpy #$68                ; $65..$67: DISCOVERED[0..2]
        bcs .g7
        tya
        pha
        sec
        sbc #$65
        tay
        lda #<(DISCOVERED+$F000)
        sta mw
        lda #>(DISCOVERED+$F000)
        sta mw+1
        lda #BANK_EXT
        jsr BankRd
        sta r0
        pla
        tay
        lda r0
        rts
.g7     cpy #$6B                ; $68..$6A: EXT_VISITED[0..2]
        bcs .gz
        tya
        pha
        sec
        sbc #$68
        tay
        lda #<(EXT_VISITED+$F000)
        sta mw
        lda #>(EXT_VISITED+$F000)
        sta mw+1
        lda #BANK_EXT
        jsr BankRd
        sta r0
        pla
        tay
        lda r0
        rts
.gz     lda #0
        rts

; Offsets from `seed` for the 8 saved ZP bytes: seed(0,1), shipx(2), shipy(3), fuel(6), day(7,8), ovl(9)
SkZpOff .byte 0, 1, shipx-seed, shipy-seed, fuel-seed, day-seed, day+1-seed, ovl-seed

; SkPackChunk: A = chunk (0..7, 16 bytes each), X = running checksum.
; Returns updated checksum in X. Runs in <= 1,700 cycles.
        SUBROUTINE
SkPackChunk
        stx ga
        cmp #0
        bne .go
        ldx #$5A
        stx ga
.go     asl
        asl
        asl
        asl
        tay                     ; Y = chunk * 16 (0, 16 .. 112)
        lda #16
        sta t0
.lp     cpy #$7F
        beq .chk
        jsr SkGetByte
        jsr SkPutChk
        iny
        dec t0
        bne .lp
        ldx ga
        rts
.chk    lda ga
        jsr SkBufWr
        ldx ga
        rts

; SkVerifyChunk: A = chunk (0..7, 16 bytes each), X = running checksum.
; Returns A = 0 (OK) or A = 1 (invalid/blank), updated checksum in X.
        SUBROUTINE
SkVerifyChunk
        stx ga
        sta r2
        cmp #0
        bne .run
        lda #$5A
        sta ga
        ldy #0
.vm     jsr SkBufRd
        cmp SkMagic,y
        bne .bad
        iny
        cpy #4
        bne .vm
        ; Verify seed != 0
        ldy #4
        jsr SkBufRd
        sta r0
        iny
        jsr SkBufRd
        ora r0
        beq .bad
        ; Verify shipx < 16 and shipy < 16
        ldy #6
        jsr SkBufRd
        cmp #16
        bcs .bad
        iny
        jsr SkBufRd
        cmp #16
        bcs .bad
.run    lda r2
        asl
        asl
        asl
        asl
        tay
        lda #16
        sta t0
.lp     cpy #$7F
        beq .end
        jsr SkBufRd
        sta r1
        lda ga
        cmp #$80
        rol
        eor r1
        sta ga
        iny
        dec t0
        bne .lp
        ldx ga
        lda #0
        rts
.end    jsr SkBufRd
        cmp ga
        bne .bad
        ldx ga
        lda #0
        rts
.bad    ldx ga
        lda #1
        rts

; SkPutByte: write byte A (in r0) from buffer index Y (4..$6A) back into live ZP/RAM.
        SUBROUTINE
SkPutByte
        sta r0
        cpy #4
        bcs .p1
        rts
.p1     cpy #12
        bcs .p2
        lda SkZpOff-4,y
        tax
        lda r0
        sta seed,x
        rts
.p2     cpy #$24                ; $0C..$23: SHIP[0..23]
        bcs .p3
        tya
        pha
        sec
        sbc #$0C
        tay
        lda r0
        jsr StPut
        pla
        tay
        rts
.p3     cpy #$44                ; $24..$43: CHARTED[0..31]
        bcs .p4
        tya
        pha
        sec
        sbc #$24
        tay
        lda #<(CHARTED+$F400)
        sta tptr
        lda #>(CHARTED+$F400)
        sta tptr+1
        ldx r0
        lda #STATE
        jsr BankWr
        pla
        tay
        rts
.p4     cpy #$62                ; $44..$61: JOBS[0..29]
        bcs .p5
        tya
        pha
        clc
        adc #[JOBS-SHIP]-$44
        tay
        lda r0
        jsr StPut
        pla
        tay
        rts
.p5     cpy #$65                ; $62..$64: JB_UNITS, JB_AVAIL, LIT
        bcs .p6
        tya
        pha
        lda SkExtraOff-$62,y
        tay
        lda r0
        jsr StPut
        pla
        tay
        rts
.p6     cpy #$68                ; $65..$67: DISCOVERED[0..2]
        bcs .p7
        tya
        pha
        sec
        sbc #$65
        tay
        lda #<(DISCOVERED+$F400)
        sta tptr
        lda #>(DISCOVERED+$F400)
        sta tptr+1
        ldx r0
        lda #BANK_EXT
        jsr BankWr
        pla
        tay
        rts
.p7     cpy #$6B                ; $68..$6A: EXT_VISITED[0..2]
        bcs .done
        tya
        pha
        sec
        sbc #$68
        tay
        lda #<(EXT_VISITED+$F400)
        sta tptr
        lda #>(EXT_VISITED+$F400)
        sta tptr+1
        ldx r0
        lda #BANK_EXT
        jsr BankWr
        pla
        tay
.done   rts

; SkUnpackChunk: A = 0 calls StClear in its own frame; A = 1..8 unpacks chunks 0..7 (16 B each).
; Chunk 7 (A = 8) finishes setup (curx/cury, ovl&3, SH_DOCK=$FF, hasgame=1, newgame=$FE).
        SUBROUTINE
SkUnpackChunk
        cmp #0
        bne .go
        jmp StClear             ; clears IMPACTS, TAKEN_P=$FFFF, GAL_PORTMAP, BANK_EXT < EXT_END
.go     sec
        sbc #1
        sta r2
        asl
        asl
        asl
        asl
        tay
        lda #16
        sta t0
.lp     jsr SkBufRd
        jsr SkPutByte
        iny
        dec t0
        bne .lp
        lda r2
        cmp #7
        bne .x
        lda shipx
        sta curx
        lda shipy
        sta cury
        lda ovl
        and #3
        sta ovl
        ldy #SH_DOCK
        lda #$FF
        jsr StPut
        lda #1
        sta hasgame
        lda #$FE                ; tell ChartInit to rebuild BANK_GAL/NAMES for loaded seed!
        sta newgame
.x      rts
