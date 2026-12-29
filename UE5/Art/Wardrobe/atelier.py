"""Sewing tools, procedural weave swatches and glTF writer. All authoring dimensions in mm."""
from pathlib import Path
from collections import defaultdict
import numpy as np
from numpy import sin,cos,pi,sqrt,exp,abs
from PIL import Image
import json,struct
ROOT=Path(__file__).resolve().parent
TEX=ROOT/'Textures'
def V(x,y,z=0): return np.stack(np.broadcast_arrays(x,y,z),axis=-1).astype(float)
def unit(a): return a/np.maximum(np.linalg.norm(a,axis=-1,keepdims=True),1e-10)
def bell(t): return exp(-t*t)
def ss(a,b,t):
    q=np.clip((t-a)/(b-a),0,1)
    return q*q*(3-2*q)
def blend(a,b,t): return a+(b-a)*np.asarray(t)[...,None]
def path(points,t):
    """Uniform cubic rail, interpolating the knots, linear tangent continuation at ends."""
    p=np.asarray(points,dtype=float)
    p=np.concatenate([(2*p[0]-p[1])[None],p,(2*p[-1]-p[-2])[None]])
    u=np.array(t)*(len(p)-3)
    i=np.clip(np.floor(u).astype(int),0,len(p)-4)
    d=(u-i)[...,None]
    a,b,c,e=(p[i+j] for j in range(4))
    return b+.5*d*((c-a)+d*((2*a-5*b+4*c-e)+d*(3*(b-c)+e-a)))
def frame(a):
    t=unit(a)
    side=unit(np.cross(V(0,0,1),t))
    return side,unit(np.cross(t,side))
def arclength(P,axis):
    step=np.linalg.norm(np.diff(P,axis=axis),axis=-1)
    lengths=np.cumsum(np.pad(step,[(1,0) if k==axis else (0,0) for k in range(2)]),axis=axis)
    return lengths
def texcoords(P,repeat=22):
    x,y=arclength(P,1),arclength(P,0)
    return np.stack([x.mean(0)[None,:]+0*y,y.mean(1)[:,None]+0*x],-1)/repeat
def weave():
    """Tiled yarn coverage from crossed filaments. Dotted tulle and plain hosiery."""
    TEX.mkdir(exist_ok=True)
    v,u=np.mgrid[:512,:512]/512.
    def strand(q,p): return np.maximum(0,cos(2*pi*q))**p
    for mode in ('HoldUps','Plumetis','Diamond','Charmeuse'):
        if mode=='HoldUps':
            # wales, loops and occasional doubled filaments
            a=strand(47*u+.13*cos(2*pi*34*v),2.5)
            b=strand(34*v+0.33*sin(2*pi*47*u),4)
            cov=.65+.22*a+.12*b
            col=.91+.06*a+.03*b
        elif mode=='Charmeuse':
            a=strand(70*v+.25*sin(2*pi*(10*u+11*v)),2)
            b=strand(21*u+35*v,1.5)
            cov=np.ones_like(a)
            col=.875+.08*a+.035*b
        else:
            a=strand(26*u+17*v,3)
            b=strand(26*u-17*v,3)
            dx=(u*2+.5*(np.floor(v*2)%2))%1-.5
            dy=(v*2)%1-.5
            mark=bell((dx*dx+dy*dy)/.007) if mode=='Plumetis' else bell((abs(dx)+abs(dy)-.144)/.036)
            cov=np.clip(.32+.24*(a+b)+.52*mark,0,1)
            col=.82+.14*(a+b)+.14*mark
        rgba=np.stack([col,col,col,cov],-1)
        Image.fromarray(np.clip(np.rint(rgba*255),0,255).astype('uint8')).save(TEX/(mode+'.png'))
def linear(hexcode):
    s=np.asarray(list(bytes.fromhex(hexcode)))/255.
    return list(np.where(s<=.04045,s/12.92,((s+.055)/1.055)**2.4))
