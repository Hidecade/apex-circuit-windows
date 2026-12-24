#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include "BackgroundMusic.h"
namespace apex {
// Recorded original calls synchronized to displayed numbers; electronic fallback.
struct CountdownAudio {
 int previous=0,lastCue=-1,serial=0;std::array<double,3> phases{};int remaining=0,duration=1;
 std::array<MusicTrack,4> clips;bool loaded=false;double duck=0;
 bool load(const std::filesystem::path&root,std::string&error){
  std::array<MusicTrack,4>next;const char*names[]={"countdown_go.wav","countdown_1.wav","countdown_2.wav","countdown_3.wav"};
  for(int i=0;i<4;i++)if(!next[i].read(root/names[i])||next[i].frames()<128){error="Invalid countdown voice: "+(root/names[i]).string();return false;}
  clips=std::move(next);loaded=true;clear();error.clear();return true;
 }
 void clear(){previous=0;lastCue=-1;serial=0;phases={};remaining=0;duration=1;duck=0;}
 double musicGain()const{return 1-.6*duck;}
 static constexpr double sampleRate=22050;
 static int stage(double seconds){return std::clamp(int(std::ceil(seconds-1e-9)),1,3);}
 int observe(bool countdown,bool racing,double seconds,bool audible){
  if(!audible)return -1;
  int cue=-1;
  if(countdown){int number=stage(seconds);if(previous!=1||lastCue!=number)cue=number;previous=1;}
  else {if(racing&&previous==1)cue=0;previous=racing?2:0;if(!racing){lastCue=-1;remaining=0;}}
  if(cue>=0){lastCue=cue;phases={};duration=remaining=loaded?int(clips[cue].frames()):int(sampleRate*(cue==0?.36:.17));serial++;}
  return cue;
 }
 double sample(bool audible){
  if(!audible)return 0;
  if(loaded){
   duck+=((remaining>0?1.:0.)-duck)*(remaining>0?.003:.0002);
   if(remaining<=0)return 0;
   size_t frame=size_t(duration-remaining--);const auto&pcm=clips[lastCue].pcm;
   return (pcm[frame*2]+double(pcm[frame*2+1]))/65536.;
  }
  if(remaining<=0)return 0;
  double elapsed=(duration-remaining)/sampleRate,tail=remaining/sampleRate;
  double envelope=std::min(1.,elapsed/.008)*std::min(1.,tail/.045);
  // C major triad (C/E/G); GO rises one octave. Equal-level sum keeps headroom.
  constexpr std::array<double,3> notes{{523.2511306011972,659.2551138257398,783.9908719634985}};
  double value=0;
  for(size_t i=0;i<phases.size();i++){
   value+=std::sin(phases[i])/3;
   phases[i]+=6.2831853071795864769*notes[i]*(lastCue==0?2:1)/sampleRate;
   phases[i]=std::fmod(phases[i],6.2831853071795864769);
  }
  remaining--;return value*envelope*.65;
 }
};
}
