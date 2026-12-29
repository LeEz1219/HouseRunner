"""Extract support heights from RunnerAuthor -SurveyCouch and fit the staged patterns.
One scene unit corresponds to one millimetre. No writes to Content from Python."""
import struct,sys,collections
from tailor import *
D=ROOT.parents[1]/'Verification'/'Wardrobe'
def read(stem):
    raw=(D/(stem+'.bin')).read_bytes()
    groups=collections.defaultdict(list)
    k=0
    while k<len(raw):
        g,p,n=struct.unpack_from('<iii',raw,k)
        k+=12
        groups[g].append(np.frombuffer(raw,'<f4',9*n,k).reshape(-1,3,3))
        k+=36*n
    return {g:np.concatenate(a) for g,a in groups.items()}

def raster(tris,x0,y0,w,h):
    """Topmost LOD0 surface, barycentric interpolation at 1 mm intervals."""
    z=np.zeros((h,w))
    t=tris.astype(float)-[x0,y0,0]
    x,y=np.maximum(0,np.ceil(t[:,:,:2].min(1)).astype(int)).T
    a,b=np.minimum(np.floor(t[:,:,:2].max(1)).astype(int),[w-1,h-1]).T
    count=np.maximum(0,a-x+1)*np.maximum(0,b-y+1)
    ends=np.cumsum(count)
    for start in range(0,ends[-1],250000):
        i=np.arange(start,min(start+250000,ends[-1]))
        j=np.searchsorted(ends,i,side='right')
        off=i-(ends[j]-count[j])
        dx=off%(a[j]-x[j]+1)+x[j]
        dy=off//(a[j]-x[j]+1)+y[j]
        o=t[j,0]
        u,v=t[j,1]-o,t[j,2]-o
        det=u[:,0]*v[:,1]-v[:,0]*u[:,1]
        xx,yy=dx-o[:,0],dy-o[:,1]
        with np.errstate(divide='ignore',invalid='ignore'):
            su=(xx*v[:,1]-yy*v[:,0])/det
            sv=(yy*u[:,0]-xx*u[:,1])/det
        m=(su>=-1e-6)&(sv>=-1e-6)&(su+sv<=1.000001)&(abs(det)>1e-9)
        np.maximum.at(z,(dy[m],dx[m]),o[m,2]+su[m]*u[m,2]+sv[m]*v[m,2])
    return z
if __name__=='__main__' and 'info' in sys.argv:
    groups=read('Before')
    for k,t in sorted(groups.items()):
        print(k,len(t),np.round(t.min((0,1)),1),np.round(t.max((0,1)),1))
    a=raster(groups[58],140,490,700,550)
    print('front',[(490+y,round(a[y,324],2)) for y in range(10,72,3)])
    b=raster(groups[68],-1100,300,600,450)
    for y in range(50,408,25):
        u=np.flatnonzero(b[y]>440)
        if len(u): print(300+y,u[0]-1100,u[-1]-1100,b[y,50:565:48].round().astype(int))
    sys.exit(0)

def sample(z,x,y):
    i=x.astype(int)
    j=y.astype(int)
    u=x-i
    v=y-j
    return (1-u)*((1-v)*z[j,i]+v*z[j+1,i])+u*((1-v)*z[j,i+1]+v*z[j+1,i+1])
def project(groups,b):
    if not b:
        z=raster(groups[58],140,490,700,550)
        def fn(p):
            u,t,h=p.T
            x=472-u
            y=978-t
            # Roll over the upholstered lip. Follow the measured seat crown first.
            top=sample(z,x-140,np.maximum(y-490,27.))
            w=ss(442,461,t)
            bend=path([(536,452),(523,448),(511,444),(502,439),(498,427),(497,413)],np.clip((t-442)/65,0,1))
            angle=ss(447,501,t)*pi*.5
            depth=np.maximum(0,t-507)
            Y=y*(1-w)+bend[:,0]*w-h*sin(angle)-ss(0,167,depth)*(11+4*sin(.03*u+.014*t))
            Z=(top+.13)*(1-w)+bend[:,1]*w+h*cos(angle)-depth
            return V(x,Y,Z)
    else:
        z=raster(groups[68],-1100,300,600,450)
        # Let sheer panels bridge tight pleats instead of penetrating steep, convex crests.
        smooth=z.copy()
        for _ in range(14):
            smooth=.2*(smooth+np.roll(smooth,1,0)+np.roll(smooth,-1,0)+np.roll(smooth,1,1)+np.roll(smooth,-1,1))
        z=np.maximum(z+.32,smooth)
        def fn(p):
            u,t,h=p.T
            x=-1029+.874*(.82*t+.126*np.maximum(t-358,0))
            y=532-.862*u
            top=sample(z,x+1100,y-300)
            if top.min()<474:
                k=top.argmin()
                raise ValueError(('missing blue layer',x[k],y[k],top[k]))
            return V(x,y,top+h)
    return fn

