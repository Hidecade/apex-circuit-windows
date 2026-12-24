#pragma once
#include "ApexCircuit.h"
namespace apex {
struct TrafficSpatial {double left=0,right=0,pitch=1,air=0;};
inline TrafficSpatial trafficSpatial(Vec relative,Vec relativeVelocity,double listenerYaw){
    double distance=length(relative);if(distance>105)return {};
    double lateral=relative.x*std::cos(listenerYaw)-relative.z*std::sin(listenerYaw);
    // Game presentation: keep left/right identity even ahead or behind.
    // Smoothly reach full pan at a two-metre lateral offset; constant power.
    double pan=std::sin(clamp(lateral/2.,-1,1)*pi*.5);
    double attenuation=1/(1+std::pow(distance/18.,2));
    double radial=(relativeVelocity.x*relative.x+relativeVelocity.z*relative.z)/std::max(3.,distance);
    double pitch=clamp(343./(343.+radial),.78,1.28);
    return {std::sqrt((1-pan)*.5)*attenuation,std::sqrt((1+pan)*.5)*attenuation,pitch,
        clamp(length(relativeVelocity)/45.,0,1)*attenuation};
}
inline short audioPCM(double value){
    // Smooth peak limiter, leaving normal levels unchanged.
    double x=value/32768.,a=std::abs(x);if(a>.85)x=std::copysign(.85+.149*std::tanh((a-.85)/.149),x);
    return short(clamp(x*32768.,-32760,32760));
}
}
