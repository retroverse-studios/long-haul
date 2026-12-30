; ------------------------------------------------------------------ TIA audio
; Slice SL_AUDIO (24): pure 60Hz TIA 2-channel sound engine.
;   Channel 0: one-shot SFX triggered via `lda #SFX_* / FAR AudioPlay, SL_AUDIO`.
;   Channel 1: subtle ambient layer:
;     - ROOM_QUAD during jump (phase < P_CRUISE): warp engine hum -> flash -> wind-down
;     - ROOM_RINGS: a roar that rises to the flash
;     - ROOM_TITLE (tmode == 0): slow lonely deep-space ostinato
;     - everywhere else: silent
;
; State lives in BANK_EXT (RAM bank 6) above EXT_END so EXT_MUTE persists across
; New Game:
;   EXT_SFX_ID  = $018 (0 = idle, 1..10 = active SFX)
;   EXT_SFX_TMR = $019 (remaining frames)
;   EXT_MUTE    = $01A (0 = sound ON, 1 = sound OFF)
;
; AudioTick is called once per frame in Overscan (kit_fixed.inc) and runs in
; ~120-160 cycles (< 3 TIM64T ticks), never threatening scanline budget.

SFX_NONE    = 0
SFX_TICK    = 1                 ; crisp UI cursor / menu tick
SFX_TRADE   = 2                 ; rising 2-note trade / upgrade / job chime
SFX_DOCK    = 3                 ; warm 3-note docking arpeggio
SFX_WARP    = 4                 ; hyperspace jump ignition sweep
SFX_ALARM   = 5                 ; urgent 2-tone raider / emergency klaxon
SFX_BEACON  = 6                 ; resonant 4-note beacon ignition chord
SFX_ORRY    = 7                 ; 3-chirp ORRY telemetry / discovery motif
SFX_ERR     = 8                 ; low refusal / hull hit buzz
SFX_FANFARE = 9                 ; solemn 4-note ending cadence
SFX_SAVE    = 10                ; SaveKey data chirp + confirm chime

; AudioPlay: A = SFX_* id (1..10). Starts SFX on channel 0 (preserves tptr).
        SUBROUTINE
AudioPlay
        tax
        beq .done
        cpx #11
        bcs .done
        lda tptr                ; save caller's tptr (AudioPlay may be called mid-room)
        pha
        lda tptr+1
        pha
        lda #<(EXT_SFX_ID+$F400)
        sta tptr
        lda #>(EXT_SFX_ID+$F400)
        sta tptr+1
        ldy #0
        lda #BANK_EXT
        jsr BankWr              ; EXT_SFX_ID = X
        lda SfxDur,x
        tax
        iny
        lda #BANK_EXT
        jsr BankWr              ; EXT_SFX_TMR = duration
        pla
        sta tptr+1
        pla
        sta tptr
.done   rts

; AudioColdInit: zero EXT_SFX_ID, EXT_SFX_TMR, EXT_MUTE once at cold boot.
        SUBROUTINE
AudioColdInit
        lda #<(EXT_SFX_ID+$F400)
        sta tptr
        lda #>(EXT_SFX_ID+$F400)
        sta tptr+1
        ldy #0
        ldx #0
        lda #BANK_EXT
        jsr BankWr              ; EXT_SFX_ID = 0
        iny
        lda #BANK_EXT
        jsr BankWr              ; EXT_SFX_TMR = 0
        iny
        lda #BANK_EXT
        jsr BankWr              ; EXT_MUTE = 0 (Sound ON by default)
        lda #>(LH_OK+$F400)     ; and there is no voyage to report
        sta tptr+1
        lda #<(LH_OK+$F400)
        sta tptr
        tay
        lda #RAM_LGH
        jmp BankWr

; AudioTick: called once per frame in Overscan (after Work).
; Uses only scratch ZP (mw, tptr, t0).
        SUBROUTINE
AudioTick
        lda #<(EXT_SFX_ID+$F000)
        sta mw
        lda #>(EXT_SFX_ID+$F000)
        sta mw+1
        ldy #2                  ; EXT_MUTE
        lda #BANK_EXT
        jsr BankRd
        beq .unmuted
        lda #0
        sta AUDV0
        sta AUDV1
        rts

