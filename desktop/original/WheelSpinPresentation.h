#pragma once
#include "ApexCircuit.h"
namespace apex {
// Scale only the presented rotation. Apply the scale to unwrapped increments
// so transitions across a full turn remain continuous.
struct WheelSpinPresentation {
 static constexpr double speedScale=3.60;
 struct Phase {double source=0,shown=0;int kind=-1;bool ready=false;};
 std::array<Phase,20> phases{};
 void clear(){phases={};}
 double sample(int car,int kind,double source){
  auto&p=phases.at(std::clamp(car,0,19));if(!std::isfinite(source))return p.shown;
  if(!p.ready||p.kind!=kind){p={source,angle(source*speedScale),kind,true};return p.shown;}
  p.shown=angle(p.shown+angle(source-p.source)*speedScale);p.source=source;return p.shown;
 }
};
}
