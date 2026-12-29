"""Cutting, seam and trim patterns for the ten removable pieces."""
from atelier import *

def bra(b):
    p=Piece('Pearl_Plunge' if b else 'Garnet_Balconette')
    def gore(u,v):
        q=2*u-1
        return V((11+12*v)*q,(61 if b else 46)+v*(23 if b else 31)+q*q*(3+2*v),7.3-2.5*v+sin(pi*v))
    p.patch('bridge','Satin',gore,17,12)
    p.cord('bridge piping','Piping',lambda t:gore(.09+.82*t,1),1.7,24)
    for s in (-1,1):
        def mirror(q):
            x,y,z=np.moveaxis(q,-1,0)
            return V(s*x,y+s*(.032*x+2.9*sin(x/24)),z)
        if b:
            high=[(6,64,7),(25,43,13),(45,14,17),(67,-17,13),(84,-43,7),(101,-15,6),(129,13,6)]
            low=[(6,70,7),(21,91,5),(47,102,5),(82,98,5),(106,84,4),(124,58,5),(134,20,5)]
        else:
            high=[(7,44,8),(19,22,14),(43,10,16),(75,9,16),(105,-14,9),(124,-7,7),(137,11,6)]
            low=[(7,51,8),(13,79,6),(40,99,4),(78,105,4),(110,91,5),(132,63,5),(142,18,5)]
        def bowl(u,v):
            a=path(high,u)
            base=path(low,u)
            q=blend(a,base,v)
            # Soft partial collapse and a few fine radial puckers around the underwire.
            dome=sin(pi*u)*sin(pi*v)
            pinch=bell((u+.12*v-(.37 if s>0 else .68))/.115)*bell((v-.43)/.34)
            fullness=((20 if b else 31)+(3.4*s))*dome
            crease=3.2*sin(28*u+4*v+s)*sin(pi*u)*bell((v-.86)/.097)
            q=q+V(0,1.3*sin(14*u+3*v)*dome,fullness+crease-(12 if s<0 else 6)*pinch*dome+1.8*sin(14*u-6*v)*dome)
            return mirror(q)
        p.patch('darted cup','Tulle',bowl,60,43)
        def lace(u,v):
            # Extend the airy scallop past the neckline. Narrow ends turn into the binding.
            t=.019+.954*u
            w=(.11+.102*sin(pi*u))
            return bowl(t,v*w)+V(0,-(1-v)*(3.2+6.8*sin(pi*u)),.9+.35*sin(pi*v))
        p.patch('neckline lace','Embroidery',lace,96,13,3.5 if b else 3.1)
        p.cord('neckline couching','Piping',lambda t:lace(t,1),1.06,94,6)
        p.cord('wire casing','Satin',lambda t:bowl(t,1),3.06,100,8,.77)
        p.cord('wire contrast piping','Piping',lambda t:bowl(t,.96)+V(0,0,.79),1.48,96)
        p.cord('upper welt','Silk',lambda t:bowl(t,0)+V(0,0,.33),.95,85)
        p.stitches('parallel lockstitches',lambda t:bowl(t,.919)+V(0,0,.81),46,.32)
        for e in (0,1):
            p.cord('end cap','Satin',lambda t:bowl(e,t),2,9)
        def dart(t,dx=0):
            u=(.675-.18*t if b else .39+.11*t-.074*sin(pi*t))+dx
            return bowl(u,.21+.76*t)+V(0,0,.7)
        p.cord('cup seam','Piping',dart,1.12,56,6,.67)
        p.stitches('dart stitches',lambda t:dart(t,.018),27,.28)
        if not b:
            p.cord('side sling','Satin',lambda t:bowl(.704+.121*sin(2.8*t),.18+.81*t)+V(0,0,.61),1.37,60,6,.63)
        # Power mesh band turns in a soft fold behind the wire.
        def wing(u,v):
            rail=path([(129,32,5.2),(148,33,4.1),(160,50,3.2),(154,69,2.8),(129,79,2.1),(95,68,1.7),(51,61,2.0),(13,64,2.0)],u)
            q=v-.5
            return mirror(rail+V(16*q*sin(2*pi*u),q*(43-19*u),1.15*sin(pi*v)+2.8*bell((u-.3)/.106)+.68*sin(15*u+4*v)))
        p.patch('folded wing','Tulle',wing,68,12)
        p.cord('side channel','Satin',lambda t:wing(0,t),1.7,29,6)
        for e in (0.,1.):
            p.cord('back elastic','Satin',lambda t:wing(t,e),1.57,68,6,.74)
        p.patch('hook pad','Satin',lambda u,v:wing(.936+.064*u,v),6,6)
        for v in (.29,.71): p.ring('hook eye',wing(1.,v),2.6,2.3,.52)
        eye=path(high,4/6)
        # Loops are separate flat ribbons. Give the free side a twist as it returns.
        if b:
            pts=[eye,(78,-54,6),(56,-78,3.4),(36,-105,3.3),(60,-119,4.6),(102,-95,5.3),(128,-58,7),(144,-17,4),(146,31,5)] if s==1 else [eye,(94,-63,4),(101,-89,3.3),(127,-104,3.8),(148,-94,5.3),(146,-72,4.2),(139,-45,4.3),(148,-16,6.7),(150,32,5)]
        else:
            pts=[eye,(98,-41,5),(76,-64,4.6),(76,-89,3.3),(106,-95,4.4),(131,-75,6.5),(142,-44,3.2),(147,-8,4),(148,33,5)] if s==-1 else [eye,(106,-40,4),(113,-66,4.7),(137,-84,4.1),(157,-72,3.5),(154,-50,5.6),(148,-31,4.2),(149,-3,4),(150,33,5)]
        def strap(t): return mirror(path(pts,t))
        strip=p.elastic('adjustable strap','Satin',strap,9 if b else 11,85,.64)
        # Doubled ends catch the eyelets and the straps fold under the adjusters.
        for start,end in ((.06,.115),(.901,.974)):
            def keeper(u,v):
                return strip(start+(end-start)*u,v)+V(0,0,.62+.68*sin(pi*u))
            p.patch('strap keeper','Satin',keeper,7,5)
            p.stitches('bar tack',lambda t:keeper(.21,t)+V(0,0,.22),5,.22)
        p.ring('strap eye',strap(.039)+V(0,0,1.55),5.68,5.68,1.09)
        f=.667 if s==1 else .72
        p.slider(strap(f),strap(f+.003)-strap(f-.003),10 if b else 12)
        p.ring('wing ring',strap(1)+V(0,0,.87),5.4,5.4,1.1)
        def catch(t):
            return blend(strap(1),wing(.124,.966),t)+V(-s*1.6*sin(pi*t),0,.42*sin(pi*t))
        join=p.elastic('wing attachment','Satin',catch,8.2,17,.2,False)
        p.stitches('anchor stitches',lambda t:join(.716,t)+V(0,0,.44),5,.2)
        if b:
            # A fine, spaced double strap across one side of each plunging cup.
            def harness(t):
                return mirror(path([eye,(57,-24,9),(31,3,13),(15,25,13),(5,59,8)],t))
            p.elastic('inner harness','Piping',harness,3.65,48,.19,False)
            p.ring('harness eye',harness(.43)+V(0,0,1.07),3.9,3.9,.9)
        else:
            # The longline points follow the base of each wired cup.
            def cradle(u,v):
                a=bowl(u,1)
                return a+V(-s*(3+3.92*(1-u)**2)*v,v*(8+18*sin(pi*u)**2),v*(.73*sin(u*21+5*v)-1.26)-1)
            p.patch('longline','Tulle',cradle,68,8)
            p.patch('longline insertion','Embroidery',lambda u,v:cradle(u,1-v)+V(0,0,.55),68,8,3.6)
            p.cord('longline foundation','Satin',lambda t:cradle(t,1),1.45,84)
    p.bow(V(0,62 if b else 47,8.4),.98 if b else 1.17)
    if b:
        p.ring('pearl link',V(0,75,10),2.4,2.5,.72)
        p.gem('pearl drop',V(0,81,10),3.42,4.67,3.3)
    return p

