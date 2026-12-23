"""Build a cast of thirty articulated jump scare creatures. Run in Blender 4.3."""
from pathlib import Path
import bpy, sys, math, random, re
from math import sin,cos,tau,pi,sqrt,exp
from mathutils import Vector as V, Euler
HERE=Path(__file__).resolve().parent
BASE=HERE.parents[1]
sys.path.insert(0,str(HERE))
import export
NAMES=re.findall(r'"([^"]+)"',(BASE/'src/horror_render.hpp').read_text().split('scareNames[30]={')[1].split('};')[0])
HUES=['7beadd','ffb358','f7d5fe','6cdaff','e4b1ff','ffab40','44eeca','ff6328','55d6ff','ddb9ff',
      'ff503a','b2fb48','1be6be','ff922e','fe3e5a','ff4a17','c088ff','ff9823','4ddafb','ffd89d',
      'ee5579','8addae','c093ff','fe712e','ff427d','ffb247','9fea4b','9d6dfb','7aeeff','ffbd4f']
INK='090713'; CAV='100811'; TAR='1e1b29'; STEEL='696278'; IVORY='e9d9be'; LIP='612132'
BONE='ba9b82'; RUST='804535'; BRASS='a87a42'; DUSK='37304b'; MEAT='8b3945'
PALE='a9b2bc'; SKIN='796659'; SICK='828166'; SEA='33515a'
def rgb(h):return tuple(int(h[i:i+2],16)/255 for i in (0,2,4))
def linear(c):return c/12.92 if c<.04045 else ((c+.055)/1.055)**2.4

def material(h):
    bright=h.startswith('+')
    col=h.lstrip('+')
    m=bpy.data.materials.get(h)
    if m is None:
        m=bpy.data.materials.new(h)
        m.diffuse_color=(*[linear(c) for c in rgb(col)],1)
        m['emission']=.98 if bright else 0.
        m.use_nodes=True
        bs=m.node_tree.nodes.get('Principled BSDF')
        bs.inputs['Base Color'].default_value=m.diffuse_color
        if bright:
            bs.inputs['Emission Color'].default_value=m.diffuse_color
            bs.inputs['Emission Strength'].default_value=2
    return m

ORIGIN=(0,0,0)
def empty(name,coord,parent=None):
    o=bpy.data.objects.new(name,None)
    collection.objects.link(o)
    o.empty_display_size=.15
    o.location=coord
    o.parent=parent
    return o

# Rigid parts use an editable origin at their actual hinge. Work in the
# character's bind space while modelling to keep appendages aligned.
class Part:
    def __init__(self,name,center=ORIGIN,parent=None):
        self.center=V(center)
        self.name=name
        self.parent=parent
        self.v=[];self.f=[];self.slots=[];self.colors=[]
        self.key=None
        parts.append(self)
    def face(self,indices,col):
        if col not in self.slots:self.slots.append(col)
        self.colors.append(self.slots.index(col))
        self.f.append(indices)
    def attach(self):
        me=bpy.data.meshes.new(self.name)
        me.from_pydata([v-self.center for v in self.v],[],self.f)
        for c in self.slots:me.materials.append(material(c))
        me.polygons.foreach_set('material_index',self.colors)
        me.polygons.foreach_set('use_smooth',[True]*len(self.f))
        me.update()
        ob=bpy.data.objects.new(self.name,me)
        collection.objects.link(ob)
        self.ob=ob
        ob.parent=self.parent.ob if self.parent else motion
        ob.location=self.center-(self.parent.center if self.parent else V(ORIGIN))
        if self.key:
            bind=ob.location.copy()
            for t in range(41):
                rot,pos,scale=self.key(t/40)
                animate(ob,t,bind+V(pos),rot,scale)
    def tube(self,pts,radii,col,n=7,flat=1.):
        pts=list(map(V,pts))
        radii=[radii]*len(pts) if isinstance(radii,(int,float)) else radii
        start=len(self.v)
        prev=None
        for i,p in enumerate(pts):
            axis=(pts[min(len(pts)-1,i+1)]-pts[max(0,i-1)]).normalized()
            if prev is None:prev=V((0,1,0)) if abs(axis.y)<.9 else V((1,0,0))
            side=axis.cross(prev).normalized()
            prev=side.cross(axis).normalized()
            for j in range(n):
                a=j*tau/n
                self.v.append(p+max(.0007,radii[i])*(flat*cos(a)*prev+sin(a)*side))
        self.stitch(start,n,len(pts),col)
    def stitch(self,b,n,count,col):
        for k in range(count-1):
            for j in range(n):
                a=b+k*n+j
                c=b+k*n+(j+1)%n
                self.face((a,c,c+n,a+n),col)
        self.face(tuple(reversed(range(b,b+n))),col)
        b+=n*(count-1)
        self.face(tuple(range(b,b+n)),col)
    def loft(self,profile,col,n=14,warp=None):
        b=len(self.v)
        for k,(x,y,z,w,d) in enumerate(profile):
            for i in range(n):
                a=tau*i/n
                p=V((x+w*cos(a),y+d*sin(a),z))
                self.v.append(warp(p,a,k) if warp else p)
        self.stitch(b,n,len(profile),col)
    def orb(self,p,r,col,rot=ORIGIN,n=10,l=6):
        if isinstance(r,(int,float)):r=(r,r,r)
        b=len(self.v)
        mat=Euler(rot).to_matrix()
        for k in range(l+1):
            y=pi*(k/l-.5)*.976
            for i in range(n):
                a=tau*i/n
                self.v.append(V(p)+mat@V((r[0]*cos(a)*cos(y),r[1]*sin(a)*cos(y),r[2]*sin(y))))
        self.stitch(b,n,l+1,col)
    def loop(self,c,w,h,r,col,n=24,depth=0):
        self.tube([(c[0]+w*cos(i*tau/n),c[1]+depth*sin(i*tau/n),c[2]+h*sin(i*tau/n)) for i in range(n+1)],r,col,7)
    def spike(self,p,q,r,col,arc=ORIGIN):
        mid=V(p).lerp(V(q),.52)+V(arc)
        self.tube([p,mid,q],[r,.71*r,.002],col,8)
    def blade(self,pts,col):
        b=len(self.v)
        self.v.extend(map(V,pts))
        self.face(tuple(range(b,b+len(pts))),col)
def animate(ob,t,loc,rot,scale):
    ob.location=loc;ob.rotation_euler=rot;ob.scale=scale
    for field in ('location','rotation_euler','scale'):
        ob.keyframe_insert(field,frame=1+t)
