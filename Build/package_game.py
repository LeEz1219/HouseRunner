"""Package a standard CMake build with relative paths for the player ZIP."""
import argparse
from pathlib import Path
import subprocess
import sys
from zipfile import ZIP_DEFLATED, ZipFile
from stage import root, runtime_files

folders = {'Ubuntu-x86_64': 'Ubuntu', 'Windows-x64': 'Windows', 'macOS-arm64': 'Apple'}
parser = argparse.ArgumentParser()
parser.add_argument('platform', choices=folders)
platform = parser.parse_args().platform
build = root / 'Build' / folders[platform]
# Use the configured build's version for all three platforms.
cache = (build / 'CMakeCache.txt').read_text(encoding='utf-8')
version = next(line.split('=', 1)[1] for line in cache.splitlines()
               if line.startswith('CMAKE_PROJECT_VERSION:STATIC='))
name = f'HouseRunnerV{version}-{platform}'
out = root / 'Build' / 'dist' / (name + '.zip')
out.parent.mkdir(exist_ok=True)
files = [(root, Path('PLAY.txt'))]
if platform == 'macOS-arm64':
    app = build / 'HouseRunner.app'
    subprocess.run(['codesign', '--verify', '--strict', app], check=True)
    if not (app / 'Contents/Resources/assets/room.d3').is_file():
        sys.exit('Missing apartment in app bundle')
    files.append((root, Path('SDL2-LICENSE.txt')))
    files.extend((build, p.relative_to(build)) for p in sorted(app.rglob('*')) if p.is_file())
else:
    subprocess.run([sys.executable, root / 'Build/unpack_room.py'], check=True)
    files.append((build, Path('HouseRunner.exe' if platform == 'Windows-x64' else 'HouseRunner')))
    files.extend((root, member) for member in runtime_files())

with ZipFile(out, 'w', ZIP_DEFLATED, compresslevel=6) as archive:
    for base, member in files:
        path = base / member
        if path.is_symlink():
            raise RuntimeError(f'Unexpected symlink {path}')
        archive.write(path, Path(name) / member)
with ZipFile(out) as archive:
    if archive.testzip() is not None:
        raise RuntimeError('ZIP integrity failure')
print(out)
