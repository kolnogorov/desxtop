; Case-insensitive substring search, cooperative VFAT scan, fixed RAM use.
; Bank 1 preserves the page and FAT iterator; locked paging falls back to reread.
SEARCH_MAX equ 31
search_char:
    ld (search_input),a
    ld a,(search_active)
    or a
    jr nz,.append
    call search_backup
    ld a,1
    ld (search_active),a
    ld (footer_dirty),a
    xor a
    ld (query_length),a
    ld (query),a
.append:
    ld a,(query_length)
    cp SEARCH_MAX
    jp nc,main_loop
    ld e,a
    ld d,0
    ld hl,query
    add hl,de
    ld a,(search_input)
    ld (hl),a
    inc hl
    ld (hl),0
    ld hl,query_length
    inc (hl)
    jp search_edit

search_delete:
    ld a,(search_active)
    or a
    jp z,parent_dir
    ld a,(query_length)
    or a
    jp z,search_cancel
    dec a
    ld (query_length),a
    ld e,a
    ld d,0
    ld hl,query
    add hl,de
    ld (hl),0
search_edit:
    call cache_reset
    xor a
    ld (search_running),a
    ld (search_next),a
    ld (search_exhausted),a
    ld (search_select_end),a
    ld (count),a
    ld (selection),a
    ld hl,page_number
    ld b,4
.zero:
    ld (hl),a
    inc hl
    djnz .zero
    ld a,3 ; short typing debounce, query itself is shown immediately
    ld (search_pending),a
    call paint_page
    call search_status
    jp main_loop

search_discard:
    call cache_reset
    ld a,(search_active)
    or a
    jr z,.clear
    ld a,1
    ld (footer_dirty),a
.clear:
    xor a
    ld (search_active),a
    ld (search_pending),a
    ld (search_running),a
    ld (search_next),a
    ld (raw_yield_enabled),a
    ret
search_parent:
    ld a,(search_active)
    or a
    jp z,parent_dir
    call search_discard
    call search_restore
    call paint_page
    call search_status
    jp parent_dir
search_cancel:
    ld a,(search_active)
    or a
    jp z,main_loop
    call search_discard
    call search_restore
    call paint_page
    call search_status
    jp main_loop

