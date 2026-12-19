"""Restore the large mesh with an atomic rename, including parallel builds."""
from pathlib import Path
import hashlib
import os
import shutil
import tempfile
import zipfile

assets = Path(__file__).resolve().parents[1] / 'assets'
target = assets / 'room.d3'
expected = '05ec4f550f2a32035d2f496caebc477f2b58889bbdd78947f48daa03075078e6'

def valid(path):
    h = hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(block)
    return h.hexdigest() == expected

def main():
    if target.exists() and valid(target):
        return
    with tempfile.NamedTemporaryFile(dir=assets, prefix='room.d3.tmp', delete=False) as out:
        temp = Path(out.name)
    try:
        with zipfile.ZipFile(assets / 'room.zip') as archive, archive.open('room.d3') as src, temp.open('wb') as out:
            shutil.copyfileobj(src, out)
        if not valid(temp):
            raise SystemExit('Apartment checksum mismatch. Restore assets/room.zip from the release.')
        os.replace(temp, target)
    finally:
        temp.unlink(missing_ok=True)

if __name__ == '__main__':
    main()
