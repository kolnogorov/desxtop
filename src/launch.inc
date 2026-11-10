; Native virtual disk launch in esxDOS 0.8.5+, stable low-memory wrapper context.
; The wrapper converts SCL to TRD before this entry on esxDOS before 0.8.9.
; API: HL -> NUL-terminated SFN path, at most 127 bytes.
; Success transfers control to esxDOS/TR-DOS. Return means failure: CF=1, A=error.
; All registers may change. launch_stage identifies the last attempted step.
; Header checks are preliminary; VDISK performs the full mount validation.
launch_image:
    ld (launch_path),hl
    ld a,1
    ld (launch_stage),a

    ld a,2
    ld (launch_stage),a
    ld hl,(launch_path)
    call launch_classify
    ret c
    ld (launch_kind),a

    ld a,3
    ld (launch_stage),a
    ld a,ESX_CURRENT
    ld b,ESX_READ_MODE
    ld hl,(launch_path)
    ESX ESX_OPEN
    ret c
    ld (launch_handle),a

    ld a,4
    ld (launch_stage),a
    call launch_check_header
    push af
    ld a,5
    ld (launch_stage),a
    ld a,(launch_handle)
    ESX ESX_CLOSE
    ; Preserve the first failure; a close failure also prevents mounting.
    jr c,.close_failed
    pop af
    ret c
    jr .validated
.close_failed:
    ld b,a
    pop af
    ret c
    ld a,b
    scf
    ret
.validated:
    ld a,6
    ld (launch_stage),a
    ld a,#60
    ESX ESX_DISK_EJECT
    ; The reference treats eject as best-effort (unit may be empty).
    ; Do not assume any registers survive it.
    ld a,7
    ld (launch_stage),a
    ld hl,(launch_path)
    ld de,launch_mount_info
    ld a,#60
    ld b,0
    ld c,ESX_CURRENT
    ESX ESX_DISK_STATUS
    ret c
    ld a,8
    ld (launch_stage),a
    ld a,#fd
    ESX ESX_AUTOLOAD
    ret c
    ; Autoload must not return normally; report that explicitly.
    ld a,ESX_ERR_IO
    scf
    ret

launch_unsupported:
    ld a,ESX_ERR_UNSUPPORTED
    scf
    ret
launch_bad_type:
    ld a,ESX_ERR_TYPE
    scf
    ret

; Classification checks the final path component, accepts case-insensitive TRD/SCL.
; A=0 TRD / A=1 SCL, CF clear; no disk side effects.
launch_classify:
    ld de,0
    ld b,128
.scan:
    ld a,(hl)
    or a
    jr z,.end
    cp '/'
    jr nz,.dot
    ld de,0
.dot:
    cp '.'
    jr nz,.next
    ld d,h
    ld e,l
.next:
    inc hl
    djnz .scan
    jr launch_bad_type
.end:
    ld a,d
    or e
    jr z,launch_bad_type
    ex de,hl
    inc hl
    ld a,(hl)
    or #20
    cp 't'
    jr z,.trd
    cp 's'
    jr nz,launch_bad_type
    ld bc,'c'*256+'l'
    ld e,1
    jr .tail
.trd:
    ld bc,'r'*256+'d'
    ld e,0
.tail:
    inc hl
    ld a,(hl)
    or #20
    cp b
    jr nz,launch_bad_type
    inc hl
    ld a,(hl)
    or #20
    cp c
    jr nz,launch_bad_type
    inc hl
    ld a,(hl)
    or a
    jr nz,launch_bad_type
    ld a,e
    or a
    ret

launch_check_header:
    ld a,(launch_kind)
    or a
    jr nz,.scl
    ; TR-DOS system sector bytes #e0..#ff at file offset #08e0.
    ld a,(launch_handle)
    ld bc,0
    ld de,#08e0
    ld l,0
    ESX ESX_SEEK
    ret c
    ld bc,32
    call launch_read_header
    ret c
    ld a,(launch_header+7)
    cp #10
    jp nz,launch_bad_type
    ld a,(launch_header+3)
    sub #16
    cp 4
    jp nc,launch_bad_type
    or a
    ret
.scl:
    ld bc,9
    call launch_read_header
    ret c
    ld hl,launch_header
    ld de,launch_scl_magic
    ld b,8
.magic:
    ld a,(de)
    cp (hl)
    jp nz,launch_bad_type
    inc hl
    inc de
    djnz .magic
    ld a,(hl)
    cp 129
    jp nc,launch_bad_type
    or a
    ret

launch_read_header:
    ld (launch_expected),bc
    ld a,(launch_handle)
    ld hl,launch_header
    ESX ESX_READ
    ret c
    ld hl,(launch_expected)
    or a
    sbc hl,bc
    jp nz,launch_bad_type
    ret

launch_path:       dw 0
launch_expected:   dw 0
launch_handle:     db 0
launch_kind:       db 0
launch_stage:      db 0
launch_scl_magic:  db 'SINCLAIR'
launch_header:     ds 32
launch_mount_info: ds 32 ; VDISK may write its description through DE.
