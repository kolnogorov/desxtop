; Restore the directory just left, including its page. Remember its actual
; SFN from cwd before CHDIR ..; no depth-limited history or banked RAM needed.
prepare_parent_return:
    xor a
    ld (return_pending),a
    ld a,(hl)
    cp '.'
    ret nz
    inc hl
    ld a,(hl)
    cp '.'
    ret nz
    inc hl
    ld a,(hl)
    or a
    ret nz
    inc a
    ld (return_pending),a
    ld hl,path
    ld de,return_name
    ld b,12
.char:
    ld a,(hl)
    inc hl
    or a
    jr z,.end
    cp '/'
    jr nz,.copy
    ld a,(hl)
    or a
    jr z,.end ; esxDOS may include a trailing slash
    ld de,return_name
    ld b,12
    jr .char
.copy:
    ld c,a
    ld a,b
    or a
    jr z,.char
    ld a,c
    ld (de),a
    inc de
    dec b
    jr .char
.end:
    xor a
    ld (de),a
    ret

restore_parent_selection:
    ld a,(return_pending)
    or a
    ret z
.page:
    xor a
    ld (return_row),a
.row:
    ld a,(return_row)
    ld b,a
    ld a,(count)
    cp b
    jr z,.next
    ld l,b
    ld h,0
    DUP 5
        add hl,hl
    EDUP
    ld de,page
    add hl,de
    bit 4,(hl)
    jr z,.miss
    inc hl
    ld de,return_name
.compare:
    ld a,(de)
    call search_lower
    ld c,a
    ld a,(hl)
    call search_lower
    cp c
    jr nz,.miss
    or a
    jr z,.found
    inc hl
    inc de
    jr .compare
.miss:
    ld hl,return_row
    inc (hl)
    jr .row
.next:
    ld a,(count)
    cp ROWS
    jp nz,first_page ; removed/renamed entry: safe ordinary first page
    call read_entry
    jp c,set_error
    or a
    jp z,first_page
    call fill_page
    call advance_page
    call cache_save_next
    jr .page ; do not paint intermediate pages
.found:
    ld a,(return_row)
    ld (selection),a
    ret

return_pending: db 0
return_row: db 0
return_name: ds 13