search_backup:
    ld hl,page_number
    ld de,saved_page
    ld bc,4
    ldir
    ld a,(selection)
    ld (saved_selection),a
    ld a,(can_page)
    or a
    ret z
    ld a,#11
    ld bc,#7ffd
    out (c),a
    ld hl,#8000
    ld de,#c000
    ld bc,#1d00
    ldir
    ld hl,raw_state_begin
    ld de,#dd00
    ld bc,raw_state_end-raw_state_begin
    ldir
    ld hl,page_number
    ld de,#de00
    ld bc,4
    ldir
    ld a,(count)
    ld (#de04),a
    ld a,(selection)
    ld (#de05),a
    jr search_bank0
search_restore:
    ld a,(can_page)
    or a
    jr nz,.banked
    ld hl,saved_page
    ld de,page_number
    ld bc,4
    ldir
    call previous_page.rewind
    ld a,(saved_selection)
    ld (selection),a
    ret
.banked:
    ld a,#11
    ld bc,#7ffd
    out (c),a
    ld hl,#c000
    ld de,#8000
    ld bc,#1d00
    ldir
    ld hl,#dd00
    ld de,raw_state_begin
    ld bc,raw_state_end-raw_state_begin
    ldir
    ld hl,#de00
    ld de,page_number
    ld bc,4
    ldir
    ld a,(#de04)
    ld (count),a
    ld a,(#de05)
    ld (selection),a
search_bank0:
    ld a,#10
    ld bc,#7ffd
    out (c),a
    ret

search_start:
    xor a
    ld (count),a
    ld (selection),a
    ld (search_pending),a
    ld (search_next),a
    ld (search_exhausted),a
    ld hl,page_number
    ld de,search_skip
    ld bc,4
    ldir
    ld a,ROWS
    ld (search_skip_row),a
    call cache_restore
    jp c,search_failed
    or a
    jr z,.rewind
    xor a
    ld hl,search_skip
    ld b,4
.zero_skip:
    ld (hl),a
    inc hl
    djnz .zero_skip
    jr .ready
.rewind:
    call open_dir
    jp c,search_failed
    call cache_save_zero
.ready:
    ld a,1
    ld (search_running),a
    call paint_page
    jp search_status

search_tick:
    ld a,(search_pending)
    or a
    jr z,.scan
    dec a
    ld (search_pending),a
    ret nz
    jp search_start
.scan:
    ld a,(search_running)
    or a
    ret z
    ld a,16
    ld (raw_budget),a
    ld a,1
    ld (raw_yield_enabled),a
.entry:
    call raw_entry
    jp c,.error
    or a
    jp z,.eof
    cp 2
    jp z,.yield
    call search_match
    jp nz,.entry
    ld hl,search_skip
    ld a,(hl)
    inc hl
    or (hl)
    inc hl
    or (hl)
    inc hl
    or (hl)
    jr z,.accept
    ld hl,search_skip_row
    dec (hl)
    jp nz,.entry
    ld (hl),ROWS
    call cache_walk_next
    ld hl,search_skip
.borrow:
    dec (hl)
    ld a,(hl)
    cp #ff
    jp nz,.entry
    inc hl
    jr .borrow
.accept:
    ld a,(search_next)
    or a
    jr z,.copy
    xor a
    ld (search_next),a
    ld (count),a
    ld (selection),a
    ld hl,page_number
.increment:
    inc (hl)
    jr nz,.new_page
    inc hl
    jr .increment
.new_page:
    call paint_page
.copy:
    ld a,(count)
    ld (draw_index),a
    add a,HIGH LFN_PAGE
    ld d,a
    ld e,0
    ld hl,LONGNAME
    ld bc,256
    ldir
    ld a,(count)
    ld l,a
    ld h,0
    DUP 5
        add hl,hl
    EDUP
    ld de,page
    add hl,de
    ex de,hl
    ld hl,dirent
    ld bc,RECORD
    ldir
    ld hl,count
    inc (hl)
    call paint_result
    ld a,(count)
    cp ROWS
    jr z,.complete
    jp .entry
.eof:
    ld a,1
    ld (search_exhausted),a
.complete:
    xor a
    ld (search_running),a
    ld (raw_yield_enabled),a
    ld (search_next),a
    ld a,(search_select_end)
    or a
    jr z,.status
    xor a
    ld (search_select_end),a
    ld a,(count)
    or a
    jr z,.status
    dec a
    ld (selection),a
    call paint_selection
.status:
    call cache_save_next
    ld a,(count)
    or a
    call z,paint_selection
    jp search_status
.yield:
    xor a
    ld (raw_yield_enabled),a
    ret
.error:
    push af
    xor a
    ld (raw_yield_enabled),a
    pop af
search_failed:
    push af
    xor a
    ld (search_running),a
    ld (search_pending),a
    call search_status
    pop af
    jp show_error

search_next_page:
    ld a,(search_running)
    ld b,a
    ld a,(search_pending)
    or b
    ret nz
    ld a,(search_exhausted)
    or a
    ret nz
    ld a,(count)
    cp ROWS
    ret nz
    ld a,1
    ld (search_next),a
    ld (search_running),a
    jp search_status
search_previous:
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
    jr nz,.start
    inc hl
    jr .borrow
.start:
    jp search_start

; Z on match, NZ on mismatch; only name presentation is compared, never SFN
; aliases guessed from it. '.' is skipped by the reader; '..' is not a hit.
search_match:
    ld a,(LONGNAME)
    cp '.'
    jr nz,.name
    ld a,(LONGNAME+1)
    cp '.'
    jr nz,.name
    ld a,(LONGNAME+2)
    or a
    jr nz,.name
    ld a,1
    or a
    ret
.name:
    ld hl,LONGNAME
.candidate:
    push hl
    ld de,query
.compare:
    ld a,(de)
    or a
    jr z,.found
    call search_lower
    ld c,a
    ld a,(hl)
    or a
    jr z,.end
    call search_lower
    cp c
    jr nz,.miss
    inc hl
    inc de
    jr .compare
.miss:
    pop hl
    inc hl
    ld a,(hl)
    or a
    jr nz,.candidate
    ld a,1
    or a
    ret
.found:
    pop hl
    xor a
    ret
.end:
    pop hl
    ld a,1
    or a
    ret
search_lower:
    cp 'A'
    ret c
    cp 'Z'+1
    ret nc
    or #20
    ret

search_status:
    ld a,(search_active)
    or a
    ld hl,empty_text
    jr z,.draw
    ld hl,find_label
    ld de,search_text
    ld bc,6
    ldir
    ld hl,query
.copy:
    ld a,(hl)
    ld (de),a
    inc hl
    inc de
    or a
    jr nz,.copy
    dec de
    ld a,'_'
    ld (de),a
    inc de
    xor a
    ld (de),a
    ld a,(search_running)
    ld b,a
    ld a,(search_pending)
    or b
    jr z,.ready
    ld a,' '
    ld (de),a
    inc de
    ld a,'*'
    ld (de),a
    inc de
    xor a
    ld (de),a
.ready:
    ld hl,search_text
.draw:
    ld de,22*256+2
    jp replace_text_row

find_label: db 'Find: '
search_active: db 0
search_running: db 0
search_pending: db 0
search_next: db 0
search_exhausted: db 0
search_select_end: db 0
search_input: db 0
search_skip: ds 4
search_skip_row: db 0
query_length: db 0
query: ds SEARCH_MAX+1
search_text: ds 43

; Detect a locked 7FFD without trusting BANKM from an interrupted game.
; Both sampled bytes are restored, including when C000 aliases a fixed bank.
paging_probe:
    ld a,(#c000)
    ld (probe_original),a
    ld a,#55
    ld (#c000),a
    ld bc,#7ffd
    ld a,#11
    out (c),a
    ld a,(#c000)
    ld (probe_other),a
    ld a,#aa
    ld (#c000),a
    ld a,#10
    out (c),a
    ld a,(#c000)
    cp #55
    ld a,0
    jr nz,.locked
    inc a
    ld (can_page),a
    ld a,#11
    out (c),a
    ld a,(probe_other)
    ld (#c000),a
    ld a,#10
    out (c),a
    jr .restore
.locked:
    ld (can_page),a
.restore:
    ld a,(probe_original)
    ld (#c000),a
    ret
can_page: db 0
probe_original: db 0
probe_other: db 0
saved_page: ds 4
saved_selection: db 0
