"""Articulated mammal and reptile studies for the apartment.

The local +X axis points to the snout. All coordinates in the constructor
describe the bind pose. Angles below are offsets about anatomical pivots.
"""
from math import sin, cos, pi, tau, acos, atan2, hypot

# Each palette runs from back through flank to belly, then skin and inner ear.
COATS = (
    ('997053','bc9068','e9ce9e','ffe6c1','cf8476','ed9b8a'),  # mouse
    ('463832','645045','927765','cfba9b','a26158','bd7368'),  # rat
    ('637a4b','8a9e5d','c2c979','f5e6ab','a4af6e','eed991'),  # gecko
    ('303036','484750','746c67','bda176','935856','c37b66'),  # shrew
)

def section(b, joint, rings, coat, n=24, markings=None):
    """Loft cross sections, authored from tail to muzzle, preserving color seams."""
    v, f, colors = [], [], []
    for j, (x, z, ry, rz) in enumerate(rings):
        for k in range(n):
            a = tau*k/n
            v.append((x, ry*cos(a), z+rz*sin(a)))
            if j:
                h = (j-1)*n
                r, r1 = h+k, h+(k+1)%n
                f.append((r, r1, r1+n, r+n))
                height = sin(a+pi/n)
                tone = 0 if height > .64 else 1 if height > -.16 else 2 if height > -.46 else 3
                col = coat[tone]
                if markings:
                    col = markings(j, k, height, col)
                colors.append(col)
    f.extend([tuple(reversed(range(n))),tuple(range(len(v)-n, len(v)))])
    b.mesh(joint, v, f, colors+[coat[1],coat[1]])

def pulse(t, middle, halfwidth):
    return max(0., 1.-((t-middle)/halfwidth)**2)**2

def movement(i):
    speed, hop, lunge = (
        (1., .013, .108), (.75, .017, .137), (.6, .007, .102), (1.25, .014, .086)
    )[i-16]
    def body(c,t):
        p=t*tau
        if c == 0:
            return (0., -.012*sin(p),0.,0.,0.,.004*sin(p))
        if c in (1,3):
            a = 1. if c==1 else 1.52
            return (0., -.018*a*cos(2*p), 0., 0., .008*a*speed*sin(p), hop*a*(.5-.5*cos(2*p)))
        if c == 2:
            up = (1-cos(p))*.5
            if i==18:
                return (0., -.075*up,0.,0.,0.,.025*up)
            return (0., -(.223 if i!=19 else .135)*up,0.,-.014*up,0.,.041*up)
        if c == 4:
            prep, hit = pulse(t,.19,.18),pulse(t,.58,.34)
            return (0., .038*prep-.095*hit,0.,lunge*hit-.035*prep,0.,.031*hit-.014*prep)
        recoil = pulse(t,.3,.30)
        return (0., -.17*recoil+.055*pulse(t,.68,.25),0.,-.095*recoil,0.,.045*recoil)
    def head(c,t):
        p=t*tau
        if c==0:
            return (.025*cos(p),.026*sin(2*p)*speed,.055*sin(p),0.,0.,0.)
        if c in (1,3):
            return (0.,.031*sin(2*p),(.13 if i==18 else .04)*sin(p),0.,0.,0.)
        if c==2:
            return (-.075*sin(p),-.08*sin(pi*t),.38*sin(p),0.,0.,0.)
        if c==4:
            if i==19:  # A fast pair of shrew bites.
                return (.046*sin(2*p),-.17*sin(2*p)*sin(pi*t),.09*sin(p),.019*pulse(t,.51,.4),0.,0.)
            if i==17:  # The rat twists to one side on the return stroke.
                return (.21*pulse(t,.73,.23),-.28*pulse(t,.35,.26)+.16*pulse(t,.62,.26),
                        -.16*pulse(t,.72,.25),.034*pulse(t,.55,.32),0.,0.)
            return (0.,-.25*pulse(t,.32,.25)+.12*pulse(t,.65,.25),.052*sin(p),.028*pulse(t,.5,.3),0.,0.)
        return (-.18*sin(p),-.21*pulse(t,.3,.26),.19*sin(p),0.,0.,0.)
    def bite(c,t):
        open_ = (.60 if i==18 else .51)*pulse(t,.41,.24) if c==4 else .30*pulse(t,.25,.25) if c==5 else .034*(1.-cos(4*pi*t))
        if c==4 and i==19:
            open_=.45*pulse(t,.24,.195)+.49*pulse(t,.66,.19)
        return (0.,open_,0.,0.,0.,0.)
    return body, head, bite

