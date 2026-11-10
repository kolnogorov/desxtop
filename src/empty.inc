; A completed empty search is a status card, never a selectable file row.
; Z means the card is visible. Pending/failed scans do not claim no matches.
empty_visible:
    ld a,(count)
    or a
    ret nz
    ld a,(search_active)
    dec a
    ret nz
    ld a,(search_exhausted)
    dec a
    ret nz
    ld a,(search_running)
    ld b,a
    ld a,(search_pending)
    or b
    ret

; HL is the attribute address after the list (row 20), screen or RAM buffer.
empty_attrs:
    push hl
    call empty_visible
    jr nz,.done
    ld de,-11*32+3
    add hl,de
    ld c,4
.row:
    ld a,(color_detail)
    ld b,26
    call fill_attr
    ld de,6
    add hl,de
    dec c
    jr nz,.row
.done:
    pop hl
    ret

paint_empty:
    call empty_visible
    ret nz
    ld hl,empty_lines
    ld a,9
.row:
    push af
    push hl
    ld d,a
    call row_begin
    pop hl
    pop af
    push af
    ld d,a
    ld e,32
    call text_at
    call row_commit
    ld hl,(text_ptr)
    inc hl
    pop af
    inc a
    cp 13
    jr nz,.row
    ret
empty_lines:
    db 0
    db '        No matches found        ',0
    db '   Edit search or press BREAK   ',0
    db 0