def pulse(t,p=.315,w=.092):return exp(-((t-p)/w)**2)
def snap(t):return pulse(t,peak,.10)+.84*pulse(t,.65,.084)
def key(rot=ORIGIN,pos=ORIGIN,scale=(1,1,1)):return rot,pos,scale
def sway(amp,freq=8,offset=0,axis=1):
    def keys(t):
        r=[0,0,0]
        r[axis]=amp*(.7*sin(t*freq+offset)+snap(t))
        return key(r)
    return keys
def motion_keys(t):
    # 30 individual approaches. A held eye contact separates the two
    # attacks. Relative depth here is the distance from the framing rail.
    k=index
    a=(.295+.035*cos(k*1.8))
    intro=max(0,1-t/a)**1.65
    exit=max(0,(t-.775)/.225)**2
    beat=snap(t)
    distance=(3.8+1.4*cos(k))*intro+4.2*exit-.43*beat+.08*sin(24*t+k)
    pitch=.09*cos(15*t+k)+.16*beat-.1+.24*sin(k*7)*intro
    roll=.125*sin(10*t+k*5)+.19*cos(9*k)*beat+.09*sin(48*t+k)*pulse(t,.44,.17)
    yaw=.15*sin(13*t+k)+.45*cos(4*k)*intro
    if k==8:roll*=.26
    if k in (3,18,29):roll+=.24*cos(9*t)
    if k in (20,23,24,28):roll+=.46*sin(5*t)
    if k in (6,16,26):pitch-=.27*sin(12*t)
    x=1.1*sin(16*k-4)*intro+.104*cos(17*t+k)+.055*sin(51*t)*pulse(t,.64)
    z=.78*sin(k*4)*intro+.07*cos(20*t)+.04*sin(63*t)*beat
    if k in (0,8,11,17):distance-=.176*beat
    if k in (9,20,23,25,28):distance+=.182*beat
    if k in (2,7,14,16):roll+=.39*sin(8*t)
    if k in (4,9,15,19):x+=.271*cos(12*t)
    if k in (1,5,12,13):yaw+=.237*sin(14*t+k)
    return (x,distance,z),(pitch,roll,yaw)
def eye(part,c,r,mode=0,col=None):
    x,y,z=c
    color=glow if col is None else col
    if mode==0:
        part.orb(c,(1.1*r,.72*r,r),INK)
        part.orb((x,y-.5*r,z),(.58*r,.32*r,.62*r),color,n=12)
        part.orb((x,y-.83*r,z),(.11*r,.055*r,.45*r),INK)
    elif mode==1:
        part.orb(c,(r,.81*r,1.15*r),'d9d6bf',n=14)
        part.orb((x,y-.73*r,z),(.69*r,.24*r,.75*r),TAR)
        part.orb((x,y-.91*r,z),(.4*r,.14*r,.49*r),color)
        part.orb((x,y-1.02*r,z),(.21*r,.06*r,.36*r),CAV)
    else:
        part.orb(c,(1.27*r,.66*r,1.15*r),INK)
        part.orb((x,y-.68*r,z),(.18*r,.05*r,.18*r),color,n=8)
    part.orb((x-.16*r,y-1.05*r,z+.24*r),.09*r,'+ffffff',n=6,l=4)
def fangs(part,c,w,h,count,depth=.0,col=IVORY,stretch=1.):
    for k in range(count):
        a=(k/(count-1)-.5)*1.88
        z=sqrt(1-a*a)*h
        tooth=(.14+.21*rand.random())*stretch
        for s in (-1,1):
            x=c[0]+a*w
            y=c[1]+s*depth*sqrt(1-a*a)
            b=c[2]+s*z
            part.spike((x,y,b),(x-a*w*.08+.04*w*rand.uniform(-1,1),y-.067,b-s*h*tooth*(1.47 if k in (1,count-2) else 1)),w*1.02/count,col,(0,-.024,0))
def maw(part,c,w,h,count=11,lip=LIP,col=IVORY,stretch=1.):
    x,y,z=c
    part.orb((x,y+.049,z),(w,.084,h),CAV,n=20,l=10)
    part.loop(c,w,h,.048,lip)
    fangs(part,c,w,h,count,col=col,stretch=stretch)
def horn(g,x,s,h,color=BONE,branches=False):
    a,y,z=x
    line=[x,(a+.31*s*h,y+.07,z+.27*h),(a+.48*s*h,y+.03,z+.72*h),(a+.38*s*h,y-.09,z+1.09*h),(a+.24*s*h,y-.24,z+1.24*h)]
    g.tube(line,[.155,.121,.077,.038,.001],color,9)
    for i in range(4):
        b=V(line[0]).lerp(V(line[1]),i*.24)
        g.orb(b,(.153-i*.007,.145-i*.007,.096),TAR,(0,.73*s,0),n=8,l=4)
    if branches:
        for i in range(1,4):
            p=line[i]
            g.spike(p,(p[0]+.54*s*h,p[1]+.22,p[2]+.5*h),.111/i,color,(.084*s,0,-.076))
def drape(parent,x,y,z,w,d,h,col,fray=0):
    # Folded bell shape with a torn lower hem.
    def warp(p,a,k):
        p.y+=.063*sin(a*12+.27*k)
        p.x+=.055*cos(a*15+.19*k)
        if k==0:p.z+=fray*(.4*sin(13*a)-.64*cos(7*a))
        return p
    parent.loft([(x,y,z-h,w,d),(x,y,z-h*.7,w*.79,d*.84),(x,y,z-h*.26,w*.66,d*.73),(x,y,z-.06,w*.35,d*.54),(x,y,z,.06,.05)],col,42,warp)
