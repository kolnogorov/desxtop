; Build all colour attributes off-screen. Bitmap and selected name stay put.
recolor_theme:
    call apply_theme
    ld hl,ROW_BUFFER
    ld de,ROW_BUFFER+1
    ld bc,767
    ld a,(color_normal)
    ld (hl),a
    ldir
    ld hl,ROW_BUFFER
    ld a,(color_bar)
    ld b,32
    call fill_attr
    ld de,ROW_BUFFER+26
    call stripe_attributes
    ld hl,ROW_BUFFER+3*32
    call selection_attrs
    ld a,(color_detail)
    ld b,64
    call fill_attr
    ld a,(color_status)
    ld b,32
    call fill_attr
    ld a,(color_help)
    ld b,32
    call fill_attr
theme_commit:
    ld hl,ROW_BUFFER
    ld de,#5800
    ld bc,768
    ldir
    ld a,(footer_dirty)
    or a
    ret z
    xor a
    ld (footer_dirty),a
    call current_help
    ld de,23*256+2
    jp replace_text_row

; HL destination attributes of first file row (screen or RAM buffer).
selection_attrs:
    ld de,page
    ld c,0
.row:
    push bc
    ld a,(count)
    cp c
    jr z,.blank
    jr c,.blank
    ld a,(selection)
    cp c
    jr z,.selected
    ld a,(de)
    and 16
    ld a,(color_normal)
    jr z,.color
    ld a,(color_directory)
    jr .color
.blank:
    ld a,(color_normal)
    jr .color
.selected:
    ld a,(color_selected)
.color:
    ld b,32
    call fill_attr
    ex de,hl
    ld bc,RECORD
    add hl,bc
    ex de,hl
    pop bc
    inc c
    ld a,c
    cp ROWS
    jr nz,.row
    jp empty_attrs

; Alternating bitmap masks: the blue outside at the right is INK, not PAPER.
stripe_attributes:
    push de
    ld hl,stripe_attrs
    ld bc,5
    ldir
    pop hl
    ld a,(theme)
    or a
    ret nz
    ld (hl),#4a ; red on blue at the left edge
    inc hl
    inc hl
    inc hl
    inc hl
    ld (hl),#69 ; blue on cyan at the right edge
    ret
