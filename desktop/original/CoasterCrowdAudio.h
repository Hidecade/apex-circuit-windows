#pragma once
#include "ApexCircuit.h"
namespace apex {
// Original voiced/formant crowd synthesis; no external recordings or ROM audio.
struct CoasterCrowdAudio {
 struct Band {
  double b0=0,b2=0,a1=0,a2=0,z1=0,z2=0;
  void tune(double hz,double width){double w=2*pi*hz/22050,alpha=std::sin(w)*width/(2*hz),a0=1+alpha;b0=alpha/a0;b2=-b0;a1=-2*std::cos(w)/a0;a2=(1-alpha)/a0;}
  double sample(double x){double y=b0*x+z1;z1=-a1*y+z2;z2=b2*x-a2*y;return y;}
 };
 struct Voice {double phase=0;uint32_t noise=1;std::array<Band,3> bands;};
 std::array<Voice,4> voices{};double time=0,targetActivity=0,activity=0,targetLeft=0,targetRight=0,left=0,right=0;
 CoasterCrowdAudio(){clear();}
 void clear(){time=activity=targetActivity=left=right=targetLeft=targetRight=0;for(size_t i=0;i<voices.size();i++){voices[i]=Voice{};voices[i].phase=i*.173;voices[i].noise=uint32_t(1234+i*7919);voices[i].bands[0].tune(780+i*55,230);voices[i].bands[1].tune(1350+i*75,330);voices[i].bands[2].tune(2650+i*80,520);}}
 static std::array<double,2> spatial(Vec relative,double yaw){
  double d=length(relative);if(d>=140)return {};
  double lateral=relative.x*std::cos(yaw)-relative.z*std::sin(yaw),along=relative.x*std::sin(yaw)+relative.z*std::cos(yaw);
  double pan=clamp(std::atan2(lateral,10+std::abs(along)*.3),-1,1),fade=clamp((140-d)/45,0,1);fade=fade*fade*(3-2*fade);
  double gain=fade/(1+std::pow(d/38,2));return {std::sqrt((1-pan)*.5)*gain,std::sqrt((1+pan)*.5)*gain};
 }
 void target(double excitement,double l,double r){targetActivity=clamp(.18+.82*excitement,0,1);targetLeft=l;targetRight=r;}
 std::array<double,2> sample(bool enabled){
  if(!enabled)return {};
  constexpr double dt=1./22050;time+=dt;activity+=(targetActivity-activity)*.001;left+=(targetLeft-left)*.0015;right+=(targetRight-right)*.0015;double mix=0;
  for(size_t i=0;i<voices.size();i++){
   auto&v=voices[i];double cycle=std::fmod(time+i*.79,3.3+i*.21),duration=1.15+i*.19,age=cycle/duration;
   double env=age<1?std::pow(std::sin(pi*age),2):0;double pitch=(280+i*82)*(1+.20*std::sin(age*pi)+.055*std::sin(time*2*pi*(5.1+i*.2))+.13*activity);
   v.phase+=pitch*dt;v.phase-=std::floor(v.phase);double pulse=0;for(int h=1;h<=12;h++)pulse+=std::sin(2*pi*h*v.phase)/h;
   v.noise=v.noise*1664525u+1013904223u;double breath=(double(v.noise>>8)/8388607.5-1)*.12;
   double voiced=v.bands[0].sample(pulse+breath)+v.bands[1].sample(pulse+breath)*.75+v.bands[2].sample(pulse+breath)*.35;
   mix+=voiced*env*(.40+.60*activity);
  }
  mix=std::tanh(mix*1.25)*.85;return {mix*left,mix*right};
 }
};
}