def palette(pearl):
    # R, G, B in sRGB. Embedded alpha is multiplied by the tint opacity.
    if pearl:
        silk,bias,edge,shine,lace,mesh,leg,toe='f5ceac','cd8c78','ffede0','fff8ed','fff3d8','ffead7','fff8ef','f6cda8'
        trim='FanLace'
        base='Diamond'
        metal='f3bf79'
        stone='f7fbfc'
    else:
        silk,bias,edge,shine,lace,mesh,leg,toe='351426','9e153c','db4560','f09994','bb254d','321929','211625','271423'
        trim='RoseLace'
        base='Plumetis'
        metal='f6b581'
        stone='a30c36'
    return { # colour, roughness, opacity, metalness, texture
        'Tulle': (mesh,.415,.79 if pearl else .91,0,base),
        'Nylon': (leg,.29,.182 if pearl else .309,0,'HoldUps'),
        'Doubled': (toe,.41,.72 if pearl else .88,0,'HoldUps'),
        'Embroidery': (lace,.46,1.,0,trim),
        'Satin': (silk,.28,1.,0,'Charmeuse'),
        'Piping': (bias,.32,1.,0,'Charmeuse'),
        'Silk': (edge,.37,1.,0,None),
        'Thread': (shine,.52,1.,0,None),
        'Gold': (metal,.205,1.,.91,None),
        'Cabochon': (stone,.135,1.,.19,None),
        'Form': ('364978' if pearl else '706f72',.9,1.,0,None)}
class Panel:
    def __init__(self,name,mat,p,uv=None):
        self.name=name
        self.mat=mat
        self.p=p
        self.uv=texcoords(p) if uv is None else uv
    def mesh(self):
        # In authoring space the z axis is up. Swap y/z for glTF and reverse winding.
        p=self.p
        n,m=p.shape[:2]
        j=np.arange(m*n).reshape(n,m)[:-1,:-1].ravel()
        faces=np.vstack([j,j+m,j+1,j+1,j+m,j+m+1]).T.reshape(-1,3)
        nor=unit(np.cross(np.gradient(p,axis=1),np.gradient(p,axis=0)))
        pos=(p[:,:,[0,2,1]].reshape(-1,3)*.001).astype('<f4')
        norm=nor[:,:,[0,2,1]].reshape(-1,3).astype('<f4')
        uv=self.uv.reshape(-1,2).astype('<f4')
        if not all(np.all(np.isfinite(a)) for a in (pos,uv,norm)): raise ValueError(self.name)
        if np.min(np.linalg.norm(norm,axis=1))<.99: raise ValueError('collapsed normal '+self.name)
        return pos,norm,uv,faces.astype('<u4')