def binary():
    groups=read('Before')
    target=ROOT/'Fitted.bin'
    with target.open('wb') as out:
        def number(*v): out.write(struct.pack('<'+'i'*len(v),*v))
        def name(n):
            assert len(n)<48 and n.isascii()
            out.write(n.encode().ljust(48,b'\0'))
        number(20261228,10)
        for b in (False,True):
            patterns=arrange(b)
            fn=project(groups,b)
            for i,obj in enumerate(patterns):
                obj.apply(fn)
                name(obj.name)
                number(1400+i+5*int(b))
                batch=collections.defaultdict(list)
                for panel in obj.panels:
                    pos,n,uv,f=panel.mesh()
                    batch[panel.mat].append((np.column_stack((pos[:,[0,2,1]]*1000,n[:,[0,2,1]],uv)).astype('<f4'),f))
                number(len(batch))
                for m,sub in batch.items():
                    name(m)
                    a,f=zip(*sub)
                    offsets=np.cumsum([0]+[len(l) for l in a[:-1]])
                    index=np.concatenate([k+int(j) for j,k in zip(offsets,f)]).astype('<u4')
                    points=np.concatenate(a)
                    number(len(points),len(index))
                    out.write(points.tobytes())
                    out.write(index.tobytes())
                print('Fitted',obj.name)
    # Native texture source is BGRA8, with a single uniform white swatch for metal and thread.
    with (ROOT/'Swatches.bin').open('wb') as out:
        textures=['White','HoldUps','Diamond','Plumetis','FanLace','RoseLace','Charmeuse']
        number(20261228,len(textures))
        for label in textures:
            rgba=np.asarray(Image.open(TEX/(label+'.png'))) if label!='White' else np.full((4,4,4),255,dtype=np.uint8)
            name(label)
            number(rgba.shape[1],rgba.shape[0])
            out.write(rgba[:,:,[2,1,0,3]].tobytes())
        for b in (False,True):
            for key,(color,rough,coverage,metal,tex) in palette(b).items():
                if key=='Form':continue
                name(('Pearl_' if b else 'Garnet_')+key)
                number(textures.index(tex or 'White'),int(coverage<1 or key=='Embroidery'))
                out.write(struct.pack('<6f',*linear(color),rough,coverage,metal))

def soup(label,t):
    import check_file as cf
    o=cf.Mesh.__new__(cf.Mesh)
    o.tris=t.astype(np.float64)
    o.lo=o.tris.min(1)
    o.hi=o.tris.max(1)
    o.levels=None
    o.name=str(label)
    o.mats=[str(label)]
    o.ends=np.array([len(t)])
    return o
def check(final):
    import check_file as cf
    G=read('After' if final else 'Before')
    G={k:v for k,v in G.items() if k not in (64,65)}
    if not final:
        with (ROOT/'Fitted.bin').open('rb') as f:
            def integer():return struct.unpack('<i',f.read(4))[0]
            assert integer()==20261228
            for i in range(integer()):
                label=f.read(48)
                id=integer()
                parts=[]
                for j in range(integer()):
                    mat=f.read(48)
                    n,m=integer(),integer()
                    pts=np.frombuffer(f.read(n*32),'<f4').reshape(-1,8)
                    faces=np.frombuffer(f.read(m*12),'<u4').reshape(-1,3)
                    parts.append(pts[:,:3][faces])
                G[id]=np.concatenate(parts)
    sets=sorted(k for k in G if k>=1400)
    assert sets==list(range(1400,1410)),sets
    checks=['outfit,other,crossingPairs,nearestSampleUpTo2mm']
    failures=0
    meshes={k:soup(k,v) for k,v in G.items()}
    for id in sets:
        for j in sorted(k for k in G if k<id):
            a,b=meshes[id],meshes[j]
            c=cf.crossings(a,b)
            closest=''
            if j==(58 if id<1405 else 68):closest=cf.form_contact(a,b)
            if c['crossingPairs']:print('CROSSING',c,flush=True)
            if closest!='':print(id,j,closest,flush=True)
            checks.append(f"{id},{j},{c['crossingPairs']},{closest}")
            failures+=c['crossingPairs']
    (D/('Contacts.csv' if final else 'Fit.csv')).write_text('\n'.join(checks)+'\n')
    print('Pairs',len(checks)-1,'Crossings',failures)
    if failures:sys.exit(1)
if __name__=='__main__':
    final='after' in sys.argv
    if not final: binary()
    check(final)

