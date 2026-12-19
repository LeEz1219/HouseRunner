"""Second wildlife collection. All bind lengths normalized to nose-to-rump length."""
from math import cos, sin, pi, tau, sqrt
from mathutils import Vector
from vertebrates import section, pulse, limb

NAMES = ['Fire Ant','Bed Bug','Cat Flea','Termite Soldier','Stink Bug','Scorpion',
         'Wolf Spider','Black Widow','Green Mantis','Millipede','House Slug',
         'Garden Snail','Ladybird','Lacewing','Honey Bee','Drain Fly','Pantry Moth',
         'Paper Wasp','Field Mouse','Dwarf Hamster']
SIDES = (-1,1)
INK='130e19'
GLOW='ffefcd'
# center height, deep shadow, shell, edge pigment, joint pigment, eye, limb radius
LOOK = [
    (.184,'661d19','c73814','ff8a31','de5322','291121',.014),
    (.109,'461a23','99352c','ed9256','af5241','280d18',.016),
    (.242,'38161a','75261c','c97535','963923','24111b',.025),
    (.14,'481b16','a24c1b','ffe8b1','d7a46b','1c0e13',.015),
    (.134,'31412c','79913a','e4d688','6d7a32','981a24',.014),
    (.14,'382638','754333','edab52','9e552b','160e1a',.023),
    (.238,'332631','684635','f7c682','815332','081225',.032),
    (.273,'0d0a13','241b2b','f31f26','251e2b','523740',.017),
    (.217,'254d2f','64a724','c0e954','74ab35','d1e648',.014),
    (.082,'241627','47212a','ec9934','a94720','201015',.007),
    (.1,'422e24','987145','ffae49','804628','17121c',.016),
    (.1,'684333','ae805b','f7da8f','6d573f','1b131d',.016),
    (.184,'190f20','bf1810','fff2c7','251927','180b17',.016),
    (.135,'216646','73bd49','d8f787','85ae43','e9ae19',.007),
    (.173,'34202c','a95921','f6b23e','54372e','180f1a',.018),
    (.145,'302d37','695954','dcbd86','574747','34182c',.014),
    (.154,'512932','a04e28','ecce91','a1784c','360e14',.011),
    (.183,'26141f','8f3520','f8ba27','bc5124','160f1a',.012)]
# patrol/chase cadence, respiratory excursion, maximum lunge, startle recoil
GAIT = [(2,3,.012,.161,.083),(1,2,.007,.091,.059),(1,2,.021,.211,.092),
        (2,3,.014,.144,.074),(1,2,.009,.11,.117),(1,2,.009,.16,.107),
        (1,2,.016,.22,.167),(1,2,.012,.149,.134),(1,3,.018,.165,.147),
        (2,3,.005,.081,.054),(1,2,.011,.094,.083),(1,2,.007,.062,.041),
        (1,2,.008,.111,.079),(2,3,.016,.128,.068),(2,3,.013,.158,.101),
        (1,2,.017,.117,.069),(1,2,.014,.134,.107),(2,3,.011,.189,.122)]

