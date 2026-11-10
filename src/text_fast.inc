; Fast six-pixel text: four fixed phases, pre-shifted glyphs, no pixel shifts
; in the hot loop. Code and glyphs use fixed uncontended bank 2, even in locked 48K mode.
FONT_CACHE equ #a800
font_init:
    ld hl,font+1
    ld de,FONT_CACHE
    ld b,98
.glyph:
    DUP 7
        ld a,(hl)
        inc hl
        ld (de),a
        inc de
    EDUP
    xor a
    ld (de),a
    inc de
    inc hl
    djnz .glyph
    ld a,HIGH FONT_CACHE
.phase:
    ld h,a
    ld l,0
    add a,4
    ld d,a
    ld e,0
    push af
    ld b,98
.shift_glyph:
    DUP 8
        ld a,(hl)
        rrca
        rrca
        ld (de),a
        inc hl
        inc de
    EDUP
    djnz .shift_glyph
    pop af
    cp HIGH FONT_CACHE+12
    jr nz,.phase
    ret

; HL ASCIIZ, D character row, E even X. At most 42 characters, no clipping
; across the right screen edge; text_ptr returns the unprinted suffix.
text_at:
    push hl
    pop ix
    ld b,42
    ld a,e
    cp 2
    jr z,.capacity
    ld b,40
    cp 14
    jr z,.capacity
    ld a,250
    sub e
    jp c,fast_return
    ld b,0
.divide:
    inc b
    sub 6
    jr nc,.divide
.capacity:
    ld a,e
    and 6
    push af
    ld a,e
    srl a
    srl a
    srl a
    ld c,a
    ld a,(row_staging)
    or a
    jr z,.visible
    ld d,HIGH ROW_BUFFER+1
    ld e,c
    jr .ready
.visible:
    ld a,d
    and 7
    rrca
    rrca
    rrca
    add a,c
    ld e,a
    ld a,d
    and 24
    or #41
    ld d,a
.ready:
    pop af
    cp 2
    jp z,fast_phase2
    or a
    jp z,fast_phase0
    cp 6
    jp z,fast_phase6
    jp fast_phase4


fast_phase0:
    ld a,(ix+0)
    or a
    jp z,fast_return
    cp 32
    jr c,.replace
    cp 130
    jr c,.glyph
.replace:
    ld a,'?'
.glyph:
    inc ix
    sub 32
    ld l,a
    ld h,0
    DUP 3
        add hl,hl
    EDUP
    ld a,h
    add a,#a8
    ld h,a
    ex de,hl
    DUP 7
        ld a,(de)
        or (hl)
        ld (hl),a
        inc de
        inc h
    EDUP
    ld a,h
    sub 7
    ld h,a
    ex de,hl
    dec b
    jp nz,fast_phase6
    jp fast_return

fast_phase2:
    ld a,(ix+0)
    or a
    jp z,fast_return
    cp 32
    jr c,.replace
    cp 130
    jr c,.glyph
.replace:
    ld a,'?'
.glyph:
    inc ix
    sub 32
    ld l,a
    ld h,0
    DUP 3
        add hl,hl
    EDUP
    ld a,h
    add a,#ac
    ld h,a
    ex de,hl
    DUP 7
        ld a,(de)
        or (hl)
        ld (hl),a
        inc de
        inc h
    EDUP
    ld a,h
    sub 7
    ld h,a
    ex de,hl
    inc e
    dec b
    jp nz,fast_phase0
    jp fast_return

fast_phase4:
    ld a,(ix+0)
    or a
    jp z,fast_return
    cp 32
    jr c,.replace
    cp 130
    jr c,.glyph
.replace:
    ld a,'?'
.glyph:
    inc ix
    sub 32
    ld l,a
    ld h,0
    DUP 3
        add hl,hl
    EDUP
    ld a,h
    add a,#b0
    ld h,a
    ex de,hl
    DUP 7
        ld a,(de)
        ld c,a
        and #0f
        or (hl)
        ld (hl),a
        inc l
        ld a,c
        and #f0
        or (hl)
        ld (hl),a
        dec l
        inc de
        inc h
    EDUP
    ld a,h
    sub 7
    ld h,a
    ex de,hl
    inc e
    dec b
    jp nz,fast_phase2
    jp fast_return

fast_phase6:
    ld a,(ix+0)
    or a
    jp z,fast_return
    cp 32
    jr c,.replace
    cp 130
    jr c,.glyph
.replace:
    ld a,'?'
.glyph:
    inc ix
    sub 32
    ld l,a
    ld h,0
    DUP 3
        add hl,hl
    EDUP
    ld a,h
    add a,#b4
    ld h,a
    ex de,hl
    DUP 7
        ld a,(de)
        ld c,a
        and #03
        or (hl)
        ld (hl),a
        inc l
        ld a,c
        and #fc
        or (hl)
        ld (hl),a
        dec l
        inc de
        inc h
    EDUP
    ld a,h
    sub 7
    ld h,a
    ex de,hl
    inc e
    dec b
    jp nz,fast_phase4
    jp fast_return
fast_return:
    ld (text_ptr),ix
    ret
