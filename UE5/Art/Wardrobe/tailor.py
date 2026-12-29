"""Offline fitting pass. No project, editor or network access.
Run with Python 3, numpy and Pillow in this directory. The forms are approximations.
Each asset keeps its own five nodes. Only Studies/*_Fit.glb include the proxy surface.
"""
from patterns import *
import argparse

def pose(b):
    if not b:
        left=stocking(b,-1)
        left.apply(lambda p:p*[-1,1,1])
        left.place(108,58,-2.8,.973)
        right=stocking(b,1).place(216,134,-2.3,1.017)
        # One leg trails in an S across the other, with unequal falls over the front rail.
        def sweep(p):
            x,y,h=p.T
            return V(x-66*bell((y-333)/121)+22*ss(490,676,y),y-10*sin(.025*x+.012*y),h)
        right.apply(sweep)
        top=bra(b).place(-103,127,-9,.981)
        shorts=briefs(b).place(-61,319,-16,.946)
        suspender=garter(b).place(-133,261,9,.898)
        return [left,right,top,shorts,suspender]
    left=stocking(b,-1).place(-105,21,2.15,.841)
    right=stocking(b,1).place(109,99,-.9,.829)
    top=bra(b).place(-5,115,9,.9)
    shorts=briefs(b).place(-3,323,12,.843)
    suspender=garter(b).place(1,233,-10,.855)
    def lean(p):
        x,y,h=p.T
        # A loose leg curves in along the bias and lies over the folded wing.
        return V(x-24*bell((y-278)/87),y+9*sin(.03*x-.007*y),h)
    right.apply(lean)
    return [left,top,right,shorts,suspender]

def surface(x,t,h,b):
    if b:
        # Inclined, rippled blanket stack. The y coordinate below follows projected length.
        y=.82*t+.126*np.maximum(t-358,0)
        a=ss(-27,336,y+14*sin(.016*x+.8))
        ripple=sin(.052*x+.69*sin(.012*t))+.34*sin(.089*x+.015*t)
        z=207*(1-a)+4.4*ripple+3.73*sin(.024*y-.02*x)+6*bell((y-68)/44)+3.2*bell((y-377)/16)
        return V(x,z+h,y)
    # Seat cushion roll: the two feet continue beyond the turn, losing support.
    bend=441
    radius=40.
    s=np.clip((t-bend)/radius,0,pi/2)
    r=t-bend-pi/2*radius
    f=ss(0,170,r)
    wrinkle=(2.2*sin(.016*x+.01*t)+1.3*sin(.027*t-.007*x))
    lip=1.4*bell((t-461)/4)
    y=np.minimum(t,bend)+radius*sin(s)+(h+lip)*sin(s)+f*(13+4.5*sin(x*.03+t*.014))
    z=-radius*(1-cos(s))-np.maximum(0,r)+(h+lip)*cos(s)+wrinkle
    return V(x,z,y)
def seat(b):
    q=Piece('Form')
    def grid(u,v):
        x=(u-.5)*(690 if b else 972)
        t=-172+v*(980 if b else 1132)
        return surface(x,t,0.,b)[...,[0,2,1]]
    # Form has a flush front face beyond the radius. Garments are free to hang.
    q.patch('layout form','Form',grid,224,316)
    if not b:
        a=q.panels[0].p
        a[:,:,1]=np.minimum(a[:,:,1],481.)
    return q