class Animal:
    def __init__(self,i,b):
        self.i,self.b=i,b
        self.h,self.dark,self.shell,self.accent,self.leg,self.eye,self.rr=LOOK[i-20]
        walk,hunt,self.lift,self.reach,self.kick=GAIT[i-20]
        self.rates=(1,walk,1,hunt,1,1)
        self.flies=32<=i<=37
        self.root=b.bone('Thorax' if i not in (30,31) else 'Mantle', (0,0,self.h),motion=self.main)
        self.head=b.bone('Head',(.224,0,.397 if i==28 else self.h),self.root,self.look)
        self.tail=b.bone('Abdomen',(-.077,0,self.h),self.root,self.trail)

    def main(self,c,t):
        q=t*tau*self.rates[c]
        i=self.i
        pitch=roll=yaw=x=y=z=0.
        if c==0:
            pitch=self.lift*cos(q)
            z=self.lift*sin(q)
            if i in (28,33): y=.024*sin(q)
        elif c==2:
            listen=.5-.5*cos(q)
            pitch=-(.13+.012*(i%5))*listen
            yaw=.062*sin(q)
            z=.045*listen
            if i in (21,24,27):pitch=.14*listen
            if i==28:roll=.186*sin(q)
            if i in (29,30,31):pitch*=.32
        elif c in (1,3):
            pace=1 if c==1 else 1.48
            roll=.036*sin(q)*pace
            yaw=.039*cos(q)*pace
            z=self.lift*cos(q*2)*pace
            if i in (22,26):
                z+=(.5-.5*cos(q))**2*(.21 if i==22 else .091)*pace
                pitch=-.19*sin(q)
            if self.flies:
                z+=.109+.045*sin(q)
                roll=.139*cos(q)
                pitch=.073*sin(q+.7)
                y=.033*cos(q)
            if i in (29,30,31):
                roll*=.12
                yaw*=.24
                z*=.24
        elif c==4:
            prep=pulse(t,.216,.21)
            hit=pulse(t,.56,.245)
            x=self.reach*(hit-.56*prep)
            z=.031*hit+.023*prep
            pitch=.129*hit-.098*prep
            if i in (22,26):
                z+=(.39 if i==22 else .247)*pulse(t,.406,.34)
                pitch+=.32*(hit-prep)
            if i in (24,29):
                pitch=.34*hit
                z=.1*hit
            if i==25:pitch=-.09*hit
            if i==28:pitch=.44*hit-.31*prep
            if i in (30,31):pitch=-.12*hit
            if self.flies:
                z+=.094+.167*prep
                pitch=.54*hit-.11*prep
                if i in (34,37):
                    pitch=-.92*hit
                    z+=.31*hit
                if i==32:roll=tau*(.5-.5*cos(pi*t))
        else:
            hurt=pulse(t,.293,.29)
            pitch=-.24*hurt
            yaw=.226*sin(q*2)*hurt
            roll=.32*hurt
            x=-self.kick*hurt
            z=.071*hurt
        # Visual gait signatures independent of distance traveled.
        # The termite braces its outsized head. Fire ants weave around a trail.
        if i==20 and c in (1,3):yaw+=.082*sin(tau*t)
        if i==23:
            if c in (1,3):pitch+=.047*cos(2*q)
            if c==5:roll*=-.71
        if i==27 and c==5:
            # Contract around the abdomen.
            pitch*=-.62
            roll*=.55
        if i==31:
            # The shell damps lateral wobble and tips over the foot in a ram.
            if c in (1,3):
                roll+=.043*sin(q+.41)
                pitch=.024*cos(q)
            elif c==4:pitch=.23*hit-.105*prep
            elif c==5:roll*=-.64
        return roll,pitch,yaw,x,y,z

    def look(self,c,t):
        p=t*tau
        hit=pulse(t,.56,.24) if c==4 else 0.
        m=(.094,.026,.34,.038,.039,.103)[c]
        if self.i==28:m*=1.55
        if self.i in (21,24,29):m*=.26
        return .026*cos(p),.044*sin(p*2)+.094*hit,m*sin(p),.028*hit,0,.007*cos(p)
    def trail(self,c,t):
        tilt,sway=.017*sin(tau*t),.047*cos(tau*t)
        if c==4:
            tilt+=(.38 if self.i in (20,24,27,29) else -.91 if self.i in (34,37) else .12)*pulse(t,.567,.272)
        if self.i in (22,24,25,29,30,31): sway*=.5
        return 0,tilt,sway,0,0,0
    def lens(self,s,x,y,z,r,col=None):
        b=self.b
        b.ball(self.head,(x,s*y,z),(r,r*.91,r*1.09),col or self.eye,n=14)
        b.ball(self.head,(x+.62*r,s*(y+.55*r),z+.56*r),(.196*r,)*3,GLOW,n=8)
    def feeler(self,s,x,y,z,length,spread=.52):
        def swivel(c,t):
            p=tau*t+.76*s
            return 0,.12*sin(p)-.21*(c==2),s*.13*cos(2*p),0,0,0
        a=(x,s*y,z)
        j=self.b.bone(f'Antenna {s:+}',a,self.head,swivel)
        def pt(u):return (x+length*u,s*(y+spread*length*u**.8),z+length*(.25*sin(2.55*u)+.114*u))
        r=.013 if self.i in (20,23,32,37) else .008
        self.b.tube(j,[pt(k/5) for k in range(6)],[r,r,.91*r,.77*r,.55*r,.21*r],self.leg)
        if self.i in (20,21,23,24,32,34):
            self.b.ball(j,pt(1),(r*2.4,r*1.27,r),self.dark,(0,.19,s*.46),n=8)
        if self.i in (23,24,35,36):
            for k in range(2,10):
                self.b.ball(j,pt(k/10),(r*1.65,r*1.35,r*1.31),self.accent if k%2 else self.shell,n=7)
                if self.i==35:
                    p=Vector(pt(k/10))
                    for d in SIDES:self.b.tube(j,[p,p+Vector((-.023,s*.027,d*.044))],[.004,.001],self.accent,n=5)
    def jaws(self,s,tip,r,col=None):
        a=Vector((tip[0],s*tip[1],tip[2]))
        def close(c,t):
            snap=.41*pulse(t,.564,.149)-.28*pulse(t,.293,.24) if c==4 else 0.
            return 0,.048*sin(t*tau),s*(.057*sin(2*t*tau)+.178*(c==2)-snap),0,0,0
        j=self.b.bone(f'Mandible {s:+}',a,self.head,close)
        path=[a+Vector((dx,s*dy,dz))*r for dx,dy,dz in ((0,0,0),(.43,.136,-.049),(.81,.025,-.16),(1,-.316,-.261))]
        self.b.tube(j,path,[.26*r,.203*r,.126*r,.001],col or self.dark,n=9)
        self.b.tube(j,[path[1],a+Vector((.69,-.19*s,-.099))*r],[.106*r,.001],self.accent,n=6)
    def legs(self,n,x0,x1,width,span,apex,step):
        b,i,h=self.b,self.i,self.h
        for s in SIDES:
            for k in range(n):
                u=k/(n-1)
                x=x0+(x1-x0)*u
                d=(2*u-1)*step
                a=Vector((x,s*width,h))
                k1=Vector((x+.7*d,s*span*.673,apex))
                foot=Vector((x+d,s*span,.026))
                r=self.rr
                if i==22 and k==0:
                    k1=Vector((-.361,s*.159,.432))
                    foot=Vector((-.654,s*.212,.041))
                    r=.053
                if i==27:k1.z+=abs(2*u-1)*.127
                if i==28: k1.x-=.048
                phase=pi*(k%2+(s==1))
                def lift(c,t,phase=phase,k=k,s=s):
                    q=t*tau*self.rates[c]+phase
                    if self.flies and 1<=c<=4:
                        return s*(.37+.087*sin(q)),.375,s*.092*cos(q),0,0,0
                    yaw=(.012,.23,.042,.341,.064,.092)[c]*cos(q)
                    up=(.009,.176,.057,.24,.109,.129)[c]*max(0.,sin(q))
                    if k==n-1 and c==2 and i in (25,26,27):up+=.391
                    if k==n-1 and c==4 and i not in (28,):up+=.56*pulse(t,.301,.26)
                    return s*up,.041*sin(q),s*yaw,0,0,0
                def flex(c,t,phase=phase,s=s,k=k):
                    q=t*tau*self.rates[c]+phase
                    pitch=.021*cos(q)
                    if c in (1,3):pitch+=.14*sin(q)
                    if c==5:pitch=.32*pulse(t,.25,.25)
                    if i==22 and k==0:
                        return 0,-.42*sin(q) if c in (1,3) else -.67*pulse(t,.35,.31) if c==4 else 0,s*pitch,0,0,0
                    return s*pitch,.021*cos(q),0,0,0,0
                thigh=b.bone(f'Femur {k+1:02} {s:+}',a,self.root,lift)
                shin=b.bone(f'Tibia {k+1:02} {s:+}',k1,thigh,flex)
                b.tube(thigh,[a,a.lerp(k1,.37),a.lerp(k1,.65),k1],[r*.89,r*1.36,r*1.18,r*.76],self.leg,n=8)
                b.ball(thigh,k1,(r,)*3,self.dark,n=8)
                heel=foot+Vector((.034,s*.029,-.021))
                b.tube(shin,[k1,k1.lerp(foot,.31),k1.lerp(foot,.71),foot,heel],[r*.91,r*.73,r*.49,r*.31,r*.18],self.leg,n=8)
                if i in (22,25,26,28,34,37):
                    b.tube(shin,[k1.lerp(foot,.23),k1.lerp(foot,.37)],[r*.82,r*.754],self.accent)
                if i in (22,26):
                    for j in range(2,9):
                        p=k1.lerp(foot,j/10)
                        b.tube(shin,[p,p+Vector((-.042,s*.016,.014))],[.006,.0005],self.dark,n=5)
                if i==34 and k==0:b.ball(shin,k1.lerp(foot,.49),(.044,.053,.078),self.accent,(0,.49,0))

