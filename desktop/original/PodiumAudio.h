#pragma once
#include "BackgroundMusic.h"
namespace apex {
// Supplied original stereo crowd/fireworks, driven by the ceremony timeline.
struct PodiumAudio {
 MusicTrack crowd,fireworks,camera;bool loaded=false,active=false;double time=0,observed=0,gain=0,duck=0;
 static constexpr double rate=22050;
 static constexpr std::array<double,16> shutterTimes{{1.8,4.4,4.64,4.91,5.7,5.96,6.23,6.9,7.15,7.42,7.7,10.2,12.7,15.0,17.4,19.0}};
 static double flash(double seconds){double out=0;for(double t:shutterTimes){double age=seconds-t;if(age>=0&&age<.15)out=std::max(out,ease(age/.012)*(1-ease((age-.02)/.13)));}return out;}
 bool load(const std::filesystem::path&root,std::string&error){
  PodiumAudio next;if(!next.crowd.read(root/"podium_crowd.wav")||!next.fireworks.read(root/"podium_fireworks.wav")||next.crowd.frames()<22050||next.fireworks.frames()<128||!next.camera.read(root/"podium_camera.wav")||next.camera.frames()<128){error="Invalid podium crowd/fireworks audio";return false;}
  next.loaded=true;*this=std::move(next);error.clear();return true;
 }
 void clear(){active=false;time=observed=gain=duck=0;}
 void observe(bool enabled,double seconds){
  enabled=enabled&&loaded&&std::isfinite(seconds)&&seconds>=0;
  if(enabled){
   // Several audio blocks may be filled for one simulation frame. Never rewind
   // to the same visual timestamp on every block; only correct a large drift.
   if(!active||seconds<observed-.1){gain=duck=0;time=seconds;}
   else if(seconds>time+.20)time=seconds;
   observed=seconds;
  }
  active=enabled;
 }
 static double ease(double x){x=std::clamp(x,0.,1.);return x*x*(3-2*x);}
 static double dip(double age){if(age<0||age>=1.9)return 0;if(age<.06)return ease(age/.06);if(age<.65)return 1;return 1-ease((age-.65)/1.25);}
 double musicGain()const{return 1-.7*duck;}
 std::array<double,2> sample(bool audible=true){
  if(!audible||!loaded)return {};
  double target=active?std::max(dip(time),dip(time-9.5)):0;duck+=(target-duck)*(target>duck?.003:.00025);
  gain+=((active?1.:0.)-gain)*(active?.002:.004);std::array<double,2>out{};
  if(gain>.00001){
   const size_t n=crowd.frames(),fade=std::min<size_t>(11025,n/4),period=n-fade;double at=std::fmod(time*rate,double(period));size_t a=size_t(at);double envelope=ease(time/.5)*ease((22-time)/2.);
   for(int c=0;c<2;c++){
    double bed=crowd.pcm[a*2+c];if(time*rate>=period&&a<fade){double u=ease(double(a)/fade);bed=crowd.pcm[(period+a)*2+c]*(1-u)+bed*u;}out[c]=bed/32768.*2.0*envelope;
    for(double start:{.5,9.5}){double age=time-start;if(age>=0&&age*rate<fireworks.frames()){size_t index=size_t(age*rate);out[c]+=fireworks.pcm[index*2+c]/32768.*1.5;}}
    for(double start:shutterTimes){double age=time-start;if(age>=0&&age*rate<camera.frames()){size_t index=size_t(age*rate);out[c]+=camera.pcm[index*2+c]/32768.*1.25;}}
    out[c]*=gain;
   }
  }
  time+=1/rate;return out;
 }
};
}
