#include "render.hpp"
#include "roster.hpp"

void Renderer::portrait(const Beast& actor,int model,float yaw,int width,int height,bool floating){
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
    portraitRig.set("eye",eye);portraitRig.mat("basis",right,up,forward);
    portraitRig.set("projection",projection);portraitFocal=focal;
}
