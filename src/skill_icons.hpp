#pragma once
#include <initializer_list>
#include "roster.hpp"

// Two-ink silhouettes on a 40-unit drawing grid. All geometry goes through
// the existing HUD batch, including subpixel edges. The paths keep open
// spaces transparent so the same art works over a cooldown mask or a disc.
namespace skill_art {
struct Pen {
    UI& u;
    float x,y,scale;
    V right{1,0},down{0,1};
    static V angle(float deg){
        float t=deg*.01745329252f;
        return {std::cos(t),std::sin(t)};
    }
    Pen rotate(float deg)const{
        V p=angle(deg);
        return {u,x,y,scale,right*p.x+down*p.y,down*p.x-right*p.y};
    }
    Pen mirror()const{return {u,x,y,scale,-right,down};}
    Pen shrink(float factor)const{return {u,x,y,scale*factor,right,down};}
    UI::Point at(V p,U c)const{
        V d=(right*p.x+down*p.y)*scale;
        return {x+d.x,y+d.y,.987f,.994f,c};
    }
    float feather()const{
        return std::min(1.15f,.80f/(u.logicalScale*scale));
    }
    void dotAt(V center,float radius,U c)const{
        auto p=at(center,c);
        u.disc({p.x,p.y},radius*scale,c,u.logicalScale);
    }
    void edge(V a,V b,V outward,U c)const{
        U transparent=c&0xffffff;
        u.quad(at(a,c),at(b,c),at(b+outward,transparent),at(a+outward,transparent));
    }
    static float side(V a,V b,V p){
        return (b.x-a.x)*(p.y-a.y)-(b.y-a.y)*(p.x-a.x);
    }
    // Triangulate short, simple outlines with either winding. Each outer
    // edge gets a feather once, leaving all internal diagonals seamless.
    void fill(U c,std::initializer_list<V> path)const{
        int idx[32],n=int(path.size());
        if(n<3||n>32)return;
        const V* p=path.begin();
        float area=0;
        for(int k=0;k<n;++k){idx[k]=k;area+=side({},p[k],p[(k+1)%n]);}
        const float sign=area>0?1.f:-1.f;
        const float f=feather()*sign;
        for(int k=0;k<n;++k){
            V a=p[k],b=p[(k+1)%n],d=b-a;
            edge(a,b,unit({d.y,-d.x})*f,c);
        }
        while(n>=3){
            const int before=n;
            for(int k=0;k<n;++k){
                int ia=idx[(k+n-1)%n],ib=idx[k],ic=idx[(k+1)%n];
                V a=p[ia],b=p[ib],d=p[ic];
                if(sign*side(a,b,d)<=0)continue;
                bool ear=true;
                for(int j=0;j<n;++j){
                    int q=idx[j];
                    if(q==ia||q==ib||q==ic)continue;
                    if(sign*side(a,b,p[q])>=0&&sign*side(b,d,p[q])>=0&&sign*side(d,a,p[q])>=0){
                        ear=false;break;
                    }
                }
                if(ear){
                    u.quad(at(a,c),at(b,c),at(d,c),at(a,c));
                    for(int j=k+1;j<n;++j)idx[j-1]=idx[j];
                    --n;break;
                }
            }
            if(n==before)break;
        }
    }
    // Sweeps can taper and spiral. The inner and outer strips share the
    // same angular samples as the solid stroke to prevent hairline gaps.
    void sweep(U c,V center,float start,float end,float r0,float r1,float w0,float w1)const{
        const int count=std::max(3,int(std::ceil(std::abs(end-start)/11)));
        const float f=feather();
        const U z=c&0xffffff;
        V a,b,prev;
        for(int j=0;j<=count;++j){
            const float t=float(j)/count;
            V axis=angle(start+(end-start)*t);
            float radius=r0+(r1-r0)*t,half=(w0+(w1-w0)*t)*.5f;
            V inner=center+axis*(radius-half),outer=center+axis*(radius+half);
            if(j){
                u.quad(at(a,c),at(b,c),at(outer,c),at(inner,c));
                u.quad(at(b,c),at(b+prev*f,z),at(outer+axis*f,z),at(outer,c));
                u.quad(at(a,c),at(a-prev*f,z),at(inner-axis*f,z),at(inner,c));
            }
            a=inner;b=outer;prev=axis;
        }
    }
    Pen move(float a,float b)const{
        auto origin=at({a,b},0);
        return {u,origin.x,origin.y,scale,right,down};
    }
    void bar(U c,V a,V b,float width)const{
        V normal=unit({a.y-b.y,b.x-a.x})*(width*.5f);
        fill(c,{a+normal,b+normal,b-normal,a-normal});
    }
    void ring(U c,float radius,float width)const{sweep(c,{},0,360,radius,radius,width,width);}
    void diamond(U c,float r,float h)const{fill(c,{{0,-h},{r,0},{0,h},{-r,0}});}
    void star(U c,V center,float r)const{
        V a{r,0},b{0,r};
        fill(c,{center-b,center+(a-b)*.27f,center+a,center+(a+b)*.27f,
                center+b,center+(b-a)*.27f,center-a,center-(a+b)*.27f});
    }
};

inline void drop(const Pen& p,U c){
    p.fill(c,{{0,-18},{8,-5},{11,2},{11,7},{9,12},{5,15},
              {0,16},{-5,15},{-9,12},{-11,7},{-11,2},{-8,-5}});
}
inline void flame(const Pen& p,U c){
    p.fill(c,{{-12,2},{-7,-4},{-4,-10},{-5,-19},{2,-13},{6,-6},{6,-2},
              {10,-8},{13,-1},{13,6},{10,12},{5,16},{-2,17},{-9,14},
              {-13,9},{-15,3},{-14,-4}});
}
inline void bolt(const Pen& p,U c){
    p.fill(c,{{2,-16},{11,-16},{4,-4},{13,-4},{-8,18},{-3,3},{-13,3}});
}
// Repeated motifs have the same orientation in both the character browser
// and the HUD. Each ink comes from the current hero and cooldown state.
inline void wheel(const Pen& p,U c,U hub){
    p.ring(c,11,4);
    for(int j=0;j<5;j++)p.rotate(j*72.f).bar(c,{0,-3},{0,-10},2.7f);
    p.dotAt({},3.3f,hub);
}
inline void quill(const Pen& p,U c){
    p.fill(c,{{0,-19},{3,-7},{0,-3},{-3,-7}});
}
inline void eye(const Pen& p,U c,U pupil){
    for(int i=0;i<2;i++){
        Pen q=p.rotate(180.f*i);
        q.fill(c,{{-18,0},{-11,-7},{-3,-10},{5,-10},{12,-7},{18,0},
                  {8,-5},{1,-6},{-6,-5}});
    }
    p.dotAt({},4.5f,pupil);
}
inline void arrow(const Pen& p,U c){
    p.fill(c,{{0,-18},{7,-6},{3,-8},{2,6},{-2,6},{-3,-8},{-7,-6}});
}
inline void snow(const Pen& p,U c,U hub){
    for(int j=0;j<6;j++){
        Pen q=p.rotate(j*60.f);
        q.bar(c,{0,-4},{0,-18},2.8f);
        for(float s:{-1.f,1.f})q.bar(c,{0,-9},{5*s,-14},2.3f);
    }
    p.diamond(hub,6,6);
}
inline void paw(const Pen& p,U pad,U toes){
    p.fill(pad,{{-11,8},{-5,0},{0,-2},{5,0},{11,8},{11,13},{6,16},
                {0,14},{-6,16},{-11,13}});
    for(float s:{-1.f,1.f}){
        p.dotAt({s*5,-11},4.1f,toes);p.dotAt({s*13,-4},3.6f,toes);
    }
}
inline void feather(const Pen& p,U c){
    p.fill(c,{{-3,9},{-7,2},{-7,-5},{-4,-1},{-5,-10},{1,-16},{7,-18},
              {8,-9},{3,-3},{8,-4},{5,4},{1,8},{3,-8}});
    p.bar(c,{-5,17},{1,-2},2.2f);
}
inline void rocket(const Pen& p,U hull,U fire){
    p.fill(hull,{{0,-18},{5,-11},{5,-2},{9,3},{9,8},{4,5},{-4,5},{-9,8},
                 {-9,3},{-5,-2},{-5,-11}});
    p.fill(fire,{{-4,8},{4,8},{0,18}});
}
inline void shield(const Pen& p,U border,U heart){
    p.fill(border,{{-14,-10},{0,-16},{14,-10},{12,6},{6,13},{0,17},{-6,13},{-12,6},
                   {-9,4},{0,12},{9,4},{10,-8},{0,-12},{-10,-8},{-9,2},{-12,4}});
    p.diamond(heart,6,8);
}
inline void heart(const Pen& p,U c){
    p.fill(c,{{0,16},{-14,1},{-15,-6},{-12,-12},{-5,-13},{0,-8},{5,-13},{12,-12},
              {15,-6},{14,1}});
}
inline void lantern(const Pen& p,U c,U flameTint){
    p.sweep(c,{0,-12},180,360,5,5,3,3);
    p.fill(c,{{-14,-7},{-6,-12},{6,-12},{14,-7}});
    for(int j=0;j<2;j++)(j?p:p.mirror()).bar(c,{11,-5},{9,10},3);
    p.fill(c,{{-10,11},{10,11},{6,16},{-6,16}});
    drop(p.move(0,3).shrink(.43f),flameTint);
}
inline void yarn(const Pen& p,U c,U thread){
    p.ring(c,13,3);
    for(int j=0;j<3;j++)p.sweep(thread,{-7,7},-88+j*6,-4-j*7,10+4.f*j,10+4.f*j,2.4f,2.4f);
    p.sweep(c,{7,-7},109,171,15,15,2.7f,2.7f);
}

inline void primary(const Pen& p,int hero,U ink,U accent){
    switch(hero){
    case 0:{ // Plasma breath: narrowing jet and a hot impact star
        Pen q=p.rotate(45);
        q.fill(ink,{{-4,15},{-1,-8},{1,-8},{4,15},{0,18}});
        q.fill(accent,{{-10,9},{-5,-3},{-7,13}});
        q.mirror().fill(accent,{{-10,9},{-5,-3},{-7,13}});
        q.star(accent,{0,-10},9);
        q.star(ink,{0,-10},4);
        break;
    }
    case 1:{ // Pulse burst: staggered parallel rounds
        Pen q=p.rotate(39);
        for(int k=-1;k<=1;++k){
            const float x=k*9.f,y=k==0?-18.f:k<0?-10.f:-5.f;
            q.fill(k==0?accent:ink,{{x,y},{x+3,y+4},{x+3,y+12},{x-3,y+12},{x-3,y+4}});
            q.fill(k==0?ink:accent,{{x-2,y+15},{x+2,y+15},{x,y+(k==0?33:21)}});
        }
        break;
    }
    case 2:{ // Acid spit: caustic bead and two drops of spray
        Pen q=p.rotate(-24);
        drop(q,ink);
        q.sweep(accent,{0,5},80,192,7,7,2,4);
        q.dotAt({12,-8},3.2f,accent);q.dotAt({6,-14},1.9f,ink);
        break;
    }
    case 3: // Ricochet: a low bank off a hard surface
        p.fill(ink,{{-17,-4},{-13,-7},{-4,6},{6,-8},{2,-11},
                    {14,-13},{13,-1},{10,-5},{-4,13}});
        p.fill(accent,{{-13,13},{-8,13},{-5,17},{-10,17}});
        p.fill(accent,{{1,13},{13,13},{10,17},{-2,17}});
        p.fill(accent,{{-13,5},{-9,7},{-12,9}});
        break;
    case 4: // Flame cone: twin tongues around a rising ember
        flame(p,ink);
        p.fill(accent,{{-7,8},{-1,0},{0,-5},{6,4},{7,10},{4,15},{0,17},{-5,15}});
        break;
    case 5:{ // Core drill: fluted tapered cutter
        Pen q=p.rotate(-39);
        q.fill(accent,{{-6,-16},{6,-16},{6,-11},{10,-11},{10,-7},{-10,-7},{-10,-11},{-6,-11}});
        q.fill(ink,{{-9,-4},{8,-4},{-7,3}});
        q.fill(ink,{{8,-1},{6,6},{-5,10},{-6,6}});
        q.fill(ink,{{5,9},{0,18},{-4,13}});
        q.fill(accent,{{-15,7},{-9,10},{-11,13}});
        q.fill(accent,{{15,7},{9,10},{11,13}});
        break;
    }
    case 6: // Hex seal: six open facets and a central rune
        for(int i=0;i<6;++i){
            Pen q=p.rotate(i*60.f);
            q.fill(ink,{{-7,-15},{0,-19},{7,-15},{5,-12},{0,-15},{-5,-12}});
        }
        p.fill(accent,{{0,-11},{4,-3},{10,0},{4,3},{0,11},{-4,3},{-10,0},{-4,-3}});
        break;
    case 8: // Sonic ripple: a directional wave front
        p.fill(ink,{{-17,-4},{-12,-4},{-5,-11},{-5,11},{-12,4},{-17,4}});
        p.sweep(accent,{-5,0},-44,44,6,6,3,3);
        p.sweep(ink,{-5,0},-44,44,13,13,3.5f,3.5f);
        p.sweep(accent,{-5,0},-44,44,20,20,4,4);
        break;
    case 9: // Chain bolt: split strike with two short side branches
        bolt(p,ink);
        p.fill(accent,{{-17,-3},{-11,-13},{-6,-13},{-11,-7},{-8,-7}});
        p.fill(accent,{{17,2},{12,12},{7,12},{12,6},{9,6}});
        break;
    case 7: // Hub cannon
        wheel(p.move(5,-4),ink,accent);
        for(int i=0;i<3;i++)p.bar(accent,{-15.f+6*i,4.f+5*i},{-9.f+6*i,-2.f+5*i},2.7f);
        break;
    case 10: { // Rail needle
        Pen q=p.rotate(44);
        q.fill(ink,{{0,-19},{3,-8},{1,17},{-1,17},{-3,-8}});
        for(float x:{-7.f,7.f})q.bar(accent,{x,-9},{x,13},3);
        break;
    }
    case 11: { // Curved scalpel with crossguard
        Pen q=p.rotate(38);
        q.fill(ink,{{-3,-1},{-3,-13},{2,-18},{5,-19},{6,-12},{2,0}});
        q.bar(accent,{0,2},{0,18},5);
        p.star(accent,{-10,-8},6);
        break;
    }
    case 12:
        feather(p.rotate(29),ink);
        flame(p.move(9,7).shrink(.43f),accent);
        break;
    case 13:
        for(int j=-1;j<=1;j++){
            Pen q=p.rotate(32.f*j);
            q.fill(j?ink:accent,{{-3,-15},{3,-15},{1,-3},{-2,1}});
            q.fill(j?ink:accent,{{-3,9},{-2,3},{3,9},{3,15},{-3,16}});
        }
        break;
    case 14: {
        Pen q=p.rotate(39);
        q.star(accent,{0,-9},10);
        q.fill(ink,{{-5,-2},{0,1},{5,-2},{1,16},{-1,16}});
        q.star(ink,{-10,-6},4);
        break;
    }
    case 15: { // Siege shell
        Pen q=p.rotate(36);
        q.fill(ink,{{-7,5},{-7,-6},{-4,-14},{0,-18},{4,-14},{7,-6},{7,5}});
        q.bar(accent,{-7,9},{7,9},4);
        q.bar(ink,{-8,14},{8,14},3);
        break;
    }
    case 16:
        rocket(p.rotate(58).move(0,-4).shrink(.78f),ink,accent);
        for(int i=0;i<2;i++)p.sweep(accent,{2,4.f+4*i},18,116,7,10,4,1);
        break;
    case 17:
        for(int i=0;i<2;i++){
            Pen q=p.rotate(30).move(i?6:-6,i?3:-3);
            q.bar(ink,{0,-13},{0,-2},5.5f);
            q.bar(accent,{0,1},{0,6},4);
            q.bar(ink,{0,9},{0,13},2.5f);
        }
        break;
    case 18: // Ink splatter
        p.dotAt({},8,ink);
        for(int j=0;j<7;j++){
            Pen q=p.rotate(j*51.43f);
            q.fill(ink,{{-3,-7},{0,-13},{4,-6}});
            if(j%2)q.dotAt({2,-16},2.6f,accent);
        }
        p.dotAt({-2,-3},2.8f,accent);
        break;
    case 19:
        p.dotAt({6,-8},8,ink);
        p.star(accent,{6,-9},5);
        p.sweep(accent,{0,-3},3,162,9,13,1,4);
        p.sweep(ink,{0,2},34,133,10,15,3,1);
        break;
    case 20:
        eye(p.move(0,-5).shrink(.9f),ink,accent);
        p.fill(accent,{{0,17},{-5,5},{0,8},{5,5}});
        break;
    case 21:
        for(int j=-2;j<=2;j++)quill(p.rotate(25.f*j),j%2?accent:ink);
        p.fill(ink,{{-11,3},{0,6},{11,3},{0,15}});
        break;
    case 22:
        p.dotAt({7,-7},7,ink);
        p.rotate(48).fill(accent,{{-5,-2},{0,1},{6,-3},{3,9},{-7,17},{-3,8}});
        p.star(ink,{-9,-3},5);
        break;
    case 23: // Prism, inbound and refracted beams
        p.fill(accent,{{-9,9},{0,-10},{9,9}});
        p.bar(ink,{-18,1},{-8,1},3);
        for(float f:{-1.f,0.f,1.f})p.bar(ink,{8,1+3*f},{16,1+8*f},2);
        break;
    case 24:
        for(int i=0;i<2;i++)(i?p:p.mirror()).fill(ink,{{2,-12},{11,-13},{13,-6},{10,4},
            {4,12},{3,15},{5,1}});
        p.star(accent,{0,-13},5);
        break;
    case 25: {
        Pen q=p.rotate(-34);
        q.sweep(ink,{0,6},0,205,10,10,5,2);
        q.bar(ink,{10,6},{10,-9},4);
        q.dotAt({10,-10},4,accent);
        q.fill(ink,{{-16,0},{-6,-6},{-3,5},{-9,1}});
        break;
    }
    case 26:
        p.dotAt({0,4},7,ink);
        p.sweep(accent,{0,3},145,322,11,14,5,1);
        p.star(ink,{5,-13},5.5f);
        p.star(accent,{10,10},4);
        break;
    case 27: {
        Pen q=p.rotate(39);
        q.diamond(ink,5,13);
        q.fill(accent,{{0,-19},{5,-9},{0,-13},{-5,-9}});
        q.bar(accent,{-8,8},{8,8},3);
        q.bar(ink,{0,9},{0,18},3.5f);
        break;
    }
    case 28: {
        Pen q=p.rotate(23);
        q.fill(ink,{{-9,-14},{9,-14},{9,14},{-9,14}});
        q.diamond(accent,5,8);
        p.bar(accent,{-17,-6},{-16,6},3);
        break;
    }
    case 29:
        for(int i=0;i<2;i++)(i?p:p.mirror()).fill(ink,{{1,-12},{8,-11},{17,-4},{13,2},
            {10,-3},{9,5},{6,10},{1,9},{4,3},{1,-2}});
        p.dotAt({0,0},3,accent);
        p.sweep(accent,{0,4},52,128,11,11,4,4);
        break;
    case 30: paw(p.rotate(23),ink,accent);break;
    case 31: snow(p,ink,accent);break;
    case 32:
        yarn(p.move(-3,-2).rotate(-21),ink,accent);
        p.sweep(accent,{11,5},-110,92,6,8,3.5f,1);
        break;
    }
}

inline void secondary(const Pen& p,int hero,U ink,U accent){
    switch(hero){
    case 0: // Seismic stomp: plated foot, claws and cracked ground
        p.fill(ink,{{-9,-14},{-1,-16},{0,-7},{8,-4},{13,1},{13,4},{-11,4},{-12,0},{-9,-5}});
        for(int j=0;j<3;++j){
            const float x=j*7.f-5.f;
            p.fill(ink,{{x-3,4},{x+2,4},{x+3,8}});
        }
        p.fill(accent,{{-16,6},{-4,10},{1,9},{-1,13},{2,18},{-7,13},{-13,12}});
        p.fill(accent,{{15,7},{12,12},{4,14},{6,10}});
        p.fill(accent,{{-18,-5},{-14,-1},{-15,3}});
        break;
    case 1: // Scatter fan: three diverging bursts from one muzzle
        for(int j=-1;j<=1;++j){
            Pen q=p.rotate(j*59.f);
            q.fill(j?ink:accent,{{0,-19},{5,-10},{2,-11},{1,-3},{-1,-3},{-2,-11},{-5,-10}});
        }
        p.fill(ink,{{-10,1},{0,6},{10,1},{7,11},{0,16},{-7,11}});
        break;
    case 2: // Scythe cross: intersecting mantis hooks
        for(int j=0;j<2;++j){
            Pen q=j?p.mirror():p;
            q.fill(j?ink:accent,{{-13,11},{-10,15},{11,-5},{16,-7},{12,-13},
                                 {8,-16},{2,-17},{7,-12},{8,-9}});
        }
        break;
    case 3: // Blade orbit: three turning blades and a bright hub
        for(int k=0;k<3;++k){
            Pen q=p.rotate(k*120.f);
            q.fill(ink,{{-5,-4},{0,-17},{8,-16},{15,-10},{7,-11},{3,-6},{3,-4}});
        }
        p.dotAt({},3.3f,accent);
        break;
    case 4: // Wing gust: stepped primary feathers with a slipstream
        p.fill(ink,{{-16,4},{-13,-3},{-7,-8},{15,-13},{9,-6},{-4,-3},
                    {16,-3},{9,2},{-4,2},{11,5},{4,9},{-9,6},{-13,9}});
        p.fill(accent,{{-12,11},{-4,10},{7,14},{0,16},{-7,13}});
        p.fill(accent,{{-19,-1},{-12,-10},{-7,-11}});
        break;
    case 5: // Pile driver: two pistons punching downward
        for(int k=0;k<2;++k){
            Pen q=k?p:p.mirror();
            q.fill(accent,{{2,-15},{9,-13},{9,-6},{2,-6}});
            q.fill(ink,{{2,-3},{12,-3},{12,2},{9,7},{2,7}});
            q.fill(accent,{{2,11},{15,7},{10,13},{3,16}});
        }
        break;
    case 6: // Soul spiral: a coiling spectral tail
        p.sweep(ink,{},-70,223,16,7,1,5);
        p.sweep(accent,{},228,505,7,1.8f,5,1);
        p.star(accent,{-7,-11},6);
        break;
    case 8: // Pincer slam: opposed crushing jaws
        for(int k=0;k<2;++k){
            Pen q=k?p:p.mirror();
            q.fill(ink,{{2,13},{2,6},{7,3},{9,-1},{8,-7},{5,-14},
                        {14,-7},{16,0},{13,7},{7,12}});
        }
        p.star(accent,{0,-5},6);
        p.fill(accent,{{-8,14},{8,14},{6,18},{-6,18}});
        break;
    case 9: // Tesla cage: paired coils and a jumping arc
        for(int k=0;k<2;++k){
            Pen q=k?p:p.mirror();
            q.fill(ink,{{9,-10},{14,-10},{16,-6},{14,-3},{9,-3},{7,-6}});
            q.fill(ink,{{10,0},{14,0},{14,4},{17,9},{7,9},{10,4}});
        }
        p.fill(accent,{{-2,-15},{5,-15},{0,-5},{6,-5},{-4,10},{-1,0},{-6,0}});
        p.fill(accent,{{-13,12},{13,12},{8,16},{-8,16}});
        break;
    case 7:
        wheel(p.move(5,0),ink,accent);
        for(float y:{-6.f,0.f,6.f})p.bar(accent,{-18+std::abs(y)*.6f,y},{-10,y},2.5f);
        break;
    case 10: // Four magnets around a lightning-filled net
        for(int j=0;j<4;j++){
            Pen q=p.rotate(j*90.f);
            q.bar(ink,{-9,-11},{8,-11},2.6f);
            q.dotAt({11,-11},3.2f,ink);
        }
        bolt(p.shrink(.47f),accent);
        break;
    case 11: // Row of sutures
        p.rotate(-25).bar(accent,{-18,0},{18,0},3);
        for(int j=-1;j<=1;j++){
            Pen q=p.rotate(-25).move(j*9,0);
            q.bar(ink,{-3,-9},{3,9},3);
            q.dotAt({-3,-9},2.4f,ink);
        }
        break;
    case 12:
        for(int j=0;j<2;j++)p.rotate(j*180.f).sweep(j?ink:accent,{},-66,144,17,4,1,6);
        p.dotAt({},3.2f,ink);
        break;
    case 13:
        for(int j=0;j<3;j++){
            Pen q=p.move(0,j*10-10);
            float w=11.f-2*j;
            q.fill(j==1?accent:ink,{{-w,3},{0,-6},{w,3},{0,-1}});
        }
        break;
    case 14: // Horseshoe and hoof sparks
        p.sweep(ink,{0,1},-24,204,12,12,5,5);
        for(float sign:{-1.f,1.f}){
            p.bar(ink,{11*sign,-13},{11*sign,0},5);
            p.bar(accent,{7*sign,-12},{13*sign,-12},4);
        }
        p.star(accent,{0,-1},6);
        break;
    case 15:
        p.fill(ink,{{-12,3},{12,3},{8,9},{0,15},{-8,9}});
        for(int j=-2;j<=2;j++)p.rotate(j*31.f).dotAt({0,-15},2.8f,j%2?ink:accent);
        for(int j=-1;j<=1;j++)p.rotate(j*43.f).dotAt({0,-7},2.3f,ink);
        break;
    case 16:
        for(int j=-1;j<=1;j++){
            Pen q=p.move(j*10,j?3:-5).shrink(j?.58f:.78f);
            rocket(q,j?ink:accent,j?accent:ink);
        }
        break;
    case 17:
        for(int i=0;i<2;i++){
            Pen q=i?p:p.mirror();
            q.fill(ink,{{2,-12},{8,-13},{15,-7},{15,5},{2,5}});
            q.dotAt({8,-3},3.4f,accent);
            for(float x:{5.f,11.f})q.bar(accent,{x,8},{x,x>10?12.f:16.f},3);
        }
        break;
    case 18: // Two curling arms
        for(int i=0;i<2;i++){
            Pen q=i?p:p.mirror();
            q.sweep(i?accent:ink,{8,-5},170,463,10,3,5,1);
            q.fill(i?accent:ink,{{-4,-4},{0,3},{9,12},{3,15},{-3,5}});
        }
        break;
    case 19: // Nautilus with a striped shell
        p.sweep(ink,{},36,508,17,3,5,2);
        for(int j=0;j<4;j++)p.rotate(90+j*25.f).bar(accent,{9,0},{13,0},2.6f);
        p.dotAt({},2,accent);
        break;
    case 20:
        eye(p.shrink(.72f),accent,ink);
        for(int j=0;j<8;j++){
            Pen q=p.rotate(j*45.f+22.5f);
            q.bar(ink,{0,-17},{0,-11},2.4f);
            q.dotAt({0,-17},1.7f,ink);
        }
        break;
    case 21:
        for(int j=0;j<10;j++)quill(p.rotate(j*36.f),j%2?accent:ink);
        break;
    case 22:
        for(int i=0;i<2;i++)(i?p:p.mirror()).fill(ink,{{2,1},{10,-9},{17,-8},{12,2},
                                                               {6,7},{3,12}});
        p.diamond(accent,4,17);
        break;
    case 23:
        for(int j=0;j<6;j++){
            Pen q=p.rotate(j*60.f);
            q.fill(j%2?ink:accent,{{-4,-8},{4,-9},{0,-19}});
        }
        p.diamond(ink,6,7);
        break;
    case 24: // Jaws
        for(int i=0;i<2;i++){
            Pen q=p.rotate(180.f*i);
            q.fill(ink,{{-15,-8},{-5,-16},{6,-16},{15,-8},{10,-1},{6,-9},
                        {2,-10},{0,-5},{-3,-10},{-7,-8},{-10,-2}});
        }
        p.star(accent,{},5);
        break;
    case 25:
        p.sweep(ink,{0,6},190,326,17,20,6,1);
        p.bar(accent,{-8,-12},{7,16},3.5f);
        p.star(ink,{8,6},5);
        break;
    case 26:
        p.ring(accent,13,2.4f);
        for(float s:{-1.f,1.f})p.dotAt({10*s,-8*s},4.3f,ink);
        p.star(ink,{},8);
        break;
    case 27: shield(p,ink,accent);break;
    case 28:
        for(int j=0;j<3;j++){
            Pen q=p.rotate(j*60.f);
            q.bar(ink,{0,-11},{0,11},3);
            for(float f:{-1.f,1.f})q.dotAt({0,f*13},3.3f,accent);
        }
        p.star(accent,{},5.5f);
        break;
    case 29:
        p.dotAt({8,-5},8,accent);
        p.sweep(ink,{12,-10},83,179,8,9,2.4f,2.4f);
        p.sweep(ink,{-6,2},10,158,10,11,4,1);
        p.star(accent,{-4,13},5);
        break;
    case 30: // Parallel claw tracks
        for(int j=-1;j<=1;j++){
            Pen q=p.rotate(35).move(j*9,0);
            q.fill(j?ink:accent,{{-2,-12},{3,-15},{1,0},{-4,13}});
        }
        break;
    case 31:
        p.sweep(ink,{2,-2},38,165,12,15,2,6);
        snow(p.move(4,-5).shrink(.58f),accent,ink);
        p.dotAt({-10,-8},3,ink);
        p.dotAt({13,1},2,ink);
        break;
    case 32: // Striped, curling tail
        p.sweep(ink,{0,-6},103,362,15,4,7,4);
        p.sweep(accent,{-6,5},-6,124,6,12,6,2);
        p.sweep(accent,{0,-6},164,182,13,12,7.5f,7);
        p.sweep(accent,{0,-6},242,264,9,8,6,5.5f);
        break;
    }
}

inline void ultimate(const Pen& p,int hero,U ink,U accent){
    switch(hero){
    case 7: // Roadbreaker, converging track treads
        for(int j=0;j<2;j++){
            Pen q=j?p:p.mirror();
            q.fill(ink,{{2,-15},{6,-15},{13,13},{6,14}});
            q.bar(accent,{8,-10},{11,-11},3);
            q.bar(accent,{10,-3},{14,-5},3);
            q.bar(accent,{12,4},{17,2},3);
        }
        return;
    case 10:
        for(int i=0;i<2;i++){
            Pen q=i?p:p.mirror();
            q.fill(ink,{{6,-10},{12,-10},{17,-3},{17,4},{12,10},{6,10},{6,5},{11,5},
                        {13,0},{11,-5},{6,-5}});
            q.bar(accent,{7,-7},{7,-13},4);
        }
        bolt(p.shrink(.55f),accent);
        return;
    case 11: // Redline, vital signs across a blade
        p.fill(ink,{{-18,-1},{-9,-1},{-4,-12},{1,6},{5,-6},{10,-1},{18,-1},{18,2},
                    {8,2},{6,-1},{1,16},{-5,-3},{-7,2},{-18,2}});
        p.sweep(accent,{},197,326,16,16,2,3);
        p.sweep(accent,{},21,159,16,16,2,3);
        return;
    case 12:
        for(int i=0;i<2;i++){
            Pen q=i?p:p.mirror();
            q.fill(ink,{{3,3},{7,-5},{17,-9},{14,-2},{10,0},{16,0},{9,6},{3,7}});
        }
        flame(p.move(0,0).shrink(.66f),accent);
        p.star(ink,{0,13},5);
        return;
    case 13: // Hellgate
        p.sweep(ink,{0,0},180,360,13,13,4,4);
        for(float x:{-13.f,13.f})p.bar(ink,{x,-1},{x,12},4);
        flame(p.move(0,6).shrink(.65f),accent);
        return;
    case 14:
        for(float f:{-1.f,0.f,1.f}){
            Pen q=p.rotate(25).move(f*11,f?0:2);
            q.star(f?ink:accent,{0,6},f?5:8);
            q.bar(f?ink:accent,{0,f?-12.f:-18.f},{0,f?0.f:-3.f},2.4f);
        }
        return;
    case 15: // Rolling thunder
        p.dotAt({0,-6},9,ink);
        p.dotAt({-10,-3},6,ink);
        p.dotAt({10,-3},6,ink);
        bolt(p.move(0,6).shrink(.67f),accent);
        return;
    case 16:
        for(int j=0;j<7;j++)p.rotate(j*360.f/7).bar(ink,{0,-17},{0,-9},4);
        p.ring(ink,10,3);
        p.star(accent,{},8);
        return;
    case 17:
        p.rotate(33).fill(ink,{{0,-19},{3,-13},{4,-6},{17,4},{4,2},{3,9},{8,14},{-8,14},
                               {-3,9},{-4,2},{-17,4},{-4,-6},{-3,-13}});
        p.star(accent,{-11,-8},5);
        p.star(accent,{10,10},5);
        return;
    case 18:
        for(int k=-1;k<=1;k++){
            Pen q=p.move(k*10,k?0:-4);
            q.fill(k?ink:accent,{{-2,13},{-4,2},{-3,-7},{1,-11},{5,-10},{1,-7},
                                 {1,3},{4,12}});
        }
        return;
    case 19:
        for(int j=0;j<4;j++)p.rotate(90.f*j).sweep(j%2?accent:ink,{},0,105,17,5,2,5);
        return;
    case 20:
        for(int j=-1;j<=1;j++)
            eye(p.move(0,j*11).shrink(j?.54f:.8f),j?accent:ink,j?ink:accent);
        return;
    case 21:
        for(int j=-1;j<=1;j++){
            Pen q=p.rotate(j*35.f);
            q.fill(j?ink:accent,{{0,-19},{5,-6},{2,-8},{2,1},{4,5},{2,9},{-2,9},
                                  {-2,-4},{-5,-3}});
        }
        p.bar(ink,{-8,12},{8,12},3);
        return;
    case 22:
        for(int j=-2;j<=2;j++){
            Pen q=p.move(j*7,0);
            float h=17-std::abs(j)*3.f;
            q.fill(j%2?accent:ink,{{0,-h},{3,-3},{-1,h},{-2,2}});
        }
        return;
    case 23:
        for(int j=0;j<6;j++)p.rotate(j*60.f).move(0,-12).diamond(j%2?accent:ink,3.5f,7);
        p.dotAt({},4.7f,ink);
        return;
    case 24: // A rift opens in broken stone
        p.fill(ink,{{-17,2},{-10,-11},{-2,-14},{-7,1},{-4,1},{-12,11}});
        p.fill(ink,{{17,-2},{10,11},{2,14},{7,-1},{4,-1},{12,-11}});
        bolt(p.shrink(.68f),accent);
        return;
    case 25:
        p.fill(ink,{{-12,5},{-14,-3},{-12,-10},{-6,-15},{5,-15},{12,-10},{14,-2},
                    {12,5},{7,8},{7,14},{-7,14},{-7,8}});
        for(int j=0;j<2;j++)(j?p:p.mirror()).fill(accent,{{2,-2},{10,-6},{9,1},{3,3}});
        p.bar(accent,{-3,9},{-3,15},2);
        p.bar(accent,{3,9},{3,15},2);
        return;
    case 26: lantern(p,ink,accent);return;
    case 27: // Visored helm
        p.fill(ink,{{-13,-2},{-10,-11},{0,-16},{10,-11},{13,-2},{0,-6}});
        p.fill(accent,{{-13,1},{0,-2},{13,1},{9,11},{5,8},{7,3},{2,6},
                       {2,16},{-2,16},{-2,6},{-7,3},{-5,8},{-9,11}});
        return;
    case 28:
        for(int i=0;i<2;i++){
            Pen q=i?p:p.mirror();
            q.fill(ink,{{2,6},{8,-8},{14,-9},{17,-1},{11,-4},{10,7}});
            q.dotAt({16,2},2.6f,accent);
        }
        p.fill(accent,{{0,-13},{4,-6},{2,6},{-2,6},{-4,-6}});
        p.dotAt({0,-15},3,ink);
        p.bar(ink,{-10,11},{10,11},4);
        return;
    case 29:
        for(int j=0;j<2;j++){
            Pen q=j?p:p.mirror();
            q.sweep(ink,{},-35,35,16,16,3,3);
            q.sweep(accent,{},-40,40,10,10,3,3);
        }
        p.bar(ink,{0,-13},{0,4},5);
        p.dotAt({0,11},3.7f,ink);
        return;
    case 30:
        heart(p,ink);
        p.sweep(accent,{0,-3},18,342,5,5,3,3);
        p.bar(accent,{5,-4},{-1,9},3);
        return;
    case 31:
        p.sweep(ink,{},90,311,15,15,5,1);
        snow(p.move(5,2).shrink(.65f),accent,ink);
        return;
    case 32:
        yarn(p.shrink(.72f),ink,accent);
        p.sweep(accent,{},-102,108,14,18,2,3);
        p.sweep(ink,{},109,249,14,18,3,2);
        return;
    default: break;
    }

    // Split the two wavefronts at the poles to make space for the crest.
    for(int j=0;j<2;++j){
        Pen q=j?p:p.mirror();
        q.sweep(accent,{},-49,0,17.7f,17.7f,1.2f,3.6f);
        q.sweep(accent,{},0,49,17.7f,17.7f,3.6f,1.2f);
        q.sweep(ink,{},-44,44,12.4f,12.4f,2.6f,2.6f);
    }
    switch(hero){
    case 0:
        p.fill(ink,{{0,-16},{3,-5},{8,0},{3,5},{0,16},{-3,5},{-8,0},{-3,-5}});
        p.star(accent,{},4);
        break;
    case 1:
        for(int k=-1;k<=1;++k){
            const float x=6.f*k,t=k?6.f:13.f;
            p.fill(k?ink:accent,{{x,-t},{x+1.8f,-t+3},{x+1.8f,t},{x-1.8f,t},{x-1.8f,-t+3}});
        }
        break;
    case 2:
        drop(p.shrink(.62f),ink);p.dotAt({-2,4},2.6f,accent);break;
    case 3:
        for(int k=0;k<4;++k)
            p.rotate(k*90.f).fill(ink,{{0,-9},{5,-4},{2,0},{-2,1}});
        p.dotAt({},2.5f,accent);break;
    case 4:
        flame(p.shrink(.54f),ink);
        p.fill(accent,{{-3,7},{1,-2},{4,5},{1,9}});break;
    case 5:
        for(int k=0;k<6;++k)
            p.rotate(k*60.f).fill(ink,{{0,-9},{7.79f,-4.5f},{3.46f,-2},{0,-4}});
        break;
    case 6:
        p.star(ink,{},9);
        p.star(accent,{0,-12},3);p.star(accent,{0,12},3);break;
    case 8:
        p.sweep(ink,{},-58,238,5.9f,5.9f,3.2f,3.2f);
        p.star(accent,{0,-5},4.5f);break;
    case 9:
        bolt(p.shrink(.60f),ink);break;
    }
}
// Shared class powers, all variants within a class use identical geometry.
inline void trait(const Pen& p,int cls,U ink,U accent){
    switch(cls){
    case 0: // Titan surge, dorsal spikes flanking a bolt
        bolt(p.shrink(.83f),accent);
        for(int i=0;i<2;i++){
            Pen q=i?p:p.mirror();
            q.fill(ink,{{8,7},{14,3},{19,-5},{18,5},{11,12},{4,16}});
            q.fill(ink,{{10,-5},{15,-13},{15,-5},{11,-2}});
        }
        break;
    case 1: // Dread call, staring eye and grasping tendrils
        eye(p.move(0,-7).shrink(.78f),ink,accent);
        for(float x:{-1.f,1.f}){
            Pen q=x<0?p:p.mirror();
            q.sweep(ink,{10,8},172,4,6,3,4,1);
        }
        p.diamond(accent,2.8f,8);
        p.dotAt({0,12},2.9f,accent);
        break;
    case 2: // Overclock, speedometer
        p.sweep(ink,{0,1},140,400,15,15,4,4);
        for(int i=-2;i<=2;i++)p.rotate(i*46.f).bar(ink,{0,-10},{0,-7},2.6f);
        p.dotAt({0,1},3.9f,accent);
        p.fill(accent,{{-2,-1},{12,-11},{2,4}});
        p.bar(accent,{-6,12},{6,12},3);
        break;
    case 3: // Second sun, healing light
        for(int i=0;i<8;i++)p.rotate(i*45.f).fill(accent,{{-3,-12},{0,-19},{3,-12}});
        for(int i=0;i<2;i++)p.rotate(i*90.f).bar(ink,{0,-9},{0,9},6);
        break;
    case 4: // Bulwark, armored shield
        shield(p,accent,ink);
        p.fill(ink,{{-7,-7},{0,-10},{7,-7},{7,-1},{0,-5},{-7,-1}});
        break;
    case 5: // Veil, suppressed sight
        eye(p,ink,accent);
        p.rotate(38).bar(accent,{0,-19},{0,19},4);
        break;
    case 6: // Phase walk, a wraith crossing a perforated wall
        p.fill(ink,{{-15,10},{-15,-3},{-11,-10},{-6,-12},{-3,-11},{-3,8},
                    {-7,5},{-10,11},{-12,6}});
        p.dotAt({-9,-4},2.3f,accent);
        for(int j=-1;j<=1;j++)p.bar(accent,{1,j*11.f-4},{1,j*11.f+4},3);
        arrow(p.move(7,0).rotate(90).shrink(.69f),ink);
        break;
    case 7: // Zoomies, speed trails and a paw
        paw(p.move(6,0).rotate(26).shrink(.74f),ink,accent);
        for(float y:{-7.f,0.f,7.f})p.bar(ink,{-18+std::abs(y)*.5f,y},{-8,y},2.5f);
        break;
    }
}

} // namespace skill_art

inline void skillIcon(UI& u,int model,int slot,float x,float y,float r,U color,U accent){
    if(r<=0||model<0||model>=heroCount||slot<0||slot>3)return;
    skill_art::Pen p{u,x,y,r/20.f};
    if(slot==0)skill_art::primary(p,model,color,accent);
    else if(slot==1)skill_art::secondary(p,model,color,accent);
    else if(slot==2)skill_art::ultimate(p,model,color,accent);
    else skill_art::trait(p,roster[model].classId,color,accent);
}