def briefs(b):
    p=Piece('Pearl_HighCut' if b else 'Garnet_Tanga')
    def panel(u,v,back=False):
        s=2*u-1
        w=19+(95 if back else 73)*(1-v)**(1.91 if b else 2.3)+((11 if back else 3) if b else (5 if back else -3))*sin(pi*v)
        x=s*w+v*(9 if b else -12)+3.8*sin(6*v+.6)*v+1.15*sin(11*v+2*s)
        y=160*v+(1-v)**2*((-9 if back else 3)+(1-s*s)*(11 if back else 28))+2.92*sin(3*s+8*v)*(1-v)
        puckers=sin(10*s+9*v)+.4*sin(22*s-6*v+.37*sin(4*v))
        z=2.47+.86*puckers if back else 7.3+1.8*puckers+5.6*bell((v-.61+.08*s)/.068)+2.9*bell((v-.86-.03*s)/.052)+4.2*bell((v-.25)/.172)
        return V(x,y,z)
    def back(u,v): return panel(u,v,True)
    for i,f in enumerate([back,panel]):
        p.patch('back mesh' if i==0 else 'front mesh','Nylon' if i==0 else 'Tulle',f,54,49)
        p.cord('foldover waist','Satin' if i==0 else 'Piping',lambda t:f(t,0),2.44,88,7,.68)
        for k in (0.,1.):
            p.cord('leg binding','Satin',lambda t:f(k,t),1.62 if i==0 else 2.31,84,7,.72)
            if i:
                p.cord('picot edge','Silk',lambda t:f(k+(1-2*k)*.022,t)+V(0,0,.64),.58,94)
                p.stitches('gusset stitching',lambda t:f(k+(1-2*k)*.057,t)+V(0,0,.74),41,.28)
    def gusset(u,v): return blend(back(u,1),panel(u,1),v)+V(0,3.2*sin(pi*v),0)
    p.patch('turned gusset','Satin',gusset,23,7)
    for k in (0.,1.):
        p.cord('crotch elastic','Satin',lambda t:gusset(k,t),2.,14)
        s=k*2-1
        a=panel(k,0.)
        c=back(k,0.)
        h=V(s*(141+4*s),-8+s*4.5,4.15)
        def hip(t): return path([a,(119*s,-2,4.6),h,(149*s,-23,4.6),(129*s,-27,3.05),c],t)
        p.elastic('hip elastic','Satin',hip,9.5 if b else 8.2,48,.37)
        def low(t): return path([panel(k,.16),(101*s,23,5),(126*s,14+s*3,4.5),h],t)
        p.elastic('lower hip trim','Piping',low,5.1,40,.23,False)
        p.cord('joined hip return','Satin',lambda t:blend(c,back(.03+.94*k,0),t),2.46,6)
        p.ring('hip link',h+V(0,0,1.96),6.3,6.3,1.21)
        p.ring('lace link',a+V(0,0,1.07),4.6,4.6,.94)
        if not b:
            # The side panels are inset from the elastic and meet the crotch.
            def edge(u,v): return panel(k+(1-2*k)*(.24-.205*v),.19+.63*u)+V(0,0,.89)
            p.patch('leg appliqué','Embroidery',edge,60,9,2.8)
    def front(u,v):
        return panel(u,.261*v if b else .209*v)+V(0,-4*(1-v),.99)
    p.patch('waist lace','Embroidery',front,100,12,3.75)
    p.cord('waist tape','Piping',lambda t:front(t,1),1.15,92,6,.7)
    if b:
        for s in (-1,1):
            p.cord('chevron inset','Silk',lambda t:panel(.5+.41*s*(1-t),.26+.32*t)+V(0,0,.96),1.25,44)
        p.gem('pearl drop',panel(.5,.58)+V(0,0,1.96),2.5,3,2.4)
    p.bow(panel(.5,0)+V(0,0,1.25),.93)
    return p