def crawlers(o):
    i,b,h=o.i,o.b,o.h
    body,head,rear=o.root,o.head,o.tail
    d,m,a,l=o.dark,o.shell,o.accent,o.leg
    ball,tube=b.ball,b.tube
    if i==20:
        ball(body,(.039,0,h),(.174,.101,.118),m,n=18)
        ball(body,(.152,0,h+.031),(.109,.115,.102),l)
        for x in (-.089,-.157):ball(rear,(x,0,h+.042),(.054,.053,.083),m)
        ball(rear,(-.355,0,h+.106),(.191,.141,.147),d,(0,.31,0),n=18)
        for k in range(4):
            u=.58-.38*k
            ball(rear,(-.355+.184*u,0,h+.106-.055*u),(.015,.146*sqrt(1-u*u),.154*sqrt(1-u*u)),m if k else a,(0,.31,0),n=16)
        tube(rear,[(-.49,0,h+.14),(-.602,0,h+.129)],[.022,.001],d)
        ball(head,(.344,0,h+.055),(.176,.185,.169),m,n=18)
        for s in SIDES:
            o.lens(s,.391,.157,h+.108,.033)
            o.feeler(s,.46,.078,h+.127,.373,.781)
            o.jaws(s,(.46,.061,h),.119)
            ball(head,(.431,s*.069,h+.172),(.084,.036,.022),l,(0,.54,.42*s))
        o.legs(3,-.061,.191,.052,.39,.316,.265)
    elif i==21:
        # Blood-red flattened abdominal plates with a dark central contents stripe.
        for k in range(8):
            u=(k-3)/4.63
            w=.304*sqrt(1-u*u)
            x=.09-k*.075
            ball(rear,(x,0,h),(.074,w,w*.299),m,n=18)
            ball(rear,(x-.024,0,h+.004),(.021,w*1.022,w*.31),d,n=16)
            ball(rear,(x,0,h+w*.281),(.045,w*.23,.011),'63232c')
            for s in SIDES:
                ball(rear,(x,s*w*.958,h+.013),(.045,.023,.013),a,n=8)
                tube(rear,[(x,s*w,h),(x-.039,s*(w+.061),h+.016)],[.004,.001],l,n=5)
        ball(body,(.227,0,h),(.145,.216,.087),l,n=16)
        ball(head,(.398,0,h),(.11,.111,.068),d)
        tube(head,[(.464,0,h-.021),(.526,0,h-.096)],[.021,.003],a)
        for s in SIDES:
            o.lens(s,.407,.093,h+.018,.031)
            o.feeler(s,.463,.063,h+.031,.278,.794)
        o.legs(3,.031,.269,.102,.392,.203,.264)
    elif i==22:
        # Compressed lateral silhouette and backward-facing combs.
        ball(body,(.126,0,h+.072),(.229,.107,.184),m)
        for j in range(7):
            u=(j-2)/5
            z=h+.113-.065*u*u
            x=.021-.071*j
            ball(rear,(x,0,z),(.102,.109*(1-u*u)**.5,.234*(1-u*u)**.5),l if j%2 else m,(0,-.245,0),n=16)
            for s in SIDES:
                tube(rear,[(x,s*.061,z+.119),(x-.079,s*.091,z+.22)],[.011,.001],d,n=6)
        ball(head,(.364,0,h+.036),(.162,.113,.133),l,(0,.41,0))
        for s in SIDES:
            o.lens(s,.385,.102,h+.069,.035)
            for n in range(8):
                x=.288+.027*n
                tube(head,[(x,.072*s,h+.021),(x-.06,.089*s,h-.102)],[.011,.002],d)
        tube(head,[(.451,0,h-.032),(.499,0,h-.192)],[.033,.003],a)
        o.legs(3,-.121,.214,.054,.219,.282,.173)
    elif i==23:
        ball(body,(.017,0,h),(.193,.134,.123),l)
        for j in range(7):
            u=(j-3)/4.1
            ball(rear,(-.116-.054*j,0,h+.017),(.082,.156*sqrt(1-u*u),.114*sqrt(1-u*u)),a if j%2 else 'efc989',n=16)
        section(b,head,[(.117,h,.078,.083),(.181,h+.014,.175,.157),(.37,h+.016,.181,.16),(.455,h,.121,.116),(.479,h,.08,.086)],(l,m,m,'cc7437'))
        for s in SIDES:
            o.feeler(s,.413,.134,h+.059,.286,.76)
            o.jaws(s,(.436,.089,h),.269,d)
            ball(head,(.417,.136*s,h+.036),(.044,.027,.026),d)
        o.legs(3,-.123,.168,.071,.343,.225,.298)
    elif i==24:
        section(b,body,[(-.501,h,.031,.022),(-.389,h,.207,.064),(-.212,h,.303,.113),(.091,h,.344,.124),(.247,h,.286,.136),(.333,h,.135,.093)],(m,m,l,d))
        ball(head,(.38,0,h),(.138,.129,.092),l)
        for s in SIDES:
            o.lens(s,.421,.117,h+.031,.036)
            o.feeler(s,.45,.081,h+.027,.409,.934)
            outline=[(.301,.135,h+.076),(.135,.407,h+.041),(-.236,.277,h+.073),(-.462,.068,h+.061),(-.226,.003,h+.118),(.171,.001,h+.152)]
            b.leaf(rear,[(x,s*y,z) for x,y,z in outline],m)
            for j in range(7):
                x=.084-.074*j
                y=.371-.291*(j/7)**1.9
                tube(rear,[(x,s*y,h+.064),(x-.046,s*(y-.013),h+.061)],.015,a if j%2==0 else d)
            tube(body,[(.194,s*.232,h+.123),(-.282,0,h+.126)],[.016,.003],a)
        ball(body,(.126,0,h+.123),(.163,.254,.047),'93a94a')
        o.legs(3,-.121,.259,.169,.48,.201,.237)