.unmuted
        ; --- Channel 0: one-shot SFX ---
        ldy #1                  ; EXT_SFX_TMR
        lda #BANK_EXT
        jsr BankRd
        beq .ch0off
        sta t0                  ; remaining frames (1..dur)
        sec
        sbc #1
        tax
        lda #<(EXT_SFX_ID+$F400)
        sta tptr
        lda #>(EXT_SFX_ID+$F400)
        sta tptr+1
        lda #BANK_EXT
        jsr BankWr              ; decrement timer
        ldy #0                  ; EXT_SFX_ID
        lda #BANK_EXT
        jsr BankRd
        tax
        beq .ch0off
        jsr .play0
        jmp .ch1
.ch0off lda #0
        sta AUDV0

        ; --- Channel 1: ambient layer ---
.ch1    lda clearing
        bne .ch1off
        lda room
        cmp #ROOM_QUAD
        beq .quad
        cmp #ROOM_TITLE
        beq .title
        cmp #ROOM_RINGS
        bne .ch1off
        jmp .rings
.ch1off lda #0
        sta AUDV1
        rts

.quad   lda phase               ; ROOM_QUAD: jump warp hum during phase 0..2
        cmp #P_CRUISE
        bcs .ch1off
        cmp #P_DEEP
        bne .qfl
        ; Deep space warp hum: gentle pulsing low drone
        lda #6
        sta AUDC1
        lda frame
        lsr
        lsr
        lsr
        and #3
        clc
        adc #22
        sta AUDF1
        lda #5
        sta AUDV1
        rts
.qfl    cmp #P_FLASH
        bne .qarr
        ; Hyperspace flash burst
        lda #8
        sta AUDC1
        lda #4
        sta AUDF1
        lda #8
        sta AUDV1
        rts
.qarr   ; Decelerating arrival wind-down (ptime 0..119)
        lda #6
        sta AUDC1
        lda ptime
        lsr
        lsr
        lsr
        clc
        adc #15
        sta AUDF1
        lda ptime
        lsr
        lsr
        lsr
        lsr
        lsr                     ; 0..3
        eor #3                  ; 3..0
        clc
        adc #1                  ; 4..1
        sta AUDV1
        rts

.title  lda tmode               ; ROOM_TITLE: lonely cosmic ostinato on main title only
        bne .ch1off
        lda frame
        and #$1F                ; 0..31 within each ~0.53s beat
        sta t0
        lda frame
        lsr
        lsr
        lsr
        lsr
        lsr                     ; step 0..7 (8-beat cycle, ~4.3s)
        and #7
        tax
        lda TitleNotes,x
        beq .ch1off
        sta AUDF1
        lda #4
        sta AUDC1
        lda t0
        cmp #20
        bcs .ch1off             ; brief breath between notes
        lsr
        lsr
        lsr                     ; 0..2
        eor #3                  ; 3..1 gentle decay
        sta AUDV1
        rts

.rings  lda #8                  ; ROOM_RINGS: a roar that rises to the flash
        sta AUDC1
        lda rtime
        cmp #RING_FRAMES
        bcs .rfl
        lsr
        lsr
        lsr
        lsr                     ; 0-9
        eor #$FF
        sec
        adc #28
        sta AUDF1
        lda rtime
        lsr
        lsr
        lsr
        lsr
        lsr
        lsr                     ; 0-2
        clc
        adc #4
        sta AUDV1
        rts
.rfl    lda #3
        sta AUDF1
        lda #RING_FRAMES+15     ; the flash: loud, and fading
        sec
        sbc rtime
        sta AUDV1
        rts

; .play0: X = SFX id (1..10), t0 = remaining frames (1..SfxDur[X]).
.play0  lda SfxHi-1,x
        pha
        lda SfxLo-1,x
        pha
        rts

SfxDur  .byte 0, 2, 12, 20, 16, 24, 32, 16, 10, 48, 18

SfxLo   .byte <[.s_tick-1], <[.s_trade-1], <[.s_dock-1], <[.s_warp-1], <[.s_alarm-1]
        .byte <[.s_beacon-1], <[.s_orry-1], <[.s_err-1], <[.s_fanf-1], <[.s_save-1]
