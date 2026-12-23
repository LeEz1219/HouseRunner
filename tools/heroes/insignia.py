"""Eight families of animated trait jewelry authored directly in Blender."""
from math import sin, cos, pi
from mathutils import Vector, Matrix, Quaternion
from workshop import layer, create, play, key, smooth_quat, TRAIT_START, TRAIT_COUNT

def build(scene,hero):
    # A personal orbit, colorway and flare rhythm for each hero within a family.
    name,rank,c=hero["name"],hero["rank"],hero["class"]
    group=layer(scene,name+" / "+hero["trait"]+" • keyed ornament")
    base=Vector(hero["accent"])
    hot=base.lerp(Vector((1.,1.,1.)),.65)
    deep=base*.52
    spin=1 if rank%2==0 else -1
    n=(5,3,4,6,6,4,3,4)[c]+rank%3
    r=(4.9,4.65,4.3,5.,5.2,4.65,4.4,4.85)[c]+.21*rank
    def part(label,profile,tint,finish,make):
        i=len(group.objects)
        obj=create(group,"%s • %02d %s"%(name,i,label),profile,tint,finish)
        obj["hr_charm"]=i
        samples=[]
        prev=None
        for f in range(TRAIT_COUNT+1):
            t=2*pi*f/TRAIT_COUNT
            xyz,quat,half=make(t)
            prev=smooth_quat(prev,quat)
            samples.append((*xyz,*prev,*half))
        a=play(obj,samples,TRAIT_START)
        for flag in ("hide_render","hide_viewport"):
            key(a,flag,0,[1,1,TRAIT_START,0],0)
    def orbit(j,dx,dz,swing=.0,ring=r,offset=0.):
        def pose(t):
            z=t*spin+2*pi*j/n+offset
            k=t*(2+rank%2)+j*2*pi/n
            x=ring+.15*sin(k)
            radial=Vector((cos(z),sin(z),0.))
            tangent=Vector((-sin(z),cos(z),0.))
            up=Vector((0.,0.,1.))
            p=radial*x+tangent*dx+up*(dz+swing*sin(k))
            return p,radial,tangent,up,k
        return pose
    def jewel(j,label,profile,color,half,dx,dz,bob=0.,tilt=0.,pitch=0.,ring=r,spinTilt=0.,offset=0.,power=1.57):
        place=orbit(j,dx,dz,bob,ring,offset)
        def transform(t):
            p,x,y,z,k=place(t)
            q=Matrix((x,y,z)).transposed().to_quaternion()
            q=q@Quaternion((0,1,0),tilt+.11*cos(k))@Quaternion((1,0,0),pitch+spinTilt*sin(k))
            return p,q,Vector(half)*(1+.11*sin(k))
        part(label,profile,color,power,transform)
    for j in range(n):
        if c==0: # Kaiju: jagged dorsal plates flaring outwards.
            jewel(j,"Titan shard",1,base,(.25,.38,.92),0,1.33,.29,.41,spinTilt=.37)
            jewel(j,"Ivory tip",1,hot,(.12,.19,.51),-.36,1.15,.24,.18,.28)
            jewel(j,"Spur",5,deep,(.32,.32,.53),.40,.83,.12,.36,-.56,power=.4)
        elif c==1: # Cthulhu creatures: a ring of blinking lidless eyes.
            jewel(j,"Sclera",0,hot,(.31,.79,.40),0,1.68,.45,.0,spinTilt=.23)
            jewel(j,"Pupil",0,deep,(.17,.18,.35),0,1.68,.45,ring=r+.24,power=.45)
            for s in [-1,1]:
                jewel(j,"Tendril",6,base,(.13,.17,.78),s*.75,1.24,.41,.21,pi+s*.47,spinTilt=.38)
        elif c==2: # Robots: ticks on a rotating dial, alternating gimbals.
            jewel(j,"Clock tooth",3,base,(.23,.54,.20),0,.84,.19,tilt=.19)
            for k in [-1,1]:
                jewel(j,"Flyweight",3,hot,(.14,.15,.38),k*.49,1.27,.19,.1,spinTilt=.61)
            jewel(j,"Pin",0,hot,(.16,.18,.16),0,.84,.19,ring=r+.25,power=2.3)
        elif c==3: # Fantasy creatures: petal rays and white-hot stellar cores.
            jewel(j,"Sun seed",0,hot,(.26,.26,.26),0,1.16,.33,ring=r+.14)
            for k in [0,1]:
                jewel(j,"Corona",5,base,(.15,.24,.8),0,1.16,.33,.37,k*pi/2,spinTilt=.7)
        elif c==4: # War Marines: overlapping shield segments with lit brows.
            jewel(j,"Shield",3,deep,(.17,1,.89),0,1.2,.20,-.12,power=.32)
            jewel(j,"Shield visor",3,base,(.13,.95,.14),0,2.08,.20,-.12,ring=r-.14)
            jewel(j,"Insignia",3,hot,(.09,.25,.25),0,1.35,.20,.0,pi/4,ring=r+.21)
        elif c==5: # Aliens: overlapping refraction blades.
            jewel(j,"Refraction",5,base,(.12,.31,1.24),0,1.61,.42,.27,1.27,spinTilt=.36)
            jewel(j,"Afterimage",5,deep,(.08,.25,.89),.52,1.22,.46,.27,1.24,spinTilt=.36,power=.68)
            jewel(j,"Trace",0,hot,(.13,.18,.13),1.28,1.14,.39)
        elif c==6: # Ghosts: wandering candle spirits with drifting sparks.
            jewel(j,"Spirit",2,base,(.31,.28,.73),0,1.7,.67,.19,.27,spinTilt=.47)
            jewel(j,"Cold core",0,hot,(.18,.17,.27),0,1.59,.67,ring=r+.24,power=2.84)
            for k in [0,1,2]:
                jewel(j,"Wisp",0,hot,(.14-k*.03,)*3,-.4-.34*k,1.31-.17*k,.39,ring=r+.07*k)
        else: # Pets: each orbiting pad has three luminous toe beans.
            jewel(j,"Paw pad",0,base,(.18,.43,.31),0,1.24,.34,.07)
            for k in [-1,0,1]:
                jewel(j,"Toe",0,hot,(.14,.15,.20),k*.34,1.87-.12*abs(k),.34,.07,-k*.39)
        # Secondary glints ride a shallower orbit exactly between motifs.
        jewel(j,"Glimmer",0,hot,(.075,.39,.085),0,.58,.17,ring=r-.23,offset=pi/n)
