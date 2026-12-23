"""Articulated insects and arachnids. Coordinates are in nominal body lengths."""
from math import sin, cos, pi
from mathutils import Vector

# Ground pivot height, shell, plates, highlight, extremities, eyes, leg radius.
LOOK=[
(.195,'241822','73352b','db7941','481e25','110f18',.015), # carpenter ant
(.126,'562518','ad5924','eab763','854729','230f19',.014),
(.083,'435b69','8daab0','d6e8df','6592a0','181e2e',.008),
(.110,'2c1326','7c2c20','ca7231','b25929','180e1e',.012),
(.126,'8e512c','dfab5d','fff1bb','d49d5a','372533',.008),
(.201,'2f3544','596774','afc2c7','7c8996','17151d',.011),
(.178,'261c29','73412d','f4c471','60332d','13101d',.018),
(.207,'47232b','97632f','f3c36e','a77843','1d101d',.017),
(.219,'232031','574349','ffc86d','423340','0a1122',.028),
(.260,'643e33','ad7850','f6daa0','ad7850','251821',.008),
(.209,'1c1123','49263b','ea532e','3b253c','15101c',.017),
(.193,'18212d','4b6870','c5decd','293440','ac162b',.013),
(.124,'352934','77544b','e9d5ac','372433','44182d',.007),
(.153,'211525','613a20','ffba19','ac6520','170e18',.014),
(.140,'72472e','c89150','f7db93','c09262','3e2128',.010),
(.161,'6d3526','c66928','ffcb62','985839','d52421',.011)]
# identity-specific rest breathing, patrol strides, chase strides, lunge and recoil
GESTURE=[
(.010,1,2,.12,.09),(.008,2,3,.17,.08),(.007,2,3,.10,.08),(.008,1,2,.08,.06),
(.005,2,3,.15,.07),(.006,1,2,.12,.04),(.012,1,2,.09,.10),(.018,1,2,.18,.10),
(.022,1,2,.19,.10),(.021,1,2,.12,.13),(.013,1,2,.13,.16),(.011,2,3,.16,.13),
(.013,1,3,.23,.09),(.010,2,3,.20,.08),(.017,1,2,.12,.14),(.015,2,3,.14,.09)]

def impulse(t,p=.51,width=.23):return max(0.,1-abs(t-p)/width)**2*(1+2*min(1.,abs(t-p)/width))