class Stack:
    """A height envelope in the unfolded coordinate chart. Later pieces rest on earlier ones."""
    def __init__(self):
        self.z=np.zeros((850,800),np.float32)
    def record(self,obj):
        # Sample the full triangles at submillimetre spacing. Work in small vector batches.
        lines=[]
        for panel in obj.panels:
            p=panel.p
            a,b,c,d=(v.reshape(-1,3) for v in (p[:-1,:-1],p[1:,:-1],p[:-1,1:],p[1:,1:]))
            lines.extend([np.stack([a,b,c],1),np.stack([d,b,c],1)])
        f=np.concatenate(lines)
        lengths=np.max(np.linalg.norm(f[:,1:,:2]-f[:,:1,:2],axis=2),axis=1)
        n=np.maximum(1,np.ceil(lengths*1.31).astype(int))
        for k in np.unique(n):
            sub=f[n==k]
            r,c=np.triu_indices(k+1)
            w=np.stack([k-c,c-r,r],1)/k
            for j in range(0,len(sub),1000):
                a=(w@sub[j:j+1000]).reshape(-1,3)
                x,y=np.rint(a[:,:2]).astype(int).T
                np.maximum.at(self.z,(y+66,x+400),a[:,2])
    def contact(self):
        # Spread point loads into bias-sized curves. Keep small trims above the envelope.
        u=self.z
        def dilate(a):
            return np.maximum.reduce((a,np.roll(a,-1,0),np.roll(a,1,0),np.roll(a,-1,1),np.roll(a,1,1)))
        u=dilate(dilate(u))
        for j in range(29):
            u=np.maximum(u,dilate(u)-(.18+.016*j))
        for i in range(11):
            u=.2*(u+np.roll(u,-1,1)+np.roll(u,1,1)+np.roll(u,-1,0)+np.roll(u,1,0))
        def on(x,y):
            ix=x+400
            iy=y+66
            i=ix.astype(int)
            j=iy.astype(int)
            l=ix-i
            k=iy-j
            return ((1-l)*u[j,i]+l*u[j,i+1])*(1-k)+((1-l)*u[j+1,i]+l*u[j+1,i+1])*k
        return on

def arrange(b):
    pieces=pose(b)
    stack=Stack()
    for i,obj in enumerate(pieces):
        rest=stack.contact()
        def crumple(p):
            x,y,h=p.T
            q=(1 if not b else -1)*(.56+i*1.64)
            # Relax the parallel edges and break their symmetry. Bias wrinkles gather near seams.
            x=x+3.4*sin(y*.035+q+x*.006)+2.7*sin(.039*x-.012*y+q)
            y=y+4.1*sin(x*.039+.011*y+q)+2.21*sin(.018*x+.059*y+2*q)
            pleat=sin(.109*x+.042*y+q)+.48*sin(.157*x-.059*y-q)
            ridge=bell((y+17*sin(.021*x+q)-[272,205,168,384,280][i])/10)
            r=2.47*ridge+.72*pleat+1.36*sin(x*.039+y*.026+q)+.54*sin(.097*y-.018*x)
            if obj.name.endswith('Stocking'):
                r+=1.86*bell((sin(.037*x-.063*y+q))/.4)*ss(46,129,y)*(1-ss(397,476,y))
            h=h+r
            # A rounded lower limit allows straps to touch without cutting through.
            d=h-.94
            h=.485+.5*(d+sqrt(d*d+.39))
            return V(x,y,h+rest(x,y))
        obj.apply(crumple)
        if i<len(pieces)-1: stack.record(obj)
    return pieces
def export(b):
    name='Pearl' if b else 'Garnet'
    pieces=arrange(b)
    out=ROOT/'Assets'
    desk=ROOT/'Studies'
    for folder in (out,desk): folder.mkdir(exist_ok=True)
    glb(desk/(name+'_Layout.glb'),pieces,b,'Unfolded fitting chart, arranged garments only')
    for obj in pieces:
        obj.apply(lambda p:surface(*p.T,b)[:,[0,2,1]])
        pts=np.concatenate([q.p.reshape(-1,3) for q in obj.panels])
        print(obj.name,np.round(pts.min(0),1),np.round(pts.max(0),1))
    glb(out/(name+'.glb'),pieces,b,'Preliminary drape. Five independent pieces in metres. No collision or support proxy.')
    glb(desk/(name+'_Fit.glb'),pieces+[seat(b)],b,'Inspection copy with indicative support. Do not import the Form node.')
if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('set',choices=['Pearl','Garnet','Both'],default='Both',nargs='?')
    opt=cli.parse_args()
    weave()
    if opt.set!='Pearl': export(False)
    if opt.set!='Garnet': export(True)