def reach(s,col,claw=IVORY,x=1.48):
    # Asymmetric grasp with an opposed thumb. Scythe-shaped nails and
    # knuckle tendons articulate with the palm at the wrist.
    k=index
    jolt=.19*sin(5*k+s*1.7)
    x+=.22*cos(s*4+k*2.5)
    sleeve=Part('Frayed sleeve',(.719*s,.163,-1.099))
    arm=Part('Forearm',(.719*s,.163,-1.099))
    wrist=(x*s,-.668,-.413+jolt)
    elbow=(1.597*s,-.052,-.921)
    shoulder=(.72*s,.163,-1.099)
    cloth=TAR if k<10 else '41444b' if k not in (14,13) else SKIN
    arm.tube([shoulder,(1.273*s,.185,-1.109),elbow,wrist],[.213,.192,.156,.088],col,11)
    sleeve.tube([shoulder,(1.225*s,.17,-1.156),elbow,V(elbow).lerp(V(wrist),.34)],[.314,.24,.223,.194],cloth,12)
    for i in range(11):
        a=tau*i/11
        d=V((.174*cos(a),.139*sin(a),.107*sin(a)))
        sleeve.spike(V(elbow)+d,V(elbow).lerp(V(wrist),.304+.447*rand.random())+d,.052,DUSK if i%4==1 else cloth)
    arm.key=sleeve.key=lambda t:key((-.087+.229*snap(t),s*(.238*sin(10*t+1.96*s+k)+.25*snap(t)),-s*(.079+.215*snap(t))))
    hand=Part('Raking fingers',wrist,arm)
    def at(x,y,z):return V(wrist)+V((x*s,y,z))
    hand.tube([at(0,.04,-.02),at(0,-.029,.119),at(-.016,-.05,.288),at(-.025,-.068,.329)],[.097,.153,.186,.16],col,9,.56)
    for j in range(4):
        off=(j-1.5)*.085
        height=(.543,.611,.535,.455)[j]*(1+.164*sin(k+j))
        base=at(off-.027,-.061,.266)
        knuckle=at(1.58*off-.096,-.083,.295+height*.52)
        knuckle2=at(1.97*off-.174,-.19,.33+height)
        tip=at(1.78*off-.303,-.386,.26+height)
        hand.tube([base,knuckle,knuckle2,tip],[.047,.041,.036,.026],col)
        hand.tube([at(off*.38,-.081,.025),at(off*.81,-.136,.188),base],[.019,.024,.017],col)
        hand.orb(knuckle,.046,col,n=7,l=4)
        hand.orb(knuckle2,.041,col,n=7,l=4)
        hand.spike(tip,tip+V((-.089*s,-.174,-.151-.07*sin(j))),.035,claw,(0,-.052,.026))
    hand.tube([at(-.047,-.076,.04),at(-.182,-.111,.108),at(-.329,-.222,.165),at(-.363,-.305,.275)],[.093,.067,.047,.028],col)
    hand.spike(at(-.363,-.305,.275),at(-.279,-.405,.381),.035,claw,(-.026*s,-.043,.022))
    hand.key=lambda t:key((.27*sin(17*t+s)-.21*snap(t),-.31*s*sin(14*t+k)-.324*s,.128*s*sin(10*t)))

def skull(center=ORIGIN,scale=1,side=0):
    k=index
    face=Part('Cranium')
    # Sculpted temples, jaw, brow and cheek hollows, in face-local space.
    skin=[PALE,'685949','d4c8c0','accbd6','706288','c39576',SEA,'68565b','95abc8','878398',
          '8e8271','888062','415d57','ad7957','af9090','704434','43364f','a97549','615861','baa489'][k]
    variation=.036*sin(k*1.71)
    def warp(p,a,j):
        p.x*=1+variation+.012*sin(a*10+j)
        p.y+=.014*sin(a*10+j)+.012*sin(a*7-2*j)
        if p.y<0:
            p.y+=.15*exp(-((abs(p.x)-.318)/.26)**2-((p.z-.227)/.19)**2)
        return p
    face.loft([(0,-.23,-.76,.099,.14),(0,-.135,-.59,.366,.394),(0,-.035,-.3,.54,.529),
                (0,.05,-.105,.677,.66),(0,.035,.04,.721,.712),(0,.053,.203,.71,.72),
                (0,.07,.321,.708,.74),(0,.07,.46,.74,.77),(0,.085,.67,.692,.709),
                (0,.12,.884,.515,.51),(0,.13,1.014,.273,.267),(0,.13,1.048,.057,.05)],skin,30,warp)
    face.key=lambda t:key((.04*sin(9*t+k),.065*sin(18*t+k)+side*(.245-.17*snap(t)),side*.16*cos(t*11)),
                          (center[0],center[1]-.16*side*sin(t*18),center[2]+.08*side*cos(t*13)),(scale*(.917+.067*cos(7*k)),scale,scale*(.952+.062*sin(3*k))))
    pair=(0,2,1,2,0,1,1,2,1,2,1,1,2,0,1,2,0,2,1,2)
    for s in (-1,1):
        w=.316+.018*cos(k)
        z=.201+.027*sin(k*4+s)
        face.orb((s*w,-.562,z),(.279,.134,.21),TAR,(0,-s*.16,0),n=16)
        face.orb((s*w,-.622,z),(.237,.102,.182),CAV,(0,-s*.16,0),n=16)
        if k not in (3,14) and not(k==13 and s==1):
            eye(face,(s*w,-.69,z),.145 if k!=7 else .174,pair[k])
        # Sunken brows, cheekbone, slight lacerations and weeping eye trails.
        face.tube([(.097*s,-.655,.32),(.352*s,-.632,.46+variation),(.58*s,-.429,.424),(.648*s,-.316,.356)],[.049,.089,.053,.014],skin,9)
        face.tube([(.124*s,-.635,.061),(.394*s,-.646,.013),(.526*s,-.538,-.06),(.622*s,-.342,-.094)],[.026,.074,.081,.033],skin,9)
        for j in range(3):
            x=(.269+.115*j)*s
            y=-.699+.021*j*j
            face.tube([(x,y,.139),(x+.012*s,y-.028,.032),(x+.043*s,y-.017,-.1),(x+.022*s,y+.04,-.31-.27*rand.random())],[.027,.023,.012,.002],MEAT if k>=10 else TAR,5)
        face.orb((.08*s,-.764,-.046),(.053,.028,.067),CAV,(0,.22*s,0))
    face.tube([(0,-.646,.334),(0,-.728,.063),(0,-.763,-.047)],[.062,.081,.039],skin)
    # The upper teeth stay fixed. The lower arch, sinews and chin pivot
    # together around a hinge directly beneath the zygomatic arch.
    if k!=10:
        w=.299+.051*cos(2.7*k)
        if k in (7,18):w=.514
        if k in (2,6,11):w=.208
        if k in (0,14,19):w=.432
        lower=Part('Mandible',(0,-.26,-.164),face)
        h=.298+.074*sin(1.71*k)
        if k in (4,7,18):h=.164
        if k in (2,6,9,16):h=.419
        if k in (1,9,17):h=.396
        z=-.165-h
        lower.orb((0,-.529,z-.036),(w+.119,.229,h+.092),skin,n=16)
        lower.orb((0,-.736,z),(w,.085,h),CAV,n=22,l=8)
        lower.loop((0,-.774,z),w,h,.041,LIP if k!=16 else PALE)
        for s in (-1,1):
            for i in range(3):
                x=(w+.044*i)*s
                lower.tube([(x,-.692,-.192),(x+.017*s,-.745,z),(x-.04*s,-.682,z-h*.77)],[.013,.008,.022],LIP,5)
        # A smaller second row of inward-facing teeth and strands of
        # translucent-looking saliva keep the jaw from reading as a flat disk.
        if k in (0,1,4,6,7,9,11,13,14,16,19):
            for j in range(5):
                u=.145*j-.854
                if j>2:u+=1.06
                x=w*u
                y=-.845+.035*rand.random()
                b=.796*sqrt(1-u*u)*h
                lower.tube([(x,y,z+b),(x+.027,y-.028,z),(x-.016,y,z-b)],[.007,.003,.006],PALE if k<10 else MEAT,4)
            for j in range(15):
                a=tau*j/15
                base=(.89*w*cos(a),-.779,z+.91*h*sin(a))
                lower.spike(base,(.68*w*cos(a),-.821,z+.69*h*sin(a)),.021,'663332')
        if k in (6,11,13,15,19):
            tongue=Part('Lashing tongue',(0,-.816,z),lower)
            tongue.tube([(0,-.816,z),(.113,-.925,z-.186),(0,-1.103,z-.394),(-.209,-1.234,z-.493)],[.091,.081,.043,.001],MEAT)
            tongue.key=sway(.42,21,k)
        if k==17:
            lower.orb((0,-.83,z),(.146,.074,.275),glow)
            for j in range(-2,3):lower.tube([(j*.066,-.898,z+h*.85),(j*.089,-.93,z),(j*.066,-.898,z-h*.85)],.012,TAR)
        else:
            n=11 if k in (7,18) else 8
            for i in range(n):
                a=(i/(n-1)-.5)*1.85
                edge=sqrt(1-a*a)*h
                for s in (-1,1):
                    if k in (11,13,15) and rand.random()<.29:continue
                    obj=face if s>0 else lower
                    zz=z+s*edge
                    size=(.067+rand.random()*.086)*(.62 if k==18 else 1.)
                    obj.spike((w*a,-.813,zz),(w*a*.93,-.89,zz-s*size),1.03*w/n,BONE if k<10 else 'ad8a6d',(0,-.02,0))
        lower.key=lambda t:key((.016+.126*snap(t)+.04*sin(24*t+k),.064*sin(17*t+k),.07*sin(14*t+k)),
                               (0,.012,-.056*snap(t)),(1,1,.81+.34*snap(t)))
    else:
        face.orb((0,-.481,-.476),(.463,.225,.342),LIP)
        for j in range(11):
            x=(j-5)*.071
            face.spike((x,-.706,-.207),(x+.02,-.815,-.333-.156*rand.random()),.039,BONE)
            face.tube([(x,-.661,-.313),(x*.94,-.743,-.516),(x*.861,-.706,-.78-.56*rand.random())],[.047,.028,.004],MEAT,6)
    return face

