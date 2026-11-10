    DEVICE ZXSPECTRUM128
    DEFINE BROWSER_NMI
    ORG #2f00
    INCLUDE "wrapper.inc"
    ASSERT wrapper_end <= #3d00
    SAVEBIN "../build/bin/NMI.SYS",wrapper_entry,wrapper_end-wrapper_entry