def limb(b, i, root, body, col, side, front):
    """Solve a two-link leg per sample. Counterrotate the planted paw."""
    gecko = i==18
    h = 1 if front else -1
    s = side
    tag = ('Fore' if front else 'Hind') + ('.L' if s>0 else '.R')
    if gecko:
        hx,hz,hy = (.151,.11,.084) if front else (-.222,.103,.092)
        kx,kz,ky = hx-.077*h,.079,.199
        ax,az,ay = hx+.035*h,.018,.25
        r, r2 = .038,.022
    else:
        if i==17:
            hx,hz,hy = (.114,.226,.129) if front else (-.305,.228,.135)
        elif i==16:
            hx,hz,hy = (.128,.20,.108) if front else (-.29,.192,.117)
        else:
            hx,hz,hy = (.102,.174,.095) if front else (-.298,.172,.101)
        kx,kz,ky = hx-.089*h,hz*.53,hy+(.016 if front else .021)
        ax,az,ay = hx+.038*h,.026,hy+.014
        r = (.061 if front else .094)*{16:1.,17:1.19,19:.89}[i]
        r2=r*(.49 if front else .39)
    hip,knee,ankle = (hx,s*hy,hz),(kx,s*ky,kz),(ax,s*ay,az)
    a,d = hypot(kx-hx,kz-hz),hypot(ax-kx,az-kz)
    def bend(x,z):
        l=max(abs(a-d)+.00001,min(a+d-.00001,hypot(x,z)))
        heading=atan2(x,-z)
        u=heading-h*acos((l*l+a*a-d*d)/(2*l*a))
        v=heading+h*acos((l*l+d*d-a*a)/(2*l*d))
        return u, v
    base_u, base_v = bend(ax-hx,az-hz)
    def gait(c,t):
        _,angle,_,x,_,z=body(c,t)
        tx,tz=ax,az
        if c in (1,3):
            phase=t*tau+(pi if h*s<0 else 0)
            if c==3 and i in (16,19):
                phase=t*tau+(.29*s)+(pi if not front else 0)
            tx+=(.093 if c==3 else .059)*sin(phase)
            tz+=((.051 if c==3 else .031) if gecko else .072 if c==3 else .041)*max(0.,cos(phase))**1.4
        if c in (2,4,5) and front:
            tx+=x*1.17
            tz+=max(0.,z-angle*ax)
        if not front and c==5:
            tx+=x
            tz+=.049*pulse(t,.27,.26)
        # Inverse root motion. Pivot of Body lies at z=.14.
        px, pz=tx-x,tz-z-.14
        u,v=bend(px*cos(angle)-pz*sin(angle)-hx, px*sin(angle)+pz*cos(angle)+.14-hz)
        return base_u-u, base_v-v, angle
    def joint(k):
        def get(c,t):
            u,v,angle=gait(c,t)
            ry = (u,v-u,-v-angle)[k]
            return (0.,ry,0.,0.,0.,0.)
        return get
    thigh=b.bone('Upper '+tag,hip,root,joint(0))
    shin=b.bone('Lower '+tag,knee,thigh,joint(1))
    paw=b.bone('Toes '+tag,ankle,shin,joint(2))
    b.tube(thigh,[hip,tuple((u+v)/2 for u,v in zip(hip,knee)),knee],[r*.91,r,r*.56],col[1],n=10)
    b.ball(thigh,hip,(r,r,r),col[1],n=10)
    b.ball(shin,knee,(r*.56,r*.56,r*.56),col[1],n=10)
    b.tube(shin,[knee,tuple((u+v)/2 for u,v in zip(knee,ankle)),ankle],[r2*1.1,r2,.016 if gecko else .019],col[1] if gecko else col[2],n=9)
    if gecko:
        b.ball(paw,ankle,(.03,.029,.016),col[4],n=10)
        for j in range(-2,3):
            angle=.93+j*.62
            length=(.064,.080,.084,.078,.052)[j+2]
            dx,dy=length*cos(angle)*h,length*sin(angle)*s
            end=(ax+dx,s*ay+dy,.008)
            b.tube(paw,[ankle,(ax+dx*.62,s*ay+dy*.62,.012),end],[.01,.006,.008],col[4],n=6)
            b.ball(paw,end,(.016,.01,.006),col[5],rot=(0,0,h*s*angle),n=8)
    else:
        foot=.051 if front else .073
        b.ball(paw,(ax+foot*.43,s*ay,.022),(foot,.031,.021),col[4],n=10)
        for j in range(-2 if not front else -1,3):
            spread=j if not front else j-.5
            base=(ax+foot*.98,s*ay+.011*spread,.018)
            end=(ax+foot*(1.78-.12*abs(spread)),s*ay+.019*spread,.009)
            b.tube(paw,[base,end,(end[0]+.011,end[1],.003)],[.011,.008,.001],col[5],n=7)