def garter(b):
    p=Piece('Pearl_Suspender' if b else 'Garnet_Suspender')
    def band(u,v):
        q=2*u-1
        x=q*(126+13*v)+1.79*sin(q*11+2*v)
        y=8*q*q+5*sin(3*q)-5*q+(33+20*bell((abs(q)-.62)/.23)+7*abs(q))*v+2*sin(10*q+v)
        z=4.3+1.38*sin(11*q+v)+.62*sin(28*q-4*v)+1.84*sin(pi*v)+2.9*bell((q-.26+.14*v)/.13)
        return V(x,y,z)
    def back(u,v):
        q=2*u-1
        return V(127*q,-13+17*q*q+v*15+2*sin(q*5),2+.51*sin(10*q+2*v))
    p.patch('back band','Doubled',back,78,6)
    for i in [0.,1.]:
        p.cord('back channel','Satin',lambda t:back(t,i),1.64,90,6,.66)
        p.cord('side stay','Satin',lambda t:blend(back(i,.05),band(i,0),t),2.01,12)
        p.cord('belt channel','Satin',lambda t:band(i,t),2.03,37)
    p.patch('centre cinch','Tulle',band,108,19)
    p.patch('lace yoke','Embroidery',lambda u,v:band(u,.96-.66*v)+V(0,0,.83),126,14,5.75)
    p.cord('waist elastic','Satin',lambda t:band(t,0),3.16,112,8,.64)
    p.cord('lower elastic','Piping',lambda t:band(t,1),1.94,112,6,.74)
    p.cord('waist piping','Silk',lambda t:band(t,.14)+V(0,0,.76),.84,115)
    p.stitches('waist stitches',lambda t:band(t,.19)+V(0,0,.6),72,.31)
    for s in (-1,1):
        for k in (0,1):
            u=.5+s*(.474 if k else .307)
            c=band(u,.962)
            for q in (-1,1):
                p.cord('boning','Piping' if not k else 'Satin',lambda t:band(u+q*.018*(1-t),.021+.955*t)+V(0,0,1.07-.91*(1-t)**7),1.32,36,6,.74)
            dx,dy=((-21 if s>0 else 16),73 if b else 65) if k==0 else ((11 if s>0 else -16),91 if b else 83)
            def tab(t):
                return c+V(dx*t+(5+2*s)*sin(2*pi*t)*sin(pi*t),dy*t-3.2*sin(pi*t),-.6+1.64*sin(pi*t*3+.67)*sin(pi*t)+t*(3.08-c[2]))
            p.elastic('garter drop','Satin' if k else 'Piping',tab,9.42,36,.47)
            p.ring('strap swivel',c+V(0,0,1.27),5.66,5.66,1.1)
            p.slider(tab(.49),tab(.5)-tab(.48),10)
            tip=tab(1)
            tilt=np.arctan2(-dx,dy)
            h=V(cos(tilt),sin(tilt),0)
            d=V(-sin(tilt),cos(tilt),0)
            def fastener(t):
                local=path([(0,-5,0),(5,-4,0),(4,3,0),(6,9,0),(4,15,0),(0,16,0),(-4,15,0),(-6,9,0),(-4,3,0),(-5,-4,0),(0,-5,0)],t)
                return tip+h*local[...,0,None]+d*local[...,1,None]+V(0,0,1.04)
            p.cord('garter loop','Gold',fastener,1.03,39,7)
            p.gem('suspender button',tip+d*10,4.59,5.25,1.92,'Satin')
            p.gem('suspender rivet',tip+d*10+V(0,0,1.7),2.26,2.2,.8,'Gold')
    p.bow(band(.5,.24)+V(0,0,1.07),1.03)
    return p

