    INCLUDE "esxdos.inc"
    INCLUDE "../build/core_size.inc"
; Fast destructive entry: no interrupted-RAM backup and no return to caller.
wrapper_entry:
    di
    ld sp,#bff0 ; outside bank-switched esxDOS RAM during filesystem calls
    xor a
    ld (pending_error),a
    ld bc,#7ffd
    ld a,#10
    out (c),a
    ld (#5b5c),a
load_core:
    di
    ld sp,#bff0
    ld a,'$'
    ld hl,core_name
    ld b,1
    ESX ESX_OPEN
    jp c,reset_machine
    ld (core_handle),a
    ld hl,#6000
    ld bc,CORE_SIZE
    ESX ESX_READ
    ld (actual_read),bc
    push af
    ld a,(core_handle)
    ESX ESX_CLOSE
    pop af
    jp c,reset_machine
    ld hl,(actual_read)
    ld de,CORE_SIZE
    or a
    sbc hl,de
    jp nz,reset_machine
    ld hl,selected_path
    ld a,(pending_error)
    ld b,a
    call #6000
    or a
    jp z,reset_machine
    ; The interrupted program may have used IM 2 and a private IY. Native
    ; loaders must not enable its IRQ handler over the browser's overwritten RAM.
    di
    im 1
    xor a
    ld i,a
    ld iy,#5c3a
    call launch_screen
    ld hl,selected_path
    call launch_selected
    ld (pending_error),a
    jp load_core

; A loaded program/snapshot owns its subsequent colours.
launch_screen:
    xor a
    ld hl,#4000
    ld de,#4001
    ld bc,6143
    ld (hl),a
    ldir
    ld hl,#5800
    ld de,#5801
    ld bc,767
    ld (hl),#38
    ldir
    ld a,#38
    ld (#5c48),a
    ld (#5c8d),a
    ld (#5c8f),a
    ld a,7
    out (#fe),a
launch_screen_done:
    ret

launch_selected:
    call launch_classify
    ld hl,selected_path
    jp nc,launch_disk
.end:
    ld a,(hl)
    inc hl
    or a
    jr nz,.end
    ld de,-4
    add hl,de
    ld a,(hl)
    and #df
    cp 'S'
    jp z,launch_snapshot ; core has checked the complete extension
    cp 'Z'
    jp z,launch_snapshot
    ld a,ESX_CURRENT
    ld b,0
    ld hl,selected_path
    ESX #8b
    ret c
    ei
    xor a
    ESX ESX_AUTOLOAD
    ret c
    ld a,6
    scf
    ret
launch_disk:
    or a ; launch_classify returned 0 for TRD, 1 for SCL
    jr z,.native
    ESX ESX_VERSION
    jr c,.convert
    ld de,#0890
    or a
    sbc hl,de
    jr nc,.native
.convert:
    ld hl,selected_path
    call scl_convert
    ret c
    ei
    jp launch_image
.native:
    ld hl,selected_path
    ei
    jp launch_image

launch_snapshot:
    ; SNAPLOAD replaces low esxDOS RAM, including this wrapper.
    ld hl,snap_command
    ld de,#5bd8
    ld bc,9
    ldir
    ld hl,selected_path
    ld bc,13
    ldir
    ld hl,snap_trampoline
    ld de,#8000
    ld bc,snap_trampoline_end-snap_trampoline
    ldir
    jp #8000
snap_trampoline:
    DISP #8000
    di
    ld sp,#bff0
    ld iy,#5c3a
    ld hl,#5bd8
    ld ix,#5bd8
    ei
    rst #08
    db #8f
    ; Failure never returns into overwritten wrapper code.
    di
    ld a,2
    out (#fe),a
.wait:
    jr .wait ; hardware NMI can reopen the browser; Space has no action
    ENT
snap_trampoline_end:

reset_machine:
    call install_reset
    jp #8100
install_reset:
    ld hl,reset_trampoline
    ld de,#8100
    ld bc,reset_trampoline_end-reset_trampoline
    ldir
    ret
reset_trampoline:
    DISP #8100
    di
    ld sp,#bff0
    ld bc,#7ffd
    ld a,#10
    out (c),a
    ld (#5b5c),a
    xor a
    ld i,a
    im 1
    ld iy,#5c3a
    jp 0
    ENT
reset_trampoline_end:

    INCLUDE "launch.inc"
    INCLUDE "scl.inc"
core_name: db '/BIN/DESXTOP.BIN',0
snap_command: db 'snapload '
core_handle: db 0
actual_read: dw 0
pending_error: db 0
selected_path: ds 128
wrapper_end:
