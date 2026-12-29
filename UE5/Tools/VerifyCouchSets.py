"""Compare the released package inventory and the two placed static mesh surveys.
Usage: python Tools/VerifyCouchSets.py <checkpoint directory>
"""
from pathlib import Path
import sys,hashlib,csv
root=Path(__file__).resolve().parents[1]
d=root/'Verification'/'Wardrobe'
previous=Path(sys.argv[1]).resolve()
def scan(base,folder):
    return {p.relative_to(base).as_posix():hashlib.file_digest(p.open('rb'),'sha256').hexdigest()
            for p in (base/folder).rglob('*') if p.is_file()}
def compare(folder):
    a,b=scan(previous,folder),scan(root,folder)
    assert set(a)<=set(b), sorted(set(a)-set(b))
    changes=sorted(k for k in a if a[k]!=b[k])
    adds=sorted(set(b)-set(a))
    with (d/(folder+'Delta.csv')).open('w',newline='') as file:
        w=csv.writer(file)
        w.writerow(['file','released','current'])
        for k in changes+adds:w.writerow([k,a.get(k,''),b[k]])
    print(folder,len(a),len(b),len(changes),'changed,',len(adds),'new')
    return changes,adds
def actors(stem):
    records={}
    for row in (d/(stem+'.tsv')).read_text(encoding='utf-8-sig').splitlines():
        name,*fields=row.split('\t')
        assert name not in records
        records[name]=fields
    return records
a,b=actors('Before'),actors('After')
assert set(a)<=set(b)
old=set()
for name,p in a.items():
    q=b[name]
    if p==q:continue
    tags=p[0].split('|')
    id=int(tags[0].removeprefix('HRPiece_'))
    assert 1085<=id<=1127 and p[:-2]==q[:-2] and q[-2:]==['01000','NoCollision'], (name,p,q)
    old.add(id)
assert old==set(range(1085,1128)),old
new=set()
for name in set(b)-set(a):
    p=b[name]
    tags=p[0].split('|')
    id=int(tags[0].removeprefix('HRSet_'))
    assert p[-2:]==['10000','NoCollision'] and p[3].startswith('/Game/HouseRunner/CouchSets/SM_'),p
    parts=[58] if id<1405 else [68,902,63,52,61]
    assert all(f'HRSupport_{g}' in tags for g in parts)
    new.add(id)
assert new==set(range(1400,1410)) and len(b)-len(a)==10
print('Placed static meshes',len(a),'->',len(b),len(a)-43,'unchanged, 43 retired, 10 added')
changed,added=compare('Content')
assert changed==['Content/HouseRunner/Apartment.umap'],changed
assert len(added)==39 and all('/CouchSets/' in k for k in added),added
changed,added=compare('Source')
for p in changed+added:print(p)
for folder in ('Config','Shaders','Build'):
    assert compare(folder)==([],[])
print('PASS released content, actor transforms, tags, material paths, profiles, visibility, support links')

