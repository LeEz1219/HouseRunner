#include "rig.hpp"

namespace {
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr V snow{.93f,.96f,1.f},carbon{.078f,.101f,.147f},steel{.48f,.58f,.67f};
constexpr float tau=6.28318531f;
V p(float x,float y,float z){return {x,y,z};}
float fract(float x){return x-std::floor(x);}

// Hot elliptical core, two streaming tongues and small detached sparks.
// A separate axis for each jet lets the paired gimbals correct for roll.
void plume(Rig3& r,V start,V axis,float width,float reach,V color,float side){
    V u=unit(cross(Y,axis)),v=cross(axis,u);
    float phi=r.t*24.f+2.7f*side;
    float power=1.f-.37f*r.hoverBlend;
    float length=reach*power*(.935f+.067f*sinf(phi)+.037f*cosf(phi*2.1f));
    V end=start+axis*length+u*(.34f*width*sinf(phi*.87f));
    r.rod(start-axis*.16f,end,width,width*.95f,color,1.61f,1,u);
    r.rod(start-axis*.19f,mix(start,end,.64f),width*1.063f,width,
          mix(color,snow,.67f),2.17f,1,u);
    for(float s:{-1.f,1.f}){
        V a=start+u*(s*width*.84f);
        V b=mix(a,end,.63f+.18f*sinf(phi+s))+u*(s*width*.67f)-v*.13f;
        r.rod(a,b,width*.35f,width*.32f,color,1.67f,1,u);
    }
    for(int i=0;i<3;i++){
        float u0=fract(2.78f*r.t+.3333f*i+side*.11f);
        V a=mix(start,end,.36f+.86f*u0)+(u*cosf(5*i+side)+v*sinf(5*i+side))*(width*(1.17f-.54f*u0));
        float rad=width*(.138f-.099f*u0);
        r.rod(a,a+axis*(rad*6.f),rad,rad,color,1.35f,1);
    }
}

// Cindercrest opens two fans of articulated mineral plates. Ribbed vents
// below the outer edges direct plasma away from the tail and folded feet.
void dorsal(Rig3& r){
    constexpr V jade{.12f,.39f,.38f},deep{.06f,.156f,.182f},copper{.81f,.405f,.114f};
    const float beat=sinf(r.t*7.4f);
    for(float s:{-1.f,1.f}){
        V base=r.flightMount+p(s*1.21f,-.87f,-.14f);
        V hinge=base+p(s*1.95f,-1.37f,.44f+.36f*beat);
        r.rod(base+Y*.5f,hinge,.72f,.54f,deep,.38f,4,Z);
        r.rod(base+Z*.18f,hinge+Z*.21f,.55f,.45f,jade,.29f,5,Z);
        r.oval(hinge,p(.62f,.58f,.63f),copper,.34f);
        for(int j=0;j<5;++j){
            float u=j*.25f,angle=1.04f-1.72f*u+.21f*sinf(r.t*7.4f-u*1.51f);
            float L=2.65f+.88f*sinf(tau*.5f*u)-.46f*u;
            V a=hinge+Z*(.37f-.92f*u)-X*(.38f*s*u);
            V b=a+p(s*L*cosf(angle),-.24f-.95f*u,L*sinf(angle));
            V fan=unit(cross(Y,b-a));
            r.rod(a,b,.714f,.291f,j%2?deep:jade,.36f,5,fan);
            r.rod(a-Y*.218f,b-Y*.086f,.327f,.13f,r.accent,
                  1.44f+.34f*sinf(7.4f*r.t-2*u),5,fan);
            r.rod(a+Y*.23f,b+Y*.061f,.15f,.12f,copper,.31f,5,fan);
            r.rod(mix(a,b,.81f),b+(b-a)*.092f,.135f,.116f,r.accent,1.65f,1,fan);
        }
        V port=hinge+p(s*.23f,-.45f,-.71f);
        r.rod(hinge+Z*.43f,port,.68f,.54f,deep,.32f,4);
        r.oval(port,p(.48f,.45f,.19f),r.accent,1.7f);
        plume(r,port,unit(p(.22f*s,-.43f,-1)),.39f,4.15f,r.accent,s);
    }
}

// Relay's paired ceramic thrusters telescope out from the existing back
// cartridge, swivelling independently while keeping the exhaust clear.
void twinJet(Rig3& r){
    constexpr V brass{.84f,.51f,.185f},alumina{.887f,.88f,.79f};
    for(float s:{-1.f,1.f}){
        float roll=.064f*sinf(6*r.t+s);
        V pack=r.flightMount-Y*1.31f;
        V hinge=pack+p(1.46f*s,-.706f,-.52f);
        V axis=unit(p(.19f*s+roll,-.237f+.152f*r.hoverBlend,-1));
        V aft=unit(cross(axis,X));
        r.rod(pack,hinge,.368f,.53f,steel,.29f,3,Z);
        r.rod(hinge-axis*1.56f,hinge+axis*1.37f,.721f,.738f,alumina,.30f,3);
        r.rod(hinge-axis*1.89f,hinge-axis*.74f,.57f,.61f,carbon,.254f,4);
        r.rod(hinge-axis*1.57f,hinge-axis*1.32f,.69f,.676f,brass,.24f,4);
        r.rod(hinge-axis*1.68f,hinge-axis*1.87f,.43f,.43f,r.accent,1.32f,4);
        r.rod(hinge+aft*.715f-axis*1.036f,hinge+aft*.72f+axis*.75f,.393f,.137f,carbon,.247f,3);
        for(int j=0;j<4;++j){
            V q=hinge+aft*.836f+axis*(.41f*j-.76f);
            r.rod(q-X*.26f,q+X*.26f,.082f,.073f,r.accent,1.48f+.33f*sinf(r.t*13-1.57f*j),3,Y);
        }
        V port=hinge+axis*1.93f;
        r.rod(hinge+axis*.81f,port,.618f,.618f,carbon,.33f,4);
        for(int j=0;j<3;++j){
            V q=hinge+axis*(1.04f+j*.34f);
            r.rod(q-axis*.109f,q+axis*.109f,.744f-.048f*j,.744f-.048f*j,j==1?steel:brass,.25f,4);
        }
        plume(r,port-axis*.21f,axis,.453f,4.41f,p(.106f,.418f,1.f),s);
    }
}

// Quarry's counter-rotating lift fans share hinge axes with their ducts.
// Safety markings and blade tips indicate rotation even at reduced detail.
void tiltFans(Rig3& r){
    constexpr V yellow{.99f,.648f,.069f},navy{.069f,.127f,.219f};
    for(float s:{-1.f,1.f}){
        V start=r.flightMount+p(s*1.63f,-1.31f,.69f);
        V elbow=start+p(s*1.09f,-1.63f,.17f);
        V hub=elbow+p(s*1.84f,-.22f,.407f);
        float pitch=-.26f+.22f*r.hoverBlend+.052f*sinf(5*r.t+s);
        V axial=rotate(Z,X,pitch),d=cross(axial,X);
        auto radial=[&](float a){return cosf(a)*X+sinf(a)*d;};
        r.rod(start,elbow,.544f,.58f,navy,.32f,3,Z);
        r.rod(elbow-X*(.28f*s),hub,.32f,.35f,steel,.34f,3,Z);
        r.oval(elbow,p(.48f,.47f,.53f),yellow,.32f,3);
        for(int i=0;i<16;++i){
            float a=i*tau/16;
            V q=hub+radial(a-.233f)*1.56f,b=hub+radial(a+.233f)*1.56f;
            r.rod(q,b,.385f,.216f,i%4?yellow:navy,.32f,3,axial);
            r.rod(q-axial*.29f,b-axial*.29f,.126f,.195f,navy,.31f,3,axial);
        }
        for(int i=0;i<5;++i){
            float a=s*(r.t*14.f+.13f*sinf(r.t*9))+i*tau/5;
            V tip=hub+radial(a)*1.38f;
            r.rod(hub,tip,.28f,.069f,steel,.282f,5,unit(cross(axial,tip-hub)));
            r.rod(mix(hub,tip,.79f),tip,.152f,.101f,r.accent,1.29f,3,unit(cross(axial,tip-hub)));
        }
        r.rod(hub-axial*.49f,hub+axial*.39f,.44f,.44f,navy,.30f,4);
        r.rod(hub+axial*.28f,hub+axial*.53f,.31f,.31f,yellow,.275f,4);
        for(int j=0;j<5;++j){
            float u=fract(1.89f*r.t+.2f*j);
            V q=hub+radial(2.4f*j+u*s)*(1.19f-.29f*u)-axial*(.32f+4.58f*u);
            float w=.062f*(1-u*.77f);
            r.rod(q,q-axial*(.94f-.45f*u),w,w,mix(snow,yellow,u),1.14f,1);
        }
    }
}

// A rotating broken seal suspends Vesper between the robe and its shadow.
void seal(Rig3& r){
    constexpr V gilt{.87f,.606f,.268f},gem{.44f,.18f,.706f};
    V base=r.flightMount-Z*3.69f;
    auto point=[&](float a,float rad,float h){
        return base+p(cosf(a)*rad,sinf(a)*rad,h+.22f*sinf(a*2+3*r.t));
    };
    for(int i=0;i<24;++i){
        float a=i*tau/24+r.t*1.21f;
        if(i%4){
            r.rod(point(a-.142f,3.54f,0),point(a+.142f,3.54f,0),.084f,.093f,r.accent,1.32f,4,Z);
        }else{
            V q=point(a,3.54f,0);
            r.rod(q-Z*.59f,q+Z*.59f,.239f,.239f,gilt,.30f,0);
            r.oval(q,p(.266f,.265f,.281f),r.accent,1.83f);
        }
    }
    for(int i=0;i<6;++i){
        float a=i*tau/6-r.t*1.84f;
        V hinge=point(a,2.53f,.23f),tip=point(a-.55f,3.94f,1.51f+.26f*sinf(4*r.t+2*a));
        r.rod(hinge,tip,.216f,.27f,gem,.25f,6,Z);
        r.rod(hinge+Z*.16f,tip+Z*.12f,.128f,.14f,r.accent,1.71f,6,Z);
        float u=fract(.7f*r.t+.3333f*i);
        V q=point(a-.42f-u,3.47f+.95f*sinf(3*u),1.f+4.14f*u);
        r.rod(q-Z*.36f,q+Z*.36f,.146f,.146f,r.accent,1.95f,1);
    }
}

// Tidelock's paired shell siphons expel twisting water streams. A travelling
// pulse pinches each jet into smaller drops and surrounding air bubbles.
void siphons(Rig3& r){
    constexpr V shell{.71f,.204f,.152f},pearl{.99f,.751f,.505f};
    constexpr V tide{.15f,.629f,.928f},foam{.536f,.944f,1.f};
    for(float s:{-1.f,1.f}){
        V base=r.flightMount+p(2.f*s,-1.53f,.21f);
        V axis=unit(p(s*(.28f+.11f*sinf(5*r.t)),-.28f,-1));
        V port=base+p(2.22f*s,-1.48f,-.23f);
        r.rod(base-X*s*.48f,port,.69f,.71f,shell,.33f,4);
        r.rod(base+Z*.32f,port+Z*.32f,.27f,.31f,pearl,.31f,5);
        r.oval(port-axis*.47f,p(.69f,.66f,.77f),shell,.29f);
        for(int j=0;j<4;++j){
            V q=port+axis*(.24f*j-.49f);
            float w=.74f-.077f*j+.064f*sinf(17*r.t-j);
            r.rod(q-axis*.174f,q+axis*.164f,w,w,j%2?pearl:shell,.27f,4);
        }
        V end=port+axis*(4.37f-.97f*r.hoverBlend+.22f*sinf(19*r.t+s));
        r.rod(port,end,.33f,.31f,tide,1.21f,1);
        for(int j=0;j<8;++j){
            auto stream=[&](float u){
                float a=u*8.17f-17*r.t+s;
                return mix(port,end,u)+(X*sinf(a)+Y*cosf(a))*(.194f+.22f*u);
            };
            float w=.168f-.074f*(j/8.f);
            r.rod(stream(j/8.f-.02f),stream((j+1)/8.f+.02f),w,w,foam,1.29f,4);
            float u=fract(1.83f*r.t+.125f*j);
            V q=mix(port,end,u)+p(cosf(15*j),sinf(15*j),0)*(.31f+.76f*u);
            float b=.091f+.063f*sinf(8*j+3*u);
            r.oval(q,p(b,b,b*1.29f),tide,.17f);
            r.oval(q+p(.35f,-.64f,.77f)*b,p(.42f,.42f,.42f)*b,snow,1.32f);
        }
    }
}
} // namespace

void propulsion(Rig3& r,int model){
    const auto begin=r.b.parts.size();
    switch(model){
        case 0:dorsal(r);break;
        case 1:twinJet(r);break;
        case 5:tiltFans(r);break;
        case 6:seal(r);break;
        case 8:siphons(r);break;
        default:return; // The remaining rigs already have articulated flight wings.
    }
    if(r.flight>=1.f)return;
    // Keep the mount seated while the rig deploys. This is visual only,
    // leaving physics, collider extent and the camera origin unchanged.
    const float k=.025f+.975f*r.flight*r.flight*(3.f-2.f*r.flight);
    const V anchor=r.world(r.flightMount);
    for(auto i=begin;i<r.b.parts.size();++i){
        auto& part=r.b.parts[i];
        part.center=mix(anchor,part.center,k);
        part.ax*=k;part.ay*=k;part.az*=k;
    }
}
