"""Optional asset build from the HouseRunner HRM3 art and original texture inputs."""
import numpy as np
from PIL import Image,ImageFont,ImageDraw
import struct,sys
from pathlib import Path
out=Path('assets')
ue=Path(sys.argv[1])
old=Path(sys.argv[2])
def raw(name,im):
    (out/(name+'.rgba')).write_bytes(struct.pack('<II',*im.size)+im.convert('RGBA').tobytes())
raw('grain',Image.open(old/'grain.jpg'))
raw('plan',Image.open(old/'plan.jpg'))
raw('floor',Image.open(old/'floor.png'))
raw('prints',Image.open(ue/'Textures/Prints.png'))
atlas=Image.new('RGBA',(2048,2304),(255,255,255,0))
d=ImageDraw.Draw(atlas)
with (out/'widths.bin').open('wb') as w:
    for k,n in enumerate(['DMSans_400Regular','DMSans_700Bold','BarlowCondensed_700Bold']):
        font=ImageFont.truetype('fonts/'+n+'.ttf',88)
        for i in range(96):
            x=i%16*128;y=(i//16+k*6)*128
            d.text((x+8,y+92),chr(32+i),font=font,fill='white',anchor='ls')
            w.write(struct.pack('<f',font.getlength(chr(32+i))*.5))
d.rectangle((2000,2276,2047,2303),fill='white')
raw('ui',atlas)
meta=[];vertices=[];indices=[];first=0
S=np.fromfile(out/'shade.bin',dtype='u1').reshape(-1,4)
levels=[0,0,0]
with open(ue/'Apartment.hrm','rb') as f:
    magic,count=struct.unpack('<4sI',f.read(8))
    assert magic==b'HRM3'
    for i in range(count):
        j,g,b,n,t=struct.unpack('<5I',f.read(20))
        assert j==i+1
        a=np.fromfile(f,[('p','3f'),('n','3f'),('uv','2f'),('col','4u1')],n)
        ix=np.fromfile(f,'<u4',t*3).reshape(-1,3)
        p=a['p'][:,[1,0,2]]*.001
        kind=a['col'][:,3]
        vertex=np.empty(n,[('p','3f'),('n','4i1'),('col','4u1'),('uv','2u2'),('light','4u1')])
        vertex['p']=p
        vertex['n'][:,:3]=np.rint(a['n'][:,[1,0,2]]*127)
        vertex['n'][:,3]=0
        vertex['col']=a['col']
        vertex['uv']=np.rint(np.clip(a['uv'],0,1)*65535)
        vertex['light']=S[first:first+n]
        first+=n
        vertices.append(vertex.tobytes())
        counts=[]
        for level,pitch in enumerate([0,.004,.012]):
            reduced=ix
            if level and t>210 and not b&1 and not (kind>=14).any():
                # Merge only within the same material. Reuse original vertices, never move the collider.
                x,y,z=np.rint(p.T/pitch).astype('i8')
                key=((x*4096+y)*4096+z)*32+kind
                _,v,id=np.unique(key,return_index=True,return_inverse=True)
                test=v[id.ravel()][ix]
                u,w,r=test.T
                reduced=test[(u!=w)&(u!=r)&(w!=r)]
                if len(reduced)<8:reduced=ix
            levels[level]+=len(reduced)
            glass=kind[reduced[:,0]]==6
            if level and (len(reduced)>.91*t):
                counts.extend([0,0])
                continue
            for tris in [reduced[~glass],reduced[glass]]:
                counts.append(tris.size)
                indices.append((tris+first-n).astype('<u4').tobytes())
        meta.append(struct.pack('<9I',g,b,n,*counts))
with (out/'room.d3').open('wb') as f:
    f.write(struct.pack('<4s3I',b'D3HR',count,first,sum(map(len,indices))//4))
    f.writelines(meta);f.writelines(vertices);f.writelines(indices)
print('Room:',count,first,'LOD triangles:',levels)
