; Legacy esxDOS: stream SCL into an owned temporary, trimmed TRD.
; Called only after the browser returned. A000-AFFF is now scratch RAM.
; HL source SFN. Success: HL temporary path, CF=0. Failure: A error, CF=1.
; The mounted TRD must remain on disk; reuse it only after ejecting unit #60.
SCL_BUFFER equ #a000
scl_convert:
    xor a
    ld (scl_input_open),a
    ld (scl_output_open),a
    ld (scl_sum),a
    ld (scl_sum+1),a
    ld (scl_sum+2),a
    ld (scl_sum+3),a
    ld a,ESX_CURRENT
    ld b,1
    ESX ESX_OPEN
    ret c
    ld (scl_input),a
    ld a,1
    ld (scl_input_open),a
    ld hl,SCL_BUFFER
    ld bc,9
    call scl_read
    jp c,scl_fail
    ld hl,SCL_BUFFER
    ld de,launch_scl_magic
    ld b,8
.magic:
    ld a,(de)
    cp (hl)
    jp nz,scl_invalid
    inc hl
    inc de
    djnz .magic
    ld a,(hl)
    cp 129
    jp nc,scl_invalid
    ld (scl_files),a
    ld (scl_left),a
    ld hl,SCL_BUFFER
    ld de,SCL_BUFFER+1
    ld bc,4095
    ld (hl),0
    ldir
    ld hl,16 ; first data track follows the 16-sector catalogue track
    ld (scl_next),hl
    ld hl,SCL_BUFFER
    ld (scl_entry),hl
.catalogue:
    ld a,(scl_left)
    or a
    jr z,.catalogue_done
    ld hl,(scl_entry)
    ld bc,14
    call scl_read
    jp c,scl_fail
    ld hl,(scl_entry)
    ld de,13
    add hl,de
    ld e,(hl)
    ld d,0
    inc hl
    push hl
    ld hl,(scl_next)
    ld a,l
    and 15
    pop bc
    ld (bc),a
    inc bc
    push hl
    DUP 4
        srl h
        rr l
    EDUP
    ld a,l
    ld (bc),a
    inc bc
    ld (scl_entry),bc
    pop hl
    add hl,de
    ld (scl_next),hl
    ld de,2561
    or a
    sbc hl,de
    jp nc,scl_invalid
    ld hl,scl_left
    dec (hl)
    jr .catalogue
.catalogue_done:
    ld hl,(scl_next)
    ld a,l
    and 15
    ld (SCL_BUFFER+#8e1),a
    ld de,16
    or a
    sbc hl,de
    ld (scl_sectors),hl
    ld hl,(scl_next)
    DUP 4
        srl h
        rr l
    EDUP
    ld a,l
    ld (SCL_BUFFER+#8e2),a
    ld a,#16
    ld (SCL_BUFFER+#8e3),a
    ld a,(scl_files)
    ld (SCL_BUFFER+#8e4),a
    ld hl,2560
    ld de,(scl_next)
    or a
    sbc hl,de
    ld (SCL_BUFFER+#8e5),hl
    ld a,#10
    ld (SCL_BUFFER+#8e7),a
    ld hl,scl_label
    ld de,SCL_BUFFER+#8f5
    ld bc,8
    ldir
    ld a,#60
    ESX ESX_DISK_EJECT ; release any earlier mount of the same temp image
    ld a,ESX_CURRENT
    ld hl,scl_tmp_dir
    ESX ESX_MKDIR ; best effort: the directory normally already exists
    ld a,ESX_CURRENT
    ld hl,scl_temp_path
    ld b,#0e ; write + create/truncate
    ESX ESX_OPEN
    jp c,scl_fail
    ld (scl_output),a
    ld a,1
    ld (scl_output_open),a
    ld hl,SCL_BUFFER
    ld bc,4096
    call scl_write
    jp c,scl_fail
.data:
    ld hl,(scl_sectors)
    ld a,h
    or l
    jr z,.checksum
    ld a,h
    or a
    ld a,16
    jr nz,.chunk
    ld a,l
    cp 16
    jr c,.chunk
    ld a,16
.chunk:
    ld (scl_chunk),a
    ld b,a
    ld c,0
    ld hl,SCL_BUFFER
    call scl_read
    jp c,scl_fail
    ld a,(scl_chunk)
    ld b,a
    ld c,0
    ld hl,SCL_BUFFER
    call scl_write
    jp c,scl_fail
    ld a,(scl_chunk)
    ld e,a
    ld d,0
    ld hl,(scl_sectors)
    or a
    sbc hl,de
    ld (scl_sectors),hl
    jr .data
.checksum:
    ; The final DWORD is the unsigned sum of every preceding SCL byte.
    ld a,(scl_input)
    ld hl,SCL_BUFFER
    ld bc,4
    ESX ESX_READ
    jp c,scl_fail
    ld hl,4
    or a
    sbc hl,bc
    jp nz,scl_invalid
    ld hl,(SCL_BUFFER)
    ld de,(scl_sum)
    or a
    sbc hl,de
    jp nz,scl_invalid
    ld hl,(SCL_BUFFER+2)
    ld de,(scl_sum+2)
    or a
    sbc hl,de
    jp nz,scl_invalid
    xor a
    ld (scl_input_open),a
    ld a,(scl_input)
    ESX ESX_CLOSE
    jp c,scl_fail
    xor a
    ld (scl_output_open),a
    ld a,(scl_output)
    ESX ESX_CLOSE
    ret c
    ld hl,scl_temp_path
    or a
    ret

scl_read:
    ld (scl_buffer_ptr),hl
    ld (scl_expected),bc
    ld a,(scl_input)
    ESX ESX_READ
    ret c
    ld hl,(scl_expected)
    or a
    sbc hl,bc
    jp nz,scl_short
    ld hl,(scl_buffer_ptr)
    ld de,(scl_sum)
    ld ix,(scl_sum+2)
.sum:
    ld a,(hl)
    add a,e
    ld e,a
    jr nc,.next
    inc d
    jr nz,.next
    inc ix
.next:
    inc hl
    dec bc
    ld a,b
    or c
    jr nz,.sum
    ld (scl_sum),de
    ld (scl_sum+2),ix
    ret
scl_write:
    ld (scl_expected),bc
    ld a,(scl_output)
    ESX ESX_WRITE
    ret c
    ld hl,(scl_expected)
    or a
    sbc hl,bc
    ret z
    ld a,ESX_ERR_IO
    scf
    ret
scl_short:
    ld a,ESX_ERR_TYPE
    scf
    ret
scl_invalid:
    ld a,ESX_ERR_TYPE
scl_fail:
    push af
    ld a,(scl_input_open)
    or a
    jr z,.output
    xor a
    ld (scl_input_open),a
    ld a,(scl_input)
    ESX ESX_CLOSE
.output:
    ld a,(scl_output_open)
    or a
    jr z,.done
    xor a
    ld (scl_output_open),a
    ld a,(scl_output)
    ESX ESX_CLOSE
.done:
    pop af
    scf
    ret
scl_tmp_dir: db '/TMP',0
scl_temp_path: db '/TMP/DSX-SCL.TRD',0
scl_label: db 'DESXTOP '
scl_input: db 0
scl_output: db 0
scl_input_open: db 0
scl_output_open: db 0
scl_files: db 0
scl_left: db 0
scl_chunk: db 0
scl_entry: dw 0
scl_next: dw 0
scl_sectors: dw 0
scl_buffer_ptr: dw 0
scl_expected: dw 0
scl_sum: dd 0
