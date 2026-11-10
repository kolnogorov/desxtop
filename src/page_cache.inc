; 24 physical page-start checkpoints, 32 bytes each, in fixed bank 2.
; Query/path changes invalidate the cache. Geometry stays with the open dir.
; Entry: page u32, cluster u32, sector u32, chain budget u32, root remaining
; u16, slot offset u16, sector-in-cluster/raw-first/raw-eof (3 bytes).
PAGE_CACHE equ #9d00
CACHE_SLOTS equ 24
    ASSERT PAGE_CACHE+CACHE_SLOTS*32 == ROW_BUFFER
cache_reset:
    xor a
    ld (cache_count),a
    ld (cache_hand),a
    ret
cache_note_page:
    ld a,(search_active)
    or a
    ret nz
cache_save_next:
    ld a,(count)
    cp ROWS
    ret nz
    ld hl,page_number
    call cache_key_from
    ld hl,cache_key
    call cache_increment
    jp cache_store
cache_save_zero:
    xor a
    ld hl,cache_walk
    ld b,4
.zero:
    ld (hl),a
    inc hl
    djnz .zero
    jr cache_walk_save
cache_walk_next:
    ld hl,cache_walk
    call cache_increment
cache_walk_save:
    ld hl,cache_walk
    call cache_key_from
    jp cache_store
cache_key_from:
    ld de,cache_key
    ld bc,4
    ldir
    ret
cache_increment:
    inc (hl)
    ret nz
    inc hl
    inc (hl)
    ret nz
    inc hl
    inc (hl)
    ret nz
    inc hl
    inc (hl)
    ret

; Carry = found, HL = slot; cache_key is the complete 32-bit page number.
cache_find:
    ld a,(cache_count)
    or a
    ret z
    ld b,a
    ld hl,PAGE_CACHE
.slot:
    push hl
    push bc
    ld de,cache_key
    ld b,4
.byte:
    ld a,(de)
    cp (hl)
    jr nz,.next
    inc hl
    inc de
    djnz .byte
    pop bc
    pop hl
    scf
    ret
.next:
    pop bc
    pop hl
    ld de,32
    add hl,de
    djnz .slot
    or a
    ret
cache_store:
    call cache_find
    jr c,.copy
    ld a,(cache_hand)
    ld l,a
    ld h,0
    DUP 5
        add hl,hl
    EDUP
    ld de,PAGE_CACHE
    add hl,de
    inc a
    cp CACHE_SLOTS
    jr c,.hand
    xor a
.hand:
    ld (cache_hand),a
    ld a,(cache_count)
    cp CACHE_SLOTS
    jr z,.copy
    inc a
    ld (cache_count),a
.copy:
    ex de,hl
    ld hl,cache_key
    ld bc,4
    ldir
    ld hl,dir_cluster
    ld bc,8
    ldir
    ld hl,chain_left
    ld bc,4
    ldir
    ld hl,root_remaining
    ld bc,2
    ldir
    ld hl,slot_offset
    ld bc,2
    ldir
    ld hl,sector_in_cluster
    ld bc,3
    ldir
    ret

; CF=I/O error; A=0 miss, A=1 restored. A checkpoint has no partial LFN.
cache_restore:
    ld hl,page_number
    call cache_key_from
    call cache_find
    jr nc,.miss
    ld de,4
    add hl,de
    ld de,dir_cluster
    ld bc,8
    ldir
    ld de,chain_left
    ld bc,4
    ldir
    ld de,root_remaining
    ld bc,2
    ldir
    ld de,slot_offset
    ld bc,2
    ldir
    ld de,sector_in_cluster
    ld bc,3
    ldir
    xor a
    ld (lfn_valid),a
    ld a,(raw_first)
    or a
    jr nz,.hit
    ld hl,(slot_offset)
    bit 1,h
    jr nz,.hit ; next raw_slot loads the next sector itself
    ld hl,(dir_sector)
    ld de,(dir_sector+2)
    ld ix,SECTOR
    call raw_read
    ret c
.hit:
    ld a,1
    or a
    ret
.miss:
    xor a
    ret
cache_count: db 0
cache_hand: db 0
cache_key: ds 4
cache_walk: ds 4
