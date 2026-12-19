"""Extract just the verified x64 static library for the Windows build."""
import hashlib
from pathlib import Path
from urllib.request import urlopen
from zipfile import ZipFile
from io import BytesIO

url = "https://github.com/libsdl-org/SDL/releases/download/release-2.32.10/SDL2-devel-2.32.10-mingw.zip"
digest = "f15cff5fca62ec9381a016ef1d42a95c638cd72d2f226ba5781c76fe43dbd1ac"
member = "SDL2-2.32.10/x86_64-w64-mingw32/lib/libSDL2.a"
with urlopen(url, timeout=90) as stream:
    data = stream.read()
if hashlib.sha256(data).hexdigest() != digest:
    raise SystemExit("Incorrect SDL2 archive checksum. Check your download.")
with ZipFile(BytesIO(data)) as z:
    z.extract(member, Path(__file__).resolve().parents[1] / '.build-win')
