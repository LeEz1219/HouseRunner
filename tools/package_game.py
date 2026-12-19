"""Create a standalone release ZIP without extra build files or the mesh archive."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import argparse
import os
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
os.chdir(root)
parser = argparse.ArgumentParser()
parser.add_argument("platform", choices=["Ubuntu-x86_64", "Windows-x64", "macOS-arm64"])
target = parser.parse_args().platform
name = 'HouseRunnerV0.1.0-' + target
Path('dist').mkdir(exist_ok=True)
out = Path('dist') / (name + '.zip')
files = [Path('PLAY.txt'), Path('SDL2-LICENSE.txt')]
if target == "macOS-arm64":
    app = Path("build-mac/HouseRunner.app")
    subprocess.run(["codesign", "--verify", "--strict", app], check=True)
    files += sorted(p for p in app.rglob("*") if p.is_file())
    assert (app / 'Contents/Resources/assets/room.d3') in files
else:
    subprocess.run([sys.executable, "tools/unpack_room.py"], check=True)
    files += [Path("HouseRunner.exe" if target == "Windows-x64" else "HouseRunner")]
    for directory in ["assets", "fonts", "shaders"]:
        files.extend(sorted(p for p in Path(directory).rglob("*")
                            if p.is_file() and p.name not in {'.DS_Store', 'room.zip'}
                            and not p.name.startswith('room.d3.tmp')))
with ZipFile(out, "w", ZIP_DEFLATED, compresslevel=6) as z:
    for p in files:
        if p.is_symlink():
            raise RuntimeError(f"Unexpected symlink {p}")
        member = p.relative_to("build-mac") if p.parts[0] == "build-mac" else p
        z.write(p, Path(name) / member)
with ZipFile(out) as z:
    if z.testzip() is not None:
        raise RuntimeError("ZIP integrity failure")
print(out)
