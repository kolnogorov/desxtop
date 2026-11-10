    DEVICE ZXSPECTRUM128
    ORG #6000
    INCLUDE "esxdos.inc"
ROWS equ 17
RECORD equ 32

entry:
    di
    ld (caller_sp),sp
    ld sp,#7ff0
    ld (result_path),hl
    ld a,b
    ld (last_error),a
    xor a
    out (#fe),a
    ld (dir_valid),a
    ld (last_key),a
    ld (selection),a
    ld (row_staging),a
    ld (footer_dirty),a
    ld (search_active),a
    ld (search_running),a
    ld (search_pending),a
    ld (raw_yield_enabled),a
    inc a ; Classic unless a saved preference overrides it
    ld (theme),a
    ld hl,fast_source
    ld de,FAST_CODE
    ld bc,fast_end-FAST_CODE
    ldir
    call paging_probe
    call font_init
    call load_theme
    call first_page
    call paint
    ld a,(last_error)
    or a
    call nz,show_error
main_loop:
    call search_tick
    call read_key
key_dispatch:
    ld b,a
    ld a,(last_key)
    cp b
    jr nz,.new
    ld a,b
    or a
    jr z,.delay
    cp 8
    jr z,.delay ; theme changes once per press, never autorepeats SD writes
    cp 6
    jr nz,.repeat
    ld a,(search_active)
    or a
    jr z,.delay ; require release after cancelling a filter / going up
.repeat:
    ld a,(key_delay)
    dec a
    ld (key_delay),a
    jr nz,.delay
    ld a,2
    ld (key_delay),a
    jr .act
.new:
    ld a,b
    ld (last_key),a
    ld a,12
    ld (key_delay),a
.act:
    ld a,b
    or a
    jr z,.delay
    cp 32
    jp nc,search_char
    cp 7
    jp z,search_cancel
    cp 9
    jp z,search_parent
    cp 8
    jp z,toggle_theme
    cp 1
    call z,cursor_up
    ld a,(last_key)
    cp 2
    call z,cursor_down
    ld a,(last_key)
    cp 3
    call z,home_previous
    ld a,(last_key)
    cp 4
    call z,end_next
    ld a,(last_key)
    cp 5
    jp z,activate
    cp 6
    jp z,search_delete
.delay:
    ld bc,2000
.wait:
    dec bc
    ld a,b
    or c
    jr nz,.wait
    jp main_loop

return_browser:
    ld sp,(caller_sp)
    ret

close_dir:
    ld a,(dir_valid)
    or a
    ret z
    xor a
    ld (dir_valid),a
    ld a,(dir_handle)
    ESX ESX_CLOSE
    ret
open_dir:
    call close_dir
    ld a,ESX_CURRENT
    ld hl,path
    ESX ESX_GETCWD
    ret c
    ld a,ESX_CURRENT
    ld hl,path
    ld b,0
    ESX ESX_OPENDIR
    ret c
    ld (dir_handle),a
    ld a,1
    ld (dir_valid),a
    jp raw_open
first_page:
    call cache_reset
    xor a
    ld (page_number),a
    ld (page_number+1),a
    ld (page_number+2),a
    ld (page_number+3),a
    ld (selection),a
    ld (count),a
    call open_dir
    jp c,set_error
    call cache_save_zero
    call read_entry
    jp c,set_error
    or a
    ret z
    call fill_page
    jp cache_save_next

; CF = I/O failure. A=0 EOF, A!=0 entry. Skip '.' only, preserve '..'.
read_entry:
    jp raw_entry
fill_page:
    xor a
    ld (count),a
    ld (selection),a
    ld hl,page
    ld (dest),hl
.copy:
    ld a,(count)
    add a,HIGH LFN_PAGE
    ld d,a
    ld e,0
    ld hl,LONGNAME
    ld bc,256
    ldir
    ld hl,dirent
    ld de,(dest)
    ld bc,RECORD
    ldir
    ld (dest),de
    ld a,(count)
    inc a
    ld (count),a
    cp ROWS
    ret z
    call read_entry
    jp c,set_error
    or a
    ret z
    jr .copy
home_previous:
    ld a,(selection)
    or a
    jp z,previous_page
    xor a
    ld (selection),a
    jp paint_selection
end_next:
    ld a,(count)
    or a
    ret z
    dec a
    ld b,a
    ld a,(selection)
    cp b
    jp z,next_page
    ld a,b
    ld (selection),a
    jp paint_selection
next_page:
    ld a,(search_active)
    or a
    jp nz,search_next_page
    ld a,(dir_valid)
    or a
    ret z
    ld a,(count)
    cp ROWS
    ret nz
    call read_entry
    jp c,show_error
    or a
    ret z
    call fill_page
    call advance_page
    jp paint_page
advance_page:
    ld hl,page_number
    inc (hl)
    jr nz,.done
    inc hl
    inc (hl)
    jr nz,.done
    inc hl
    inc (hl)
    jr nz,.done
    inc hl
    inc (hl)
.done:
    ret
previous_page:
    ld a,(search_active)
    or a
    jp nz,search_previous
    ld hl,page_number
    ld a,(hl)
    inc hl
    or (hl)
    inc hl
    or (hl)
    inc hl
    or (hl)
    ret z
    ld hl,page_number
.borrow:
    dec (hl)
    ld a,(hl)
    cp #ff
    jr nz,.rewind
    inc hl
    jr .borrow
.rewind:
    call cache_restore
    jp c,show_error
    or a
    jr nz,.read
    call open_dir
    jp c,show_error
    call cache_save_zero
    ld hl,page_number
    ld de,skip_pages
    ld bc,4
    ldir
.skip_page:
    ld hl,skip_pages
    ld a,(hl)
    inc hl
    or (hl)
    inc hl
    or (hl)
    inc hl
    or (hl)
    jr z,.read
    ld b,ROWS
.skip_entry:
    push bc
    call read_entry
    pop bc
    jp c,show_error
    or a
    jp z,paint_page
    djnz .skip_entry
    call cache_walk_next
    ld hl,skip_pages
.skip_borrow:
    dec (hl)
    ld a,(hl)
    cp #ff
    jr nz,.skip_page
    inc hl
    jr .skip_borrow
.read:
    call read_entry
    jp c,show_error
    or a
    jp z,paint_page
    call fill_page
    jp paint_page

cursor_up:
    ld a,(selection)
    or a
    jr nz,.inside
    ld hl,page_number
    ld a,(hl)
    inc hl
    or (hl)
    inc hl
    or (hl)
    inc hl
    or (hl)
    ret z
    ld a,(search_active)
    or a
    jr z,.ordinary
    ld a,1
    ld (search_select_end),a
    jp search_previous
.ordinary:
    call previous_page
    ld a,(count)
    or a
    ret z
    dec a
    ld (selection),a
    jp paint_selection
.inside:
    dec a
    ld (selection),a
    jp paint_selection
cursor_down:
    ld a,(selection)
    inc a
    ld b,a
    ld a,(count)
    cp b
    jp z,next_page
    ret c
    ld a,b
    ld (selection),a
    jp paint_selection

selected_entry:
    ld a,(selection)
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld de,page
    add hl,de
    ret
activate:
    ld a,(search_pending)
    or a
    jp nz,main_loop
    ld a,(count)
    or a
    jp z,main_loop
    call selected_entry
    bit 4,(hl)
    jr z,.file
    inc hl
    jp change_dir
.file:
    inc hl
    push hl
    call supported_file
    pop hl
    jr nc,.supported
    ld hl,formats_text
    ld de,21*256+2
    call replace_text_row
    jp main_loop
.supported:
    ld de,(result_path)
    ld bc,13
    ldir
    call close_dir
    ld a,1
    jp return_browser
supported_file:
    ld b,0
.end:
    ld a,(hl)
    or a
    jr z,.ext
    inc hl
    inc b
    jr .end
.ext:
    ld a,b
    cp 4
    ret c
    ld de,-4
    add hl,de
    ld a,(hl)
    cp '.'
    jr nz,.bad
    inc hl
    ld de,formats
    ld b,(formats_end-formats)/3
.format:
    push bc
    push hl
    ld b,3
    ld c,0
.char:
    ld a,(hl)
    cp 'a'
    jr c,.compare
    cp 'z'+1
    jr nc,.compare
    and #df
.compare:
    ex de,hl
    cp (hl)
    ex de,hl
    jr z,.match
    inc c
.match:
    inc hl
    inc de
    djnz .char
    ld a,c
    pop hl
    pop bc
    or a
    ret z
    djnz .format
.bad:
    scf
    ret
parent_dir:
    ; '/' has no parent: preserve the current page and selection.
    ld a,(path)
    cp '/'
    jr nz,.change
    ld a,(path+1)
    or a
    jp z,main_loop
.change:
    ld hl,parent
change_dir:
    ; CHDIR may invalidate open iterator; reopen it after the operation.
    push hl
    call prepare_parent_return
    ld a,(search_active)
    or a
    jr z,.unfiltered
    call search_discard
    call search_status
.unfiltered:
    call close_dir
    pop hl
    ld a,ESX_CURRENT
    ESX ESX_CHDIR
    jr c,.failed
    call first_page
    call restore_parent_selection
    call paint_directory
    jp main_loop
.failed:
    push af
    call first_page
    call paint_directory
    pop af
    call show_error
    jp main_loop
set_error:
    ld (last_error),a
    ret
show_error:
    call set_error
    ld a,1
    ld (footer_dirty),a
    ld hl,error_text
    ld de,23*256+2
    jp replace_text_row

; Replace one row via ordinary RAM; never erase the visible row first.
replace_text_row:
    push hl
    push de
    call row_begin
    pop de
    pop hl
    call text_at
    jp row_commit

ROW_BUFFER equ #a000 ; 8 x 32 bytes at Spectrum scanline stride, through #a71f
paint:
    call apply_theme
    xor a
    ld hl,#4000
    ld de,#4001
    ld bc,6143
    ld (hl),a
    ldir
    ld hl,#5800
    ld de,#5801
    ld bc,767
    ld a,(color_normal)
    ld (hl),a
    ldir
    ld a,(color_bar)
    ld hl,#5800
    ld b,32
    call fill_attr
    ld hl,title
    ld de,2
    call text_at
    call paint_stripes
    ld hl,path
    ld de,1*256+2
    call text_at
    call current_help
    ld de,23*256+2
    call text_at
    ld hl,#5800+22*32
    ld a,(color_status)
    ld b,32
    call fill_attr
    ld a,(color_help)
    ld b,32
    call fill_attr
    xor a
    ld (footer_dirty),a
    call search_status
    jp paint_page

paint_directory:
    ld hl,path
    ld de,1*256+2
    call replace_text_row
    jp paint_page

paint_page:
    call cache_note_page
    ; Only restore the help row if an earlier error replaced it.
    ld a,(footer_dirty)
    or a
    jr z,.list
    xor a
    ld (footer_dirty),a
    call current_help
    ld de,23*256+2
    call replace_text_row
.list:
    xor a
    ld (draw_index),a
.rows:
    ld a,(draw_index)
    add a,3
    ld d,a
    call row_begin
    ld a,(draw_index)
    ld b,a
    ld a,(count)
    cp b
    jr z,.blank
    jr c,.blank
    ld a,b
    add a,HIGH LFN_PAGE
    ld h,a
    ld l,0
    ld a,(draw_index)
    add a,3
    ld d,a
    ld e,14
    ld c,40
    call text_elided
.blank:
    call row_commit
    ld a,(draw_index)
    inc a
    ld (draw_index),a
    cp ROWS
    jr nz,.rows
    jp paint_selection

paint_selection:
    ld hl,#5800+3*32
    call selection_attrs
    ld hl,#5800+20*32
    ld a,(color_detail)
    ld b,64
    call fill_attr
    ld hl,empty_text
.details:
    ld a,(count)
    or a
    jr z,.name
    ld a,(selection)
    add a,HIGH LFN_PAGE
    ld h,a
    ld l,0
.name:
    push hl
    ld d,20
    call row_begin
    pop hl
    ld de,20*256+2
    call text_at
    call row_commit
    ld hl,(text_ptr)
    push hl
    ld d,21
    call row_begin
    pop hl
    ld de,21*256+2
    ld c,42
    call text_elided
    call row_commit
    jp paint_empty
fill_attr:
    ld (hl),a
    inc hl
    djnz fill_attr
    ret

load_theme:
    ld a,'$'
    ld hl,theme_path
    ld b,1
    ESX ESX_OPEN
    ret c
    ld (theme_handle),a
    ld hl,theme
    ld bc,1
    ESX ESX_READ
    ld a,(theme_handle)
    ESX ESX_CLOSE
    ld a,(theme)
    cp 2
    ret c
    ld a,1
    ld (theme),a
    ret
toggle_theme:
    ld a,(theme)
    xor 1
    ld (theme),a
    ld a,'$'
    ld hl,theme_path
    ld b,#0a
    ESX ESX_OPEN
    jr c,.failed
    ld (theme_handle),a
    ld hl,theme
    ld bc,1
    ESX ESX_WRITE
    push af
    push bc
    ld a,(theme_handle)
    ESX ESX_CLOSE
    pop bc
    jr c,.close_failed
    pop af
    jr c,.failed
    ld a,b
    or a
    jr nz,.failed
    dec c
    jr z,.saved
    jr .failed
.saved:
    call recolor_theme
    jp main_loop
.close_failed:
    pop af
.failed:
    call recolor_theme
    ld a,1
    ld (footer_dirty),a
    ld hl,theme_save_error
    ld de,23*256+2
    call replace_text_row
    jp main_loop
apply_theme:
    ld hl,palette_dark
    ld a,(theme)
    or a
    jr z,.copy
    ld hl,palette_classic
.copy:
    ld de,color_normal
    ld bc,8
    ldir
    ld a,(color_border)
    out (#fe),a
    ret

; Native 128-menu stripe geometry, five attribute cells, eight scanlines.
paint_stripes:
    ld de,#5800+26
    call stripe_attributes
    ld hl,#4000+26
    ld c,1
    ld b,8
.row:
    ld a,c
    ld (hl),a
    inc l
    cpl
    ld (hl),a
    inc l
    cpl
    ld (hl),a
    inc l
    cpl
    ld (hl),a
    inc l
    cpl
    ld (hl),a
    ld l,26
    inc h
    sla c
    inc c
    djnz .row
    ret

; HL string, DE position, C capacity. Elide only on overflow, never change
; the original name used for navigation/launch or its full-name cache.
text_elided:
    push de
    ld de,display_text
    ld b,c
.copy:
    ld a,(hl)
    or a
    jr z,.end
    ld (de),a
    inc de
    inc hl
    djnz .copy
    ld a,(hl)
    or a
    jr z,.end
    dec de
    dec de
    dec de
    ld a,'.'
    ld (de),a
    inc de
    ld (de),a
    inc de
    ld (de),a
    inc de
.end:
    xor a
    ld (de),a
    pop de
    ld hl,display_text
    jp text_at

FAST_CODE equ #b800
fast_source:
    DISP FAST_CODE
    INCLUDE "text_fast.inc"
row_begin:
    ld a,d
    ld (staged_row),a
    ld a,1
    ld (row_staging),a
    ; DI throughout the browser: use SP only as a fast zero-fill pointer.
    ld (row_stack_restore+1),sp
    ld de,0
    ld hl,ROW_BUFFER+32
    ld bc,256
    ld a,8
.scan:
    ld sp,hl
    DUP 16
        push de
    EDUP
    add hl,bc
    dec a
    jr nz,.scan
row_stack_restore:
    ld sp,0
    ret
row_commit:
    ld a,(staged_row)
    and 7
    rrca
    rrca
    rrca
    ld e,a
    ld a,(staged_row)
    and 24
    or #40
    ld d,a
    ld hl,ROW_BUFFER
    ld b,8
.scan:
    push bc
    push hl
    push de
    DUP 32
        ldi
    EDUP
    pop de
    pop hl
    inc d
    inc h
    pop bc
    djnz .scan
    xor a
    ld (row_staging),a
    ret

text_ptr: dw 0
text_x: db 0
fast_end:
    ASSERT fast_end < #bf00
    ENT

    INCLUDE "keyboard.inc"
    INCLUDE "search.inc"
    INCLUDE "navigation.inc"
    INCLUDE "page_cache.inc"
    INCLUDE "theme.inc"
    INCLUDE "empty.inc"

current_help:
    ld hl,help
    ld a,(search_active)
    or a
    ret z
    ld hl,find_help
    ret

; Append a freshly matched result without repainting earlier rows.
paint_result:
    ld a,(draw_index)
    add a,3
    ld d,a
    call row_begin
    ld a,(draw_index)
    add a,HIGH LFN_PAGE
    ld h,a
    ld l,0
    ld a,(draw_index)
    add a,3
    ld d,a
    ld e,14
    ld c,40
    call text_elided
    call row_commit
    ld a,(count)
    cp 1
    jp z,paint_selection
    ld a,(draw_index)
    add a,3
    ld l,a
    ld h,0
    DUP 5
        add hl,hl
    EDUP
    ld de,#5800
    add hl,de
    ld a,(dirent)
    and 16
    ld a,(color_normal)
    jr z,.attr
    ld a,(color_directory)
.attr:
    ld b,32
    jp fill_attr

find_help: db 'ENTER Open DEL Edit BREAK Back CS+ENT Up',0
empty_text: db 0
title: db 'desxtop',0
help: db 'ENTER Open DEL Up ',128,129,' Page CS+T Theme',0
error_text: db 'I/O error. Retry or select another file.',0
formats_text: db 'Supported: TAP TRD SCL SNA Z80',0
formats: db 'TAPTRDSCLSNAZ80'
formats_end:
theme_path: db '/SYS/CONFIG/DESXTOP.CFG',0
theme_save_error: db 'Theme changed; settings not saved.',0
stripe_attrs: db #42,#72,#74,#6c,#68
; normal, directory, title, cursor, detail, border, order, help
palette_dark: db #07,#45,#4f,#68,#38,0,#06,#07
palette_classic: db #38,#39,#47,#69,#79,7,#06,#07
color_normal: db 7
color_directory: db #45
color_bar: db #4f
color_selected: db #68
color_detail: db #4f
color_border: db 0
color_status: db 5
color_help: db #0d
theme: db 1
theme_handle: db 0
parent: db '..',0
caller_sp: dw 0
result_path: dw 0
dir_handle: db 0
dir_valid: db 0
count: db 0
selection: db 0
last_key: db 0
key_delay: db 0
last_error: db 0
row_staging: db 0
staged_row: db 0
footer_dirty: db 0
draw_index: db 0
page_number: ds 4
skip_pages: ds 4
dest: dw 0
glyph_ptr: dw 0
pixel_ptr: dw 0
text_row: db 0
shift_bits: db 0
glyph_rows: db 0
display_text: ds 43
path equ #9800
dirent equ #9900
page equ #9a00
    INCLUDE "vfat.inc"
font: INCBIN "../build/font.bin"
core_end:
    ASSERT core_end < #7e00
    SAVEBIN "../build/bin/DESXTOP.BIN",entry,core_end-entry
