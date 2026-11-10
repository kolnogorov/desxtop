; Streaming FAT16/FAT32 VFAT reader, read-only. Device from F_FSTAT of
; the current esxDOS directory, hence partition-relative LBAs (no guessing).
; RAM is fixed regardless of directory size. No interface RAM is used.
LFN_PAGE equ #8000                 ; 17 x 256 bytes
SECTOR equ #9200
FATBUF equ #9400
LONGNAME equ #9600                 ; 256 bytes, ASCII presentation
COMPONENT equ #9700                ; SFN path component

raw_open:
    ld a,(dir_handle)
    ld hl,SECTOR
    ESX ESX_FSTAT
    ret c
    ld a,(SECTOR+1)
    ld (raw_device),a
    ld de,0
    ld hl,0
    ld ix,SECTOR
    call raw_read
    ret c
    ld hl,(SECTOR+11)
    ld de,512
    or a
    sbc hl,de
    jp nz,raw_bad
    ld a,(SECTOR+13)
    or a
    jp z,raw_bad
    ld b,a
    dec a
    and b
    jp nz,raw_bad
    ld a,b
    ld (cluster_sectors),a
    ld hl,(SECTOR+14)
    ld (fat_start),hl
    ld hl,0
    ld (fat_start+2),hl
    ld hl,(SECTOR+22)
    ld de,0
    ld a,h
    or l
    ld (fat32),a                    ; zero means FAT32 for now
    jr nz,.size
    ld hl,(SECTOR+36)
    ld de,(SECTOR+38)
.size:
    ld a,(SECTOR+16)
    cp 1
    jr z,.one
    cp 2
    jp nz,raw_bad
    add hl,hl
    rl e
    rl d
.one:
    ld bc,(fat_start)
    add hl,bc
    jr nc,.base
    inc de
.base:
    ld (root_sector),hl
    ld (root_sector+2),de
    ld bc,(SECTOR+17)
    ; RootDirSectors = ceil(RootEntCnt/16), using 32-bit addition.
    push hl
    ld h,b
    ld l,c
    ld bc,15
    add hl,bc
    ld b,4
.divide:
    srl h
    rr l
    djnz .divide
    ld (root_sectors),hl
    ld b,h
    ld c,l
    pop hl
    add hl,bc
    jr nc,.data
    inc de
.data:
    ld (data_sector),hl
    ld (data_sector+2),de
    call raw_geometry
    ret c
    ld hl,0
    ld de,0
    ld a,(fat32)
    or a
    jr nz,.root16
    inc a
    ld hl,(SECTOR+44)
    ld de,(SECTOR+46)
    res 7,d
    res 6,d
    res 5,d
    res 4,d
    jr .root
.root16:
    xor a
.root:
    ld (fat32),a
    ld (root_cluster),hl
    ld (root_cluster+2),de
    call raw_start
    ld hl,path
    ld (path_scan),hl
.component:
    ld hl,(path_scan)
    ld a,(hl)
    cp '/'
    jr nz,.non_slash
    inc hl
.non_slash:
    ld a,(hl)
    or a
    ret z
    ld de,COMPONENT
    ld b,12
.copy:
    ld a,(hl)
    or a
    jr z,.copied
    cp '/'
    jr z,.copied
    ld (de),a
    inc de
    inc hl
    djnz .copy
    ld a,(hl)
    cp '/'
    jr z,.copied
    or a
    jp nz,raw_bad
.copied:
    xor a
    ld (de),a
    ld (path_scan),hl
.find:
    call raw_entry
    ret c
    or a
    jp z,raw_bad
    ld hl,dirent+1
    ld de,COMPONENT
.compare:
    ld a,(de)
    cp (hl)
    jr nz,.find
    inc hl
    inc de
    or a
    jr nz,.compare
    ld a,(dirent)
    and 16
    jp z,raw_bad
    ld ix,(slot_ptr)
    ld l,(ix+26)
    ld h,(ix+27)
    ld de,0
    ld a,(fat32)
    or a
    jr z,.sub
    ld e,(ix+20)
    ld d,(ix+21)
.sub:
    call raw_start
    jr .component

; Bounds derived from BPB, plus the selected active FAT on FAT32.
raw_geometry:
    ld hl,(SECTOR+19)
    ld de,0
    ld a,h
    or l
    jr nz,.total
    ld hl,(SECTOR+32)
    ld de,(SECTOR+34)