def stocking(b,side):
    """Cut two sheer stockings with shaped heels, softly closed toes and wide open welts."""
    p=Piece(('Pearl' if b else 'Garnet')+('_Left' if side<0 else '_Right')+'Stocking')
    # Edge pairs in the plane of a relaxed side profile. The knee gathers absorb length.
    # The upper and lower walls share their turned edges. The upper wall balloons a little.
    stations=np.array([
        [-55,0,55,0],[-55,38,54,39],[-49,70,50,68],[-46,114,47,111],
        [-42,155,42,154],[-41,190,39,190],[-40,226,39,227],[-37,262,39,259],
        [-36,300,35,302],[-33,336,31,335],[-27,373,28,373],[-25,404,26,405],
        [-26,426,30,437],[-36,442,31,462],[-57,458,21,480],[-79,478,-2,501],
        [-100,495,-34,523],[-114,508,-65,541],[-118,522,-90,547],[-110,536,-102,542]],float)
    if side<0:
        stations[3:12,0::2]+=np.array([6,11,10,5,0,-3,-1,0,4])[:,None]
    else: stations[3:12,0::2]+=np.array([-6,-9,-7,-1,5,9,9,8,5])[:,None]
    def sock(u,v,front=True):
        x1,y1,x2,y2=np.moveaxis(path(stations,v),-1,0)
        s=u*2-1
        soften=1-ss(.888,.994,v)
        x=side*((1-u)*x1+u*x2)
        y=(1-u)*y1+u*y2
        r=sin(pi*u)
        # More creasing at the ankle and across the knee than over the welt.
        fold=.72*bell((y-221)/46)+1.23*bell((y-402)/39)+.56*bell((y-74)/21)
        gather=sin(.181*y+3.8*s+side)+.54*sin(.292*y-2.3*s)
        x+=1.8*sin(.057*y+side)+1.9*fold*gather+.91*sin(4*s+y*.076)*soften
        y+=(1.66*sin(4*s+.034*y+side)+.61*sin(9*s+.09*y))*soften+2.4*s*s*ss(52,0,y)
        q=(sin(6*s+y*.024)+.46*sin(13*s-.042*y+side)+.21*sin(.069*y-21*s))*soften
        z=1.57+.42*q+.29*sin(4*s-.09*y)+.41*fold*(gather+1.3)+.39*sin(.099*y+s)
        if front:
            z+=r*(4.81+1.68*q+2.22*fold*(1.38+gather)+3.47*bell((y-465)/43)+1.26*bell((y-17)/21))*(1-ss(.962,1,v))
        return V(x,y,z)
    # Leg and foot have two distinct transmitting walls. The lace in the welt is cut out.
    p.patch('stocking back','Nylon',lambda u,v:sock(u,v,False),34,180)
    p.patch('stocking front','Nylon',lambda u,v:sock(u,.052+.948*v),34,172)
    p.patch('wide floral welt','Embroidery',lambda u,v:sock(u,.055*v)+V(0,0,.25),54,14,2.5)
    p.patch('double welt','Doubled',lambda u,v:sock(u,.053+.027*v)+V(0,0,.36),38,8)
    for v,w in ((.052,1.43),(.068,.66),(.082,1.18)):
        p.cord('welt detail','Satin' if w>1.35 else 'Piping',lambda t:sock(t,v)+V(0,0,.61),w,64,6,.62)
    p.cord('welt back','Satin',lambda t:sock(t,0,False),1.03,61,6,.72)
    p.stitches('welt stitching',lambda t:sock(t,.058)+V(0,0,.8),31,.23)
    # A tapered reinforced heel with a contrasting Cuban point, line up the calf and shaped toe.
    def heel(u,v):
        return sock(.985-u*(.026+.58*v**1.45),.555+.212*v)+V(0,0,.55)
    p.patch('reinforced heel','Doubled',heel,23,36)
    p.cord('heel join','Piping',lambda t:heel(1,t),.6,45,5,.6)
    p.cord('back seam','Satin',lambda t:sock(.967-.126*sin(pi*t),.081+.485*t)+V(0,0,.58),.79,94,5,.64)
    # Embroidered sprig follows the heel point, above the doubled knit.
    def sprig(x,y):
        return sock(.828+x*.016,.595-y*.00188)+V(0,0,1.08)
    def stem(t):
        return sprig(-2-5*sin(t*pi*.93),43*t)
    p.cord('heel vine','Piping',stem,.64,57,5,.69)
    p.cord('heel tendril','Piping',lambda t:sprig(-2-13*t,-2+13*t+2*sin(pi*t)),.48,27,5,.72)
    for leaf in range(4):
        at=.14+.17*leaf
        dx=(1 if leaf%2 else -1)*7.82
        def blade(u,v):
            width=(2*v-1)*(.13+1.89*sin(pi*u))
            return sprig(-2-5*sin(at*pi*.93)+dx*u+width,at*43+8.5*u-.85*width*np.sign(dx))
        p.patch('embroidered leaf','Silk' if b else 'Piping',blade,11,5)
    def flower(t,offset):
        a=2*pi*t
        r=4.17+1.77*cos(a*5)+offset
        return sprig(-3.09+r*cos(a),42.85+r*sin(a))
    for t in [0,-1.23]:
        p.cord('ankle petal','Piping' if t==0 else 'Silk',lambda u:flower(u,t),.62,65,5,.68)
    p.gem('silk seed',sprig(-3.09,42.85),1.42,1.42,.57,'Thread')
    p.patch('closed toe','Doubled',lambda u,v:sock(u,.875+.125*v)+V(0,0,.55),28,20)
    p.cord('toe closure','Doubled',lambda t:sock(t,1)+V(0,0,.24),.65,16,6)
    p.cord('toe join','Satin',lambda t:sock(t,.875)+V(0,0,.64),.9,49,6,.56)
    p.stitches('toe stitching',lambda t:sock(t,.882)+V(0,0,.89),21,.23)
    for k in (0.,1.):
        p.cord('turned edge','Doubled',lambda t:sock(k,t)+V(0,0,.14),.58,162,5,.68)
    return p

