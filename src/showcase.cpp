#include "render.hpp"
#include "roster.hpp"

using namespace GL;

void Renderer::portrait(const Beast& actor,int model,float yaw,int width,int height,bool floating){
    if(!portraitRig.id) portraitRig.load("beast.vert","showcase.frag");
    if(!studio.id) studio.load("fullscreen.vert","studio.frag");
    glActiveTexture(Tex0);
    int res=std::clamp(height*4/3,480,1080);
    gallery.resize(res,res,true);
    gallery.use();
    glDisable(Blend);
    glEnable(Test);
    glDepthMask(true);
    glEnable(Cull);
    // Fixed framing avoids breathing-induced zoom. Pull back on the two long
    // tails as they swing into profile and shift the subject to keep both ends.
    const V Z{0,0,1}, accent=roster[model].accent;
    const float side=std::sin(yaw), tilt=model>=15&&model<=17?.32f:model>=29?.215f:.114f;
    const V forward=unit(V{-side,-std::cos(yaw),-tilt});
    const V right=unit(cross(forward,Z)), up=cross(right,forward);
    const float tail=(model==0||model==4)?clamp((std::abs(side)-.45f)/.55f,0,1):0;
    const float reveal=tail*tail*(3-2*tail);
    constexpr float heights[]={11.5f,11.5f,12.2f,11.6f,12.1f,11.1f,12.1f,9.7f,11.6f,12.8f,
      9,11.5f,12.1f,9,11.8f,7.4f,8.3f,8.4f,11.4f,10.6f,11.8f,
      12.3f,9.5f,12,10,12,11.8f,11.6f,11.8f,8.2f,9.4f,10.4f,9.4f};
    const float heightMM=heights[model];
    const V center=actor.root+Z*(heightMM*.000475f-.00135f*actor.flight)-right*(side*.00335f*reveal);
    const V eye=center-forward*.044f;
    float focal=.044f/(heightMM*.000617f+.0021f*reveal+(model==8?.00053f:0.f));
    // Open the lens only when an extended attack or a moving tail would
    // cross the outer margin. Test the support of each ellipsoid against
    // four frustum planes, including perspective foreshortening.
    constexpr float airWidth[]={.82f,.79f,.66f,.77f,.60f,.81f,.80f,.78f,.83f,.73f,
      .83f,.83f,.68f,.83f,.68f,.83f,.83f,.68f,.83f,.83f,.68f,
      .88f,.88f,.88f,.88f,.88f,.88f,.88f,.88f,.88f,.88f,.88f,.88f};
    static_assert(std::size(airWidth)==heroCount&&std::size(heights)==heroCount);
    focal*=1.f-actor.flight*(1.f-airWidth[model]);
    float limit=focal;
    for(V axis:{right,-right,up,-up}){
        V plane=axis*focal-forward*.94f;
        for(const auto& part:actor.parts){
            V d=part.center-eye;
            float support=len({dot(plane,part.ax),dot(plane,part.ay),dot(plane,part.az)});
            float e=dot(d,plane)+support;
            if(e>0) limit=std::min(limit,focal/(1.f+e/(.94f*dot(d,forward))));
        }
    }
    focal=limit;
    // Perspective depth from 15 mm to 75 mm. Reuse the same depth range for
    // the key light camera and the viewing camera.
    const Four projection{{focal,focal,1.5f},-.0375f};
    const V keyDir=unit(right*(-.79f)+up*.98f-forward*.82f);
    const V keyRight=unit(cross(-keyDir,Z)),keyUp=cross(keyRight,-keyDir);
    const V keyEye=actor.root+Z*.0058f+keyDir*.044f;
    const Four keyProj{{3.49f,3.49f,1.5f},-.0375f};

    // Temporarily use color 0 as a shadow map. Detach every image before
    // sampling it, so that the GL 3.3 draw calls never read a bound attachment.
    auto attach=[](U slot,U tex){glFramebufferTexture2D(Frame,slot,Tex,tex,0);};
    glDrawBuffers(1,&Color0);
    glClearColor(1,1,1,1);
    glClear(0x4100);
    auto& s=portraitRig;
    s.use();
    s.set("root",actor.root); s.mat("body",actor.right,actor.forward,actor.up);
    s.set("actorScale",1.f); s.set("accent",accent);
    s.bind("grain",grain,0); s.bind("keyMap",0,1);
    s.set("lightPass",1); s.set("eye",keyEye);
    s.mat("basis",keyRight,keyUp,-keyDir); s.set("projection",keyProj);
    beast.draw(actor.parts);

    // Keep the default read buffer (COLOR_ATTACHMENT0) valid on older GL 3.3.
    attach(Color0+1,0);
    attach(Color0,gallery.tex[1]);
    glClearColor(0,0,0,0);
    glClear(0x4100);
    s.set("lightPass",0); s.set("eye",eye);
    s.mat("basis",right,up,forward); s.set("projection",projection);
    s.set("keyEye",keyEye); s.mat("keyFrame",keyRight,keyUp,-keyDir);
    s.set("keyProj",keyProj); s.bind("keyMap",gallery.tex[0],1);
    beast.draw(actor.parts);

    glDisable(Cull); glDisable(Test);
    glBindVertexArray(empty);
    attach(Color0,gallery.tex[0]); attach(DepthAttachment,0);
    studio.use();
    studio.bind("paint",gallery.tex[1],0); studio.bind("depthMap",gallery.tex[2],1);
    studio.set("eye",eye); studio.set("root",actor.root); studio.set("accent",accent);
    studio.mat("basis",right,up,forward); studio.set("focal",focal);
    portraitFocal=focal;
    studio.set("boxRadius",boxRadius);studio.set("floating",floating?1:0);
    glUniform3fv(studio.loc("feet[0]"),6,&actor.feet[0].x);
    glDrawArrays(Tri,0,3);
    attach(Color0+1,gallery.tex[1]); attach(DepthAttachment,gallery.tex[2]);
    glBindFramebuffer(Frame,0); glViewport(0,0,width,height);
    glActiveTexture(Tex0);
}
