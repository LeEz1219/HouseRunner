"""Procedural PBR trims in continuous textile coordinates.

Run with Python 3, Pillow and NumPy. Both bands use a 55 x 27.5 mm repeat.
Repeat U only. V=0 is the free scallop, V=1 the sewn edge. A is yarn
coverage, RGB is unassociated sRGB white thread with baked low relief.
All ornaments are drawn in local textile coordinates and wrapped in X.
"""
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

OUT = Path(__file__).resolve().parent / "Textures"
W,H = 1024,512
S = 3        # mask supersampling
P = 24       # apron for filtering the U seam
PI = np.pi
sin,cos = np.sin,np.cos
V = lambda x,y: np.array([x,y],float)
def unit(a): return np.stack((cos(a),sin(a)),axis=-1)
def perp(P): return np.stack((-P[...,1],P[...,0]),axis=-1)
def lens(path): return np.linalg.norm(path,axis=-1,keepdims=True)
def normal(v): return perp(v)/np.maximum(lens(v),1.e-9)
def samples(n=81): return np.linspace(0,1,n)
def curve(*points,n=81):
    """Quadratic and piecewise cubic Beziers."""
    t = samples(n)[:,None]
    m = 1-t
    if len(points)==3:
        a,b,c=np.asarray(points)
        return m*m*a+2*m*t*b+t*t*c
    if len(points)==2: return m*points[0]+t*points[1]
    a,b,c,d=np.asarray(points[:4])
    z=m**3*a+3*m*m*t*b+3*m*t*t*c+t**3*d
    if len(points)>4:
        return np.vstack([z[:-1],curve(*points[3:],n=n)])
    return z
def length(path): return np.sum(lens(np.diff(path,axis=0)))
def point(path,t):
    d=np.r_[0.,np.cumsum(lens(np.diff(path,axis=0)))]
    return np.stack([np.interp(t*d[-1],d,c) for c in path.T],axis=-1)

