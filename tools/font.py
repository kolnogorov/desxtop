"""Build the modified SMART font. Copyright 2022 Bob Fossil; GPL-2.0-only."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def make_font():
    data = bytearray((ROOT/'assets/fonts/smart/SMART.FNT').read_bytes())
    pos = (ord('i')-32)*8+1
    data[pos:pos+7] = bytes(v >> 1 for v in data[pos:pos+7])
    # Private display codes 128/129, six-pixel arrows.
    data[96*8:] = bytes([6, 0, 0x20, 0x60, 0xf8, 0x60, 0x20, 0,
                         6, 0, 0x20, 0x30, 0xf8, 0x30, 0x20, 0])
    # Four-phase renderer assumes exactly six ink columns; byte 0 is metadata.
    assert len(data) == 98*8
    assert all(not (value & 3) for i,value in enumerate(data) if i % 8)
    return bytes(data)
