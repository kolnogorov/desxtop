    DEVICE ZXSPECTRUM128
    ORG #2000
    INCLUDE "wrapper.inc"
    SAVEBIN "../build/bin/DSX",wrapper_entry,wrapper_end-wrapper_entry