class Band:
    def __init__(self,style):
        size=(S*(W+2*P),S*H)
        self.style=style
        self.A=Image.new('L',size)
        self.B=Image.new('L',size)
        self.ad=ImageDraw.Draw(self.A)
        self.bd=ImageDraw.Draw(self.B)
        self.base()
    def wraps(self,path):
        coords=(path+V(W/2+P,0))*S
        l,h=coords[:,0].min(),coords[:,0].max()
        for k in (0,-1,1):
            if h+S*(W*k+13)<0 or l+S*(W*k-13)>self.A.width: continue
            yield list(map(tuple,coords.astype(int)+np.array([S*W*k,0])))
    def fill(self,path,a=170,b=64):
        for p in self.wraps(path):
            self.ad.polygon(p,a)
            self.bd.polygon(p,b)
    def line(self,path,w=4,a=253,b=190):
        for p in self.wraps(path):
            width=max(1,round(S*w))
            if a is not None: self.ad.line(p,a,width,'curve')
            self.bd.line(p,b,width,'curve')
    def cord(self,path,w=7):
        """Couching with a raised spine and transverse binding stitches."""
        self.line(path,w,250,135)
        self.line(path,w*.62,255,221)
        if w<4: return
        t=samples(max(3,int(length(path)/3.7)))
        xy=point(path,t)
        n=normal(np.gradient(xy,axis=0))
        d=(n+.42*perp(n))*w*.42
        for p,q in zip(xy-d,xy+d): self.line(np.array([p,q]),1,None,161)
    def bead(self,pt,r=4):
        for p in self.wraps(np.array([pt])):
            x,y=p[0]
            for c,a,b in [(1,248,132),(.76,255,211),(.47,255,246)]:
                d=round(c*r*S)
                rect=(x-d,y-d,x+d,y+d)
                self.ad.ellipse(rect,a)
                self.bd.ellipse(rect,b)
    def ribbon(self,inner,outer,weight=1.,sewn=4,holes=False):
        """Radial satin stitching across a pair of guide rails."""
        self.fill(np.vstack([inner,outer[::-1]]),int(135*weight),62)
        n=max(5,round(max(length(inner),length(outer))/3.9))
        knot=samples(n)
        a,b=[np.array([np.interp(knot,samples(len(c)),c[:,i]) for i in range(2)]).T for c in (inner,outer)]
        for i,(u,v) in enumerate(zip(a,b)):
            if holes and i%9 in (0,1): continue
            self.line(np.array([u,v]),2.3,int((213+(i%3)*9)*weight),94+(i*17)%39)
        if sewn:
            self.cord(inner,sewn*.75)
            self.cord(outer,sewn)
    def edge(self,x):
        if self.style=="Rose":
            return 23+61*sin(PI*x/512)**2+22*sin(PI*x/W)**2
        return 24+60*sin(PI*x/512)**2+29*sin(PI*x/W)**2
    def base(self):
        # Bias braid, picot loops and ladder at the top.
        x=np.linspace(-512,512,1025)
        p=np.stack([x,self.edge(x)],axis=1)
        def offset(d): return p + V(0,d)
        for i in range(-24,24):
            t=samples(31)
            u=(i+t)*W/48
            y=self.edge(u)
            p1=np.stack([u,y-10*sin(t*PI)],axis=1)
            self.line(p1,2.8)
            self.bead(p1[15],3.1)
            self.line(np.stack([u,y+4+8*sin(t*PI)],axis=1),2.6)
        for d,w in ((0,5),(12,4.1),(18,2.2)): self.cord(offset(d),w)
        for y in (498,505,511):
            self.cord(curve((-512,y),(512,y)),5 if y!=505 else 3)
        for i in range(-32,32):
            x=16*i
            self.line(np.array([(x,497),(x+8,489),(x+16,497)]),2.2)
            self.bead((x+8,489),2.35)
    def leaf(self,p1,p2,p3,r=21,serrate=True):
        """Two satin fields either side of a curved central vein."""
        a=curve(p1,p2,p3)
        t=samples(len(a))[:,None]
        e=normal(np.gradient(a,axis=0))
        thick=r*sin(PI*t)**.8 * (1.1-.22*t)
        if serrate: thick*=1+.055*np.cos(16*PI*t)
        for s in [-1,1]:
            b=a+s*e*thick
            c=point(a,np.maximum(0,t[:,0]-.14*sin(PI*t[:,0])))
            self.ribbon(c,b,.87,3.2,True)
        self.cord(a,4.4)
    def curl(self,guide,w=5):
        p=curve(*guide,n=48)
        self.cord(p,w)
        self.bead(p[-1],w*1.32)
    def blossom(self,ctr,size,count=5,angle=0):
        # Little open blossoms with filigree petals and knotted centres.
        for i in range(count):
            e=unit(angle+i*2*PI/count)
            n=perp(e)
            def f(u,v): return ctr+(u*e+v*n)*size
            half=.49 if count<=5 else .36
            a=curve(f(.18,0),f(.53,-.07),f(.78,-half),f(1,-.14),f(1.09,-.025),f(.97,-.06),f(.94,0),n=22)
            b=curve(f(.18,0),f(.53,.07),f(.78,half),f(1,.14),f(1.09,.025),f(.97,.06),f(.94,0),n=22)
            self.ribbon(a,b,.96,3.25)
            self.line(np.array([f(.26,0),f(.76,0)]),2.4)
        self.bead(ctr,max(3,size*.145))
        for i in range(7): self.bead(ctr+size*.22*unit(i*PI*2/7),max(2,size*.074))
    def export(self):
        """Combine veil and stitched relief, shade thread normals in sRGB."""
        size=(W+2*P,H)
        a=np.asarray(self.A.resize(size,Image.Resampling.LANCZOS),dtype=float)/255
        b=self.B.resize(size,Image.Resampling.LANCZOS)
        h=np.asarray(b.filter(ImageFilter.GaussianBlur(1.4)),float)/255
        y,x=np.mgrid[0:H,0:W+2*P]+.5
        x-=W/2+P
        # Diamond tulle made of intersecting pairs of lightly twisted filaments.
        s=2*PI*x/16
        t=2*PI*y/12
        def yarn(q,wob):
            phi=q+.12*cos(wob*1.5)
            return np.exp(-7.3*(1.-cos(phi)))*(.72+.08*sin(wob*3))
        net=1.-.946*(1-yarn(s+t,s-t))*(1-yarn(s-t,s+t))
        net*=np.clip(y-self.edge(x)+.5,0,1)
        coverage=1-(1-net)*(1-a)
        height=h+.24*net*(1-a)
        gy,gx=np.gradient(height)
        grain=np.random.default_rng(17).normal(0,1,a.shape)
        relief=.89+.089*height-.57*gx-.76*gy+.018*grain
        # Keep transparent texels pale to avoid dark seams in distant mip levels.
        intensity=np.clip(np.where(coverage<.01,.94,relief),.68,1)
        rgba=np.stack([intensity,intensity*.995,intensity*.989,coverage],axis=2)
        data=np.uint8(np.round(rgba[:,P:-P]*255))
        Image.fromarray(data).save(OUT/(self.style+"Lace.png"))
        print(self.style, "alpha mean %.3f"%np.mean(data[:,:,3]/255),
              "open tulle %.3f"%np.mean(net[y>134]),
              "U boundary delta %.3f"%np.mean(np.abs(coverage[:,P]-coverage[:,-P-1])),
              "across %.3f"%np.mean(np.abs(np.diff(coverage,axis=1))))