class Piece:
    def __init__(self,name):
        self.name=name
        self.panels=[]
        self.notes=[]
    def add(self,label,mat,P,uv=None):
        self.panels.append(Panel(label,mat,P,uv))
    def patch(self,label,mat,fn,nu,nv,tile=None):
        v,u=np.mgrid[0:1:complex(nv+1),0:1:complex(nu+1)]
        P=fn(u,v)
        uv=None
        if tile is not None:
            # Keep sampling inside the cut edge for the V seam of lace bands.
            uv=np.stack([u*tile,v*.993+.0035],-1)
        self.add(label,mat,P,uv)
    def cord(self,label,mat,f,r,n=64,sides=6,depth=1.):
        t=np.linspace(0,1,n+1)
        p=f(t)
        d=unit(np.gradient(p,axis=0))
        if np.max(abs(d[:,2]))>.92:
            ref=np.eye(3)[np.argmin(np.max(abs(d),axis=0))]
            side=unit(np.cross(ref,d))
            rise=unit(np.cross(d,side))
        else: side,rise=frame(d)
        a=np.linspace(0,2*pi,sides+1)[:,None,None]
        P=p[None]+r*(side[None]*cos(a)+rise[None]*sin(a)*depth)
        self.add(label,mat,P[::-1].copy())
    def elastic(self,label,mat,f,w,n=64,roll=.35,welt=True):
        def strip(t,v):
            s=(v-.5)*2
            p=f(t)
            side,up=frame(f(t+.0001)-f(t-.0001))
            tilt=roll*sin(9*t+.2)*sin(pi*t)
            return p+side*(s*w*.5*cos(tilt))[...,None]+up*(.65*(1-s*s)+.5*s*w*sin(tilt))[...,None]
        self.patch(label,mat,strip,n,5)
        if welt:
            for k in [.08,.92]:
                self.cord(label+' selvedge','Silk' if mat=='Piping' else 'Piping',lambda t:strip(t,k)+V(0,0,.16),.42,n,5)
        return strip
    def stitches(self,label,f,count,r=.24,mat='Thread'):
        # A single lockstitch run, with real gaps between the individual threads.
        t=(np.arange(count)[None,:,None]+np.array([.08,.43,.80])[None,None,:])/count
        p=f(t)
        side,_=frame(f(t+.0001)-f(t-.0001))
        h=V(0,0,np.array([.04,r*.86,.04]))
        stitch=p+side*np.array([-r,0,r])[:,None,None,None]+h
        stitch+=V(0,0,np.array([.03,.22,.03])[:,None,None])
        for j in range(count): self.add(label,mat,stitch[:,j])
    def ring(self,label,c,rx=5,ry=5,w=1.15,tilt=0):
        def loop(t):
            a=2*pi*t
            return c+V(rx*cos(a)*cos(tilt)-ry*sin(a)*sin(tilt),rx*cos(a)*sin(tilt)+ry*sin(a)*cos(tilt),.35*sin(a))
        self.cord(label,'Gold',loop,w,32,8)
    def gem(self,label,c,rx,ry,h,mat='Cabochon'):
        def shell(u,v):
            a=(v-.5)*pi*.98
            return c+V(rx*cos(a)*cos(2*pi*u),ry*cos(a)*sin(2*pi*u),h*sin(a))
        self.patch(label,mat,shell,16,10)
    def slider(self,c,tan,w=12):
        d=unit(tan)
        n=unit(np.cross(V(0,0,1),d))
        c=c+V(0,0,1.55)
        a,b=w/2+1,5.9
        def rect(t):
            angle=t*2*pi
            x,y=cos(angle),sin(angle)
            return c+n*(a*x/(x*x+.038)**.37)[...,None]+d*(b*y/(y*y+.038)**.37)[...,None]
        self.cord('adjuster','Gold',rect,1.04,44,7)
        self.cord('adjuster bridge','Gold',lambda t:c+n*((2*t-1)*a)[...,None]+V(0,0,.7),.91,6,7)
    def bow(self,c,size=1):
        for s in (-1,1):
            def loop(u,v):
                a=2*pi*u
                q=sin(pi*u)**.8
                return c+size*V(s*(1+15*q*q+1.45*(v-.5)*q),-2.3*q+4.4*sin(a)*q+(v-.5)*(4+7*q),1.5+q*(2.9-2*cos(a)+1.95*sin(a))+.55*sin(v*pi))
            self.patch('bow loop','Piping',loop,28,6)
            self.cord('bow binding','Silk',lambda t:loop(t,.965),size*.33,26,5)
            def tail(u,v):
                return c+size*V(s*(1+9*u+sin(4*u)+5*(v-.5)),(13+4*s)*u+2*sin(pi*u)-3*abs(2*v-1)*u**5,1.2+.96*sin(5*u)+.7*sin(pi*v))
            self.patch('bias-cut tail','Piping',tail,16,6)
        self.gem('knot',c+V(0,0,3.7*size),4*size,4.6*size,3*size,'Satin')
        self.ring('setting',c+V(0,0,6*size),2.35*size,2.35*size,.57*size)
        self.gem('stone',c+V(0,0,6.3*size),2.1*size,2.1*size,1.1*size)
    def apply(self,fn):
        ends=np.cumsum([p.p.size//3 for p in self.panels])
        arr=fn(np.concatenate([p.p.reshape(-1,3) for p in self.panels]))
        for p,pts in zip(self.panels,np.split(arr,ends[:-1])): p.p=pts.reshape(p.p.shape)
    def place(self,x,y,theta=0,scale=1):
        a=theta*pi/180
        def drape(p):
            return V(x+(p[:,0]*cos(a)-p[:,1]*sin(a))*scale,y+(p[:,0]*sin(a)+p[:,1]*cos(a))*scale,p[:,2]*scale)
        self.apply(drape)
        return self

def glb(filename,pieces,pearl,description):
    data={'asset':{'version':'2.0','generator':'HouseRunner / Couch tailoring','extras':{'description':description}},
          'scene':0,'scenes':[{'nodes':list(range(len(pieces)))}],'nodes':[],'meshes':[],'materials':[],'textures':[],'images':[],
          'samplers':[{'magFilter':9729,'minFilter':9987,'wrapS':10497,'wrapT':10497}],
          'bufferViews':[],'accessors':[],'extensionsUsed':['KHR_materials_sheen']}
    buffer=bytearray()
    def block(b,target=None):
        b=bytes(b)
        d={'buffer':0,'byteOffset':len(buffer),'byteLength':len(b)}
        if target:d['target']=target
        data['bufferViews'].append(d)
        buffer.extend(b)
        buffer.extend(bytes((-len(b))%4))
        return len(data['bufferViews'])-1
    def acc(a,kind):
        vec=kind!='SCALAR'
        d={'bufferView':block(a.tobytes(),34962 if vec else 34963),
           'type':kind,'count':len(a),'componentType':5126 if vec else 5125}
        if vec:d.update(min=a.min(0).tolist(),max=a.max(0).tolist())
        data['accessors'].append(d)
        return len(data['accessors'])-1
    swatches=palette(pearl)
    mats,tex={},{}
    for obj in pieces:
        batch=defaultdict(list)
        names=defaultdict(list)
        for panel in obj.panels:
            batch[panel.mat].append(panel.mesh())
            if panel.name not in names[panel.mat]:names[panel.mat].append(panel.name)
        prim=[]
        for mat,parts in batch.items():
            if mat not in mats:
                color,rough,opacity,metal,img=swatches[mat]
                pbr={'baseColorFactor':linear(color)+[opacity],'metallicFactor':metal,'roughnessFactor':rough}
                M={'name':mat,'pbrMetallicRoughness':pbr,'doubleSided':True,
                   'alphaMode':'BLEND' if opacity<1 or mat=='Embroidery' else 'OPAQUE'}
                if img is not None:
                    if img not in tex:
                        tex[img]=len(data['textures'])
                        data['images'].append({'name':img,'bufferView':block((TEX/(img+'.png')).read_bytes()),'mimeType':'image/png'})
                        data['textures'].append({'sampler':0,'source':len(data['images'])-1})
                    pbr['baseColorTexture']={'index':tex[img]}
                if not metal and mat!='Form':
                    fiber=np.array(linear(color))*.16+.045
                    M['extensions']={'KHR_materials_sheen':{'sheenColorFactor':fiber.tolist(),'sheenRoughnessFactor':min(rough+.14,1)}}
                mats[mat]=len(data['materials'])
                data['materials'].append(M)
            a,b,c,f=zip(*parts)
            z=np.cumsum([0]+[len(p) for p in a[:-1]])
            indices=np.concatenate([q+int(i) for q,i in zip(f,z)]).ravel()
            A={'POSITION':acc(np.concatenate(a),'VEC3'),'NORMAL':acc(np.concatenate(b),'VEC3'),'TEXCOORD_0':acc(np.concatenate(c),'VEC2')}
            prim.append({'material':mats[mat],'attributes':A,'indices':acc(indices,'SCALAR'),'extras':{'construction':names[mat]}})
        data['nodes'].append({'name':obj.name,'mesh':len(data['meshes'])})
        data['meshes'].append({'name':obj.name,'primitives':prim})
    data['buffers']=[{'byteLength':len(buffer)}]
    j=json.dumps(data,separators=(',',':')).encode()
    j+=b' '*((-len(j))%4)
    Path(filename).write_bytes(struct.pack('<4sII',b'glTF',2,28+len(j)+len(buffer))+struct.pack('<I4s',len(j),b'JSON')+j+struct.pack('<I4s',len(buffer),b'BIN\0')+buffer)

