"""Build desxtop with sjasmplus; no firmware distribution is required."""
from pathlib import Path
import argparse
import os
import shutil
import subprocess
from font import make_font

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--assembler', default=os.environ.get('SJASMPLUS'))
    args = parser.parse_args()
    assembler = args.assembler
    if not assembler:
        assembler = shutil.which('sjasmplus')
    if not assembler:
        parser.error('Specify --assembler PATH or SJASMPLUS')
    for name in ('bin', 'list'):
        (ROOT / 'build' / name).mkdir(parents=True, exist_ok=True)
    (ROOT/'build/font.bin').write_bytes(make_font())
    for source in ('src/browser.asm', 'src/dsx.asm', 'src/nmi.asm'):
        path = ROOT / source
        subprocess.run([assembler, '--nologo', f'--lst={ROOT / "build/list" / (path.stem + ".lst")}',
                        f'--sym={ROOT / "build/list" / (path.stem + ".sym")}', path.name],
                       cwd=path.parent, check=True)
        if path.stem == 'browser':
            size=(ROOT/'build/bin/DESXTOP.BIN').stat().st_size
            (ROOT/'build/core_size.inc').write_text(f'CORE_SIZE equ {size}\n')
    print('Built DESXTOP.BIN, DSX and NMI.SYS in build/bin/')


if __name__ == '__main__':
    main()
