# SMART font

Copyright © 2022 Bob Fossil. Licensed under **GNU GPL version 2 only**; see [LICENSE](../../../LICENSE).

`SMART.FNT` and `font_smart.asm` are the unmodified font data and editable assembly source supplied with Bob Fossil's file browser. The browser distribution itself is not included in this repository.

Each character has one metadata byte followed by seven bitmap bytes. `tools/font.py` produces the desxtop variant at build time:

- moves the lowercase `i` one pixel to the right;
- adds left/right arrows at character codes 128 and 129;
- keeps the bitmap within six columns.

The renderer leaves the first scanline of each character cell blank. The source files retain their original copyright notice. The modified font is distributed with the same GPL-2.0-only license.
