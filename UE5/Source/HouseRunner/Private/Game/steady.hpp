#pragma once
#include <algorithm>
#include <cmath>

// Math for the simulation. The C++ standard leaves the last bit of sin, cos,
// atan2, exp and hypot to each platform's library. One differing bit is enough
// to send a Survival run another way. These use only operations that IEEE 754
// rounds exactly (+ - * / and sqrt) in double precision, then round to float,
// so one seed plays out alike on Windows, Linux and macOS.
//
// Arguments are finite game values: seconds, radians and metres. Rendering,
// menus and sound can keep using the standard library.
namespace steady {
inline constexpr double halfPi=1.5707963267948966;

namespace detail {
// Series for |r| <= pi/4. The first omitted term is below 3e-14.
inline double sine(double r){
    const double q=r*r;
    return r*(1+q*(-1./6+q*(1./120+q*(-1./5040+q*(1./362880+q*(-1./39916800+q*(1./6227020800.)))))));
}
inline double cosine(double r){
    const double q=r*r;
    return 1+q*(-1./2+q*(1./24+q*(-1./720+q*(1./40320+q*(-1./3628800+q*(1./479001600.+q*(-1./87178291200.)))))));
}
// Angle as a quarter turn count and a remainder. The two parts of pi/2 keep
// the product exact for the turn counts a run can reach.
inline double quarter(double x,int& turn){
    const double n=std::floor(x*(1/halfPi)+.5);
    turn=int(n-4*std::floor(n*.25));
    return (x-n*1.5707963109016418)-n*1.5893254773528197e-8;
}
}

inline float sin(float x){
    int turn;
    const double r=detail::quarter(x,turn),s=turn&1?detail::cosine(r):detail::sine(r);
    return float(turn&2?-s:s);
}
inline float cos(float x){
    int turn;
    const double r=detail::quarter(x,turn),c=turn&1?detail::sine(r):detail::cosine(r);
    return float(turn==1||turn==2?-c:c);
}
inline float exp(float x){
    if(x<-110)return 0;
    constexpr double ln2=.6931471805599453;
    const double n=std::floor(std::min(x,200.f)*(1/ln2)+.5),r=std::min(x,200.f)-n*ln2;
    double sum=1;
    for(int k=12;k>0;--k)sum=1+sum*r/k;
    return float(std::ldexp(sum,int(n)));
}
inline float atan2(float y,float x){
    const double ay=std::abs(double(y)),ax=std::abs(double(x)),high=std::max(ax,ay);
    double angle=0;
    if(high>0){
        double t=std::min(ax,ay)/high;
        // Shift the upper half towards zero, where the series converges fast.
        const bool shift=t>.41421356;
        if(shift)t=(t-1)/(t+1);
        const double q=t*t;
        double sum=0;
        for(int k=27;k>0;k-=2)sum=1./k-q*sum;
        angle=t*sum+(shift?halfPi*.5:0);
        if(ay>ax)angle=halfPi-angle;
    }
    if(std::signbit(x))angle=2*halfPi-angle;
    return float(std::signbit(y)?-angle:angle);
}
inline float hypot(float x,float y){
    return float(std::sqrt(double(x)*x+double(y)*y));
}
}
