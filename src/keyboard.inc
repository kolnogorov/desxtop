; Matrix scan. Unshifted letters/digits are always search text.
; CAPS SHIFT arrows navigate. CAPS+T is the theme command.
read_key:
    ld hl,key_matrix
    ld bc,#fefe
    ld d,8
.scan:
    in a,(c)
    cpl
    and 31
    ld (hl),a
    inc hl
    rlc b
    dec d
    jr nz,.scan
    ld a,(key_matrix)
    and 1
    ld (caps_down),a
    ld a,(key_matrix+6)
    and 1
    jr z,.break
    ld a,(caps_down)
    or a
    ld a,5
    ret z
    ld a,9
    ret
.break:
    ld a,(caps_down)
    or a
    jr z,.text
    ld a,(key_matrix+7)
    and 1
    ld a,7
    ret nz
    ld a,(key_matrix+2)
    and 16
    ld a,8
    ret nz
.navigation:
    ld a,(key_matrix+4)
    bit 0,a
    jr nz,.parent
    bit 3,a
    ld e,1
    jr nz,.direction
    bit 4,a
    ld e,2
    jr nz,.direction
    bit 2,a
    ld e,4
    jr nz,.direction
    ld a,(key_matrix+3)
    bit 4,a
    ld e,3
    jr nz,.direction
.text:
    ld hl,key_ascii
    ld a,(key_matrix+7)
    and 2
    jr z,.table
    ld hl,key_symbols
.table:
    ld de,key_matrix
    ld b,8
.row:
    ld a,(de)
    ld c,5
.bit:
    rrca
    jr nc,.next
    push af
    ld a,(hl)
    or a
    jr nz,.character
    pop af
.next:
    inc hl
    dec c
    jr nz,.bit
    inc de
    djnz .row
    xor a
    ret
.character:
    ld c,a
    pop af
    ld a,c
    cp ' '
    ret nz
    ld a,(search_active)
    or a
    ret z
    ld a,' '
    ret
.parent:
    ld a,6
    ret
.direction:
    ld a,e
    ret
key_ascii:
    db 0,'zxcv','asdfg','qwert','12345','09876','poiuy',0,'lkjh',' ',0,'mnb'
key_symbols:
    db 0,':',0,'?','/',0,0,0,0,0,0,0,0,'<','>','!@#$%','_)(',39,'&',34,';',0,']','[',0,'=+-^',' ',0,'.,*'
key_matrix: ds 8
    ASSERT key_symbols-key_ascii == 40
    ASSERT key_matrix-key_symbols == 40
caps_down: db 0
