#pragma once
#include <array>
#include <algorithm>
#include <cmath>
namespace apex {
// Presentation-only free revving; never writes vehicle RPM, speed or physics.
struct PrestartEngineAudio {
 std::array<double,4> rpm{2400,2400,2400,2400};double blend=0;
 void clear(){rpm={2400,2400,2400,2400};blend=0;}
 void tick(bool countdown,bool racing,bool audible,const std::array<double,4>&gas,double dt){
  if(!audible||(!countdown&&!racing)){clear();return;}
  dt=std::isfinite(dt)?std::clamp(dt,0.,.1):0;
  if(countdown){blend=1;for(int p=0;p<4;p++){double pedal=std::isfinite(gas[p])?std::clamp(gas[p],0.,1.):0;double target=2400+10600*std::pow(pedal,.8);double tau=target>rpm[p]?.12:.28;rpm[p]+=(target-rpm[p])*(-std::expm1(-dt/tau));}}
  else {blend*=std::exp(-dt/.18);if(blend<.0001)blend=0;}
 }
 double selectedRPM(int player,double actual)const{return actual+(rpm[player&3]-actual)*blend;}
};
}