.total:
    ld (volume_sectors),hl
    ld (volume_sectors+2),de
    ld bc,(data_sector)
    or a
    sbc hl,bc
    ex de,hl
    ld bc,(data_sector+2)
    sbc hl,bc
    ex de,hl
    jp c,raw_bad
    ld a,(cluster_sectors)
.divide:
    srl a
    jr z,.count
    srl d
    rr e
    rr h
    rr l
    jr .divide
.count:
    ld (cluster_count),hl
    ld (cluster_count+2),de
    ; Exclude FAT12 and inconsistent FAT16/FAT32 BPBs.
    ld a,d
    or e
    jr nz,.large
    ld bc,4085
    or a
    sbc hl,bc
    jp c,raw_bad
    add hl,bc
    ld bc,65525
    or a
    sbc hl,bc
    jr nc,.large
    ld a,(fat32)
    or a
    jp z,raw_bad
    xor a
    ret
.large:
    ld a,(fat32)
    or a
    jp nz,raw_bad
    ; FAT32 FS version 0; respect ExtFlags active FAT with mirroring off.
    ld hl,(SECTOR+42)
    ld a,h
    or l
    jp nz,raw_bad
    ld a,(SECTOR+40)
    bit 7,a
    ret z
    and 15
    ret z
    ld b,a
    ld a,(SECTOR+16)
    cp b
    jp z,raw_bad
    jp c,raw_bad
    ; Only 1 or 2 FATs accepted above, so the only nonzero index is 1.
    ld hl,(SECTOR+36)
    ld de,(SECTOR+38)
    ld bc,(fat_start)
    add hl,bc
    jr nc,.active
    inc de
.active:
    ld (fat_start),hl
    ld (fat_start+2),de
    or a
    ret

; DEHL directory cluster (0 is FAT16 fixed root).
raw_start:
    ld (dir_cluster),hl
    ld (dir_cluster+2),de
    ld hl,cluster_count
    ld de,chain_left
    ld bc,4
    ldir
    xor a
    ld (sector_in_cluster),a
    ld (raw_eof),a
    ld (lfn_valid),a
    ld hl,512
    ld (slot_offset),hl
    ld hl,(root_sectors)
    ld (root_remaining),hl
    ld hl,(root_sector)
    ld de,(root_sector+2)
    ld (dir_sector),hl
    ld (dir_sector+2),de
    ld a,1
    ld (raw_first),a
    ret

; Read one partition-relative sector, DEHL=LBA, IX=buffer. Preserve IX.
raw_read:
    ld b,d
    ld c,e
    ex de,hl
    push ix
    pop hl
    ld a,(raw_device)
    push ix
    ESX ESX_DISK_READ
    pop ix
    ret
raw_bad:
    ld a,ESX_ERR_IO
    scf
    ret

; Sector containing a directory cluster, DEHL = data+(cluster-2)*SPC.
cluster_lba:
    ld hl,(dir_cluster)
    ld de,(dir_cluster+2)
    ld bc,2
    or a
    sbc hl,bc
    jr nc,.multiply
    dec de
.multiply:
    ld a,(cluster_sectors)
.shift:
    srl a
    jr z,.add
    add hl,hl
    rl e
    rl d
    jr .shift
.add:
    ld bc,(data_sector)
    add hl,bc
    ex de,hl
    ld bc,(data_sector+2)
    adc hl,bc
    ex de,hl
    ret

raw_slot:
    ld a,(raw_yield_enabled)
    or a
    jr z,.budget_ready
    ld a,(raw_budget)
    or a
    jr nz,.budget
    ld a,2
    or a
    ret
.budget:
    dec a
    ld (raw_budget),a
.budget_ready:
    ld a,(raw_eof)
    or a
    jr z,.active
    xor a
    ret
.active:
    ld hl,(slot_offset)
    bit 1,h
    jp z,.slot
    ld a,(raw_first)
    or a
    jr z,.advance
    xor a
    ld (raw_first),a
    ld hl,(dir_cluster)
    ld de,(dir_cluster+2)
    ld a,h
    or l
    or d
    or e
    jr z,.root_read
    call cluster_lba
    jr .read
.advance:
    ld hl,(dir_cluster)
    ld de,(dir_cluster+2)
    ld a,h
    or l
    or d
    or e
    jr nz,.cluster
    ld hl,(root_remaining)
    dec hl
    ld (root_remaining),hl
    ld a,h
    or l
    jp z,.eof
    jr .increment
.cluster:
    ld a,(sector_in_cluster)
    inc a
    ld b,a
    ld a,(cluster_sectors)
    cp b
    jr z,.chain
    ld a,b
    ld (sector_in_cluster),a
