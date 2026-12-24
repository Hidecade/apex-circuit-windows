#pragma once
#include <cmath>
namespace apex {
// Presentation only. Heading is motion relative to the course tangent, not
// body heading (which also contains slip), and speed is a positive magnitude.
class ReverseWarning {
    double lastClock=-1,badTime=0;
public:
    void clear(){lastClock=-1;badTime=0;}
    bool observe(double clock,bool enabled,double speed,double motionHeading){
        if(!enabled||!std::isfinite(clock)||!std::isfinite(speed)||!std::isfinite(motionHeading)){clear();return false;}
        if(lastClock<0||clock<lastClock||clock-lastClock>1.){lastClock=clock;badTime=0;return false;}
        double dt=clock-lastClock;lastClock=clock;
        if(speed*std::cos(motionHeading)<-1.)badTime+=dt;
        else badTime=0;
        return badTime>=.35-1e-9;
    }
};
}