def build(i,b):
    h,d,m,a,l,e,lr=LOOK[i]
    breath,stride,sprint,lunge,recoil=GESTURE[i]
    eye_glint='f4f5df'
    side=(-1,1)
    angle=2*pi
    sphere=b.ball
    tube=b.tube
    fly=i>=11
    spider=i in (8,9,10)
    freq=(1,stride,1,sprint,1,1)
    def w(c,t):return angle*freq[c]*t
    def base(c,t):
        q=w(c,t)
        dx=dy=dz=rx=ry=rz=0.
        if c==0:
            dz=breath*(.35+.65*sin(q))
            ry=breath*cos(q)*1.2
            if i in (2,4):rz=.037*sin(q)
        elif c==2:
            ry=-.072-.05*sin(q)
            dz=.036+.012*cos(q)
            rz=(.085+.018*(i%4))*sin(q)
            if i==5:ry=.13;dz=.012
        elif c in (1,3):
            gain=1. if c==1 else 1.35
            rx=.039*sin(q)*gain
            rz=.04*sin(q+.3)*gain
            dz=breath*(.6+.8*cos(q*2))*gain
            if i in (7,8):
                hop=(.5-.5*cos(q))**2
                dz+=hop*(.11 if c==1 else .21)
                ry=-.14*sin(q)
            if fly:
                dz+=.058+.043*sin(q)
                ry=.06+.038*sin(q+.8)
                rx=.11*sin(q)
                dy=.027*cos(q)
        elif c==4:
            prep=impulse(t,.22,.22);hit=impulse(t,.55,.27)
            dx=lunge*(hit-.42*prep)
            dz=.043*prep+.018*hit
            ry=-.135*prep+.094*hit
            if i in (7,8):
                dz+=.247*impulse(t,.40,.34)
                ry+=.25*(hit-prep)
            if i==3:ry=-.24*hit;dz=.119*hit
            if i==5:
                u=max(0.,min(1.,(t-.12)/.76))
                ry=angle*u*u*(3-2*u);dz=.26*sin(u*pi)**2
            if i in (11,12,14,15):ry=.34*hit; dz=.125+.14*prep+(.255*hit if i==12 else .055*hit)
            if i==13:ry=-.9*hit;dz=.24+.125*prep+.249*hit
        else:
            pulse=impulse(t,.25,.25)
            dx=-recoil*pulse;dz=.089*pulse
            ry=-.16*pulse;rx=(.13 if i in (9,10) else .28)*pulse;rz=.09*sin(q*3)*(1.-t)
        return rx,ry,rz,dx,dy,dz
    body=b.bone('Thorax',(0,0,h),motion=base)
    def aft(c,t):
        q=w(c,t)
        sway=.024*sin(q+.8)
        lift=.021*sin(q)
        if c==4:
            if i==13:lift=-.88*impulse(t,.58,.29)
            elif i==3:lift=1.05*impulse(t,.5,.32)
            elif i in (0,10):lift=.38*impulse(t,.58,.3)
            else:lift+=.09*impulse(t)
        if i in (2,4,12):sway*=4
        if i==5 and c in (2,4):lift=-.37
        return 0,lift,sway,0,0,.005*cos(q)
    abdomen=b.bone('Abdomen',(-.085,0,h),body,aft)
    def scan(c,t):
        q=angle*t
        f=(.09,.024,.24,.022,.034,.068)[c]
        reach=impulse(t,.55,.28) if c==4 else 0.
        return .022*sin(q+.6),-.064*cos(q)+.15*reach,f*sin(q),.045*reach,0.,.004*cos(q)
    head=b.bone('Head',(.24,0,h),body,scan)
    def eye(x,y,z,rx,ry,rz,s,color=e,rot=0):
        sphere(head,(x,s*y,z),(rx,ry,rz),color,(0,rot,0),n=14)
        sphere(head,(x+rx*.68,s*(y+ry*.51),z+rz*.52),(rx*.19,ry*.16,rz*.17),eye_glint,n=8)
    def antenna(s,x,y,z,length,width=.011,bend=.38):
        def sense(c,t):
            p=angle*t+s*.8
            return 0,.12*sin(p)-(.18 if c==2 else 0),s*(.085+.05*(c==2))*cos(p*2),0,0,0
        limb=b.bone(f'Feeler {s:+}',(x,s*y,z),head,sense)
        path=[(x,s*y,z),(x+length*.26,s*(y+length*.13),z+length*.22),
              (x+length*.62,s*(y+length*bend*.72),z+length*.35),
              (x+length*.84,s*(y+length*bend),z+length*.3)]
        tube(limb,path,[width,width*.92,width*.58,width*.26],l)
        if i in (0,6,7,15):sphere(limb,path[-1],(width*1.4,width,width),a,n=8)
        if i==14:
            for j in range(1,9):
                p=Vector(path[1]).lerp(Vector(path[2]),j/9)
                tube(limb,[p,p+Vector((-.026,s*.082,.027))],[.006,.002],a,n=5)
    def jaw(s,x,y,z,r):
        def snap(c,t):
            close=impulse(t,.57,.15) if c==4 else 0.
            return 0.,0.,s*(.062*cos(angle*t*2)+.16*(c==2)-close*.42),0,0,0
        p=(x,s*y,z)
        bone=b.bone(f'Pincer {s:+}',p,head,snap)
        tube(bone,[p,(x+r*.55,s*(y+.27*r),z-.14*r),(x+r,s*(y-.4*r),z-.38*r)],[r*.29,r*.21,.0018],m if i not in (0,4,8) else a,n=8)
    def legs(count,x0,x1,width,span,knee,reach):
        for s in side:
            for j in range(count):
                u=j/(count-1)
                x=x0+(x1-x0)*u
                front=2*u-1.
                foot_x=x+reach*front
                root=Vector((x,s*width,h*.95))
                k=Vector((x+reach*front*.64,s*(span*.68),knee))
                foot=Vector((foot_x,s*span,.024))
                rr=lr
                if i==5:k.z=.166
                if i==7 and j==0:k=Vector((-.385,s*.215,.469));foot=Vector((-.61,s*.332,.031));rr=.036
                if i==8 and j==count-1:rr*=1.34
                if i==9:foot.y*=1-.16*sin(pi*u);k.z+=.10*abs(front)
                if fly:foot.z=.029
                phase=(j%2)*pi+(pi if s>0 else 0) if count<=4 else j*1.19+s*pi*.5
                if i==5:phase*=1.3
                def step(c,t,s=s,phase=phase,j=j):
                    q=w(c,t)+phase
                    swing=(.016,.19,.036,.27,.06,.04)[c]
                    lift=(.004,.119,.02,.21,.045,.034)[c]
                    if fly and c in (1,2,3,4):return s*(.42+.095*sin(q)),.32,s*.12*cos(q),0,0,0
                    raise_front=.0
                    if j>=count-1 and c==4:raise_front=.66*impulse(t,.30,.28)
                    if j>=count-1 and c==2 and spider:raise_front=.34+.13*sin(q)
                    if i==5 and c in (2,4):return s*.58,0,s*.5,0,0,0
                    return s*(lift*max(0,sin(q))+raise_front),.025*sin(q),s*swing*cos(q),0,0,0
                upper=b.bone(f'Leg {j+1:02} {s:+}',root,body,step)
                def flex(c,t,s=s,phase=phase,j=j):
                    q=w(c,t)+phase
                    f=.026*cos(q)
                    if c in (1,3):f+=(.119 if i!=7 or j!=0 else .43)*sin(q)
                    if c==5:f=.31*impulse(t,.28,.29)
                    return s*f,.04*cos(q),0,0,0,0
                lower=b.bone(f'Shin {j+1:02} {s:+}',k,upper,flex)
                tube(upper,[root,root.lerp(k,.32),root.lerp(k,.64),k],[rr*.9,rr*1.32,rr*1.07,rr*.74],l)
                sphere(upper,k,(rr*.94,)*3,d,n=7)
                tube(lower,[k,k.lerp(foot,.24),k.lerp(foot,.7),foot,foot+Vector((.008,s*.039,-.019))],[rr*.82,rr*.74,rr*.48,rr*.39,rr*.17],l if i!=7 else m)
                if i in (4,7,8,9,10,13):
                    tube(lower,[k.lerp(foot,.23),k.lerp(foot,.32)],[rr*.8,rr*.79],d if i in (4,9,13) else a)
                if i in (1,7):
                    for f in (.37,.48,.59,.7):
                        p=k.lerp(foot,f)
                        tube(lower,[p,p+Vector((-.038,s*.021,-.019))],[.005,.0008],d,n=5)
    if i==0: # ant with an articulated petiole and ridged gaster
        sphere(body,(.076,0,h),(.196,.132,.127),m,n=16)
        sphere(body,(.16,0,h+.055),(.107,.111,.099),d)
        sphere(abdomen,(-.116,0,h+.013),(.075,.067,.092),l)
        sphere(abdomen,(-.326,0,h+.053),(.222,.16,.18),d,n=18)
        for j in range(4):
            v=-.58+j*.32
            sphere(abdomen,(-.326+.222*v,0,h+.053),(.011,.163*(1-v*v)**.5,.183*(1-v*v)**.5),'87412e',n=16)
        sphere(head,(.359,0,h+.028),(.16,.161,.154),m,n=16)
        for s in side:
            eye(.417,.133,h+.066,.041,.024,.049,s)
            antenna(s,.437,.078,h+.12,.346,.014,.73)
            jaw(s,.46,.069,h-.012,.118)
        legs(3,-.065,.202,.076,.376,.279,.242)
    elif i==1: # cockroach with paired pronotal bars and fan-veined tegmina
        sphere(body,(-.022,0,h),(.4,.216,.11),d,n=18)
        sphere(head,(.391,0,h-.023),(.11,.116,.093),d)
        sphere(body,(.253,0,h+.058),(.176,.18,.095),a,n=16)
        for s in side:
            sphere(body,(.282,s*.07,h+.128),(.111,.031,.027),d,(0,.154,-s*.091))
            sphere(abdomen,(-.123,s*.093,h+.054),(.383,.111,.068),m,(0,-.086,-s*.017),n=18)
            for j in range(4):
                y=.03+.034*j
                tube(abdomen,[(.15,s*.14,h+.1),(-.112,s*y,h+.123-.005*(j-2)**2),(-.39,s*(y*.65+.03),h+.08)],[.004,.005,.002],'ce8941')
            tube(abdomen,[(-.375,.094*s,h-.01),(-.55,.147*s,h+.022)],[.023,.002],a)
            eye(.443,.086,h+.004,.039,.034,.036,s)
            antenna(s,.452,.052,h+.024,.918,.012,.57)
            jaw(s,.464,.033,h-.052,.067)
        legs(3,-.169,.219,.105,.352,.171,.275)
    elif i in (2,4,5):
        # Serialized overlap at each shield joint keeps the wave continuous.
        ct={2:10,4:15,5:8}[i]
        x0={2:.32,4:.387,5:.343}[i]
        step_x=(x0+.452)/(ct-1)
        prev=body
        for j in range(ct):
            u=j/(ct-1)
            x=x0-step_x*j
            width={2:.036+.112*(1-u**1.5),4:.065+.032*sin(pi*u),5:.152+.122*sin(pi*u)}[i]
            height={2:width*.54,4:.051+.013*sin(pi*u),5:.124+.078*sin(pi*u)}[i]
            def ripple(c,t,j=j):
                swing=(.005,.026,.008,.039,.046,.021)[c]
                sway=swing*sin(w(c,t)-j*.73)
                if i==5:
                    curl={2:.19,4:.50,5:.092}.get(c,0)
                    if c in (4,5):curl*=impulse(t,.49,.36)
                    return 0,-curl,sway*.27,0,0,0
                return 0,.006*sin(w(c,t)-j*.53),sway,0,0,0
            band=b.bone(f'Tergite {j+1:02}',(x+step_x*.46,0,h),prev,ripple)
            prev=band if i!=5 else body
            sphere(band,(x,0,h),(.88*step_x,width,height),m if j%2==0 else l,n=14)
            sphere(band,(x-step_x*.32,0,h+.003),(.23*step_x,width*.951,height*.974),d,n=14)
            if i==4:
                for s in (-1,0,1):
                    sphere(band,(x,s*width*.61,h+height*(1.-.18*abs(s))),(.72*step_x,.009,.006),d,n=8)
            else:
                for s in side:
                    sphere(band,(x,s*width*.7,h+height*.693),(.013,.011,.01),a,n=7)
        sphere(head,(.414,0,h),(.103,.143 if i==5 else .091,.083 if i==5 else .067),l)
        for s in side:
            eye(.455,.112 if i==5 else .073,h+.031,.024,.021,.022,s)
            antenna(s,.469,.052,h+.024,{2:.58,4:.656,5:.176}[i],lr*1.17,.65)
            if i==4:jaw(s,.458,.052,h-.007,.098)
        if i==2:
            for s in (-1,0,1):
                tube(prev,[(-.46,0,h),(-.649,s*.089,h+.043),(-.94+.104*abs(s),s*.196,h+.026)],[.012,.007,.001],a)
            legs(3,.013,.299,.07,.234,.167,.102)
        elif i==4:
            legs(15,-.45,.39,.044,.358,.25,.33)
            for s in side:
                tube(prev,[(-.469,s*.043,h),(-.738,s*.187,.285),(-1.121,s*.298,.239)],[.01,.006,.001],l)
        else:legs(7,-.36,.322,.121,.281,.11,.061)
    elif i==3:
        sphere(body,(.107,0,h),(.217,.109,.088),d)
        sphere(body,(.252,0,h+.022),(.101,.106,.085),m)
        sphere(head,(.408,0,h),(.111,.123,.095),m)
        for j in range(7):
            x=-.03-.068*j
            width=.114-.006*(j-2)**2*.31
            sphere(abdomen,(x,0,h),(.068,width,.076),d if j%2 else m)
        for s in side:
            sphere(body,(.072,s*.064,h+.061),(.143,.073,.055),l,(0,0,-.13*s))
            eye(.438,.101,h+.029,.035,.021,.037,s)
            antenna(s,.451,.075,h+.035,.475,.012,.68)
            jaw(s,.477,.046,h-.027,.071)
            def pinch(c,t,s=s):
                return 0,0,s*(.048*cos(angle*t)+(.49*impulse(t,.58,.19) if c==4 else -.17*(c==2))),0,0,0
            bone=b.bone(f'Forceps {s:+}',(-.399,s*.036,h),abdomen,pinch)
            tube(bone,[(-.397,s*.038,h),(-.516,s*.098,h+.01),(-.637,s*.076,h+.031),(-.691,s*.015,h+.056)],[.047,.032,.017,.002],m,n=10)
        legs(3,-.081,.216,.083,.328,.178,.21)
    elif i==6:
        sphere(body,(.013,0,h),(.415,.319,.161),d,n=18)
        sphere(head,(.39,0,h+.007),(.127,.177,.111),l)
        sphere(body,(.251,0,h+.075),(.19,.261,.167),d,n=18)
        for s in side:
            sphere(abdomen,(-.126,s*.132,h+.079),(.37,.212,.201),m,n=20)
            # Speckles following the rounded elytra
            for j in range(12):
                u=.67*cos(j*2.4);v=.78*sin(j*1.8)*.79+.096
                if u*u+v*v>.93:continue
                z=(1-u*u-v*v)**.5
                sphere(abdomen,(-.126+.37*u,s*(.132+.212*v),h+.079+.2*z),(.036,.033,.017),a if j%3 else d,(-s*v,u*.52,0),n=9)
            eye(.45,.124,h+.044,.048,.042,.046,s)
            antenna(s,.472,.067,h+.028,.18,.022,.88)
            jaw(s,.458,.06,h-.04,.07)
        legs(3,-.178,.215,.202,.427,.222,.205)
    elif i==7:
        sphere(body,(.123,0,h+.023),(.202,.137,.149),d)
        sphere(abdomen,(-.199,0,h),(.319,.129,.112),m,n=18)
        sphere(head,(.365,0,h+.033),(.153,.17,.157),l,n=16)
        for s in side:
            sphere(abdomen,(-.177,s*.064,h+.072),(.327,.081,.068),a,(0,-.143,0),n=16)
            for j in range(4):
                z=h+.14-.004*(j-2)**2
                tube(abdomen,[(.108,s*.072,z+.026),(-.13,s*(.019+.029*j),z),(-.431,s*.043,z-.06)],.004,d)
            tube(abdomen,[(-.429,.062*s,h),(-.697,.136*s,h+.099)],[.016,.001],l)
            eye(.415,.137,h+.09,.052,.039,.069,s)
            antenna(s,.458,.086,h+.126,.816,.009,.49)
            jaw(s,.488,.046,h-.017,.082)
        legs(3,-.118,.229,.105,.316,.263,.124)
    elif spider:
        size={8:(.283,.205,.203),9:(.386,.119,.12),10:(.299,.266,.268)}[i]
        x={8:-.247,9:-.206,10:-.228}[i]
        lift={8:.034,9:.042,10:.092}[i]
        sphere(abdomen,(x,0,h+lift),size,d if i!=9 else m,(0,.17,0),n=20)
        sphere(body,(.176,0,h),(.242,.225 if i==8 else .155,.177 if i==8 else .139),d,n=18)
        sphere(head,(.31,0,h+.034),(.164,.22 if i==8 else .139,.184 if i==8 else .127),m,n=16)
        for s in side:
            for j in range(3):
                x0=x+size[0]*(-.5+.392*j)
                sphere(abdomen,(x0,s*.55*size[1],h+lift+size[2]*(.77-.054*(j-1)**2)+.17*(x-x0)),(.048,size[1]*.18,.02),a,(-s*.51,.14,0),n=9)
            if i==8:
                eye(.442,.078,h+.091,.077,.076,.086,s)
                eye(.393,.182,h+.084,.045,.046,.051,s)
                eye(.299,.174,h+.147,.033,.031,.036,s)
                sphere(head,(.434,s*.072,h-.039),(.082,.06,.081),'188c87')
                sphere(head,(.462,s*.151,h-.065),(.089,.046,.05),'f4d6a3',(.1,.33,0))
                sphere(head,(.376,s*.084,h+.185),(.039,.093,.023),a,(0,.54,0))
            else:
                for j in range(4):eye(.467-.015*j,.016+.032*j,h+.062+.019*(j%2),.021,.019,.021,s)
                sphere(head,(.436,s*.047,h-.014),(.061,.042,.077),l)
            jaw(s,.471,.049,h-.048,.095 if i!=9 else .061)
        if i==10:
            for s in side:
                sphere(abdomen,(x+s*.072,0,h+lift+.255-.012*s),(.105,.064,.024),a,(0,.18+s*.26,0))
        if i==8:legs(4,-.019,.295,.126,.485,.316,.335)
        elif i==9:legs(4,-.013,.237,.082,1.02,.611,.74)
        else:legs(4,-.017,.261,.109,.646,.376,.492)
    else:
        # Dipterans, a wasp and a tineid. Each wing is a two-sided membrane
        # with a tapered costal rib, vein branches, and a separate hinge.
        wh={11:.173,12:.072,13:.134,14:.123,15:.168}[i]
        sphere(body,(.086,0,h+.037),(.184,wh,wh),d if i!=15 else m,n=16)
        sphere(head,(.354,0,h+.052),(.146,wh*.97,wh),m,n=16)
        if i==12:
            sphere(abdomen,(-.254,0,h+.028),(.319,.055,.05),m,(0,.162,0))
            for k in range(6):
                sphere(abdomen,(-.103-k*.069,0,h+.003+.011*k),(.012,.055-.001*k,.052-.001*k),a)
            tube(head,[(.413,0,h+.031),(.878,0,h-.09)],[.015,.003],d)
            for s in side:
                tube(head,[(.415,s*.021,h+.021),(.589,s*.043,h+.018)],[.011,.006],a)
        elif i==13:
            sphere(abdomen,(-.116,0,h+.062),(.138,.047,.043),l)
            sphere(abdomen,(-.321,0,h+.075),(.228,.129,.132),d,n=20)
            for k in range(4):
                u=-.734+.437*k
                sphere(abdomen,(-.321+.221*u,0,h+.075),(.045,.134*(1-u*u)**.5,.138*(1-u*u)**.5),a,n=16)
            tube(abdomen,[(-.511,0,h+.073),(-.647,0,h+.009)],[.025,.001],d)
            sphere(head,(.429,0,h+.04),(.082,.085,.091),a)
        else:
            radius={11:.154,14:.096,15:.149}[i]
            sphere(abdomen,(-.237,0,h+.029),(.287,radius,.87*radius),m,n=18)
            for k in range(5):
                u=-.689+.307*k
                sphere(abdomen,(-.237+.287*u,0,h+.029),(.026,radius*1.032*(1-u*u)**.5,radius*.912*(1-u*u)**.5),d,n=14)
            if i in (11,15):
                tube(head,[(.401,0,h+.037),(.487,0,h-.064),(.53,0,h-.079)],[.035,.023,.024],d,n=8)
        for s in side:
            er={11:.118,12:.052,13:.073,14:.061,15:.126}[i]
            eye(.398,wh*.659,h+.063,er*.825,er*.763,er,s,e,-.32)
            antenna(s,.424,.037,h+.084,{11:.112,12:.309,13:.278,14:.38,15:.124}[i],.009 if i!=13 else .012,.56)
            if i==13:
                jaw(s,.481,.04,h-.012,.065)
                sphere(body,(.104,s*.062,h+.148),(.085,.037,.019),a,(-s*.49,0,0))
            if i in (11,15):
                for k in range(2):
                    sphere(body,(.069,s*(.031+.052*k),h+.037+wh*(.959-.12*k)),(.121,.017,.011),m if i==11 else a,(-s*.33,0,0))
            pivot=Vector((.134,s*wh*.53,h+.037+wh*.799))
            def flap(c,t,s=s):
                wave=(.034,.73,.46,.85,.75,.51)[c]
                count={11:3,12:4,13:3,14:2,15:4}[i] if c else 1
                if c==2:count=3
                if c==5:count=2
                if i==14:wave*=.94
                fold={11:.51,12:.68,13:.52,14:.431,15:.38}[i]
                return s*(.27+wave*sin(angle*count*t)),.025*sin(angle*t),s*(fold if c==0 else -.37+.09*cos(angle*count*t)),0,0,0
            wing=b.bone(f'Wing {s:+}',pivot,body,flap)
            length={11:.744,12:.681,13:.61,14:.86,15:.683}[i]
            width={11:.161,12:.074,13:.111,14:.27,15:.164}[i]
            def wing_pt(u,v,dz=0):
                return pivot+Vector((-.825*length*u+.533*width*v,s*(.533*length*u+.825*width*v),.012*u+dz))
            rim=[(0,0),(.207,.49),(.56,.84),(.841,.821),(.968,.578),(1.,.16),(.934,-.358),(.714,-.642),(.414,-.587),(.174,-.246)]
            membrane={11:'afc6d3',12:'9cabae',13:'cfa873',14:'cf9758',15:'d7d1ae'}[i]
            vein={11:'647b81',12:'705755',13:'905833',14:'efbb73',15:'a48463'}[i]
            b.leaf(wing,[wing_pt(u,v) for u,v in rim],membrane)
            tube(wing,[wing_pt(u,v) for u,v in rim+[rim[0]]],.0062 if i!=12 else .004,vein,n=5)
            for k in (2,4,5,6,8):
                u,v=rim[k]
                tube(wing,[wing_pt(.037,0),wing_pt(u*.47,.134 if k<6 else -.094),wing_pt(u,v)],[.005,.003,.001],vein,n=5)
            if i==14:
                for k in range(14):
                    v=k/14
                    u=.993-.149*abs(v-.57)*2
                    tube(wing,[wing_pt(u-.079,-.35+v*.95),wing_pt(u+.032,-.35+v*.95)],[.011,.003],a,n=5)
                for k in range(6):
                    sphere(wing,wing_pt(.64+.174*sin(k*2),.11+.34*cos(k*2.7),.005),(.024,.015,.005),d,n=8)
            if i in (13,14):
                b.leaf(wing,[wing_pt(u,v,-.013) for u,v in ((0,0),(.172,-.442),(.521,-1.11),(.774,-1.08),(.82,-.57),(.62,-.27))],vein)
        legs(3,-.075,.221,wh*.55,.384 if i==12 else .273,.23 if i!=12 else .266,.32 if i==12 else .186)