def tail(b,i,root,col,body):
    """Each vertebral link has its own phase and taper."""
    length, radius, z0, amplitude = (
        (.975,.024,.173,.19),(.892,.041,.198,.146),(.846,.065,.121,.105),(.528,.021,.157,.073)
    )[i-16]
    n=14 if i!=19 else 10
    def path(t):
        return (-.431-length*t, amplitude*sin(1.73*pi*t)*sin(.75*pi*t),
                z0*max(0,1.-t*2.42)**2+.026+.009*sin(5*t)+.064*t**7
                +(.028 if i==18 else .009 if i==17 else 0.)*sin(pi*t))
    def diameter(t): return radius*(1.-.965*t)**(.72 if i==18 else .91)
    parent=root
    for j in range(n):
        p=j/n
        a,m,c=path(p),path(p+.65/n),path((j+1)/n)
        ra,rm,rc=diameter(p),diameter(p+.65/n),diameter((j+1)/n)
        def wave(clip,t,q=p):
            phase=t*tau-q*(6.5 if i==18 else 4.6)
            yaw=(.016,.052,.037,.073,.069,.091)[clip]*(.8+q)*sin(phase)
            if i==18: yaw*=1.55
            pitch=(.004*sin(phase*2)*q + (.082*pulse(t,.30,.30) if clip==5 and q==0 else 0.))
            if q==0:
                _,tilt,_,_,_,rise=body(clip,t)
                # Keep the distal links level as the chest lifts.
                pitch += -tilt + max(0.,-rise-.431*tilt)/(.24 if i!=19 else .16)
            return (0.,pitch,yaw,0.,0.,0.)
        parent=b.bone('Tail %02d'%(j+1),a,parent,wave)
        if i==18:
            first = col[0] if j%3 else '465539'
            band = col[2] if j%3==0 else first
        elif i==19:
            first,band = col[1],col[2]
        else:
            first,band = col[4],col[5]
        b.ball(parent,a,(ra,ra,ra),first,n=8)
        b.tube(parent,[a,m],[ra,rm],first,n=8)
        b.tube(parent,[m,c],[rm,rc],band,n=8)