.increment:
    ld hl,(dir_sector)
    ld de,(dir_sector+2)
    inc hl
    ld a,h
    or l
    jr nz,.read
    inc de
    jr .read
.root_read:
    ld hl,(root_sector)
    ld de,(root_sector+2)
.read:
    ld (dir_sector),hl
    ld (dir_sector+2),de
    ld ix,SECTOR
    call raw_read
    ret c
    ld hl,0
.slot:
    ld de,SECTOR
    add hl,de
    push hl
    pop ix
    ld (slot_ptr),hl
    ld hl,(slot_offset)
    bit 1,h
    jr z,.offset
    ld hl,0
.offset:
    ld de,32
    add hl,de
    ld (slot_offset),hl
    ld a,1
    or a
    ret
.chain:
    ; A corrupted cyclic chain must terminate with I/O error.
    ld hl,chain_left
    ld a,(hl)
    inc hl
    or (hl)
    inc hl
    or (hl)
    inc hl
    or (hl)
    jp z,raw_bad
    ld hl,chain_left
.borrow:
    dec (hl)
    ld a,(hl)
    cp #ff
    jr nz,.chain_offset
    inc hl
    jr .borrow
.chain_offset:
    ld hl,(dir_cluster)
    ld de,(dir_cluster+2)
    ; FAT offset = cluster * 2 (16) or * 4 (32), then /512.
    ld a,(fat32)
    ld b,1
    or a
    jr z,.fat_shift
    inc b
.fat_shift:
    add hl,hl
    rl e
    rl d
    djnz .fat_shift
    ld a,h
    and 1
    ld b,a
    ld c,l
    ld (fat_offset),bc
    ld b,9
.fat_div:
    srl d
    rr e
    rr h
    rr l
    djnz .fat_div
    ld bc,(fat_start)
    add hl,bc
    ex de,hl
    ld bc,(fat_start+2)
    adc hl,bc
    ex de,hl
.fat_read:
    ld ix,FATBUF
    call raw_read
    ret c
    ld hl,(fat_offset)
    ld bc,FATBUF
    add hl,bc
    ld c,(hl)
    inc hl
    ld b,(hl)
    inc hl
    ld de,0
    ld a,(fat32)
    or a
    jr z,.fat16_end
    ld e,(hl)
    inc hl
    ld a,(hl)
    and 15
    ld d,a
    cp 15
    jr nz,.next_cluster
    ld a,e
    cp #ff
    jr nz,.next_cluster
.fat16_end:
    ld a,b
    cp #ff
    jr nz,.next_cluster
    ld a,c
    cp #f8
    jr nc,.eof
    jp raw_bad                      ; reserved/bad cluster
.next_cluster:
    ld h,b
    ld l,c
    ld a,d
    or e
    or h
    jr nz,.valid_cluster
    ld a,l
    cp 2
    jp c,raw_bad
.valid_cluster:
    push hl
    push de
    ld bc,2
    or a
    sbc hl,bc
    jr nc,.bounds
    dec de
.bounds:
    ld bc,(cluster_count)
    or a
    sbc hl,bc
    ex de,hl
    ld bc,(cluster_count+2)
    sbc hl,bc
    pop de
    pop hl
    jp nc,raw_bad
    ld (dir_cluster),hl
    ld (dir_cluster+2),de
    xor a
    ld (sector_in_cluster),a
    call cluster_lba
    jp .read
.eof:
    ld a,1
    ld (raw_eof),a
    xor a
    ret

; Return SFN record and LONGNAME, validating the VFAT ordinal + checksum.
raw_entry:
    call raw_slot
    ret c
    or a
    ret z
    cp 2
    ret z
    ld a,(ix+0)
    or a
    jr nz,.nonzero
    inc a
    ld (raw_eof),a
    xor a
    ret
.nonzero:
    cp #e5
    jr z,.discard
    ld a,(ix+11)
    cp #0f
    jp z,lfn_slot
    and 8
    jr nz,.discard
    ; SFN checksum before converting the 11-byte FAT spelling.
    push ix
    pop hl
    ld b,11
    xor a
.checksum:
    rrca
    add a,(hl)
    inc hl
    djnz .checksum
    ld b,a
    ld a,(lfn_sum)
    cp b
    jr nz,.short
    ld a,(lfn_expected)
    or a
    jr nz,.short
    ld a,(lfn_valid)
    or a
    jr nz,.name
.short:
    xor a
    ld (lfn_valid),a
