"""Summarise part extents and sRGB finish IDs. Run with the project directory as cwd."""
from struct import iter_unpack, unpack
from collections import Counter
from pathlib import Path
import csv
with Path("Content/RunnerData/assets/room.d3").open('rb') as f, open("Verification/Pieces.csv","w",newline="") as out:
    magic,n,nv,ni=unpack("<4I",f.read(16))
    assert magic==0x52483344 and n==4838
    parts=list(iter_unpack("<9I",f.read(n*36)))
    writer=csv.writer(out)
    writer.writerow("piece group flags faces x y z w d h kinds colors".split())
    for i,(group,flags,count,a,b,*_) in enumerate(parts):
        points=f.read(count*28)
        xyz=zip(*iter_unpack("<3f16x",points))
        bounds=[(round(min(v)*1000,3),round(max(v)*1000,3)) for v in xyz]
        finishes=Counter(points[19::28]).most_common()
        swatches=Counter((p[0],p[1],p[2]) for p in iter_unpack("<16x3B9x",points)).most_common(4)
        writer.writerow([i,group,flags,(a+b)//3]+[round((a+b)*.5,2) for a,b in bounds]+[round(b-a,2) for a,b in bounds]+[":".join(str(q) for q,c in finishes),":".join("%02x%02x%02x"%q for q,c in swatches)])