def ear(b,i,s,head,col):
    """Small cupped pinnae, each with independent flick and fold."""
    x,y,z,r={16:(.206,.118,.332,.115),17:(.174,.13,.328,.09),19:(.171,.105,.256,.053)}[i]
    def twitch(c,t):
        flick = pulse(t,.41+s*.17,.09)
        return (s*(-.31*flick+.18*int(c==5)*sin(pi*t)), -.15*flick,
                s*(.064*sin(t*tau)+(.53 if c==4 else .72 if c==5 else -.22 if c==2 else 0.)*sin(t*pi)**2),0.,0.,0.)
    bone=b.bone('Pinna.'+('L' if s>0 else 'R'),(x,s*y,z-.36*r),head,twitch)
    # A radial shell with raised rim and recessed ear bowl faces forward and out.
    angle=.84 if i==16 else 1.08
    ring=16
    verts,faces,colors=[],[],[]
    profile=((.02,-.28),(.58,-.22),(.92,-.05),(1.,.12),(.92,.25),(.79,.23),(.57,.057),(.02,-.05))
    layers=(col[1],col[1],col[2],col[2],col[5],col[5],col[4])
    for j,(radius,depth) in enumerate(profile):
        for k in range(ring):
            a=tau*k/ring
            u,v=radius*cos(a),radius*sin(a)
            du=r*u*(.8+.16*v)
            dd=r*(depth-.26*v)
            verts.append((x+dd*cos(angle)-du*sin(angle),s*(y+dd*sin(angle)+du*cos(angle)),z+r*(v+.22)))
            if j:
                q=(j-1)*ring+k
                q1=(j-1)*ring+(k+1)%ring
                face=(q,q1,q1+ring,q+ring)
                faces.append(face if s>0 else face[::-1])
                colors.append(layers[j-1])
    cap=tuple(range(ring))
    faces.extend([cap[::-1] if s>0 else cap,tuple(len(verts)-ring+k for k in (cap if s>0 else cap[::-1]))])
    b.mesh(bone,verts,faces,colors+[col[1],col[4]])
    b.ball(bone,(x+.25*r,s*(y+.18*r),z-.16*r),(.22*r,.35*r,.24*r),col[5],n=10)