def predators(o):
    i,b,h=o.i,o.b,o.h
    body,head,rear=o.root,o.head,o.tail
    d,m,a,l=o.dark,o.shell,o.accent,o.leg
    ball,tube=b.ball,b.tube
    if i==25:
        ball(body,(.13,0,h),(.251,.194,.126),m,n=16)
        ball(head,(.338,0,h),(.172,.148,.093),d)
        for j in range(7):
            w=.207-.005*(j-2)**2
            ball(rear,(-.064-j*.061,0,h),(.082,w,.66*w),m if j%2 else d,n=16)
        # Strike travels distally, carrying the telson forward over the crest.
        parent=rear
        chain=[(-.408,0,h),(-.587,0,.24),(-.609,0,.42),(-.53,0,.593),(-.364,0,.694),(-.174,0,.715),(.025,0,.654)]
        for j,(p,r) in enumerate(zip(chain,chain[1:])):
            def sting(c,t,j=j):
                hit=pulse(t,.478+j*.015,.22) if c==4 else 0.
                wind=pulse(t,.214,.21) if c==4 else 0.
                tilt=(.61,.056,-.322,-.403,-.138,.551)[j]
                return .042*cos(tau*t-j*.45),.023*sin(tau*t-j*.64)+tilt*(hit-.26*wind),.039*sin(tau*t-j*.27),0,0,0
            parent=b.bone(f'Tail link {j+1}',p,parent,sting)
            tube(parent,[p,Vector(p).lerp(Vector(r),.58),r],[.063,.076,.048],m if j%2 else l,n=10)
            ball(parent,r,(.058,)*3,d)
        ball(parent,(.068,0,.632),(.112,.073,.086),a,(0,.38,0))
        tube(parent,[(.106,0,.611),(.176,0,.576),(.211,0,.447)],[.057,.032,.001],d,n=10)
        for s in SIDES:
            o.lens(s,.41,.036,h+.076,.024)
            o.jaws(s,(.435,.046,h-.016),.101)
            def swing(c,t,s=s):
                return 0,.083*sin(tau*t),s*(.057*cos(tau*t)-(.457*pulse(t,.56,.214) if c==4 else 0)),0,0,0
            p=(.261,s*.076,h)
            claw=b.bone(f'Pedipalp {s:+}',p,body,swing)
            tube(claw,[p,(.297,s*.351,h+.043),(.471,s*.361,h+.07)],[.041,.069,.057],l,n=10)
            ball(claw,(.511,s*.343,h+.076),(.134,.102,.085),m)
            for k in SIDES:
                p=(.553,s*(.343+k*.056),h+.076)
                def grip(c,t,k=k,s=s):
                    return 0,0,s*k*(.11*sin(tau*t)-(.21*pulse(t,.563,.21) if c==4 else 0)),0,0,0
                tip=b.bone(f'Chela {s:+} {k:+}',p,claw,grip)
                tube(tip,[p,(.697,s*(.331+.083*k),h+.082),(.784,s*(.32+.021*k),h+.103)],[.063,.038,.003],a if k==1 else l,n=9)
        o.legs(4,-.147,.195,.089,.491,.281,.253)
    elif i in (26,27):
        wolf=i==26
        ball(body,(.183,0,h),(.237,.199 if wolf else .169,.141),m,n=18)
        ball(head,(.319,0,h+.033),(.163,.161 if wolf else .126,.129),d,n=16)
        if wolf:
            ball(rear,(-.226,0,h+.067),(.293,.223,.186),m,(0,.22,0),n=22)
            ball(body,(.172,0,h+.133),(.187,.036,.028),a)
            for j in range(5):
                x=-.031-.083*j
                z=h+.246-.009*(j-1)**2
                for s in SIDES:tube(rear,[(x,0,z),(x-.077,s*.137,z-.051)],[.024,.013],d,n=7)
        else:
            ball(rear,(-.246,0,h+.124),(.317,.288,.319),d,n=24)
            for s in SIDES:
                # Two triangles track the rounded underside, with a red dorsal stripe.
                for j in range(5):
                    z=.437-.006*j*j
                    ball(rear,(-.246+s*.046*j,0,h+z),(.039,.019+j*.017,.014),a,(0,.16*j*s,0))
                    ball(rear,(-.246+s*.046*j,0,h+.251-z),(.04,.022+j*.022,.017),a,(0,-.16*j*s,0))
        for s in SIDES:
            for j in range(4):
                o.lens(s,.468-.019*j,.023+.031*j,h+.067+(.049 if j in (1,2) else 0),.036 if wolf and j in (1,2) else .019)
            ball(head,(.431,.051*s,h-.038),(.071,.053,.091),l)
            o.jaws(s,(.443,.062,h-.069),.117,'d9b875' if wolf else 'b79166')
            if wolf:
                ball(head,(.461,.145*s,h-.071),(.094,.039,.042),a,(0,.55,0))
                for j in range(11):
                    u=-.77+.144*j
                    p=Vector((-.226+.293*u,s*.17*sqrt(1-u*u),h+.173-.046*u))
                    tube(rear,[p,p+Vector((-.046,s*.052,.028))],[.014,.001],a if j%2 else d,n=6)
        o.legs(4,-.023,.279,.122,.543 if wolf else .749,.388 if wolf else .412,.429 if wolf else .621)
    else: # mantis
        ball(rear,(-.262,0,h+.021),(.296,.089,.073),m,(0,.116,0),n=18)
        tube(body,[(-.11,0,h),(.106,0,h+.038),(.304,0,.512)],[.067,.046,.053],l,n=12)
        ball(head,(.341,0,.563),(.082,.136,.082),m)
        ball(head,(.393,0,.515),(.054,.066,.055),a)
        for s in SIDES:
            o.lens(s,.359,.113,.573,.058)
            ball(head,(.41,s*.132,.582),(.016,.022,.021),d)
            o.feeler(s,.348,.036,.611,.246,.528)
            o.jaws(s,(.421,.027,.488),.051)
            ball(rear,(-.226,.049*s,h+.084),(.349,.064,.039),l,(0,.093,.025*s),n=16)
            tube(rear,[(.097,.073*s,h+.079),(-.531,.051*s,h+.133)],[.011,.002],a)
            def reach(c,t,s=s):
                hit=pulse(t,.495+s*.039,.217) if c==4 else 0.
                return s*.034*cos(tau*t),-.087*sin(tau*t)-1.231*hit,s*.073*cos(tau*t),0,0,0
            root=(.273,s*.033,.451)
            elbow=(.42,s*.151,.247)
            wrist=(.536,s*.161,.432)
            arm=b.bone(f'Coxa {s:+}',root,body,reach)
            tube(arm,[root,elbow],[.021,.029],m,n=9)
            def cut(c,t,s=s):
                return 0,.104*sin(tau*t)+1.63*(pulse(t,.499+s*.039,.221) if c==4 else 0),0,0,0,0
            rake=b.bone(f'Raptorial femur {s:+}',elbow,arm,cut)
            tube(rake,[elbow,(.481,s*.156,.351),wrist],[.023,.042,.019],a,n=10)
            tube(rake,[wrist,(.55,s*.169,.288),(.606,s*.18,.204)],[.026,.015,.001],m)
            for j in range(6):
                p=Vector(elbow).lerp(Vector(wrist),.19+j*.107)
                tube(rake,[p,p+Vector((.059,0,-.011))],[.015,.001],d,n=6)
        o.legs(2,-.134,.051,.05,.325,.317,.226)