def hair(face,haircol,count=24,length=1.):
    for s in (-1,1):
        locks=Part('Trailing locks',(.51*s,.0,.6),face)
        for j in range(count//2):
            a=rand.random()
            x=.61+.21*a
            z=.61+.27*rand.random()
            y=-.45+.65*rand.random()
            locks.tube([(.18*s,y*.64,.963),(x*s,y,z),((x+.127)*s,y-.09,.34),
                        ((x+.036)*s,y-.1,-.19),((x+.135)*s,y-.082,-.686),((x-.016)*s,y-.24,-.74-length*rand.random())],
                       [.099,.095,.073,.056,.032,.002],haircol if j%5 else DUSK,6)
        locks.key=sway(.088,11,s*2)
def rag(face):
    # Asymmetric, hooded cloth with an open face and ripped ends.
    for s in (-1,1):
        piece=Part('Torn veil',(.33*s,0,.73),face)
        for i in range(15):
            u=i/14
            x=.719+.398*u
            y=-.296+.79*u
            g=.18*sin(31*u)
            end=-1.09-.84*rand.random()
            a=(.075*s,y*.47,1.1)
            b=(s*x,y-.196,.634+.084*g)
            c=(s*(x+.09),y-.08+g,.052)
            d=(s*(x+.065),y-.063,-.651)
            e=(s*(x+.305),y+.033,end)
            piece.tube([a,b,c,d,e],[.074,.121,.144,.138,.008],PALE if i in (0,14) and index==2 else TAR if i%4 else DUSK,6,.39)
        piece.key=sway(.098,13,s*.57)
def circlet(face,col):
    face.tube([(.749*cos(i*pi/20),.016+.719*sin(i*pi/20),.594+.084*cos(i*pi/10)) for i in range(41)],.048,col)
    for j in range(-4,5):
        x=.72*sin(j*.34)
        y=-.727*cos(j*.34)
        face.spike((x,y,.59),(x*1.4,y-.08,.97+.168*cos(j*4)),.077,col)
def fungi(face,c,r):
    x,y,z=c
    face.tube([c,(x+.025,y-.08,z+.071),(x-.032,y-.09,z+r*.91)],[r*.38,r*.32,r*.315],PALE)
    face.orb((x-.032,y-.11,z+r*.91),(r,r*.86,r*.67),RUST,(.33,.1,0))
    for j in range(5):
        a=tau*j/5
        face.orb((x-.032+.63*r*cos(a),y-.11-.62*r,z+r*.91+.34*r*sin(a)),r*.103,glow,n=6,l=4)
def human(k):
    coat=Part('Shoulders')
    coat.loft([(0,.21,-2.49,1.258,.55),(0,.21,-1.29,1.27,.53),(0,.23,-.885,.819,.46),
                (0,.29,-.63,.394,.334),(0,.226,-.274,.243,.266)],TAR if k<10 else '3e4143',21)
    cloth=[TAR,DUSK,'8891a5',SEA,DUSK,'554541','2b4145',DUSK,TAR,TAR,TAR,'48483a',RUST,
           '4b4441','817a74',TAR,INK,TAR,DUSK,'4c443e'][k]
    # Pleated mantles, split lapels, bone clasps and uneven collar seams.
    # The lower hem recedes into the compositing fog before termination.
    drape(coat,0,.177,-.658,1.493,.843,2.467,cloth,.437)
    for s in (-1,1):
        coat.tube([(.317*s,.012,-.522),(.718*s,-.217,-.708),(.511*s,-.364,-1.063),(.053*s,-.521,-1.76)],
                  [.147,.244,.161,.037],cloth if k%2 else DUSK,10,.54)
        for j in range(6):
            x=(.372+.098*j)*s
            coat.tube([(x,.022,-.713),(.889*x,-.393,-1.109),(1.24*x,-.411,-1.687),(1.65*x,-.466,-2.791)],
                      [.082,.065,.058,.004],cloth if j%2 else TAR,6)
    for j in range(5):
        coat.orb((0,-.477-.055*j,-1.224-.29*j),(.056,.04,.057),BRASS if k%3 else BONE,n=7,l=4)
    if k==8:
        for s in (-1,1):
            face=skull((.596*s,0,s*.106),.797,s)
            hair(face,PALE if s==1 else INK,18)
            for j in range(9):
                face.tube([(.19*s,-.61,.767-.056*j),(.076*s,-.719,.642-.052*j),(.12*s,-.678,.513-.046*j)],.009,glow,5)
            reach(s,PALE)
        return
    face=skull()
    if k in (0,1,2,6,7,9):hair(face,INK if k!=2 else PALE)
    if k in (0,2,9,16):rag(face)
    if k in (0,3,4,6,7,9,10,11,13,14,16,18,19):
        for s in (-1,1):
            if k in (4,9,11,16) and s==-1:continue
            if k in (6,13,18,19) and s==1:continue
            reach(s,PALE if k<10 else SICK,x=1.568 if k==9 else 1.419)
    if k==0: # Shroud Widow
        for j in range(6):
            x=.157*(j-2.5)
            eye(face,(x,-.672+.39*x*x,.619+.095*cos(j*1.2)),.068,2)
        for s in (-1,1):
            fang=Part('Hook',(.66*s,0,-.135),face)
            fang.tube([(.524*s,-.425,-.134),(.702*s,-.729,-.414),(.648*s,-.784,-.773),(.289*s,-.93,-.917)],[.089,.102,.077,.002],BONE)
            fang.key=sway(.21,18,s)
    elif k==1: # Bell Wraith
        face.loft([(0,0,.465,1.238,1.064),(0,0,.548,1.18,1.006),(0,0,.753,.795,.762),
                   (0,0,1.113,.668,.633),(0,0,1.336,.27,.26)],BRASS,24)
        face.loop((0,0,1.396),.201,.222,.064,BRASS)
        for s in (-1,1):
            bell=Part('Tolling bell',(.882*s,-.36,.49),face)
            bell.tube([(.882*s,-.36,.49),(.913*s,-.469,-.165)],.021,BRASS)
            drape(bell,s*.913,-.469,-.165,.242,.242,.36,BRASS)
            bell.orb((s*.913,-.469,-.576),.077,BONE)
            bell.key=sway(.34,21,1.13*s)
    elif k==2: # Hollow Bride
        circlet(face,'c7b499')
        for i in range(12):
            x=.064*(i-5.5)
            face.tube([(x,-.809,.68),(x-.143,-.83,.23),(x+.039,-.912,-.43-.361*rand.random())],[.008,.006,.001],IVORY,5)
        for s in (-1,1):
            for j in range(3):
                for a in range(6):
                    u=tau*a/6
                    face.orb((s*(.57+.109*j)+.099*cos(u),-.53+j*.117,.683-.169*j+.091*sin(u)),(.076,.064,.072),LIP,n=7,l=4)
    elif k==3: # Frost Mourner
        for i in range(-8,9):
            x=.074*i
            y=-.771+.44*x*x
            face.spike((x,y,.367+.075*sin(i*2)),(x*1.057,y-.077,-.088-rand.random()*.51),.042,PALE if i%3 else glow)
            face.spike((x,.031,.776),(x*1.98,.091,1.06+rand.random()*.586),.094,PALE)
        for s in (-1,1):horn(face,(s*.514,-.21,.627),s,.724,'80bace',True)
    elif k==4: # Moth Oracle
        eye(face,(0,-.735,.604),.183,1)
        for s in (-1,1):
            wing=Part('Oracle wing',(.534*s,.224,.264),face)
            for j in range(12):
                u=j/11
                tip=(s*(1.139+1.028*sin(u*pi*.85)),.21-.317*sin(u*6),-1.245+2.78*u)
                wing.tube([(.47*s,.214,0),V(tip)*.731,tip],[.102,.236,.091],DUSK if j%3 else STEEL,7,.37)
            wing.loop((s*1.491,-.02,.57),.366,.41,.054,BRASS)
            eye(wing,(s*1.491,-.068,.57),.244)
            wing.key=sway(.412,25,1.61*s,2)
            face.tube([(.217*s,0,.85),(.554*s,0,1.452),(.932*s,-.15,1.614)],[.035,.016,.002],BRASS)
    elif k==5: # Candle Saint
        face.loop((0,.349,.283),1.305,1.304,.034,glow,48)
        for j in range(-4,5):
            x=.233*j
            z=.717+.211*cos(4*j)+.341*(1-abs(x))
            y=-.266-.36*cos(1.76*x)
            face.tube([(x,y,.564),(x,y,z)],[.108,.098],IVORY)
            flame=Part('Candle flame',(x,y,z),face)
            flame.tube([(x,y,z),(x-.018,y,z+.142),(x+.067,y,z+.327)],[.056,.106,.001],glow)
            flame.key=sway(.31,25,j)
            for i in (-1,0,1):
                face.spike((x+.051*i,y-.084,z),(x+.064*i,y-.113,.223+.137*sin(j+i)),.032,IVORY)
    elif k==6: # The Drowned
        for s in (-1,1):
            for j in range(6):
                fluke=Part('Gill fan',(.562*s,-.127,.365-.141*j),face)
                fluke.spike((.562*s,-.127,.365-.141*j),(s*(1.36+.172*cos(j*2)),.313,.86-.319*j),.16,SEA,(0,-.123,0))
                fluke.key=sway(.129,15,s+j)
            for j in range(11):
                x=s*(.563+.56*rand.random())
                face.orb((x,-.536,.65-1.48*rand.random()),.047*rand.random()+.023,'78a9a3',n=7,l=4)
    elif k==7: # Ash Child
        for s in (-1,1):
            face.orb((s*.761,0,.73),.435,TAR)
            for j in range(11):
                p=(.74*s,-.312,.611+j*.03)
                face.tube([p,(s*(.89+.18*rand.random()),-.439,.412),(1.22*s,-.48,-.58*rand.random())],[.052,.039,.004],INK)
        for j in range(12):
            x=rand.uniform(-.4,.4)
            face.tube([(x,-.675,.917),(.745*x,-.714,.627),(1.12*x,-.756,.531)],[.003,.008,.002],glow,4)
    elif k==9: # Whisper Choir
        for j in range(5):
            a=(j-2)*.996
            g=Part('Whispering mask',(0,.13,0))
            x,y,z=1.295*sin(a),-.328+.16*cos(a),1.067*cos(a)
            g.orb((x,y,z),(.354,.26,.511),PALE)
            for s in (-1,1):eye(g,(x+s*.129,y-.228,z+.091),.085,2)
            maw(g,(x,y-.28,z-.21),.096,.17,5)
            g.key=sway(.11,14,2*j)
    elif k==10: # Jawless Porter
        face.loft([(0,0,.602,.903,.879),(0,0,.77,.795,.799),(0,.01,1.108,.874,.771),(0,.01,1.182,.723,.71)],TAR,21)
        face.tube([(-.74,-.33,.615),(0,-1.012,.556),(.74,-.33,.615)],.069,BRASS)
        face.orb((0,-.842,.842),(.197,.066,.19),BRASS)
        eye(face,(0,-.907,.839),.116)
    elif k==11: # Rot Gardener
        for s in (-1,1):
            vine=Part('Seed runner',(.578*s,-.186,-.133),face)
            vine.tube([(.421*s,-.611,.211),(.883*s,-.735,-.012),(.931*s,-.606,-.682),(.618*s,-.522,-1.276)],[.086,.064,.041,.002],SEA)
            vine.key=sway(.18,16,s*1.89)
            for j in range(9):
                vine.spike((s*.893,-.616,.085-.124*j),(s*(.99+rand.random()*.37),-.747,.209-.124*j),.087,'506d37')
        for j in range(8):fungi(face,(.497*cos(j*2.8),-.331+.188*j/8,.759+.13*sin(j)),.245)
    elif k==12: # Sewer Diver
        face.loop((0,-.574,.047),.878,1.018,.125,BRASS,34)
        face.loop((0,-.677,.047),.818,.961,.046,STEEL,34)
        for j in range(16):
            a=j*tau/16
            face.orb((.878*sin(a),-.692,.047+1.018*cos(a)),.047,BONE,n=6,l=3)
        for j in range(-2,3):
            x=.264*j
            face.tube([(x,-.699,.787),(x,-.918,0),(x,-.718,-.711)],.023,RUST)
        for s in (-1,1):
            hose=Part('Diving hose',(.78*s,-.346,-.123),face)
            hose.tube([(.721*s,-.311,-.129),(1.27*s,-.519,-.056),(1.393*s,-.65,-.803),(.732*s,-.615,-1.408)],.161,TAR,13)
            for j in range(9):hose.orb(((1.27+.015*j)*s,-.519-.015*j,-.056-.089*j),(.193,.19,.038),RUST)
            hose.key=sway(.083,19,s)
    elif k==13: # Spore Host
        for i in range(22):
            x=rand.uniform(.116,.83)
            z=rand.uniform(-.224,.891)
            fungi(face,(x,-.641+.19*x,z),rand.uniform(.1,.268))
        for j in range(3):
            root=Part('Burst pustule',(.44,-.664,.24),face)
            root.orb((.447+.145*j,-.825,.345-.107*j),.113,glow)
            root.key=lambda t,j=j:key(scale=(1+.22*sin(36*t+j),)*3)
    elif k==14: # Stitch Nurse
        face.loft([(0,0,.57,.776,.765),(0,0,.63,.758,.769),(0,.162,1.121,.941,.631),(0,.17,1.156,.882,.623)],PALE,9)
        for i in (-1,1):
            face.tube([(.118*i,-.814,.678),(-.126*i,-.814,.918)],.036,MEAT)
        for s in (-1,1):
            for j in range(6):
                x=s*(.137+j*.069)
                face.tube([(x-.034,-.719,.376),(x,-.756,.196),(x+.043,-.728,.058)],.015,IVORY)
            needle=Part('Needle',(s*.704,-.54,.216),face)
            needle.spike((s*.571,-.698,.167),(s*1.464,-.885,.738),.033,PALE)
            needle.key=sway(.12,18,s)
    elif k==15: # Rust Butcher
        face.orb((0,.172,.18),(.927,.674,.934),RUST,n=19)
        face.tube([(-.713,-.447,.448),(0,-.874,.516),(.713,-.447,.448)],.073,STEEL)
        for j in range(-3,4):
            face.spike((.121*j,-.912,-.059+.056*abs(j)),(.164*j,-.918,-.625),.061,RUST)
        for s in (-1,1):
            hook=Part('Cleaver',(1.381*s,-.429,-.8))
            hook.tube([(1.381*s,-.429,-1.432),(1.381*s,-.429,.871)],.071,RUST)
            hook.blade([(1.381*s,-.426,.89),(1.778*s,-.426,.863),(1.91*s,-.426,.14),(1.793*s,-.426,-.21),(1.381*s,-.426,-.28)],STEEL)
            hook.tube([(1.778*s,-.427,.863),(1.91*s,-.427,.14),(1.793*s,-.427,-.21)],.028,IVORY)
            hook.key=lambda t,s=s:key((0,-.525*s*snap(t),s*.09*sin(15*t)))
    elif k==16: # Black Marrow
        for s in (-1,1):
            for j in range(5):
                ribs=Part('Marrow cage',(.519*s,0,.46-.229*j),face)
                ribs.tube([(.519*s,0,.46-.229*j),((1.321-.08*j)*s,-.163,.296-.229*j),((1.089-.06*j)*s,-.619,-.067-.229*j),(.469*s,-.835,.02-.211*j)],[.125,.095,.064,.002],BONE)
                ribs.key=sway(.213,14,s+j*.46,2)
    elif k==17: # Lantern Eater
        for s in (-1,1):
            face.orb((.371*s,-.739,.183),(.217,.134,.192),glow)
            face.loop((.371*s,-.841,.183),.235,.214,.044,BRASS)
            chain=Part('Lantern chain',(.834*s,.016,.712),face)
            for j in range(12):chain.loop((.919*s,-.286, .659-.147*j),.046+.03*(j%2),.116,.018,BRASS,9)
            chain.key=sway(.24,16,s)
        face.tube([(-.94,0,.561),(0,0,1.336),(.94,0,.561)],.142,BRASS,10)
    elif k==18: # Wire Grinner
        for j in range(16):
            z=.651+.021*j
            face.tube([(-.796,-.11,z),(-.43,-.627,z-.167),(0,-.722,z+.041*cos(j)),(.57,-.497,z-.023),(.774,-.127,z-.189)],.013,STEEL)
        for s in (-1,1):
            for j in range(5):
                cable=Part('Loose wire',(.519*s,-.365,.41-.182*j),face)
                cable.tube([(.519*s,-.365,.41-.182*j),(.942*s,-.794,.207-.13*j),(s*1.226,-.704,.407-.28*j),(s*1.566,-.914,1.086-.486*j)],.02,glow if j==2 else STEEL)
                cable.key=sway(.17,21,s+j)
    elif k==19: # Bone Miller
        for s in (-1,1):
            horn(face,(.46*s,-.11,.676),s,.754)
            disc=Part('Bone wheel',(.923*s,-.262,-.346),face)
            for j in range(15):
                a=tau*j/15
                disc.spike((.923*s,-.262,-.346),(.923*s+.713*cos(a),-.441,-.346+.713*sin(a)),.132,BONE,(.087*sin(a),0,-.087*cos(a)))
            disc.loop((.923*s,-.381,-.346),.426,.426,.049,TAR)
            eye(disc,(.923*s,-.428,-.346),.202,1)
            disc.key=lambda t,s=s:key((0,s*11*t,0))

def monster(k):
    body=Part('Carapace')
    if k==20: # Choir of Eyes
        body.orb((0,.102,0),(.858,.631,.918),MEAT,n=24,l=14)
        iris=Part('Central iris')
        eye(iris,(0,-.588,.058),.392,1)
        iris.key=lambda t:key((.18*sin(15*t),0,.21*cos(21*t)))
        for j in range(16):
            a=j*tau/16
            x,z=cos(a),sin(a)
            tendril=Part('Optic stalk',(.329*x,.056,.329*z))
            r=.989+.287*(j%2)
            tendril.tube([(.319*x,0,.319*z),(.706*x,-.36,.706*z),(r*x,-.684,r*z)],[.166,.148,.066],MEAT if j%3 else LIP)
            eye(tendril,(r*x,-.689,r*z),.161+.087*(j%2),1)
            tendril.key=sway(.129,17,j,0 if abs(x)<.5 else 2)
            body.spike((.54*x,-.725,.54*z),(.36*x,-.887,.36*z),.083,IVORY)
    elif k==21: # Antler Shade
        body.loft([(0,-.611,-.94,.152,.098),(0,-.489,-.704,.272,.312),
                   (0,-.316,-.392,.329,.418),(0,-.053,.066,.644,.553),(0,.02,.457,.675,.612),
                   (0,.029,.777,.452,.486),(0,0,.864,.167,.209)],BONE,18)
        for s in (-1,1):
            horn(body,(s*.377,-.071,.527),s,1.163,PALE,True)
            horn(body,(s*.527,-.107,.468),s,.533,TAR)
            eye(body,(s*.357,-.49,.174),.202,2)
            body.orb((s*.097,-.821,-.548),(.076,.047,.193),CAV,(0,-.167*s,0))
            body.spike((s*.512,.018,.266),(s*1.357,-.259,.537),.171,TAR)
            for j in range(6):
                mane=Part('Briar',(.32*s,0,.358))
                x=(.52+.138*j)*s
                mane.tube([(.32*s,0,.358),(x,.224,-.054),(x+.195*s,-.144,-.488),(x+.08*s,-.182,-1.25-.24*rand.random())],[.133,.126,.098,.002],TAR if j%2 else SEA)
                mane.key=sway(.117,19,j+s)
    elif k==22: # Veil Spider
        body.orb((0,.512,.324),(1.022,.877,1.039),DUSK,n=23,l=13)
        body.orb((0,-.144,0),(.862,.694,.69),TAR,n=22,l=13)
        for s in (-1,1):
            for j in range(4):
                x,y,z,r=[(.211,-.821,.178,.181),(.517,-.681,.191,.13),(.35,-.596,.467,.093),(.687,-.479,.329,.067)][j]
                eye(body,(s*x,y,z),r,0)
                leg=Part('Ceiling leg',(.56*s,.06,.036))
                z=1.456-.936*j
                leg.tube([(.562*s,.06,.036),(s*(1.173+.118*j),-.283,z*.821),(s*(1.239+.203*j),-.627,z),(s*(.804+.266*j),-1.394,z*.74)],[.161,.079,.068,.003],DUSK if j%2 else STEEL)
                leg.key=sway(.184,19,j+s,1)
            fang=Part('Chelicera',(.433*s,-.436,-.237))
            fang.tube([(.433*s,-.436,-.237),(.526*s,-.806,-.487),(.417*s,-.991,-.757),(.102*s,-1.078,-.477)],[.148,.141,.088,.002],BONE)
            fang.key=sway(.271*s,16,s)
            for j in range(5):
                body.tube([(.677*s,0,.429),((1.37+.12*j)*s,-.349,1.39-.569*j)],.006,PALE,4)
    elif k==23: # Wick Centipede
        body.orb((0,-.215,0),(.653,.539,.644),RUST,n=18,l=12)
        for j in range(13):
            a=.961*j
            x=(.834+.047*j)*cos(a)
            z=(.834+.03*j)*sin(a)
            seg=Part('Flame ring',ORIGIN)
            seg.orb((x,.485+.097*j,z),.35+.03*j,TAR if j%2 else RUST)
            seg.spike((x,.28,z),(x*1.63,-.12,z*1.68),.101,glow)
            seg.key=lambda t,j=j:key((0,t*1.317+.168*sin(16*t-.34*j),0),(0,.294*sin(13*t+j),0))
        for s in (-1,1):
            eye(body,(s*.278,-.659,.124),.163,0)
            for j in range(4):
                p=(s*.364,-.414,.289-.212*j)
                fang=Part('Pincer',p)
                fang.tube([p,(s*(.662+.192*j),-.621,.428-.432*j),(s*(.522+.177*j),-1.226,.696-.396*j)],[.086,.064,.003],BRASS)
                fang.key=sway(.271*s,17,j,2)
        maw(body,(0,-.748,-.251),.271,.241,8)
    elif k==24: # Maw Flower
        body.orb((0,.046,0),.715,LIP,n=18,l=10)
        maw(body,(0,-.671,0),.582,.564,16,MEAT,BONE,1.75)
        for i in range(12):
            a=tau*i/12
            d=V((cos(a),0,sin(a)))
            p=d*.44
            g=Part('Corolla',p)
            g.tube([p,d*.832+V((0,-.334,0)),d*1.248+V((0,-.141,0)),d*1.631+V((0,-.449,0))],[.083,.262,.234,.002],MEAT if i%2 else LIP,10,.41)
            g.spike(d*.586+V((0,-.353,0)),d*1.47+V((0,-.42,0)),.066,'cc7680')
            eye(g,d*1.054+V((0,-.408,0)),.122,2)
            g.key=lambda t,a=a:key((-.5*sin(a)*snap(t),.136*sin(a+11*t),.5*cos(a)*snap(t)))
    elif k==25: # Clockwork Raven
        body.orb((0,.14,.246),(.732,.781,.734),TAR,n=20,l=12)
        body.tube([(0,-.46,.176),(0,-.826,.094),(0,-1.236,-.186),(0,-1.306,-.448)],[.339,.262,.119,.003],BRASS,9)
        beak=Part('Lower bill',(0,-.34,-.072))
        beak.spike((0,-.34,-.072),(0,-1.18,-.423),.227,RUST)
        beak.key=lambda t:key((.45*snap(t),0,0))
        for s in (-1,1):
            eye(body,(.389*s,-.532,.329),.159)
            body.loop((.389*s,-.66,.329),.201,.199,.033,BRASS)
            wing=Part('Knife primaries',(.433*s,0,0))
            for j in range(11):
                z=1.469-.273*j
                x=(.962+.883*sin(j*.251))*s
                wing.spike((.193*s,.168,z*.14),(x,-.474,z),.203,STEEL if j%4 else BRASS,(.12*s,.079,.131))
            wing.key=sway(.26,18,s,2)
            body.tube([(s*.315,-.622,.497),(s*.741,-.343,.672),(s*.891,-.061,.809)],[.073,.062,.004],BRASS)
    elif k==26: # The Mimic
        # A hungry chest with an upper lid, nested gums and an articulated tongue.
        for s in (-1,1):
            box=Part('Hinged lid' if s>0 else 'Coffer',(0,.553,.321*s))
            for j in range(5):
                h=s*(.323+.111*j)
                box.loft([(0,0,h-.055,1.26,.823),(0,0,h+.055,1.26,.823)],'753b30' if j%2 else RUST,4)
            box.orb((0,-.636,.361*s),(1.011,.261,.176),LIP)
            for j in range(-7,8):
                x=.132*j
                box.spike((x,-.808,.334*s),(x*.94,-.963,(.274*rand.random()-.028)*s),.069,BONE)
            for x in (-.664,.664):
                box.tube([(x,-.576,.31*s),(x,-.576,.788*s)],.078,BRASS)
            if s>0:
                for i in (-1,1):eye(box,(i*.349,-.754,.639),.173,1)
            box.key=lambda t,s=s:key((-.29*s*snap(t),.063*s*cos(t*14),0))
        body.orb((0,0,0),(1.06,.47,.886),CAV)
        tongue=Part('Bait',(0,-.425,-.213))
        tongue.tube([(0,-.425,-.213),(.254,-.88,-.203),(.356,-1.279,-.487),(-.125,-1.236,-.746)],[.081,.171,.122,.004],MEAT)
        tongue.key=sway(.29,19,1)
    elif k==27: # Rift Squid
        body.loft([(0,-.13,-.364,.404,.417),(0,-.053,.116,.857,.718),(0,.159,.659,.701,.581),
                  (0,.345,1.156,.315,.281),(0,.492,1.489,.026,.087)],DUSK,22)
        for s in (-1,1):eye(body,(.367*s,-.637,.155),.217,1)
        for j in range(10):
            a=tau*j/10
            s=1 if j%2 else -1
            x=(j-4.5)*.138
            p=(x,-.213,-.114)
            limb=Part('Siphon',p)
            track=[p,(1.361*x,-.542,-.311),(x*1.932,-.841,-.729+.17*cos(a)),
                   (x*2.253+.194*s,-.735,-1.046+.531*sin(a)),(x*2.471+.156*s,-1.119,-.798+.939*sin(a))]
            limb.tube(track,[.132,.12,.098,.072,.003],STEEL if j%2 else DUSK,9)
            for q in track[1:-1]:limb.orb(V(q)+V((0,-.095,0)),.044,glow,n=7,l=4)
            limb.key=sway(.381,13,j,1)
    elif k==28: # Glass Serpent
        body.loft([(0,-.511,-.182,.327,.345),(0,-.322,.116,.834,.632),(0,.126,.718,.652,.761),(0,.126,.972,.231,.273)],SEA,12)
        body.orb((0,-.148,-.256),(.542,.445,.673),LIP)
        for s in (-1,1):
            eye(body,(.428*s,-.753,.376),.171,0)
            body.spike((.331*s,-.812,.049),(.226*s,-1.186,-.651),.112,IVORY,(.013*s,-.131,0))
            fin=Part('Glass hood',(.471*s,0,0))
            for j in range(11):
                x=(.781+.811*sin(j*.286))*s
                fin.spike((.329*s,.216,.254-.082*j),(x,-.09,.999-.221*j),.182,PALE if j%3 else SEA)
                fin.spike((.572*s,.039,.354-.1*j),(.88*x,-.099,.954-.227*j),.039,glow)
            fin.key=sway(.118*s,16,s)
        jaw=Part('Recurved jaw',(0,.052,-.273))
        jaw.tube([(0,.052,-.273),(0,-.295,-.636),(0,-.762,-.788)],[.27,.315,.184],SEA,11)
        for s in (-1,1):jaw.tube([(0,-.617,-.571),(0,-1.178,-.415),(.167*s,-1.554,-.342)],[.057,.043,.003],MEAT)
        jaw.key=lambda t:key((.428*snap(t),0,0))
    else: # Eclipse King
        body.orb((0,.145,.025),1.074,INK,n=24,l=14)
        body.loop((0,.12,.025),1.091,1.091,.064,glow,52)
        for j in range(24):
            a=tau*j/24
            x,z=sin(a),cos(a)
            g=Part('Solar thorn',(.96*x,0,.96*z))
            power=1.663+.229*(j%2)
            g.spike((.96*x,0,.96*z),(x*power,.15,z*power),.133,BRASS,(.074*z,-.068,-.074*x))
            g.key=sway(.238,13,j*.661)
        eye(body,(0,-.948,0),.39,0)
        for j in range(3):
            ring=Part('Orrery',ORIGIN)
            ring.loop((0,-.932,0),.526+.114*j,.526+.114*j,.023,BRASS,36)
            eye(ring,(0,-.962,.526+.114*j),.108,2)
            ring.key=lambda t,j=j:key((0,(1 if j%2 else -1)*tau*t+1.245*j,0))

def build():
    global index,collection,parts,motion,glow,rand,peak
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.frame_start=1;scene.frame_end=41;scene.render.fps=30
    for t,name in [(1,'Manifest'),(13,'Lunge'),(19,'Hold'),(27,'Recoil'),(41,'Dissolve')]:scene.timeline_markers.new(name,frame=t)
    for index,name in enumerate(NAMES):
        peak=.295+.035*cos(index*1.8)
        collection=bpy.data.collections.new('%02d • %s'%(index,name))
        scene.collection.children.link(collection)
        rand=random.Random(9937+index)
        glow='+'+HUES[index]
        root=empty(name,((index%6-2.5)*5.6,0,(2-index//6)*5.6))
        root['scare_id']=index;root['hue']=rgb(HUES[index])
        motion=empty(name+' | camera lunge',ORIGIN,root)
        for i in range(41):
            p,q=motion_keys(i/40)
            animate(motion,i,p,q,(1,1,1))
        parts=[]
        if index<20:human(index)
        else:monster(index)
        for part in parts:part.attach()
    scene.frame_set(13)
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            space=area.spaces.active
            space.region_3d.view_rotation=Euler((pi/2,0,0)).to_quaternion()
            space.region_3d.view_perspective='ORTHO'
            space.region_3d.view_distance=26
            space.overlay.show_overlays=False
            space.shading.color_type='MATERIAL'
            space.shading.light='STUDIO'
            space.shading.show_cavity=True
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'JumpScares.blend'),compress=True)
    export.export(BASE/'assets/horror/scares.bin')

if __name__=='__main__':build()