def mammal(b,i,root,head,jaw,col):
    # The rat carries mass in its shoulders, the shrew slopes to a long tactile
    # muzzle. The mouse's round skull leaves room for the large mobile ears.
    torso, skull, eyes = {
        16: (
            [(-.493,.20,.043,.048),(-.47,.21,.095,.11),(-.42,.217,.143,.155),
             (-.344,.221,.174,.186),(-.24,.221,.19,.193),(-.14,.222,.182,.181),
             (-.029,.218,.165,.161),(.10,.218,.146,.151),(.181,.217,.114,.123),(.245,.218,.074,.092)],
            [(.064,.248,.077,.075),(.139,.25,.125,.123),(.215,.253,.139,.131),
             (.277,.247,.131,.12),(.332,.231,.112,.1),(.382,.209,.091,.076),
             (.436,.195,.066,.052),(.483,.193,.033,.025)],
            (.34,.098,.265,.034)),
        17: (
            [(-.493,.21,.048,.059),(-.464,.224,.109,.133),(-.394,.236,.172,.184),
             (-.289,.245,.203,.21),(-.206,.248,.208,.213),(-.112,.235,.204,.199),
             (.008,.217,.196,.176),(.085,.22,.183,.17),(.164,.219,.146,.144),(.23,.218,.108,.106)],
            [(.044,.23,.092,.087),(.147,.231,.148,.138),(.21,.227,.145,.139),(.27,.221,.139,.121),
             (.321,.209,.124,.103),(.378,.192,.098,.082),(.439,.183,.074,.059),(.485,.181,.039,.033)],
            (.32,.114,.248,.028)),
        19: (
            [(-.49,.18,.036,.047),(-.46,.183,.087,.099),(-.39,.19,.128,.136),(-.28,.19,.154,.157),
             (-.19,.194,.161,.157),(-.095,.19,.155,.15),(.024,.179,.14,.135),
             (.12,.172,.132,.122),(.194,.166,.1,.1),(.253,.159,.072,.07)],
            [(.045,.184,.089,.081),(.12,.185,.127,.113),(.176,.184,.128,.115),
             (.232,.17,.108,.097),(.288,.152,.088,.078),(.349,.134,.061,.057),
             (.409,.119,.04,.043),(.454,.108,.026,.027),(.491,.105,.018,.017)],
            (.282,.081,.19,.021))
    }[i]
    def streak(j,k,h,c):
        if i==17 and h>.955 and j<8: return '3a2d28'
        if i==16 and h>.97 and j<7: return '885d45'
        if i==19 and -.38<h<-.08: return '8e7c66'
        return c
    section(b,root,torso,col,markings=streak)
    section(b,head,skull,col)
    xn,zn,rn,_=skull[-1]
    x,y,z,r=eyes
    b.ball(head,(xn,0,zn+.004),(.022,rn*.98,rn*.71),col[4],n=14)
    chin=xn-.028 if i!=19 else xn-.068
    lower=.043 if i==16 else .052 if i==17 else .021
    # Oral cavity and lower jaw pivot around a point behind the incisors.
    b.ball(jaw,(chin-.071,0,zn-lower),(.102,lower*1.41,lower*.42),col[3],rot=(0,-.09,0))
    b.ball(jaw,(chin-.039,0,zn-.78*lower),(.072,lower*1.12,lower*.26),'572e32',rot=(0,-.09,0))
    for s in (-1,1):
        ear(b,i,s,head,col)
        b.ball(head,(x,s*y,z),(r*1.12,r*.89,r*1.15),col[0],n=12)
        b.ball(head,(x+.11*r,s*(y+.22*r),z+.06*r),(r,r*.94,r),'1a1118',n=16)
        b.ball(head,(x+.72*r,s*(y+.888*r),z+.4*r),(.21*r,.21*r,.21*r),'fff6db',n=8)
        b.ball(head,(x+.94*r,s*(y+.70*r),z-.17*r),(.089*r,)*3,'afcdbd',n=7)
        b.ball(head,(xn+.017,s*rn*.43,zn+.009),(.006,.006,.004),'5a302d',n=8)
        if i!=19:
            b.ball(head,(xn-.052,s*.038,zn-.011),(.055,.043,.038),col[2],n=12)
            b.tube(head,[(xn-.023,s*.012,zn-.022),(xn-.018,s*.012,zn-.049),
                          (xn-.021,s*.012,zn-.064)],[.014,.011,.009],'ffdc87',n=8)
        else:
            b.tube(head,[(xn-.064,s*.014,zn-.017),(xn-.046,s*.012,zn-.048)],[.012,.002],'e9c389',n=8)
        def flutter(c,t,side=s):
            return (0., .04*sin(tau*2*t),side*(.08*sin(3*tau*t)+.26*int(c==2)),0.,0.,0.)
        whisk=b.bone('Vibrissae.'+('L' if s>0 else 'R'),(xn-.06,s*rn,zn),head,flutter)
        for j in range(5):
            u=j-2
            length={16:.173,17:.221,19:.119}[i]
            start=(xn-.047-.007*j,s*rn,zn+.007*u)
            bend=(xn-.054+.024*u,s*(rn+length*.57),zn+.020*u+.013)
            end=(xn-.104+.053*u,s*(rn+length*(1-.065*abs(u))),zn+(.036 if i==19 else .047)*u+.014)
            curve=[]
            for step in range(6):
                t=step/5
                curve.append(tuple((1-t)**2*a+2*(1-t)*t*m+t*t*c for a,m,c in zip(start,bend,end)))
            b.tube(whisk,curve,[.0026,.0022,.0018,.0014,.0009,.00042],'dcc399' if j%2 else '765749',n=5)