def creepers(o):
    i,b,h=o.i,o.b,o.h
    d,m,a,l=o.dark,o.shell,o.accent,o.leg
    ball,tube=b.ball,b.tube
    mill=i==29
    count=23 if mill else 14
    step=.922/count
    parent=o.root
    for j in range(count):
        u=j/(count-1)
        x=.397-j*step
        def ripple(c,t,j=j):
            q=t*tau*o.rates[c]-j*.647
            bend=.056 if c in (1,3) else .019
            yaw=bend*sin(q)
            if mill and c in (2,4,5):yaw+=.221*(pulse(t,.546,.414) if c!=2 else sin(pi*t)**2)
            return 0,.006*cos(q),yaw,0,0,0
        seg=b.bone(f'Segment {j+1:02}',(x+step*.45,0,h),parent,ripple)
        parent=seg
        if mill:
            r=.056+.013*sin(pi*u)
            ball(seg,(x,0,h),(step*.862,r,r),m,n=14)
            ball(seg,(x-.012,0,h),(.009,r*1.04,r*1.04),d)
            for s in SIDES:
                ball(seg,(x,s*r*.79,h+.037),(.016,.013,.011),a,n=7)
                def paddle(c,t,s=s,j=j):
                    q=t*tau*o.rates[c]-j*.88+s*pi/2
                    gain=(.013,.39,.061,.59,.28,.197)[c]
                    return s*gain*max(0,sin(q)),0,s*gain*cos(q),0,0,0
                foot=b.bone(f'Leg fan {j+1:02} {s:+}',(x,s*.046,h-.022),seg,paddle)
                for f in SIDES:tube(foot,[(x+.007*f,s*.042,h-.019),(x+.009*f,s*.093,.047),(x+.011*f-.026,s*.114,.007)],[.011,.008,.003],l,n=6)
        else:
            r=.032+.096*(1-u**2)
            ball(seg,(x,0,.066),(.081,r,.053),a,n=14)
            ball(seg,(x,0,.053+r*.438),(.068,r*.834,r*.734),m,n=14)
            for s in SIDES:
                ball(seg,(x,s*r*.536,.041+r*.914),(.026,.022,.017),d if j%2 else l,n=7)
    ball(o.head,(.428,0,h+.009),(.094,.078 if mill else .116,.075 if mill else .098),l)
    for s in SIDES:
        if mill:
            o.lens(s,.455,.069,h+.025,.018)
            o.feeler(s,.477,.031,h+.037,.164,.63)
        else:
            for j in range(2):
                p=(.431,s*.058,h+.034)
                end=(.629-.064*j,s*(.19-.033*j),.172+.214*j)
                def retract(c,t,s=s,j=j):
                    q=tau*t+s+j
                    return s*.079*cos(q),.14*sin(q)-.25*(c==2)+(.87*pulse(t,.29,.28) if c==5 else 0),s*.137*sin(q*2),0,0,0
                stalk=b.bone(f'Tentacle {j} {s:+}',p,o.head,retract)
                tube(stalk,[p,end],[.031,.013],m,n=8)
                ball(stalk,end,(.023,)*3,d if not j else INK,n=10)
                if j:ball(stalk,(end[0]+.014,end[1]+s*.011,end[2]+.01),(.006,)*3,GLOW,n=7)
    if i==30:
        ball(o.root,(.136,0,.169),(.21,.122,.094),l,(0,-.112,0),n=20)
        for j in range(18):
            x=.133+.176*cos(j*2.4)
            y=.071*sin(j*3.91)
            z=.168+.093*sqrt(max(0,1-((x-.136)/.21)**2-(y/.122)**2))
            ball(o.root,(x,y,z),(.018,.017,.01),d if j%3 else a,n=8)
    if i==31:
        # Incremental logarithmic whorl with a raised outer lip.
        ball(o.root,(-.12,0,.349),(.291,.231,.277),'844420',n=24)
        for s in SIDES:
            path=[]
            for k in range(71):
                u=k/70
                r=.013+.226*u**2
                path.append((-.121+r*cos(15.71*u),s*.229*sqrt(1-(r/.291)**2),.361+r*sin(15.71*u)))
            for k in range(70):
                tube(o.root,path[k:k+2],[.016+.048*(k/70)**2,.016+.048*((k+1)/70)**2],a if k%9<2 else 'b96224',n=9)
            tube(o.root,path,[.006+.009*(k/70)**2 for k in range(71)],d,n=6)