.name:
    ld a,(ix+11)
    ld (dirent),a
    push ix
    pop hl
    ld de,dirent+1
    ld b,8
    call .part
    ld a,(hl)
    cp ' '
    jr z,.terminate
    ld a,'.'
    ld (de),a
    inc de
    ld b,3
    call .part
.terminate:
    xor a
    ld (de),a
    ld a,(dirent+1)
    cp '.'
    jr nz,.display
    ld a,(dirent+2)
    or a
    jr z,.discard
.display:
    ld a,(lfn_valid)
    or a
    jr nz,.ready
    ld hl,dirent+1
    ld de,LONGNAME
.fallback:
    ld a,(hl)
    ld (de),a
    inc hl
    inc de
    or a
    jr nz,.fallback
.ready:
    xor a
    ld (lfn_valid),a
    ld a,1
    or a
    ret
.discard:
    xor a
    ld (lfn_valid),a
    jp raw_entry
.part:
    ld a,(hl)
    inc hl
    cp ' '
    jr z,.skip
    ld (de),a
    inc de
.skip:
    djnz .part
    ret

lfn_slot:
    ld a,(ix+0)
    bit 7,a
    jp nz,raw_entry.discard
    bit 5,a
    jp nz,raw_entry.discard
    and 31
    jp z,.bad
    cp 21
    jp nc,.bad
    ld c,a
    bit 6,(ix+0)
    jr z,.continuation
    ld (lfn_expected),a
    ld a,(ix+13)
    ld (lfn_sum),a
    ld a,1
    ld (lfn_valid),a
    push bc
    ld hl,LONGNAME
    ld de,LONGNAME+1
    ld bc,255
    ld (hl),0
    ldir
    pop bc
.continuation:
    ld a,(lfn_valid)
    or a
    jp z,.bad
    ld a,(lfn_expected)
    cp c
    jp nz,.bad
    ld a,(lfn_sum)
    cp (ix+13)
    jp nz,.bad
    ld a,(ix+12)
    or (ix+26)
    or (ix+27)
    jp nz,.bad
    ld a,c
    dec a
    ld (lfn_expected),a
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    ld d,h
    ld e,l
    add hl,hl
    add hl,de
    ld e,a
    ld d,0
    add hl,de                     ; (ordinal-1)*13
    ld de,LONGNAME
    add hl,de
    ex de,hl
    ld hl,lfn_offsets
    ld b,13
.char:
    push hl
    ld l,(hl)
    ld h,0
    push ix
    pop bc
    add hl,bc
    ld a,(hl)
    inc hl
    ld c,(hl)
    ; Outside Latin ASCII is presented as '?'. UTF16 never used for opening.
    ld b,a
    ld a,c
    or a
    ld a,b
    jr z,.low_byte
    cp #ff
    jr nz,.question
    inc c
    jr z,.zero
    jr .question
.low_byte:
    or a
    jr z,.put
    cp #ff
    jr nz,.ascii
    inc c
    jr z,.zero
.ascii:
    ld a,c
    or a
    ld a,'?'
    jr nz,.put
    dec hl
    ld a,(hl)
    cp 32
    jr c,.question
    cp 127
    jr c,.put
.question:
    ld a,'?'
    jr .put
.zero:
    xor a
.put:
    ; The twentieth slot ends beyond 255; never overwrite adjacent RAM.
    push af
    ld a,d
    cp HIGH LONGNAME
    jr nz,.outside
    ld a,e
    cp 255
    jr z,.outside
    pop af
    ld (de),a
    jr .next
.outside:
    pop af
.next:
    inc de
    pop hl
    inc hl
    ld a,l
    cp LOW lfn_offsets_end
    jr nz,.char
    jp raw_entry
.bad:
    jp raw_entry.discard
lfn_offsets: db 1,3,5,7,9,14,16,18,20,22,24,28,30
lfn_offsets_end:
raw_state_begin:
raw_device: db 0
fat32: db 0
cluster_sectors: db 0
sector_in_cluster: db 0
raw_first: db 0
raw_eof: db 0
lfn_valid: db 0
lfn_expected: db 0
lfn_sum: db 0
fat_start: ds 4
volume_sectors: ds 4
cluster_count: ds 4
chain_left: ds 4
root_sectors: dw 0
root_remaining: dw 0
root_sector: ds 4
root_cluster: ds 4
data_sector: ds 4
dir_cluster: ds 4
dir_sector: ds 4
slot_offset: dw 512
slot_ptr: dw 0
fat_offset: dw 0
path_scan: dw 0


raw_state_end:
raw_yield_enabled: db 0
raw_budget: db 0
