"""Package the exact built binaries, installation guide and matching source."""
from pathlib import Path
import hashlib
import json
import re
import shutil
import tempfile
import zipfile

ROOT=Path(__file__).resolve().parents[1]
VERSION=(ROOT/'VERSION').read_text(encoding='utf-8').strip()
if not re.fullmatch(r'\d+\.\d+\.\d+', VERSION):
    raise ValueError('VERSION must contain MAJOR.MINOR.PATCH')
NAME=f'desxtop-{VERSION}'


def is_source_file(path):
    # Keep local assistant instructions out of source archives as well as Git.
    name=path.name.lower()
    instructions={'agents.md','agents.override.md','claude.md','claude.local.md',
                  'gemini.md','codex.md','skill.md','copilot-instructions.md'}
    private_sources={'src/dxprobe.asm','src/dxstart.asm','src/console.inc'}
    return (path.is_file() and path.relative_to(ROOT).as_posix() not in private_sources
            and '__pycache__' not in path.parts
            and path.suffix!='.pyc' and name not in instructions
            and not name.endswith('.instructions.md')
            and not any(part.startswith('.') for part in path.relative_to(ROOT).parts))


def package_into(dest):
    files={
        'SD/BIN/DSX':ROOT/'build/bin/DSX',
        'SD/BIN/DESXTOP.BIN':ROOT/'build/bin/DESXTOP.BIN',
        'SD/SYS/NMI.SYS':ROOT/'build/bin/NMI.SYS',
        'README.md':ROOT/'README.md',
        'README.ru.md':ROOT/'README.ru.md',
        'LICENSE':ROOT/'LICENSE',
        'SOURCE/README.md':ROOT/'README.md',
        'SOURCE/README.ru.md':ROOT/'README.ru.md',
        'SOURCE/.github/workflows/release.yml':ROOT/'.github/workflows/release.yml',
    }
    for name in ('VERSION','LICENSE','NOTICE.md','CHANGELOG.md','esxdos.html','.gitignore','.gitattributes'):
        files['SOURCE/'+name]=ROOT/name
    for name in ('build.py','font.py','package.py'):
        files['SOURCE/tools/'+name]=ROOT/'tools'/name
    for directory in ('src','assets'):
        for p in (ROOT/directory).rglob('*'):
            if is_source_file(p):
                files['SOURCE/'+p.relative_to(ROOT).as_posix()]=p
    # Only our three SD binaries are shipped. SNAPLOAD remains an external
    # runtime dependency of the user's already installed esxDOS.
    for name,source in files.items():
        out=dest/name
        out.parent.mkdir(parents=True,exist_ok=True)
        shutil.copyfile(source,out)
    # The same user guide is available at the archive root; its images and
    # supplementary documents live alongside the bundled source.
    for guide_name in ('README.md','README.ru.md'):
        guide=(dest/guide_name).read_text(encoding='utf-8').replace(
            '(https://kolnogorov.github.io/desxtop/esxdos.html', '(esxdos.html')
        (dest/'SOURCE'/guide_name).write_text(guide,encoding='utf-8')
        guide=guide.replace('(assets/', '(SOURCE/assets/')
        for name in ('NOTICE.md','CHANGELOG.md','esxdos.html'):
            guide=guide.replace(f'({name})', f'(SOURCE/{name})')
            guide=guide.replace(f'({name}#', f'(SOURCE/{name}#')
        (dest/guide_name).write_text(guide,encoding='utf-8')
    manifest={name:{'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()}
              for name,p in files.items() if name.startswith('SD/')}
    (dest/'binaries.json').write_text(json.dumps({'version':VERSION,'files':manifest},indent=2)+'\n')
    archive=dest.parent/(NAME+'.zip')
    with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
        for name in sorted(files):
            z.write(dest/name,name)
        z.write(dest/'binaries.json','binaries.json')
    with zipfile.ZipFile(archive) as z:
        assert z.testzip() is None
        for name in manifest:
            assert z.read(name)==files[name].read_bytes()
        assert sorted(n for n in z.namelist() if n.startswith('SD/'))==sorted(manifest)
    checksum=hashlib.sha256(archive.read_bytes()).hexdigest()
    archive.with_suffix('.zip.sha256').write_text(f'{checksum}  {archive.name}\n',encoding='ascii')
    print(archive)
    print(json.dumps(manifest,indent=2))


def main():
    release=ROOT/'build/release'
    release.mkdir(parents=True,exist_ok=True)
    # Fresh generated staging tree: no stale private files from an older build.
    with tempfile.TemporaryDirectory(prefix='.'+NAME+'-',dir=release) as staging:
        package_into(Path(staging))


if __name__=='__main__':
    main()
