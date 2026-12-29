"""Join actual editor exports. Executed only against generated verification tables."""
from pathlib import Path
import csv
from collections import Counter
v=Path(__file__).resolve().parents[1]/"Verification"
def rows(name):
    with (v/(name+'.csv')).open(encoding='utf-8-sig') as f:return list(csv.DictReader(f))
def by(name,key):return {r[key]:r for r in rows(name)}
base=by('Modeling','asset')
base.update(by('TangentAndSlabRefit','asset'))
base.update(by('GlazingRefit','asset'))
base.update(by('Refit','asset'))
compiled=by('CompiledMeshes','mesh')
pieces=by('Pieces','piece')
assert len(base)==4838 and len(compiled)==4990
merged=[]
for a in rows('Apartment'):
    key=a['asset']
    piece=a['piece']
    name=key.rsplit('/',1)[1]
    item=base[name]
    co=compiled[key]
    glass=''
    if '6' in pieces[piece]['kinds'].split(':'):
        group=int(a['group'])
        glass="iced" if group in (255,256) else "pane" if group in (368,370,406,407,408,967,968) else "dry"
    merged.append(dict(piece=piece,group=a['group'],asset=key,finish_indices=pieces[piece]['kinds'],glass=glass,
        modeling=item['modeling'],source_faces=item['sourceFaces'],author_faces=item['authoredFaces'],
        curved_base_faces=item['curvedFaces'],tufts=item['tufts'],lod_faces=co['faces'],nanite=co['nanite'],
        X=a['x'],Y=a['y'],Z=a['z']))
with (v/'ApartmentCoverage.csv').open('w',newline='') as f:
    w=csv.DictWriter(f,merged[0].keys());w.writeheader();w.writerows(merged)
print(len(merged),len(set(i['group'] for i in merged)),Counter(i['modeling'] for i in merged),Counter(i['glass'] for i in merged))
print({k:sum(int(i[k]) for i in merged)for k in ['source_faces','author_faces','curved_base_faces','tufts','lod_faces','nanite']})
characters=rows('CharacterEnhancements')
for chunk in (characters[:33],characters[33:73],characters[73:]):
    print(len(chunk),sum(int(x['detail_triangles']) for x in chunk),sum(int(x['main_triangles'])+int(x['accessory_triangles']) for x in chunk))
assert len(characters)==103 and min(int(c['detail_triangles'])for c in characters)>0
