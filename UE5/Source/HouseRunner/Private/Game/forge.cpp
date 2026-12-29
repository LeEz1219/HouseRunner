#include "rig.hpp"

// All dimensions are local millimetres. Rigs emit in a stable order, including
// the flight hardware at rest, so a keyed part keeps its identity in Blender.
namespace {
constexpr float pi=3.14159265f,tau=2*pi;
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr V tire{.048f,.066f,.088f},steel{.215f,.259f,.322f},silver{.67f,.77f,.86f};
constexpr V bone{.99f,.912f,.726f},gold{1,.669f,.164f},teal{.14f,.963f,.916f};
constexpr V cherry{.97f,.218f,.165f},blue{.127f,.256f,.48f},lilac{.818f,.465f,1};
V v(float x,float y,float z){return {x,y,z};}
V circle(float a){return {cosf(a),sinf(a),0};}
float snap(float f){return f*(2-f);}
float wave(float f){return sinf(f*pi);}
float power(const Rig3& r){return 1.35f+.2f*sinf(3*r.t)+2.1f*r.charge+1.64f*(r.alt+r.attack);}
float thrust(const Rig3& r){return r.flight*(1-.52f*r.hoverBlend);}

// Turbine cone with a flared collar, a luminous core and two exhaust tongues.
// Cold jets retract fully inside the nozzle instead of disappearing.
void jet(Rig3& r,V p,V dir,float radius,V heat,float impulse){
    V a=unit(dir)*radius;
    r.rod(p-a,p+.3f*a,radius,radius,steel,.23f,4);
    r.rod(p+.08f*a,p+.56f*a,radius*1.04,radius*1.04,tire,.28f,4);
    r.rod(p+.33f*a,p+.63f*a,radius*.78,radius*.78,heat,power(r),4);
    float plume=impulse*(3.3f+.42f*sinf(35*r.t+4*p.x));
    r.rod(p+.41f*a,p+a*(.63f+plume),radius*.57,radius*.57,heat,2.8f,1);
    r.rod(p+.49f*a,p+a*(.66f+.69f*plume),radius*.32,radius*.32,bone,3.7f,1);
}
void lens(Rig3& r,V p,float radius,V iris,float shut=0){
    V scale=v(radius,radius*.79,radius*(1-.75*shut));
    r.oval(p,scale,tire,.19f);
    r.oval(p+Y*(.30*radius),scale*.83f,iris,power(r));
    r.oval(p+Y*(.73*radius),v(.223*radius,.32*radius,scale.z*.69),tire,.12f);
    r.oval(p+v(-.245f,.903f,.21*scale.z/radius)*radius,scale*.131f,bone,1.65f);
}
void bearing(Rig3& r,V p,float s,float radius,V paint){
    V a=X*(s*radius*.31f);
    r.rod(p-a,p+a,radius,radius,tire,.48f,4,Z);
    r.rod(p,p+a*1.3f,.772f*radius,.772f*radius,paint,.26f,4,Z);
    r.rod(p+.8f*a,p+1.59f*a,.412f*radius,.412f*radius,silver,.18f,4,Z);
}
void wheelBot(Rig3& r){
    constexpr V shell{.894f,.243f,.058f},band{.985f,.72f,.136f};
    float slam=wave(r.alt),kick=snap(r.attack),f=thrust(r);
    float bob=.13f*sinf(3.3f*r.t)+.09f*r.walk*sinf(4*r.phase);
    V hub=v(0,0,2.657+.44*r.air+.17*r.flight);
    V body=hub+v(.18*r.walk*cosf(r.phase),.27+r.walk*.55-kick*.84,2.21+bob-.6*slam+.37*r.charge);
    // One broad suspended drive wheel with individually hinged tread blocks.
    r.rod(hub-X*.94f,hub+X*.94f,2.47f,2.47f,tire,.66f,4,Z);
    for(int j=0;j<24;j++){
        float a=tau*j/24+r.phase;
        V dir=v(0,sinf(a),cosf(a)),tangent=v(0,cosf(a),-sinf(a));
        V pad=hub+dir*2.45f;
        r.part(pad,X*.99f,tangent*.365f,dir*.18f,j%6?steel:band,.37f,3);
        r.part(pad+dir*.13f,X*.82f,tangent*.12f,dir*.067f,tire,.62f,3);
    }
    r.rod(hub,body,.69f,.83f,silver,.31f,4);
    r.oval(body,v(2.32f,1.62f,1.55f),shell,.28f,3,.12f);
    V eye=body+v(0,.38-.22*kick,1.87+.18*bob);
    r.oval(eye,v(1.81f,1.29f,1.32f),steel,.29f,3);
    r.oval(eye+Z*.73f,v(2,1.48f,.72f),band,.3f,3,-.09f);
    r.oval(eye+Y*1.16f,v(1.62f,.41f,.61f),tire,.21f,3);
    lens(r,eye+v(.29*sinf(2*r.t),1.31f,0),.59f,teal,.37*slam);
    for(int j=-3;j<=3;j++){
        r.oval(body+v(.356*j,1.53f,-.15f),v(.107f,.18f,.495f),tire,.4f,3);
        r.oval(body+v(.327*j,-1.548f,.21f),v(.096f,.11f,.46+.17*cosf(j+r.t*5)),r.accent,power(r),3);
    }
    for(float s:{-1.f,1.f}){
        V out=X*s, mount=body+out*2.08f;
        bearing(r,hub+out*1.01f,s,1.52f,shell);
        for(int i=0;i<6;i++){
            float a=tau*i/6+r.phase;
            V pin=hub+out*1.635f+v(0,cosf(a),sinf(a))*.91f;
            r.oval(pin,v(.1f,.13f,.13f),r.accent,power(r));
        }
        r.rod(hub+out*1.37f,mount,.36f,.51f,steel,.27f,3);
        r.rod(hub+out*1.63f,mount+out*.25,.126f,.13f,silver,.17f,4);
        r.oval(mount,v(.73f,1.24f,1.18f),band,.27f,3);
        bearing(r,mount+out*.49f,s,.81f,shell);
        V point=mount+v(s*(1+slam+.6*f),.85+.9*slam-.68*kick,-1.34+.38*kick+f);
        r.rod(mount,point,.49f,.54f,steel,.28f,4);
        V dir=unit(v(.68*s*slam,1,.17-kick*.29-.21*f));
        r.rod(point-dir,point+dir*1.25,.83f,.86f,shell,.23f,3);
        for(int i=0;i<3;i++){
            V at=point+dir*(.75+i*.36-.24*kick);
            r.rod(at,at+dir*.32f,.68-i*.08,.68-i*.08,i==1?band:steel,.29f,4);
        }
        r.rod(point+dir*(1.5-.24*kick),point+dir*(1.86+.49*kick),.35f,.35f,r.accent,power(r),4);
        V thruster=mount+v(.17*s,-.88f,-.67f);
        jet(r,thruster,v(.27*s,-.89+.53*r.flight,-.71f),.59f,r.accent,f);
        r.foot(v(.72*s,0,hub.z-2.657));
    }
}

// Flux. A suspended gyroscope counter-rotates inside its field coils. The
// opening of the pole shoes and separating parallel rails drive two attacks.
void magnetic(Rig3& r){
    const V porcelain{.864f,.93f,.96f}, navy{.061f,.121f,.296f};
    float open=wave(r.alt),shunt=snap(r.attack),f=thrust(r);
    float hum=4*r.t+r.phase*.13f;
    V core=v(.24f*sinf(2*r.t),-.43*shunt,4.53+.32*sinf(hum)+.37*r.air);
    r.oval(core,v(1.82f,1.71f,1.82f),navy,.13f);
    for(int i=0;i<2;i++){
        float tilt=(i?1:-1)*(.37+.7*open+.28*sinf(2*r.t+i));
        V normal=unit(v(sinf(tilt),.27*cosf(r.t),cosf(tilt)));
        V u=unit(cross(Y,normal)),b=cross(normal,u);
        float radius=2.32f+i*.69f+.53f*open;
        for(int k=0;k<16;k++){
            float a=tau*k/16+(i?1:-1)*r.t*1.5f;
            V d=u*cosf(a)+b*sinf(a),side=cross(normal,d);
            V p=core+d*radius;
            r.part(p,side*(radius*.239),normal*.18f,d*.18f,k%4?porcelain:r.accent,k%4?.2:power(r),3);
            if(k%2==0)r.part(p+d*.17f,side*.28f,normal*.102f,d*.073f,k%4?gold:teal,power(r),3);
        }
    }
    for(float s:{-1.f,1.f}){
        r.oval(core+Z*(1.45*s),v(1.2f,1.22f,.58f),porcelain,.23f);
        r.oval(core+Z*(1.86*s),v(.61f,.62f,.26f),r.accent,power(r));
        V a=core+v(1.45*s,0,0),p=core+v((3.82+open)*s,.51f,0);
        r.rod(a,p,.38f,.37f,tire,.23f,4,Z);
        bearing(r,p,s,1.12f,porcelain);
        for(float z:{-1.f,1.f}){
            V b=p+v(.5*s,.23f,z*(1.31+open));
            V end=b+v(-.45*s,1.28+shunt,.5*z);
            r.rod(p,b,.59f,.65f,navy,.28f,3);
            r.rod(b,end,.52f,.59f,porcelain,.27f,4);
            r.rod(mix(b,end,.68f),end+Y*.17f,.5,.62f,z>0?gold:r.accent,power(r),4);
        }
        jet(r,p-Z*.61f,v(s*.45,-.4-f,-1),.53f,teal,.22+.7*f);
        V n=core+Y*.93f+X*(s*(.68+.28*shunt));
        r.rod(n,n+Y*(2.61-.7*shunt),.17f,.29f,silver,.21f,3);
        r.rod(n+Z*.21f,n+Y*(2.52-.7*shunt)+Z*.21f,.084f,.109f,r.accent,power(r),4);
        for(int i=-1;i<=1;i++)r.foot(v(s*(1.6-.3*i*i),1.5*i,0));
    }
    lens(r,core+Y*1.35f,.79f,r.accent,.48*shunt);
    for(int j=0;j<6;j++)r.oval(core+rotate(v(0,-1.57f,.78f),Y,hum+tau*j/6),v(.15f,.16f,.17f),gold,power(r));
}

// Suture. Opposite knee linkages keep the sterilizer level in a stride.
// The independent upper hands carry scalpels and the lower pair carry clamps.
void surgeon(Rig3& r){
    constexpr V shell{.984f,.977f,.921f},wine{.483f,.044f,.127f};
    float spindle=r.walk*sinf(r.phase),f=thrust(r);
    float cut=wave(r.attack), fan=wave(r.alt);
    V pelvis=v(.21*spindle,0,4.2+.14*cosf(2*r.phase)*r.walk-.42*r.air);
    V chest=pelvis+v(.34*cut,.62*r.walk+.83*cut+.55*r.climb,2.69+.111*sinf(3*r.t)-.4*fan);
    V face=chest+v(0,.34+.31*r.charge,2.23+.11*cosf(2.7*r.t));
    r.oval(pelvis,v(1.28f,.84f,.81f),wine,.24f,3);
    r.rod(pelvis,chest,.66f,.67f,steel,.35f,4);
    for(int j=0;j<4;++j)
        r.oval(mix(pelvis,chest,.18+j*.169),v(.92f,.71f,.224f),j%2?r.accent:shell,j%2?1.35:.27,3);
    r.oval(chest,v(1.47f,1.01f,1.21f),shell,.22f,3);
    r.rod(chest,face,.52f,.49f,tire,.3f,4);
    r.oval(face,v(1.32f,1.18f,1.34f),shell,.21f,3);
    r.oval(face+Y*.53f,v(1.329f,.94f,.685f),tire,.137f,3);
    r.oval(face+Y*1.431f,v(.68f,.12f,.087f),r.accent,power(r),3);
    r.oval(face+Y*1.431f,v(.098f,.12f,.439f),r.accent,power(r),3);
    r.oval(face+v(0,.81f,-.743f),v(.86f,.47f,.46f),wine,.23f,3);
    for(int k=-2;k<=2;k++)r.oval(face+v(.22*k,1.24f,-.74f),v(.055f,.085f,.238f),silver,.2f,3);
    for(float s:{-1.f,1.f}){
        V out=X*s;
        bearing(r,face+out*1.21f,s,.58f,teal);
        V hip=pelvis+out*.82f;
        float lift=std::max(0.f,r.walk*s*cosf(r.phase));
        V foot=v(s*(1+.56*fan),s*1.9*spindle-.6*r.air-.81*f,.32+1.27*lift+.94*r.air+.29*s*f);
        V knee=mix(hip,foot,.51f)+v(.23*s,1.12+.4*lift,0);
        r.rod(hip,knee,.53f,.46f,wine,.27f,4);
        r.rod(hip,mix(hip,knee,.77f),.58f,.54f,shell,.275f,3);
        bearing(r,knee,s,.52f,wine);
        r.rod(knee,foot,.31f,.33f,steel,.21f,4);
        r.rod(knee+Y*.27f,foot+Y*.18f,.48f,.369f,shell,.28f,1);
        r.rod(knee-Y*.26f,mix(knee,foot,.78f)-Y*.26f,.144f,.116f,r.accent,power(r),4);
        r.oval(foot+Y*.28f,v(.46f,.88f,.32f),wine,.31f,3);
        for(int k=-1;k<=1;k++)r.foot(foot+v(0,k*.51+.31,-.3f));
        V tank=chest+v(.84*s,-.85f,.19f);
        r.oval(tank,v(.456f,.52f,1.67f),steel,.22f,3);
        r.oval(tank-Y*.35f,v(.318f,.27f,1.21f),teal,1.2f,3);
        for(int j=-1;j<=1;j++)r.oval(tank+Z*(j*.79),v(.49f,.69f,.085f),teal,.3f,3);
        jet(r,tank-Z*1.38f,v(.47*s,-.44f,-1),.49f,r.accent,f);
        for(int k=0;k<2;k++){
            float swing=k?fan:cut*(s<0?.5f:1.f);
            V shoulder=chest+v(1.37*s,-.24*k,.1+.56*(1-2*k));
            V elbow=shoulder+v(s*(1.54+.65*r.air+.94*swing),-.4-s*spindle+.5*swing,
                               (k?-1.76:1.07)+.23*sinf(3*r.t+s+2*k));
            V wrist=elbow+v(.24*s+swing*s*(k?.94:-1.41),1.95+1.34*swing+.41*spindle*s,
                            (k?-.37:.03)+(k?1.12:-.82)*swing-.38*f);
            r.oval(shoulder,v(.61f,.53f,.58f),wine,.29f);
            r.rod(shoulder,elbow,.32f,.39f,steel,.24f,4);
            r.rod(mix(shoulder,elbow,.13f),mix(shoulder,elbow,.79f),.414f,.48f,shell,.28f,3);
            bearing(r,elbow,s,.41f,wine);
            r.rod(elbow,wrist,.33f,.3f,shell,.25,4);
            r.rod(elbow-Z*.23f,wrist-Z*.23f,.102f,.106f,teal,.14f,4);
            r.oval(wrist,v(.41f,.5,.414f),tire,.24f,3);
            for(float j:{-1.f,1.f}){
                V mid=wrist+v((k?.35:.19)*j,.58f,(k?.39:-.24));
                V tip=wrist+v(j*(.094+.52*swing),k?1.45:2.18,k?.74:-1.16+1.74*cut);
                r.rod(wrist,mid,.134f,.153f,silver,.14f,4);
                r.rod(mid,tip,.108f,k?.158:.27,k?silver:r.accent,k?.17:power(r),2);
            }
        }
    }
}

// Two long bones, overlapping primaries, shorter coverts and a contrasting
// leading edge. Primary feathers follow the wrist with a delayed downbeat.
void pinion(Rig3& r,V root,float s,float span,float angle,float extend,V feather,V edge,V tips){
    V side=X*s;
    V lift=side*cosf(angle)+Z*sinf(angle);
    V elbow=root+(lift+Y*.31f)*(.32*span);
    V wrist=elbow+(lift*.84f-Z*.21f-Y*.67f)*(.31*span);
    r.rod(root,elbow,.39f,.56f,edge,.27f,4,Z);
    r.rod(elbow,wrist,.42f,.32f,edge,.29f,4,Z);
    for(int i=0;i<10;i++){
        float u=i/9.f;
        V start=i<5?mix(root,elbow,u*2):mix(elbow,wrist,u*2-1);
        float flex=angle-.31-.18*cosf(8*r.t-u*2)*r.flight;
        V ray=side*cosf(flex)+Z*sinf(flex);
        V end=start+(ray*(.074+.5*u*extend)-Y*(.542-.295*u*extend)-Z*(.25*(1-extend)))*span;
        float width=span*(.063-.018*u);
        r.rod(start,end,width,.144f,feather,.32f,5,Z);
        r.rod(mix(start,end,.6f),end,width*.71,.159f,i%3?tips:edge,i%3?.34:1.21,1,Z);
        r.rod(start+Z*.112f,mix(start,end,.61f)+Z*.106f,width*.92,.238f,
              i%2?edge:feather,.31f,1,Z);
    }
}

void phoenix(Rig3& r){
    constexpr V ember{.714f,.064f,.119f},flame{1,.269f,.046f};
    float soar=thrust(r),flap=sinf(r.t*(8.5f+r.flight*2)),step=r.walk*sinf(r.phase);
    float quill=wave(r.attack),spiral=wave(r.alt);
    V chest=v(.14*step,.33+.73*quill+.53*soar,
              4.68+.19*sinf(3.9*r.t)+.25*step*step+.75*r.air+.34*flap*r.flight-.41*spiral);
    V head=chest+v(.55*spiral,1.86+1.11*quill+.3*r.charge,3.48-1.31*quill-.61*soar);
    r.oval(chest,v(1.58f,2.22f,2.12f),ember,.28f,0,.6f);
    r.oval(chest+v(0,.87f,.27f),v(1.42f,1.53f,1.68f),flame,.25,1,.5);
    r.rod(chest+Z*.61f,head,.97f,1.12f,flame,.31f,4);
    r.oval(head,v(.97f,1.1f,1.09f),flame,.29f);
    V beak=head+v(0,1.94f,-.66f);
    r.rod(head+Y*.52f,beak,.52f,.57f,gold,.23f,2);
    r.rod(head+v(0,.65f,-.38f),beak-v(0,.29f,.13+.61*quill),.38f,.26f,ember,.3f,1);
    for(int i=-2;i<=2;i++){
        V tip=head+v(.59*i,-1.37-.21*cosf(7*r.t+i),2.54-.26*std::abs(i)+.24*r.charge);
        r.rod(head+Z*.39f,tip,.29f,.462f,i%2?gold:ember,i%2?1.14:.28,2);
    }
    for(int j=-3;j<=3;++j){
        V root=chest+v(.23*j,-1,-.78f);
        float a=j*.32+spiral*2.71;
        V end=root+v(2*sinf(a)+.63*sinf(r.t*5+j*.4),-6.58+.29*std::abs(j),1.44*cosf(a)+1.19*sinf(r.t*4+j*.31)+.8*soar);
        r.rod(root,end,.53f,.41f,j%2?ember:flame,.31f,2);
        r.rod(mix(root,end,.51f),end+v(.14*j,-.94f,.16*sinf(j+r.t*7)),.354f,.22f,j%2?gold:r.accent,power(r),2);
    }
    for(float s:{-1.f,1.f}){
        V eye=head+v(.68*s,.64f,.24f);
        lens(r,eye,.33f,teal);
        r.rod(eye+v(-.24*s,.34f,.17f),eye+v(.5*s,-.88f,.69f),.147f,.23f,gold,.2f,1);
        for(int j=0;j<5;j++){
            float f=.19*j+.087;
            V a=mix(chest,head,f)+v(.72*s,.66f,0);
            r.rod(a+Z*.32f,a+v(.5*s,-.6f,-.78f),.28f,.36f,(j%2)?gold:ember,.34f,5);
        }
        V haunch=chest+v(.92*s,-.48f,-1.2f);
        V heel=v(1.01*s,1.24*step*s-.74*r.air,.29+1.01*std::max(0.f,s*r.walk*cosf(r.phase))+1.34*r.air);
        V hock=mix(haunch,heel,.55f)+v(.12*s,-1.1f,.26f);
        r.rod(haunch,hock,.64f,.65f,ember,.31f,1);
        r.rod(hock,heel,.234f,.254f,gold,.27f,4);
        for(int j=-1;j<=1;j++){
            V toe=heel+v(.51*j,1.15-.31*std::abs(j),-.11f);
            r.rod(heel,toe,.121f,.167f,gold,.31f,4);
            r.rod(toe-Y*.14f,toe+v(0,.27f,-.085f),.094f,.143f,tire,.23f,2);
            r.foot(toe-Z*.17f);
        }
        float spread=.43+.54*r.flight+.28*spiral;
        float angle=.96-.46*r.flight+.66*flap*r.flight+.1*sinf(r.t*3.4)-quill*.47+s*.3*spiral;
        pinion(r,chest+v(s,-.33f,.81f),s,7.24f,angle,spread,ember,flame,gold);
    }
}

void hound(Rig3& r){
    constexpr V hide{.092f,.081f,.168f},fur{.238f,.142f,.256f},iron{.47f,.21f,.18f};
    float bite=snap(r.attack),howl=wave(r.alt),f=thrust(r),step=r.walk*cosf(r.phase*2);
    V hip=v(0,-1.89f,3.8+.16*step+.17*r.air),chest=hip+v(0,3.28f,.39+.19*sinf(r.t*3.24)-.34*bite+.73*howl);
    r.oval(hip,v(1.55f,1.64f,1.49f),hide,.64f);
    r.rod(hip-Y,chest+Y,1.57f,1.38f,fur,.69f,4);
    r.oval(chest,v(2.21f,1.7f,1.95f),hide,.62f);
    for(int i=0;i<5;i++){
        V p=mix(hip,chest,i*.2f)+Z*1.3f;
        r.rod(p,p+v(0,-.7f,.91+.24*sinf(5*r.t+i)),.24f,.46f,iron,.29f,1);
    }
    for(int i=-1;i<=1;i++){
        float yaw=.38f*i+.097f*sinf(r.t*2.4+i*2);
        float lunge=bite*(.7+.3*sinf(18*r.attack+2*i));
        V ahead=v(sinf(yaw),cosf(yaw),0),side=v(cosf(yaw),-sinf(yaw),0);
        V neck=chest+v(i*.89,.37f,1.04f);
        V head=chest+v(i*(2.36+.41*howl),2.11-.54*std::abs(i)+1.42*lunge,
                        2.54-.82*std::abs(i)+.17*sinf(3*r.t+2*i)+.78*howl-.63*lunge);
        r.rod(neck-Z*.67f,head,1.139f,1.07f,fur,.61f,4);
        r.rod(mix(neck,head,.11f),mix(neck,head,.48f),1.18f,1.12f,iron,.34f,4);
        r.oval(head,v(1.13f,1.27f,1.21f),hide,.55f,0,0,-yaw);
        V muzzle=head+ahead*1.01f+Z*(.67*howl-.2);
        r.oval(muzzle,v(.718f,1.02f,.47f),fur,.51f,3,.36*howl,-yaw);
        r.oval(muzzle+ahead*.82f+Z*(.33*howl+.08),v(.49f,.39f,.27f),tire,.29f,3,0,-yaw);
        V jaw=muzzle-Z*(.61+.61*howl+.49*wave(lunge));
        r.rod(head-Z*.46f,jaw+ahead*.93f,.61f,.32f,hide,.55f,3,side);
        r.rod(muzzle-Z*.28f,jaw,.472f,.64f,r.accent,power(r));
        for(float s:{-1.f,1.f}){
            V ear=head+side*(.69*s)+v(0,-.33f,.57f);
            r.rod(ear,ear+side*(.48*s)-Y*(.5+.7*bite)+Z*1.61f,.43f,.47f,fur,.53f,1);
            V eye=head+ahead*.967f+side*(s*.61)+Z*.355f;
            r.oval(eye,v(.28f,.22f,.136f),r.accent,power(r),0,0,-yaw,-s*.38);
            r.rod(eye-side*(.27*s)+Z*.11f,eye+side*(.5*s)+Z*.31f,.16f,.163f,iron,.3f,1);
            V fang=muzzle+side*(.50*s)+ahead*.46f;
            r.rod(fang,fang-Z*(.83+.19*howl),.156f,.136f,bone,.29f,5);
            r.rod(ear-Z*.45f,ear-Y*1.2f+Z*(1+.3*howl),.216f,.29f,gold,.29f,2);
            r.rod(ear-Z*.86f,ear-Y*1.35f-Z*.54f,.24f,.53f,fur,.41f,1);
        }
    }
    for(float s:{-1.f,1.f})for(int front:{0,1}){
        float stride=r.walk*(front?1:-1)*s;
        V upper=(front?chest:hip)+X*(s*1.3);
        V heel=upper+v(.11*s,1.7*stride*sinf(r.phase)-.92*r.air,.0);
        heel.z=.39+std::max(0.f,stride*cosf(r.phase))*1.24+.71*r.air;
        V joint=mix(upper,heel,.57f)+v(.14*s,-.8f,0);
        r.rod(upper+Z*.41f,joint,.77f,.863f,hide,.61f,4);
        r.rod(joint,heel,.48f,.5,fur,.61f,4);
        r.oval(heel,v(.56f,.76f,.39f),hide,.58f);
        r.oval(mix(heel,joint,.31f),v(.55f,.45f,.22f),gold,.29f,3);
        for(int j=-1;j<=1;j++)r.oval(heel+v(j*.33,.67f,-.17f),v(.20f,.43f,.21f),iron,.26f);
        r.foot(heel-Z*.38f);
        V flame=upper+v(.54*s,.13f,0);
        for(int j=-1;j<=1;j++)
            r.rod(flame+Z*(.27*j),flame+v(.55*s,-1.63-3*f,.64*j-.91*f+.36*sinf(12*r.t+j)),
                  .233f,.36f,j?cherry:r.accent,power(r),2);
    }
    V prev=hip-Y;
    for(int j=0;j<9;j++){
        float a=r.t*4+.33*j;
        V next=prev+v(.53*cosf(a),-.45-.24*f,.38+.32*sinf(a));
        r.rod(prev,next,.285-.015*j,.334-.015*j,j%3?fur:iron,.41f,4);
        prev=next;
    }
    r.rod(prev-Z*.39f,prev+v(0,-.46f,.96f),.325f,.32f,r.accent,power(r),2);
}

// Zephyr's gallop uses opposed diagonal pairs, rear hocks and foreleg
// carpi bending in opposite directions. The legs tuck under the breast
// when airborne, then kick forward to discharge the hoof gust.
void pegasus(Rig3& r){
    constexpr V coat{.857f,.926f,.994f},mane{.243f,.367f,.744f},hoof{.145f,.174f,.368f};
    float gust=wave(r.alt),bolt=snap(r.attack),beat=sinf(7*r.t),f=thrust(r);
    V hip=v(.1*sinf(r.phase)*r.walk,-2.1f,4.94+.174*r.walk*cosf(r.phase*2)+.56*r.air);
    V chest=hip+v(0,3.86-.34*gust,.25+.14*sinf(3.5*r.t)+1.17*gust-.45*bolt);
    V poll=chest+v(.11*sinf(r.t*2),1.48+1.23*bolt,3.59-.92*bolt-.64*f);
    V muzzle=poll+v(0,2.27+.44*f,-1.48+1.11*bolt+.72*gust);
    r.rod(hip-Y*1.2f,chest+Y*1.28f,1.45f,1.46f,coat,.38f,4);
    r.oval(hip,v(1.44f,1.53f,1.46f),coat);
    r.oval(chest,v(1.56f,1.62f,1.79f),coat);
    r.rod(chest-Z*.34f,poll+Z*.59f,1.13f,1.48f,coat,.34f,1);
    r.rod(mix(chest,poll,.17f),mix(chest,poll,.36f),1.29f,1.39f,gold,.24f,4);
    r.oval(poll,v(.931f,1.15f,1.12f),coat);
    r.rod(poll,muzzle,.778f,.826f,coat,.4f,1);
    r.oval(muzzle,v(.68f,.82f,.547f),silver,.42f);
    r.rod(mix(poll,muzzle,.69f),mix(poll,muzzle,.79f),.748f,.726f,gold,.25,4);
    for(int j=0;j<8;j++){
        float u=j/7.f;
        V a=mix(poll,chest,u)+Z*.69f;
        r.rod(a,a+v(.28*sinf(r.t*4-u*6),-1.96-f,.69-1.42*u),.48f,.64f,j%3?mane:r.accent,.33f,5);
        V t=hip+v(.2*cosf(j),-.88f,.4f);
        V end=t+v(.15*(j-3)+.58*sinf(3*r.t+j*.17),-2.5-2*f-.25*cosf(j),-4+.46*sinf(j)+2.98*r.air);
        r.rod(t,end,.34f,.49f,j%3?mane:r.accent,.32f,6);
    }
    for(float s:{-1.f,1.f}){
        V ear=poll+v(.53*s,-.24f,.53f);
        r.rod(ear,ear+v(.41*s,-.33f,1.44f),.36f,.35f,coat,.3f,1);
        V eye=poll+v(.693*s,.57f,.19f);
        lens(r,eye,.25,lilac);
        r.oval(muzzle+v(.391*s,.587f,.073f),v(.172f,.184f,.116f),hoof);
        r.rod(eye+v(.16*s,-.12f,-.28f),muzzle+v(.53*s,0,.04f),.067f,.091f,gold,.24f,4);
        for(int k=0;k<2;k++){
            V joint=(k?chest:hip)+X*(1.02*s);
            float a=r.phase+pi*(k+(s>0));
            float swing=sinf(a)*r.walk,lift=std::max(0.f,cosf(a))*r.walk;
            V foot=joint+v(.166*s,1.58*swing-r.air*(k?.47:1.57)+2.38*gust*k,0);
            foot.z=.34+1.13*lift+(k?2.14:1.11)*r.air+gust*k*2.81;
            V knee=mix(joint,foot,.51f)+Y*((k?1:-1)*(.48+.98*lift+r.air));
            r.oval(joint,v(.719f,.93f,1.25),coat);
            r.rod(joint,knee,.63f,.708f,coat,.39f,1);
            r.oval(knee,v(.364f,.384f,.44f),gold,.26f,3);
            r.rod(knee,foot,.282f,.292f,coat,.4f,4);
            r.oval(foot,v(.409f,.49f,.34f),hoof,.25,3);
            r.oval(foot+Z*.32f,v(.422f,.467f,.136f),r.accent,power(r),3);
            r.foot(foot-Z*.34f);
        }
        float elevation=1.04-.6*r.flight+.72*beat*r.flight-.56*gust+.079*cosf(r.t*2.5);
        pinion(r,mix(chest,hip,.28f)+v(s,0,.91f),s,7.16f,elevation,.43+.57*r.flight,coat,gold,r.accent);
    }
    V crest=poll+Y*.93f+Z*.68f;
    r.rod(crest,crest+v(0,.87+.56*bolt,1.01+r.charge),.21f,.41f,gold,.21f,2);
}

// A continuous racetrack parameterization prevents the pads from skating
// at the joins between the return run, road wheels and rounded idlers.
void tank(Rig3& r){
    constexpr V green{.247f,.345f,.188f},sand{.658f,.636f,.39f};
    float recoil=snap(r.attack),spray=wave(r.alt),f=thrust(r);
    V hull=v(0,-.22*recoil,2.06+.063*sinf(2*r.phase)*r.walk+.49*r.air);
    r.oval(hull,v(3.59f,4.92f,1.29f),green,.35f,3);
    r.oval(hull+Z*.64f,v(3.06f,4.41f,.93f),sand,.39f,3);
    for(float s:{-1.f,1.f}){
        V belt=v(2.975*s,0,1.325+.5*r.air);
        r.oval(belt,v(.861f,4.25,1.15f),tire,.59f,3);
        for(int j=-2;j<=2;j++){
            V hub=belt+v(.62*s,j*1.45,-.1f);
            bearing(r,hub,s,.913f,green);
            if(j%2==0)r.foot(hub-Z*1.18f);
        }
        constexpr float rad=1.17f,L=3.11f,arc=pi*rad,P=4*L+2*arc;
        for(int i=0;i<32;i++){
            float q=fmodf(i*P/32+r.phase*P/tau,P);
            float a=q<2*L?0:q<2*L+arc?(q-2*L)/rad:q<4*L+arc?pi:pi+(q-4*L-arc)/rad;
            float y=q<2*L?q-L:q<2*L+arc?L:q<4*L+arc?3*L+arc-q:-L;
            V tangent=v(0,cosf(a),-sinf(a)),d=v(0,sinf(a),cosf(a));
            r.part(belt+Y*y+d*rad,X*.862f,tangent*.384f,d*.155f,i%4?steel:tire,.45f,3);
        }
        r.oval(hull+v(2.97*s,0,.74f),v(1.04f,4.55f,.416f),green,.39f,3);
        for(int j=-2;j<=2;j++){
            V plate=hull+v(3.61*s,j*1.58,.29f);
            r.oval(plate,v(.29f,.797f,.704f),j%2?green:sand,.45f,3);
            r.oval(plate+X*(.29*s),v(.084f,.31f,.16f),j?steel:r.accent,j?.2:power(r),3);
        }
        for(float side:{-1.f,1.f}){
            V at=hull+v(1.6*s,3.43*side,-.16f);
            jet(r,at,v(.67*s,.41*side,-1),.563f,teal,f);
            r.oval(hull+v(1.65*s,4.52*side,.51f),v(.45f,.4f,.33f),side>0?gold:cherry,1.72f,3);
        }
    }
    V turret=hull+v(0,-.56f,1.72f);
    float yaw=.11*sinf(r.t*1.73)*(1-r.attack)+.33*spray;
    V forward=v(sinf(yaw),cosf(yaw),0),right=cross(forward,Z);
    V dir=unit(forward+Z*(.16+.12*r.charge+.21*recoil));
    r.oval(turret-Z*.21f,v(2.51f,2.55f,.74f),steel,.29f,4);
    r.oval(turret+Z*.49f,v(2.361f,2.83f,1.135f),green,.43f,3,0,-yaw);
    r.oval(turret-right*.73f+Z*1.47f,v(1.07f,1.08f,.42f),steel,.29f,4);
    for(float s:{-1.f,1.f}){
        V port=turret+right*(s*1.73)+forward*1.342f+Z*.51f;
        for(int j=0;j<3;++j){
            V t=port+Z*((j-1)*.39);
            V d=dir+right*(s*(.34+.71*spray));
            r.rod(t,t+d*1.26f,.233f,.261f,sand,.35f,4);
            r.rod(t+d,t+d*1.4f,.156f,.18f,r.accent,power(r),4);
        }
        for(int j=-1;j<=1;j++){
            V box=turret+right*(s*2.16)+forward*(j*1.15)+Z*.51f;
            r.oval(box,v(.37f,.58f,.52f),sand,.35f,3,0,-yaw);
        }
        r.oval(turret-forward*2.56f+Z*.37f+right*s,v(.56f,.38f,.132f),r.accent,power(r),3,0,-yaw);
    }
    V mount=turret+forward*1.79f+Z*.48f;
    V end=mount+dir*(5.62-1.024*recoil);
    r.rod(mount-dir,mount+dir*1.49f,.86f,.86f,sand,.34f,3);
    r.rod(mount,end,.37f,.37f,steel,.25,4);
    for(int j=0;j<4;j++){
        V a=end-dir*(.42*j);
        r.rod(a-dir*.26f,a+dir*.26f,.446f,.459f,j%2?tire:green,.28f,4);
    }
    r.rod(end,end+dir*.318f,.34f,.34f,r.accent,power(r),4);
    V aerial=turret+right*1.18f-forward*1.52f+Z;
    r.rod(aerial,aerial+v(.18f,.15*cosf(2*r.t),2.19f),.073f,.073f,tire,.28f,4);
}

// Ducted air propellers on the Skimmer, articulated three-blade rotors on
// the Osprey. Both use the same hub with independent blade pitch and sweep.
void rotor(Rig3& r,V hub,V axis,float radius,float spin,int count,V tips){
    V lateral=cross(axis,X);
    r.rod(hub-axis*.48f,hub+axis*.36f,.39f,.39f,silver,.24f,4);
    r.rod(hub+axis*.27f,hub+axis*.478f,.23f,.23f,r.accent,power(r),4);
    for(int i=0;i<count;i++){
        float a=tau*i/count+spin;
        V d=X*cosf(a)+lateral*sinf(a);
        V p=hub+d*.11f,e=hub+d*radius+axis*(radius*.053);
        V broad=unit(cross(axis,d)+axis*.39f);
        r.rod(p,e,.281f,.089f,steel,.24f,3,broad);
        r.rod(mix(p,e,.81f),e,.208f,.097f,tips,.3f,3,broad);
    }
}

void hovercraft(Rig3& r){
    constexpr V deck{.13f,.46f,.427f},navy{.05f,.116f,.22f};
    float fire=snap(r.attack), salvo=wave(r.alt),f=thrust(r);
    V root=v(.13*r.walk*cosf(r.phase),-.62*fire,2.32+.159*sinf(5*r.t)+.53*r.air);
    r.oval(root-Z*.53f,v(3.91f,5.23f,1.128f),tire,.55f,3);
    r.oval(root+Z*.18f,v(3.86f,5.03f,.83f),deck,.36f,3);
    r.oval(root+Z*.64f,v(3.48f,4.68f,.73f),silver,.29f,3);
    for(int i=0;i<30;i++){
        float a=tau*i/30;
        V p=root+v(3.48*sinf(a),4.92*cosf(a),-.69f);
        r.oval(p,v(.76f,.51f,.764f),i%5?tire:steel,.53f,3,0,-a);
        r.oval(p+Z*.613f,v(.481f,.44f,.077f),i%3?navy:r.accent,i%3?.23:1.33,3,0,-a);
    }
    V tower=root+v(0,.41f,1.49f);
    r.oval(tower,v(1.47f,2.04f,1.08f),deck,.36f,3);
    r.oval(tower+v(0,.215f,.713f),v(1.39f,1.83f,.726f),navy,.14f,3,-.15f);
    r.oval(tower+Z*1.25,v(1.427f,1.73f,.33f),silver,.23f,3);
    for(int j=-1;j<=1;j++)r.rod(tower+v(1.062*j,1.91f,.493f),tower+v(j,1.33f,1.34f),.064f,.106f,silver,.217f,4);
    V bow=root+v(0,3.93f,.84f);
    r.rod(bow-Y*1.42f,bow+Y*1.27f,.81f,.684f,navy,.3f,4);
    r.rod(bow+Y*.83f,bow+Y*(1.62+fire),.47f,.41f,r.accent,power(r),1);
    for(float s:{-1.f,1.f}){
        V hub=root+v(2.07*s,-3.27f,2.94+.65*f);
        r.rod(hub-Z*2.37f,hub,.41f,.58f,navy,.29f,3);
        for(int j=0;j<16;++j){
            float a=tau*j/16;
            V d=v(cosf(a),0,sinf(a)),t=cross(Y,d);
            r.part(hub+d*1.814f,t*.44f,Y*.429f,d*.205f,j%4?deck:silver,.309f,3);
        }
        rotor(r,hub,Y,1.72f,s*(r.t*15+.39*sinf(12*r.t)+.71*r.phase),5,gold);
        V rack=root+v(2.38*s,1.67f,1.84+.38*salvo);
        r.rod(rack-Z*1.46f,rack,.49f,.48f,navy,.32f,4);
        r.oval(rack,v(.922f,1.48f,.794f),deck,.29f,3,.21+.31*salvo);
        V d=unit(v(.19*salvo*s,1,.22+.65*salvo));
        for(int i=0;i<4;i++){
            V missile=rack+v((i%2-.5)*.761,0,(i/2-.5)*.66);
            r.rod(missile-d*1.46f,missile+d*1.718f,.31f,.31f,steel,.31f,4);
            r.rod(missile+d*1.23f,missile+d*(2.12+.21*salvo*i),.27f,.29f,gold,.29f,1);
        }
        for(float j:{-1.f,1.f}){
            jet(r,root+v(2.28*s,2.54*j,-1.11f),v(.38*s,.41*j,-1),.669f,r.accent,.27+.85*f);
            r.foot(v(s*2.48,3.62*j,.02f));
        }
    }
}

void tiltrotor(Rig3& r){
    constexpr V armor{.296f,.317f,.389f},paint{.921f,.322f,.09f},glass{.072f,.212f,.291f};
    float f=thrust(r),kick=r.attack*std::abs(sinf(10*r.attack)),rack=wave(r.alt);
    V seat=v(.13*sinf(r.phase)*r.walk,-.41*kick,2.97+.75*r.air+.081*sinf(3.8*r.t));
    V nose=seat+v(0,3.68f,-.62f),tail=seat+v(0,-6.21f,1.06f);
    r.rod(seat+Y*2.41f,tail,1.39f,1.28f,armor,.36f,1);
    r.oval(seat+Y*1.33f,v(1.39f,3.18f,1.46f),armor,.314f,3,-.21f);
    r.oval(seat+v(0,2.19f,.5),v(1.285f,2.46f,1.213f),glass,.135f,3,-.36f);
    r.rod(seat+Z*1.434f,nose+v(0,1.03f,.38f),.084f,.12f,steel,.267f,4);
    r.oval(nose,v(1.21f,1.354f,.783f),paint,.286f,3);
    r.rod(tail-X*2.89f,tail+X*2.89f,.154f,.899f,silver,.284f,3,Z);
    V chin=nose-Z*.66f;
    r.oval(chin,v(.76f,.712f,.52f),steel,.23f,3);
    for(int j=-1;j<=1;j++){
        V p=chin+v(.248*j,.383f,0);
        r.rod(p,p+Y*(1.92-.53*kick),.114f,.134f,tire,.256f,4);
        r.rod(p+Y*(1.74-.54*kick),p+Y*(2.09-.54*kick),.137f,.143f,r.accent,power(r),4);
    }
    for(float s:{-1.f,1.f}){
        V out=X*s;
        r.rod(nose+out*1.06f,seat+out*.9f+Z*1.38f,.129f,.099f,silver,.19f,4);
        V fin=tail+out*2.28f;
        r.rod(fin-Z*.62f,fin+v(.52*s,-1.17f,2.41f),.207f,1.012f,armor,.34f,3);
        r.rod(fin+Z*.28f-Y*.11f,fin+v(.51*s,-1.31f,2.43f),.223f,.56f,paint,.33f,3);
        V wing=seat+Z*.82f;
        V engine=wing+v(4.52*s,-.68f,.49f);
        r.rod(wing-out*.56f,engine,.36f,1.21f,armor,.347f,3,Z);
        r.rod(wing+Y*.57f,engine+Y*.61f,.23f,.396f,paint,.34f,3,Z);
        float pitch=1.24-.59*f+.17*r.hoverBlend-.26*r.walk;
        V axis=v(0,cosf(pitch),sinf(pitch));
        r.rod(engine-axis*1.42f,engine+axis*1.64f,.87f,.72f,armor,.32f,4);
        r.rod(engine+axis*.74f,engine+axis*1.49f,.84f,.74f,paint,.29f,4);
        rotor(r,engine+axis*1.73f,axis,3.33f,s*(r.t*17+.59*sinf(12*r.t)+.84*r.phase),3,r.accent);
        jet(r,engine-axis*1.033f,-axis,.681f,teal,f);
        V pod=wing+v(2.44*s,.23f,-1.2+.32*rack);
        r.rod(pod,pod+Z*1.24f,.242f,.64f,steel,.29f,4);
        V dir=unit(v(s*rack*.42,1,-.24*rack));
        r.rod(pod-dir*1.39f,pod+dir*1.83f,.861f,.82f,armor,.351f,4);
        for(int k=0;k<6;k++){
            float a=tau*k/6;
            V p=pod+v(cosf(a),0,sinf(a))*.51f;
            r.rod(p+dir*.93f,p+dir*1.82f,.23f,.23f,tire,.32f,4);
            r.rod(p+dir*1.59f,p+dir*(2.02+.36*rack),.176f,.176f,gold,.269f,1);
        }
        for(float j:{-1.f,1.f}){
            V wheel=v((1.32-.39*r.flight)*s,j*2.27,.489+r.air*1.93);
            r.rod(seat+Y*(j*1.42),wheel,.186f,.21f,silver,.26f,4);
            bearing(r,wheel,s,.481f,armor);
            r.foot(wheel-Z*.48f);
        }
    }
}

// Orryx swims above ten independently curled arms. Suckers follow the
// inner faces of the tendrils as they plant, trail or lash toward the aim.
void squid(Rig3& r){
    constexpr V skin{.252f,.088f,.356f},fin{.55f,.16f,.62f},golden{1,.81f,.167f};
    const float lash=wave(r.alt),squeeze=snap(r.attack),f=r.flight;
    const float rhythm=3.3f*r.t,drift=.19f*cosf(rhythm);
    V head=v(.15*sinf(2*r.t),-.37*squeeze+.46*lash,4.32+drift+.57*r.air);
    V dome=head+v(0,-.27-.3*f,1.63-.36*squeeze);
    r.oval(dome,v(2.07+.23*squeeze,1.79f,2.82f),skin,.32f,1,.15f);
    r.oval(head,v(2.25,1.91f,1.49f),fin,.38f);
    r.oval(head-Z*1.22f,v(1.81f,1.44f,.57f),skin,.45f,4);
    for(int j=0;j<9;j++){
        V n=circle(tau*j/9);
        V root=dome+n*1.48f;
        r.rod(root,dome+n*.73f+Z*1.92f,.2f,.16f,j%2?fin:r.accent,j%2?.27:power(r),2,Z);
        r.oval(root+Z*.36f,v(.22f,.22f,.23f),golden,.29f);
    }
    for(float s:{-1.f,1.f}){
        V pupil=head+v(1.18*s,1.44f,.21f);
        lens(r,pupil,.665f,golden,.29*r.charge);
        r.rod(pupil+v(-.66*s,.45f,.33f),pupil+v(.91*s,0,.95f),.21f,.33f,skin,.32f,1);
        // Sweeping hydrofoils turn down upon acceleration.
        for(int k=0;k<5;k++){
            V a=dome+v(1.36*s,-.35f,1.59-.57*k);
            float beat=sinf(rhythm*2+.68*k);
            V b=a+v(s*(1.08+.63*f+.71*sinf(.75*k)), -1.11-.87*f,.71+.65*f*beat-.31*k);
            r.rod(a,b,.61f,.25,k%2?fin:skin,.34f,5,Z);
            r.rod(mix(a,b,.67f),b,.33f,.16f,r.accent,power(r),1,Z);
        }
    }
    V mouth=head+v(0,1.63f,-.59f);
    r.rod(mouth-Y*.39f,mouth+Y*(.77+.6*squeeze),.48f,.54f,tire,.28f,4);
    r.oval(mouth+Y*(.76+.6*squeeze),v(.29f,.18f,.33f),r.accent,power(r));
    for(int i=0;i<10;i++){
        float a=tau*i/10+pi*.5f,phase=2*a+rhythm;
        V out=circle(a),side=cross(Z,out);
        V prior=head+out*1.2f-Z*.88f;
        float lift=std::max(0.f,sinf(r.phase+i*pi))*r.walk;
        for(int j=1;j<=7;j++){
            float t=j/7.f,coil=1.12f*sinf(4.7f*t+phase);
            float fan=t*(2.81f-.91f*f)+.43f*sinf(5.3f*t);
            V dest=head+out*(1.21+fan)+side*(t*coil)-Y*(f*t*t*2.05);
            dest.z=(head.z-.88)*(1-t)*(1-t)+.21f+.47f*lift*t+.69f*r.air*t+.35f*wave(t)*f;
            dest+=Z*(.52*t*t*t*(1+cosf(phase+3*t)));
            dest+=(Y*(3.2f*std::max(0.f,out.y)+.95f)+Z*2.26f)*(lash*t);
            const float w=.462f-.327f*t;
            r.rod(prior,dest,w,w,j%2?fin:skin,.28f,4,side);
            r.oval(dest,v(w,w,w),j==7?r.accent:skin,j==7?power(r):.38);
            if(j%2)r.oval(mix(prior,dest,.6f)+out*(.72*w)+Z*.08f,v(.48*w,.48*w,.38*w),j==3?golden:r.accent,power(r));
            prior=dest;
        }
        if(i%2==0)r.foot(prior-Z*.13f);
    }
}

// Helix. A pair of raised logarithmic spirals forms the shell. The horns
// unfold into luminous fins and the pearl advances on its own stalk.
void nautilus(Rig3& r){
    constexpr V shell{.91f,.72f,.48f},lapis{.061f,.24f,.33f},amber{1,.545f,.105f};
    float open=wave(r.alt),shot=snap(r.attack),f=r.flight;
    V core=v(.24*sinf(r.phase)*r.walk,-.88-.24*shot,4.46+.24*sinf(3*r.t)+.53*r.air);
    r.oval(core,v(2.67f,3.25,3.28f),shell,.23f);
    // Inlaid stripes sit flush against the outer whorl.
    for(int j=0;j<18;j++){
        float a=tau*j/18+.18*r.walk*cosf(r.phase)+open*.61;
        V n=v(0,cosf(a),sinf(a));
        r.oval(core+n*2.84f,v(1.68f,.54f,.21f),j%3?lapis:amber,.23f,3,a);
    }
    for(float s:{-1.f,1.f}){
        V side=X*s,base=core+side*2.09f;
        r.oval(base,v(.72f,2.44f,2.45f),lapis,.22f);
        auto point=[&](float u){
            float a=10.8f*u+open*.97f+.08f*sinf(3*r.t);
            float rad=.16f*std::exp(2.57f*u);
            return base+side*(.73-.32*u*u)+v(0,rad*cosf(a),rad*sinf(a));
        };
        for(int i=0;i<29;i++){
            float u=i/29.f;
            V p=point(u),q=point((i+1)/29.f),over=(q-p)*.21f;
            r.rod(p-over,q+over,.104+.15*u,.112+.13*u,i%4?r.accent:shell,i%4?power(r):.24,4,X);
        }
        r.oval(base+side*.78f,v(.31f,.42f,.42f),amber,power(r));
        for(int j=0;j<4;j++){
            V a=core+v(s*1.68,-1.11f,.94-.51*j);
            V b=a+v(s*(1.92+1.62*f-.19*j),-2.33-j*.24,.81-.43*j+f*sinf(8*r.t-.46*j));
            r.rod(a,b,.83f,.19f,j%2?r.accent:lapis,j%2?power(r):.26,5,Z);
        }
    }
    V hood=core+v(0,2.36f,-1.47+.29*open);
    r.oval(hood,v(2.18f,2.36f,1.52f),lapis,.28f);
    r.oval(hood+Z*.8f,v(2.29f,2.4f,.95f),shell,.3f,5,-.2f);
    for(float s:{-1.f,1.f}){
        V tip=hood+v(s*1.66,1.84f,.72+.23*sinf(2*r.t+s));
        r.rod(hood,tip,.38f,.46f,lapis,.36f,1);
        lens(r,tip,.49f,amber);
    }
    for(int i=0;i<9;i++){
        float a=(i-4)*.27f,p=3.6f*r.t+i;
        V root=hood+v(1.58*sinf(a),1.19f,-.45f);
        V mid=root+v(1.28*sinf(a),1.2f,-.81+.3*sinf(p));
        V tip=mid+v((.73+1.02*open)*sinf(a),1.53+.49*cosf(p),.72*cosf(2*a)+.65*open+.6*r.air);
        r.rod(root,mid,.36f,.32f,lapis,.29f,4);
        r.rod(mid-Z*.18f,tip,.23f,.225f,r.accent,power(r),2);
    }
    V pearl=hood+v(0,2.37+shot*1.17,.18f);
    r.rod(hood,pearl,.51f,.52f,tire,.34f,4);
    float size=.45f+.37f*r.charge;
    r.oval(pearl,v(size,size,size),bone,power(r));
    for(float s:{-1.f,1.f})r.foot(v(s,.63f,core.z-4.45));
}

// Argus carries a central eye on a spindle of black glass. The pinions
// display rows of watching eyes, each with its own blink and gaze timing.
void oracle(Rig3& r){
    constexpr V violet{.196f,.094f,.299f},wine{.55f,.074f,.25f},sun{1,.755f,.18f};
    float flare=wave(r.alt),shot=snap(r.attack),f=r.flight;
    V center=v(.19*sinf(3*r.t),-.55*shot,5.21+.25*sinf(3*r.t)+.37*r.air);
    r.oval(center,v(1.76f,1.18f,2.78f),violet,.24f,5);
    r.oval(center-Z*1.59f,v(1.42f,1.25,1.91f),wine,.22f,1,pi);
    V pupil=center+Y*(.66+.43*shot);
    lens(r,pupil,1.31f,r.accent,.43*r.charge);
    for(int i=0;i<16;i++){
        float a=tau*i/16+.35*r.t;
        V n=v(cosf(a),0,sinf(a));
        V p=center+n*1.43f+Y*.99f;
        r.rod(p,p+n*(.6+.36*flare),.16f,.12f,sun,.28f,1,Y);
    }
    for(float s:{-1.f,1.f}){
        V shoulder=center+X*(s*1.28);
        for(int j=0;j<2;j++){
            float beat=sinf(7*r.t+.85*j);
            V hinge=shoulder+v(s*(1.47+.52*f),-.15f,j?-.91:1.46);
            V end=hinge+v(s*(1.59+1.61*f+flare),-.55-.72*f,(j?-1.84:1.96)+(.27+.81*f)*beat);
            r.rod(shoulder,hinge,.53f,.49f,wine,.22f,4);
            r.rod(hinge,end,.44f,.52f,sun,.22f,1,Y);
            for(int i=0;i<5;i++){
                float t=i*.2f;
                V base=mix(hinge,end,t);
                V tip=base+v(s*(2.51-1.07*t+.46*flare),-.74-.22*i,(j?-1.89:-1.32)+.52*t+.6*beat*f);
                r.rod(base,tip,.67f,.38f,i%2?wine:violet,.25,5,Z);
                r.rod(mix(base,tip,.47f),tip+(tip-base)*.08f,.19f,.12f,r.accent,power(r),2,Y);
                if(i%2==0){
                    V eye=mix(base,tip,.38f)+Y*.33f;
                    float blink=std::pow(std::max(0.f,cosf(2.1f*r.t+2*t+j+s)),18.f);
                    lens(r,eye,.34+.08*t,sun,blink);
                }
            }
        }
    }
    for(int i=0;i<7;i++){
        float a=tau*i/7+1.6*r.t;
        V stem=center+circle(a)*1.05f-Z*1.57f;
        V p=stem+circle(a+.64)*(1.11+.35*flare)-Z*1.73f;
        V tip=p+circle(a+2.1)*1.26f-Z*(1.09+.31*cosf(a+2*r.t));
        r.rod(stem,p,.39f,.31f,violet,.27f,4);
        r.rod(p,tip,.24f,.19f,wine,.31f,2);
        r.oval(tip,v(.21f,.21f,.26f),r.accent,power(r));
    }
}
}
void forgeHero(Rig3& r,int id){
    switch(id){
        case 7: wheelBot(r);break;
        case 10: magnetic(r);break;
        case 11: surgeon(r);break;
        case 12: phoenix(r);break;
        case 13: hound(r);break;
        case 14: pegasus(r);break;
        case 15: tank(r);break;
        case 16: hovercraft(r);break;
        case 17: tiltrotor(r);break;
        case 18: squid(r);break;
        case 19: nautilus(r);break;
        case 20: oracle(r);break;
    }
}