SfxHi   .byte >[.s_tick-1], >[.s_trade-1], >[.s_dock-1], >[.s_warp-1], >[.s_alarm-1]
        .byte >[.s_beacon-1], >[.s_orry-1], >[.s_err-1], >[.s_fanf-1], >[.s_save-1]

; 1: SFX_TICK (2 frames)
.s_tick lda #12
        sta AUDC0
        lda #6
        sta AUDF0
        lda t0
        asl                     ; 4 -> 2
        sta AUDV0
        rts

; 2: SFX_TRADE (12 frames: rising 2-note chime)
.s_trade
        lda #12
        sta AUDC0
        lda t0
        cmp #7
        lda #15
        bcs .tr1
        lda #10
.tr1    sta AUDF0
        lda t0
        lsr
        cmp #6
        bcc .trv
        lda #6
.trv    sta AUDV0
        rts

; 3: SFX_DOCK (20 frames: warm 3-note arpeggio 24 -> 18 -> 12)
.s_dock lda #4
        sta AUDC0
        lda t0
        cmp #14
        bcs .dk0
        cmp #7
        bcs .dk1
        lda #12
        bne .dkf
.dk0    lda #24
        bne .dkf
.dk1    lda #18
.dkf    sta AUDF0
        lda t0
        lsr
        lsr
        clc
        adc #2
        sta AUDV0
        rts

; 4: SFX_WARP (16 frames: white-noise ignition sweep)
.s_warp lda #8
        sta AUDC0
        lda t0
        clc
        adc #8
        sta AUDF0
        lda t0
        lsr
        clc
        adc #1
        sta AUDV0
        rts

; 5: SFX_ALARM (24 frames: urgent 2-tone klaxon)
.s_alarm
        lda #4
        sta AUDC0
        lda t0
        and #4
        beq .al1
        lda #14
        bne .alf
.al1    lda #19
.alf    sta AUDF0
        lda #7
        sta AUDV0
        rts

; 6: SFX_BEACON (32 frames: resonant 4-note ascending chord)
.s_beacon
        lda #12
        sta AUDC0
        lda t0
        lsr
        lsr
        lsr                     ; 3..0
        tax
        lda BcnNotes,x
        sta AUDF0
        lda t0
        lsr
        lsr
        cmp #7
        bcc .bv
        lda #7
.bv     sta AUDV0
        rts

; 7: SFX_ORRY (16 frames: 3-chirp telemetry motif)
.s_orry lda #12
        sta AUDC0
        lda t0
        lsr
        lsr                     ; 3..0
        tax
        lda OrryNotes,x
        sta AUDF0
        lda #5
        sta AUDV0
        rts

; 8: SFX_ERR (10 frames: low refusal buzz)
.s_err  lda #6
        sta AUDC0
        lda t0
        cmp #5
        lda #26
        bcs .ef
        lda #30
.ef     sta AUDF0
        lda #5
        sta AUDV0
        rts

; 9: SFX_FANFARE (48 frames: solemn 4-note ending cadence)
.s_fanf lda #4
        sta AUDC0
        lda t0
        lsr
        lsr
        lsr
        lsr                     ; 2..0 (and 3 at t0=48)
        and #3
        tax
        lda FanfNotes,x
        sta AUDF0
        lda t0
        lsr
        lsr
        lsr
        clc
        adc #2
        cmp #8
        bcc .fv
        lda #7
.fv     sta AUDV0
        rts

; 10: SFX_SAVE (18 frames: crisp data chirp + confirm)
.s_save lda #12
        sta AUDC0
        lda t0
        lsr
        lsr                     ; 4..0
        and #3
        tax
        lda SaveNotes,x
        sta AUDF0
        lda #6
        sta AUDV0
        rts

TitleNotes .byte 29, 0, 21, 0, 24, 0, 19, 0
BcnNotes   .byte 10, 15, 21, 29         ; played index 3 -> 0 (29 -> 21 -> 15 -> 10)
OrryNotes  .byte 13, 8, 11, 14          ; played index 3 -> 0
FanfNotes  .byte 12, 15, 18, 24         ; played index 3 -> 0 (24 -> 18 -> 15 -> 12)
SaveNotes  .byte 8, 12, 6, 9            ; played index 3 -> 0
