#pragma once
#include <algorithm>
#include <cmath>
namespace apex {
// Time-based digital-to-analogue input adapter; vehicle/ROM steering is unchanged.
struct KeyboardSteering {
 double value=0;
 static constexpr double pressSeconds=.24,releaseSeconds=.12;
 double tick(double target,double dt){
  target=std::clamp(target,-1.,1.);dt=std::max(0.,dt);
  if(value*target<0){double time=std::abs(value)*releaseSeconds;
   if(dt<time){value+=(value>0?-1:1)*dt/releaseSeconds;return value;}
   value=0;dt-=time;
  }
  double distance=dt/(target==0?releaseSeconds:pressSeconds);
  value+=std::clamp(target-value,-distance,distance);return value;
 }
 void reset(){value=0;}
};
}
