; Minimal esxDOS 0.8.5+ ABI. M_GETVERSION is optional (not present before 0.8.7).
; External runtime: esxDOS 0.8.5+. See README.md for supported configurations.
ESX_DISK_STATUS equ #80
ESX_DISK_READ   equ #81
ESX_DISK_INFO   equ #84
ESX_DISK_EJECT  equ #85
ESX_VERSION    equ #88
ESX_AUTOLOAD   equ #90
ESX_OPEN       equ #9a
ESX_CLOSE      equ #9b
ESX_FSTAT      equ #a1
ESX_READ       equ #9d
ESX_WRITE      equ #9e
ESX_SEEK       equ #9f
ESX_OPENDIR    equ #a3
ESX_READDIR    equ #a4
ESX_GETCWD     equ #a8
ESX_CHDIR      equ #a9
ESX_MKDIR      equ #aa
ESX_CURRENT    equ '*'
ESX_READ_MODE  equ 1
ESX_ERR_TYPE   equ 4
ESX_ERR_IO     equ 6
ESX_ERR_NAME   equ 7
ESX_ERR_UNSUPPORTED equ 10

    MACRO ESX function
    IFDEF TEST_API
        call fake_esx
    ELSE
        IF function == ESX_DISK_READ || function == ESX_DISK_INFO || function == ESX_FSTAT || function == ESX_OPEN || function == ESX_READ || function == ESX_WRITE || function == ESX_OPENDIR || function == ESX_READDIR || function == ESX_GETCWD || function == ESX_CHDIR || function == ESX_MKDIR
            push hl
            pop ix
        ENDIF
        rst #08
    ENDIF
        db function
    ENDM