def fliers(o):
    i,b,h=o.i,o.b,o.h
    body,head,rear=o.root,o.head,o.tail
    d,m,a,l=o.dark,o.shell,o.accent,o.leg
    ball,tube=b.ball,b.tube
    # thorax, abdomen, eyes, feelers, wing span, wing chord, membrane, veins
    r,w,er,ant,length,width,mem,vein=[
        (.215,.291,.051,.171,.74,.185,'ebc48e','8f6941'),
        (.074,.057,.053,.612,.938,.18,'d2e7a9','558341'),
        (.194,.165,.086,.221,.68,.184,'e7d9bc','977451'),
        (.137,.114,.081,.306,.778,.314,'77635e','bea675'),
        (.123,.077,.067,.327,.793,.237,'a24727','e4bc81'),
        (.106,.089,.067,.281,.642,.096,'c08b57','81461e')][i-32]
    ball(body,(.089,0,h+.043),(.189,r,r*.946),d if i in (32,34,37) else m,n=18)
    ball(head,(.362,0,h+.036),(.136,.069+r*.421,.057+r*.382),d if i==32 else m,n=16)
    if i==32:
        ball(rear,(-.103,0,h+.04),(.379,.291,.181),INK,n=20)
        ball(body,(.177,0,h+.119),(.183,.283,.172),d,n=18)
    elif i==37:
        tube(rear,[(.053,0,h),(-.253,0,h+.049),(-.337,0,h+.064)],[.057,.021,.045],l,n=10)
        ball(rear,(-.394,0,h+.069),(.178,.102,.107),d,n=16)
        for j in range(4):
            u=-.63+.409*j
            v=.113*sqrt(1-u*u)
            ball(rear,(-.394+.178*u,0,h+.069),(.024,v,v),a,n=16)
        tube(rear,[(-.514,0,h+.064),(-.672,0,h+.016)],[.027,.001],d)
    else:
        ball(rear,(-.252,0,h+.031),(.28,w,w*.97),m,n=18)
        for j in range(6):
            u=-.79+.302*j
            v=w*1.085*sqrt(1-u*u)
            ball(rear,(-.252+.28*u,0,h+.031),(.039,v,v*.974),a if j%2 else d if i==34 else l,n=14)
        if i==34:
            tube(rear,[(-.482,0,h+.036),(-.62,0,h-.012)],[.029,.001],d)
            # Honey bee's dense golden collar.
            for k in range(62):
                ang=2.399*k
                q=.17*cos(k*2.143)
                v=.177*sqrt(1-(q/.194)**2)
                ball(body,(.092+q,v*cos(ang),h+.051+v*sin(ang)),(.042,.034,.035),a if k%3 else m,n=8)
    for s in SIDES:
        o.lens(s,.401,.051+r*.31,h+.056,er)
        o.feeler(s,.428,.041,h+.093,ant,.716)
        if i in (33,37):o.jaws(s,(.463,.033,h),.083)
        if i==32:
            ball(body,(.248,s*.173,h+.222),(.082,.086,.038),a,(-s*.41,.49,0))
            def spread(c,t,s=s):
                op=.033*sin(tau*t) if not c else .84+.062*sin(2*tau*t)
                if c==4:op*=1-pulse(t,.56,.31)
                return s*op*.51,.39*op,-s*op,0,0,0
            lid=b.bone(f'Elytron {s:+}',(.135,s*.104,h+.166),body,spread)
            ball(lid,(-.134,s*.132,h+.116),(.371,.214,.218),m,(0,-.101,0),n=22)
            for u,v in ((.44,.181),(-.409,.311),(-.08,.838)):
                z=sqrt(1-u*u-v*v)
                ball(lid,(-.134+.371*u,s*(.132+.214*v),h+.117+.218*z+.037*u),(.063,.061,.021),INK,(-s*v,u*.54-.1,0),n=12)
        if i==37:
            ball(body,(.133,.068*s,h+.119),(.113,.027,.022),a,(-.41*s,0,0))
            ball(head,(.463,.027*s,h+.041),(.042,.031,.046),a)
        if i==35:
            for k in range(13):
                p=Vector((-.202+k*.032,.091*s,h+.109))
                tube(body,[p,p+Vector((-.066,s*.061,.084))],[.009,.001],l,n=5)
        pivot=Vector((.136,s*r*.69,h+.041+r*(.47 if i==32 else .754)))
        def flap(c,t,s=s):
            q=tau*t*(1 if not c else (3,3,4,3,2,4)[i-32])
            tilt=(.024,.67,.479,.855,.726,.346)[c]
            sweep=((.68,.61,.46,.33,.419,.53)[i-32] if c==0 else -.353+.131*cos(q))
            if i==32 and c==4:
                close=pulse(t,.56,.31)
                tilt*=1-close
                sweep+=close*(.68-sweep)
            return s*(.211+tilt*sin(q)),.116*cos(q),s*sweep,0,0,0
        wing=b.bone(f'Wing {s:+}',pivot,body,flap)
        def pt(u,v,z=0):return pivot+Vector((-.783*length*u+.622*width*v,s*(.622*length*u+.783*width*v),.013*u+z))
        edge=[(0,0),(.279,.51),(.557,.773),(.816,.792),(.941,.616),(1,.307),(.96,-.066),(.804,-.487),(.501,-.625),(.24,-.398)]
        if i==36:edge=[(0,0),(.38,.479),(.777,.692),(1,.694),(.921,-.413),(.735,-.967),(.395,-.801),(.12,-.327)]
        b.leaf(wing,[pt(u,v) for u,v in edge],mem)
        tube(wing,[pt(u,v) for u,v in edge+[edge[0]]],.0054,vein,n=5)
        for u,v in edge[2:-1]:
            tube(wing,[pt(.026,0),pt(.41*u,.23*v),pt(u,v)],[.0046,.003,.001],vein,n=5)
        if i==33:
            for k in range(1,12):
                u=.085+.071*k
                margin=sin(pi*(u-.02))**.54
                tube(wing,[pt(u,-.585*margin),pt(u+.049,.75*margin)],.0025,vein,n=5)
            b.leaf(wing,[pt(u,v,-.019) for u,v in ((0,0),(.249,-.712),(.659,-1.051),(.852,-.777),(.684,-.115))],'93c277')
        if i==35:
            for k in range(3,8):
                p,q=pt(*edge[k]),pt(*edge[k+1])
                for j in range(6):
                    c=p.lerp(q,j/6)
                    tube(wing,[c,c+.085*(c-pivot)],[.009,.001],a if j%3 else m,n=5)
            for k in range(6):ball(wing,pt(.704+.161*sin(2.31*k),.127+.377*cos(1.72*k),.006),(.021,.021,.006),a,n=8)
        if i==36:
            b.leaf(wing,[pt(u,v,.005) for u,v in ((0,0),(.329,.406),(.474,.307),(.509,-.685),(.271,-.618))],a)
            for k in range(3):
                u=.562+.103*k
                tube(wing,[pt(u,-.657,.008),pt(u+.067,-.171,.008),pt(u,.208,.008),pt(u+.071,.63,.008)],.013,d if k!=1 else a)
        if i in (34,37):
            b.leaf(wing,[pt(u,v,-.017) for u,v in ((.01,0),(.22,-.653),(.61,-.987),(.74,-.566),(.613,-.129))],vein)
    o.legs(3,-.093,.201,.56*r,.389 if i==32 else .322,.233,.27 if i in (33,37) else .187)

