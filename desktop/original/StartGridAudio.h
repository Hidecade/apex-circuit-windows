#pragma once
#include "TrafficAudio.h"
namespace apex {
// APEX sound presentation only: surround the stationary grid with idle and independently timed throttle blips.
struct StartGridAudio {
    double blend=0,elapsed=0;
    void clear(){blend=elapsed=0;}
    void tick(bool countdown,double seconds){
        seconds=std::clamp(seconds,0.,1.);
        if(countdown||blend>0)elapsed+=seconds;
        blend=countdown?std::min(1.,blend+seconds/.12):std::max(0.,blend-seconds/.45);
    }
    int sourceLimit()const{return blend>0?15:4;}
    TrafficSpatial spatial(Vec relative,Vec velocity,double yaw,int nearestRank)const{
        auto out=trafficSpatial(relative,velocity,yaw);
        double d=length(relative);if(d>105)return {};
        double ordinary=1/(1+std::pow(d/18.,2)),grid=1/(1+std::pow(d/32.,2));
        double scale=((1-blend)*ordinary+blend*grid)/ordinary;
        if(nearestRank>=4)scale*=blend;
        out.left*=scale;out.right*=scale;out.air*=1-blend;return out;
    }
    double rev(int index)const{
        int style=index*7%5;if(style==0)return 0; // Some drivers remain at idle.
        double period=style==2?1.15:style==3?2.6:1.8+(index%3)*.27;
        double phase=elapsed/period+index*.61803398875;
        double wave=.5-.5*std::cos(2*pi*phase);
        return std::pow(wave,style==2?4.:style==3?.8:2.);
    }
    double rpm(int index,int kind,double drivingRPM)const{
        double idle=2500+(kind%3)*110+(index*137%360)+70*std::sin(elapsed*1.7+index*2.4);
        double ceiling=6500+(index%4)*1500;
        return drivingRPM*(1-blend)+(idle+(ceiling-idle)*rev(index))*blend;
    }
    double throttle(int index,double driving)const{return driving*(1-blend)+(.16+.68*rev(index))*blend;}
    double gain(double speechDuck)const{return (1+.35*blend)*(1-.15*speechDuck*blend);}
};
}
