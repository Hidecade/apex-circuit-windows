#pragma once
#include <algorithm>
#include <cmath>
namespace apex {
// Event envelope shared by wheel FFB and controller rumble, separate from camera shake.
struct CollisionFeedback {
    double remaining=0,duration=0,amplitude=0;unsigned serial=0;bool wasCrashing=false;
    void clear(){remaining=duration=amplitude=0;wasCrashing=false;serial++;}
    double level()const{return duration>0?amplitude*std::clamp(remaining/(duration*.75),0.,1.):0;}
    void trigger(double strength,double seconds){
        double current=level();amplitude=std::max(current,std::clamp(strength,0.,1.));
        remaining=duration=std::max(remaining,seconds);serial++;
    }
    void contact(double strength,double gain=1){
        if(std::isfinite(strength)&&strength>0&&std::isfinite(gain)&&gain>0){
            gain=std::clamp(gain,0.,1.);
            trigger((.20+.6*std::clamp(strength,0.,1.))*gain,gain==1?.18:.06+.12*std::sqrt(gain));
        }
    }
    void tick(double dt,bool crashing){
        if(std::isfinite(dt)&&dt>0)remaining=std::max(0.,remaining-dt);
        if(crashing&&!wasCrashing)trigger(1.,.60);
        wasCrashing=crashing;
    }
};
}
