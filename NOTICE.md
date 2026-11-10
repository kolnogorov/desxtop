# Copyright and third-party notices

desxtop is distributed under the **GNU General Public License, version 2 only**. See [LICENSE](LICENSE).

## SMART font

Copyright © 2022 Bob Fossil. GPL-2.0-only.

The original bitmap and assembly source are in [`assets/fonts/smart`](assets/fonts/smart). desxtop modifies the lowercase `i`, adds two arrow glyphs and uses a fixed six-pixel advance with a blank top scanline. The modifications are expressed in [`tools/font.py`](tools/font.py) and the renderer source, so the distributed font can be rebuilt.

## External runtime and test dependencies

esxDOS, its firmware and its `SNAPLOAD` command are separate software, not part of this repository or the desxtop release archive. Users supply their installed esxDOS 0.8.5 or newer environment, including `/BIN/SNAPLOAD` for SNA and Z80 files.

The source of Bob Fossil's plugins and the supplied esxDOS binaries were consulted during API research. His alternative browser distribution is not included.
