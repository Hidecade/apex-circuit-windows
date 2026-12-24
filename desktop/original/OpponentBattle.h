#pragma once
#include <algorithm>
#include <cmath>
namespace apex {
// APEX race direction requested 2026-11-03, separate from decoded ROM logic.
struct OpponentBattle {
    int side=0;
    double offset=0,paceBlend=0,worldScale=1,curvePace=1;
    double update(double gap,double dt,bool active,double engagement=1,double rankOffset=0,double encounterWeight=1){
        double desired=0;
        if(active){
            if(!side)side=gap<0?-1:1;
            else if(side<0&&gap>18)side=1;
            else if(side>0&&gap< -18)side=-1;
            double distance=std::clamp(std::abs(gap)/240.,0.,1.);
            double encounter=side<0?.05:-(.02+.02*distance);
            desired=(rankOffset*(1-encounterWeight)+encounter*encounterWeight)*engagement;
        }else side=0;
        double change=(desired-offset)*(1-std::exp(-dt/4.));
        offset+=std::clamp(change,-.02*dt,.02*dt);
        offset=std::clamp(offset,-.04,.05);
        return 1+offset;
    }
    double converge(double target,double dt){
        paceBlend+=(std::clamp(target,0.,1.)-paceBlend)*(1-std::exp(-dt/8.));
        return std::clamp(paceBlend,0.,1.);
    }
};
}