def gecko(b,root,head,jaw,col):
    body=[(-.48,.136,.059,.059),(-.416,.13,.082,.066),(-.325,.124,.102,.074),
          (-.264,.118,.119,.081),(-.187,.115,.122,.088),(-.085,.113,.126,.089),
          (.02,.114,.121,.084),(.104,.119,.111,.077),(.165,.128,.096,.07),
          (.214,.139,.078,.068),(.265,.15,.075,.069),(.32,.162,.079,.063)]
    skull=[(.187,.154,.055,.043),(.235,.165,.105,.065),(.293,.176,.141,.074),
           (.354,.173,.136,.072),(.414,.165,.108,.053),(.46,.156,.078,.041),(.488,.151,.048,.028),(.497,.151,.029,.022),(.502,.151,.015,.013)]
    def barring(j,k,h,c):
        if h>.96: return 'ddbf74'
        if h>.27 and (j+(k%2))%4==0: return '465739'
        if .06<h<.23: return 'e9cf7f'
        return c
    section(b,root,body,col,markings=barring)
    section(b,head,skull,col)
    b.ball(jaw,(.377,0,.113),(.121,.088,.025),col[3],n=16)
    b.ball(jaw,(.382,0,.127),(.116,.091,.019),'723939',n=16)
    b.ball(jaw,(.415,0,.137),(.078,.051,.013),'ce826c',n=12)
    for s in (-1,1):
        # Scales, lateral rosettes and enlarged golden adhesive toe pads.
        for j, (x,z,ry,rz) in enumerate(body[1:-1],1):
            a=.47+.148*sin(j*3.65)
            cp=x,s*ry*sin(a),z+rz*cos(a)
            b.ball(root,cp,(.025,.021,.009),'3d4a36',rot=(-a*s*.72,0,0),n=8)
            b.ball(root,(x,s*ry*sin(a),cp[2]+.006),(.014,.012,.006),'d5b665',rot=(-a*s*.72,0,0),n=7)
            b.ball(root,(x+.015,s*.887*ry,z+.453*rz),(.012,.009,.01),'efda91',n=7)
        b.ball(head,(.342,.106*s,.204),(.067,.056,.063),'526039',n=14)
        b.ball(head,(.352,.115*s,.208),(.053,.048,.053),'f0b145',n=16)
        # Iris and pupil aligned along an outward-facing axis.
        angle=s*1.06
        b.ball(head,(.372,.15*s,.213),(.011,.036,.038),'d3842b',rot=(0,0,angle),n=12)
        b.ball(head,(.377,.156*s,.214),(.009,.013,.038),'1b1b18',rot=(0,0,angle),n=14)
        b.ball(head,(.382,.162*s,.235),(.008,)*3,'fff5c9',n=8)
        b.ball(head,(.464,s*.051,.178),(.009,.006,.005),'40432b',n=8)
        b.ball(head,(.25,s*.115,.17),(.019,.009,.016),'414731',n=10)
        b.tube(head,[(.481,.052*s,.134),(.43,.091*s,.13),(.38,.115*s,.132),(.32,.133*s,.139)],
               [.002,.004,.004,.002],'604534',n=6)

def build(i,b):
    col=COATS[i-16]
    body, look, bite=movement(i)
    root=b.bone('Body',(0,0,.14),motion=body)
    head=b.bone('Skull',(.185,0,.149 if i==18 else .20),root,look)
    jaw=b.bone('Jaw',(.297,0,(.151,.14,.122,.11)[i-16]),head,bite)
    tail(b,i,root,col,body)
    for side in (-1,1):
        for front in (True,False):
            limb(b,i,root,body,col,side,front)
    if i==18: gecko(b,root,head,jaw,col)
    else: mammal(b,i,root,head,jaw,col)