def rodents(i,b):
    hamster=i==39
    col=('625355','98867b','f2ded1','fff9ec','e99e8d','e7b4aa') if hamster else ('603725','b5622b','deae5c','fff1cb','db8b81','ebba98')
    def motion(c,t):
        q=tau*t
        quick=1.21 if hamster else 1.66
        if c in (1,3):
            g=1 if c==1 else quick
            return 0,-.029*g*cos(2*q),0,0,.011*g*sin(q),.011*g*(1-cos(2*q))
        if c==2:
            f=.5-.5*cos(q)
            return 0,(-.29 if hamster else -.33)*f,0,-.036*f,0,.07*f
        if c==4:
            strike=pulse(t,.56,.31)
            crouch=pulse(t,.21,.2)
            return 0,.078*crouch-.087*strike,0,(.114 if hamster else .147)*strike-.051*crouch,0,.031*strike-.018*crouch
        if c==5:
            u=pulse(t,.25,.244)
            return 0,-.216*u,0,-.106*u,0,.076*u
        return 0,-.011*sin(q),0,0,0,(.009 if hamster else .006)*sin(q)
    def turn(c,t):
        q=tau*t
        hit=pulse(t,.56,.25) if c==4 else 0
        return .057*sin(q),.039*cos(q*2)+.216*hit,(.109,.054,.47,.045,.062,.19)[c]*sin(q),.022*hit,0,0
    def bite(c,t):
        return 0,.53*pulse(t,.405,.217) if c==4 else .053*(1.-cos(tau*t*2)),0,0,0,0
    body=b.bone('Body',(0,0,.14),motion=motion)
    head=b.bone('Skull',(.145,0,.233),body,turn)
    jaw=b.bone('Jaw',(.306,0,.136),head,bite)
    if hamster:
        trunk=[(-.491,.237,.046,.066),(-.436,.244,.172,.162),(-.321,.258,.244,.214),(-.134,.255,.267,.228),(.014,.242,.262,.209),(.138,.224,.221,.192),(.27,.192,.136,.131)]
        face=[(.042,.242,.154,.14),(.153,.259,.216,.193),(.266,.257,.221,.18),(.354,.242,.204,.151),(.415,.214,.139,.103),(.484,.206,.066,.051)]
        x,y,z,r=.381,.165,.282,.043
    else:
        trunk=[(-.487,.197,.042,.065),(-.436,.201,.119,.132),(-.327,.208,.167,.168),(-.193,.21,.162,.177),(-.016,.201,.153,.149),(.128,.197,.122,.13),(.221,.21,.089,.106)]
        face=[(.062,.23,.071,.077),(.178,.244,.141,.124),(.267,.236,.148,.128),(.353,.205,.114,.101),(.439,.187,.072,.061),(.485,.178,.027,.022)]
        x,y,z,r=.329,.106,.26,.044
    def stripe(j,k,h,c):
        if h>.964:return '403038' if hamster else '512b1e'
        if hamster and j in (3,4) and h<.81:return 'f9ece6'
        return c
    section(b,body,trunk,col,markings=stripe)
    section(b,head,face,col)
    for s in SIDES:
        for front in (False,True):limb(b,17 if hamster else 16,body,motion,col,s,front)
        # Hinged outer ears and inset pinna.
        pivot=(.186,s*(.161 if hamster else .105),.346 if hamster else .304)
        def twitch(c,t,s=s):
            return s*.44*pulse(t,.46+s*.16,.12),-.19*sin(tau*t),s*(.32 if c==4 else .059)*cos(tau*t),0,0,0
        ear=b.bone(f'Ear {s:+}',pivot,head,twitch)
        radius=.088 if hamster else .119
        for k in range(2):
            p=Vector(pivot)+Vector((.013*k,s*(.041+.018*k),radius*.46))
            b.ball(ear,p,(.038-k*.014,radius*(.85-k*.24),radius*(1-k*.28)),col[0 if not k else 5],(.0,-.173,s*.902),n=16)
        b.ball(head,(x,y*s,z),(r,r,r*1.076),INK,n=16)
        b.ball(head,(x+.59*r,s*(y+.612*r),z+.469*r),(.219*r,)*3,GLOW,n=8)
        nz=face[-1][1]
        b.ball(head,(.426,.113*s if hamster else .046*s,nz-.019),(.069,.103,.092) if hamster else (.049,.046,.034),col[3],n=14)
        b.tube(head,[(.463,.012*s,nz-.018),(.472,.012*s,nz-.068)],[.013,.011],'f5d695')
        def wave(c,t,s=s):
            return 0,.104*sin(tau*t*2),s*.11*cos(tau*t*3),0,0,0
        whiskers=b.bone(f'Whiskers {s:+}',(.433,s*.068,nz),head,wave)
        for j in range(-2,3):
            b.tube(whiskers,[(.438,s*.047,nz),(.463,s*.161,nz+.027*j),(.446+.044*j,s*(.327 if hamster else .249),nz+.044*j)],[.003,.002,.0005],col[3] if j%2 else col[0],n=5)
    b.ball(head,(.486,0,nz+.004),(.027,.038,.026),col[4])
    b.ball(jaw,(.406,0,nz-.064),(.081,.076,.026),col[3])
    b.ball(jaw,(.426,0,nz-.053),(.061,.054,.024),'783a3d')
    if hamster:b.ball(body,(-.476,0,.206),(.083,.057,.057),col[2])
    else:
        parent=body
        def pt(u):return (-.441-u*.813,.223*sin(u*5.29),.183*max(0,1-2.76*u)**2+.031+.063*u**8)
        for j in range(14):
            def sweep(c,t,j=j):
                return 0,-motion(c,t)[1] if j==0 else .004*sin(tau*t-j*.28),(.022,.048,.039,.081,.093,.116)[c]*sin(tau*t-j*.422),0,0,0
            parent=b.bone(f'Tail {j:02}',pt(j/14),parent,sweep)
            b.tube(parent,[pt(j/14),pt((j+1)/14)],[.022-.0014*j,.022-.0014*(j+1)],col[4] if j<9 else col[3],n=9)

def build(i,b):
    if i>=38:return rodents(i,b)
    o=Animal(i,b)
    if i<25:crawlers(o)
    elif i<29:predators(o)
    elif i<32:creepers(o)
    else:fliers(o)
