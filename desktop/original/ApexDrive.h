#pragma once
#include <algorithm>
#include <cmath>

namespace apex::drive {
// SI units. Tractive effort rolls off with road speed while air drag rises.
// At full pedal the two curves intersect at the gearing design speed.
struct Output { double thrust, drag; };
template<class Telemetry>
inline Output power(Telemetry& dash,double velocity,double ratio,double gas,double brake,
                    bool manual,int shift,double tow,double dt){
    constexpr double redline=16500;
    constexpr double ranges[]={29,42,54,65,75,84,94};
    const double design=91.*ratio*(manual?1.01:1.);
    auto rpm=[&](int g){return redline*velocity/(ranges[g]*ratio);};
    int gear=std::clamp(dash.gear,0,6);
    if(manual){
        int next=std::clamp(gear+shift,0,6);
        if(next>gear||rpm(next)<18000)gear=next;
    }else{
        while(gear<6&&rpm(gear)>15500)++gear;
        while(gear>0&&rpm(gear-1)<13900)--gear;
    }
    dash.gear=gear;
    dash.rpm=int(std::clamp(rpm(gear),1800.,18000.));
    dash.displayRPM+=int((dash.rpm-dash.displayRPM)*(1-std::exp(-dt*18)));
    const double x=velocity/design,x2=x*x;
    const double coupling=gear==0?1.:std::clamp(rpm(gear)/9000.,.2,1.);
    double power=std::max(0.,17.2-10.*x2*x2);
    if(manual&&gear<6)power*=std::clamp((18000.-rpm(gear))/1200.,0.,1.);
    return {gas*coupling*power-brake*26.9,.32+6.88*x2*(1.-.18*tow)};
}
inline double wheelTravel(double speed,double dt){return speed*dt/.335;}
// Independent tyre response. Keep rear cornering stiffness high during
// throttle transitions. Speed in m/s, grip in m/s^2 and steering in radians.
inline constexpr double frontStiffness=13,rearStiffness=22.5;
inline double lateralGrip(double speed){
    // Extra cornering reserve at medium speeds, fading out on fast straights.
    const double x=(speed-49.)/31.;
    const double reserve=std::max(0.,1.-x*x);
    return (46.+.004*speed*speed)*(1.+.24*reserve*reserve-.20*std::clamp((speed-67.)/15.,0.,1.));
}
inline double lock(double speed){return .105+.335/(1+speed*speed/170)+.065*std::clamp((speed-40)/36.,0.,1.);}
}