def rose():
    d=Band("Rose")
    # S-shaped branches interlock across the repeat. Endpoints use the same
    # U seam position, allowing the small blossom to sit across two tiles.
    d.cord(curve((-534,224),(-458,371),(-330,359),(-249,308),(-163,250),(-226,165),(-124,135)),8)
    d.cord(curve((-180,283),(-251,437),(-427,466),(-504,222)),6)
    d.cord(curve((-83,400),(65,564),(159,283),(309,303),(416,319),(424,179),(546,260)),7)
    d.cord(curve((96,228),(209,247),(169,83),(330,156),(391,184),(359,282),(521,227)),7)
    d.curl([(-252,309),(-296,350),(-394,337),(-386,259),(-384,191),(-258,217),(-295,274),(-311,300),(-347,272),(-328,259)],5.6)
    d.curl([(314,303),(415,303),(461,378),(400,433),(352,475),(263,416),(324,365),(353,341),(388,395),(354,394)],6)
    d.curl([(157,176),(193,139),(202,86),(161,88),(138,89),(116,109),(146,116)],4)
    d.curl([(-421,364),(-480,293),(-519,370),(-483,406),(-451,438),(-409,404),(-444,385)],4.8)
    d.curl([(-181,188),(-237,68),(-99,66),(-122,122)],5.2)
    for a,b,c,r in [
        ((-232,296),(-226,228),(-332,166),24),
        ((-287,202),(-305,151),(-397,126),21),
        ((-373,331),(-432,307),(-443,216),18),
        ((-225,345),(-254,441),(-386,459),27),
        ((-227,340),(-320,340),(-353,380),17),
        ((-147,343),(-168,400),(-220,461),22),
        ((-201,172),(-172,132),(-211,119),14),
        ((68,439),(200,424),(200,315),20),
        ((113,434),(166,475),(260,401),21),
        ((161,394),(234,402),(288,325),17),
        ((162,206),(225,143),(315,237),30),
        ((196,210),(263,265),(297,248),14),
        ((382,215),(417,167),(418,92),17),
        ((456,239),(388,176),(483,114),21),
        ((357,291),(297,262),(240,292),14),
        ((-488,271),(-455,294),(-475,332),13),
        ((-312,363),(-380,338),(-412,348),12)]:
        d.leaf(a,b,c,r)
    d.blossom(V(503,210),59,6,-.54)
    d.blossom(V(-218,313),42,5,-.36)
    d.blossom(V(331,286),47,5,0)
    d.blossom(V(-119,438),36,5,.12)
    d.blossom(V(-429,151),33,5,.24)
    d.blossom(V(44,107),36,5,.15)
    # Off-centre cabbage rose. Alternating arcs of curled petals open around
    # a spiral centre. f and g are the two satin rails of each petal.
    def flower(x,y,r):
        ctr=V(x,y)
        for j,(size,k,off) in enumerate([(1,6,-.8),(.746,5,-.15),(.508,4,.66),(.316,3,-.62),(.167,2,1.25)]):
            R=size*r
            for i in range(k):
                u=samples(101)
                a=off+2*PI*(i+1.24*(u-.5))/k
                v=sin(PI*u)**.8
                dr=(.042*sin(u*5*PI+i*2+j)+.027*sin(u*8*PI+i*4-j))*v
                outer=R*(.68+(.34+.05*sin(i*2.2+j))*v+dr)
                inner=R*(.68+(.016+.046*cos(i+1.3*j))*v-.12*sin(2*PI*u))
                f=ctr+unit(a)*inner[:,None]*V(1,.935)
                g=ctr+unit(a+.08*v)*outer[:,None]*V(1,.935)
                d.ribbon(f,g,.92,5.9 if j<3 else 4.5,True)
                if R>80:
                    p=.21*f+.79*g
                    d.line(p[10:90],2.3,249,195)
                    for i1 in range(4):
                        s=int(i1*19+18)
                        d.bead(p[s],2.5)
        p=samples(70)
        d.cord(ctr+unit(p*2.8*PI+.27)*((1-p)*r*.105)[:,None],4.6)
        d.bead(ctr,4)
    flower(-31,250,182)
    # Floating French knots against uncovered net above and beneath the rose.
    for i in range(-8,8):
        for j in range(6):
            p=V((i+.50*(j%2))*64,127+64*j)
            if d.A.getpixel((int((p[0]+512+P)*S),int(p[1]*S)))==0:
                d.bead(p,3.1)
    return d



