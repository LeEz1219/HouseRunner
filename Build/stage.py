"""Stage the game's runtime files for the EXE and the app bundle."""
from pathlib import Path
import filecmp
import shutil
import sys

root = Path(__file__).resolve().parents[1]

def runtime_files():
    yield Path('SDL2-LICENSE.txt')
    for folder in ('assets', 'shaders', 'fonts'):
        for path in sorted((root / folder).rglob('*')):
            if (path.is_file() and path.name not in {'.DS_Store', 'room.zip'}
                    and not path.name.startswith('room.d3.tmp')):
                yield path.relative_to(root)

if __name__ == '__main__':
    target = Path(sys.argv[1])
    for relative in runtime_files():
        src, dst = root / relative, target / relative
        dst.parent.mkdir(parents=True, exist_ok=True)
        if not dst.exists() or not filecmp.cmp(src, dst, shallow=False):
            shutil.copy2(src, dst)