def fan():
    d=Band("Fan")
    # Palm-shaped sprays and strings of pearls nest under the open fan.
    def spray(s):
        def pt(x,y): return V(x*s,y)
        def pts(*args): return [pt(x,y) for x,y in args]
        def leaf(a,b,c,r): d.leaf(*pts(a,b,c),r,serrate=False)
        d.cord(curve(*pts((36,447),(211,487),(420,418),(450,202))),6)
        d.cord(curve(*pts((104,459),(281,485),(431,404),(463,286))),4)
        d.cord(curve(*pts((252,420),(409,390),(487,310),(511,235))),5)
        d.curl(pts((98,403),(231,361),(264,457),(169,428)),4.7)
        d.curl(pts((413,305),(438,207),(392,114),(325,152),(281,175),(339,227),(362,176)),5)
        d.curl(pts((365,188),(394,162),(431,254),(373,274)),4.2)
        d.cord(curve(*pts((143,451),(311,428),(309,293))),5)
        d.cord(curve(*pts((288,408),(370,374),(380,275))),5)
        d.cord(curve(*pts((314,411),(375,450),(461,413))),4.8)
        b=curve(*pts((131,456),(267,509),(462,469),(510,292)))
        d.line(b,2.2)
        for p in point(b,samples(32)): d.bead(p,4)
        leaf((338,394),(393,397),(456,353),13)
        leaf((282,436),(363,480),(422,441),13)
        leaf((362,323),(354,300),(373,262),10)
        leaf((286,383),(272,347),(296,300),9)
        leaf((174,385),(247,329),(267,306),10)
        leaf((424,277),(384,234),(404,205),10)
        leaf((422,264),(413,203),(429,158),9)
        leaf((437,243),(410,166),(467,127),11)
        leaf((211,430),(240,380),(299,371),12)
        leaf((111,463),(164,446),(220,473),9)
        leaf((457,343),(437,302),(467,261),9)
        d.blossom(pt(398,308),43,5,-PI/2)
        d.blossom(pt(300,366),32,5,PI/2)
        d.blossom(pt(436,168),38,6,0)
        d.blossom(pt(468,415),28,6,0)
    for s in [-1,1]: spray(s)
    # Narrow lily petals meet across the repeat.
    def lily(center,ang,R,w):
        e=unit(ang-PI/2)
        n=perp(e)
        def f(u,v): return center+R*e*u+n*w*v
        p=curve(f(0,0),f(.58,.09),f(.68,2.04),f(1,0))
        q=curve(f(0,0),f(.58,-.09),f(.68,-2.04),f(1,0))
        d.ribbon(p,q,.87,4.2,True)
        d.cord(curve(f(.06,0),f(.99,0)),2.8)
        d.bead(f(.69,0),4)
    center=V(512,238)
    for a,r,w in [(0,154,26),(-.48,137,18),(.48,137,18),(-1.,102,14),(1.,102,14)]:
        lily(center,a,r,w)
    d.blossom(center,32,6,PI/2)
    d.bead(V(512,287),7)
    d.bead(V(512,306),4)
    # Nine plumes with graduated openwork, a satin border and an inset
    # pendant on each tip. Angles are measured out from the centre ray.
    t=samples(91)
    def polar(a,r): return V(0,443)+unit(a-PI/2)*np.asarray(r)[...,None]
    D=PI*13.7/180
    for i in range(-4,5):
        theta=D*i
        big=(i%2==0)
        u=t*2-1
        a=theta+D*u*.5
        arch=cos(PI*u*.5)**.8
        r=338+48*arch+3*abs(i)
        if big:
            g,h=polar(a,r),polar(a,r-19)
            d.ribbon(h,g,.98,5.4)
        else:
            g,h=polar(a,r-4),polar(a,r-13)
            d.ribbon(h,g,.93,4.8)
        d.cord(polar(a,r-27),3.1)
        for bead in polar(a,r-22)[5:-3:10]: d.bead(bead,2.7)
        # Radial teardrop-shaped tracery, kept open at its eye.
        da=.087*sin(PI*t)**.96 * (1+.36*(t-.5))
        rr=108+246*t
        for sign in [-1,1]:
            p=polar(theta+da*sign,rr)
            q=polar(theta+da*sign*(.55 if big else .78),rr)
            d.ribbon(p,q,.87,3.5)
        d.cord(curve(polar(theta,117),polar(theta,274)),5 if big else 3.6)
        d.bead(polar(theta,284),4.5)
        d.bead(polar(theta,296),3)
        if big:
            d.bead(polar(theta,313),8.5)
            d.bead(polar(theta,332),4)
        else:
            d.bead(polar(theta,309),4.6)
            d.bead(polar(theta,325),6)
        # Embroidered hinge scallop and seed pearl.
        d.ribbon(polar(a,101+43*arch),polar(a,128+48*arch),.95,4.1)
        d.bead(polar(theta,118),5)
        d.cord(polar(a,83+36*arch),3.1)
    for i in range(-5,5):
        a=(i+.5)*D
        p=curve(polar(a,12),polar(a,337))
        d.cord(p,8.6 if abs(a)>1 else 4.8)
        for r in [201,218,237,257,280,305,326]:
            d.bead(polar(a,r),3.6 if r<240 else 4.5)
    d.ribbon(polar((t-.5)*9*D,55),polar((t-.5)*9*D,74),.98,4.8)
    d.blossom(V(0,440),45,7,-PI/2)
    d.bead(V(0,440),10)
    return d

if __name__=="__main__":
    OUT.mkdir(exist_ok=True)
    rose().export()
    fan().export()

