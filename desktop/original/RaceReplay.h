#pragma once
#include "ApexCircuit.h"
namespace apex {
// Presentation recording, never a second physics simulation. 30 Hz poses are
// interpolated at render speed. At most 12 minutes, thinning older long runs
// evenly instead of dropping the beginning of the race.
struct ReplayPose {
 float s,d,speed,heading,slip,roll,pitch,driftYaw,visualYaw,visualPitch,visualRoll;
 float crashHeight,crestLift,roughness,wheelAngle,tireAngle,throttle,rpm,demand;
 int kind=0,crash=0;CarDamage damage{};
 static ReplayPose from(const Car&c){return {float(c.s),float(c.d),float(c.speed),float(c.heading),float(c.slip),float(c.roll),float(c.pitch),float(c.driftYaw),float(c.visualYaw),float(c.visualPitch),float(c.visualRoll),float(c.crashHeight),float(c.crestLift),float(c.roughness),float(c.wheelAngle),float(c.tireAngle),float(c.throttle),float(c.vrState.displayRPM),float(c.vrState.demand),c.kind,c.vrState.crashRemaining,c.damage};}
 Car car()const{Car c;c.s=s;c.d=d;c.speed=speed;c.heading=heading;c.slip=slip;c.roll=roll;c.pitch=pitch;c.driftYaw=driftYaw;c.visualYaw=visualYaw;c.visualPitch=visualPitch;c.visualRoll=visualRoll;c.crashHeight=crashHeight;c.crestLift=crestLift;c.roughness=roughness;c.wheelAngle=wheelAngle;c.tireAngle=tireAngle;c.throttle=throttle;c.kind=kind;c.vrState.displayRPM=rpm;c.vrState.demand=demand;c.vrState.crashRemaining=crash;c.damage=damage;return c;}
};
struct RaceReplay {
 struct Frame {double at=0;std::array<ReplayPose,16> cars;float pitElapsed=0,pitApproach=0;bool pit=false;};
 static constexpr size_t maxFrames=30*60*12;
 // Reserve ten seconds at a time. Adding a page never copies earlier poses.
 // Thinning at the 12-minute limit reuses the pages already allocated.
 struct FrameStore {
  static constexpr size_t pageSize=30*10;
  std::vector<std::vector<Frame>> pages;
  size_t count=0;
  void clear(){pages.clear();count=0;}
  size_t size()const{return count;}
  bool empty()const{return count==0;}
  size_t capacity()const{
   size_t total=0;for(const auto&page:pages)total+=page.capacity();
   return total;
  }
  const Frame& operator[](size_t i)const{return pages[i/pageSize][i%pageSize];}
  const Frame& front()const{return (*this)[0];}
  const Frame& back()const{return (*this)[count-1];}
  void push_back(const Frame&frame){
   size_t index=count/pageSize;
   if(index==pages.size())pages.emplace_back().reserve(pageSize);
   auto&page=pages[index];
   if(count%pageSize==page.size())page.push_back(frame);
   else page[count%pageSize]=frame;
   ++count;
  }
  void thin(){
   size_t out=0;
   for(size_t i=0;i<count;i+=2){
    pages[out/pageSize][out%pageSize]=(*this)[i];
    ++out;
   }
   count=out;
  }
 };
 FrameStore frames;
 double clock=0,next=0,interval=1./30,playhead=0,idle=0,parkStart=0,musicQuiet=0;size_t cursor=0;int viewOffset=0;bool armed=false,ready=false,playing=false;
 void reset(){frames.clear();clock=next=playhead=idle=parkStart=musicQuiet=0;interval=1./30;cursor=0;viewOffset=0;armed=ready=playing=false;}
 void arm(){reset();armed=true;}
 size_t bytes()const{return frames.capacity()*sizeof(Frame);}
 void push(const std::array<Car,16>&cars,bool pit,double elapsed,double approach){
  if(frames.size()>=maxFrames){frames.thin();interval*=2;}
  Frame f;f.at=clock;f.pit=pit;f.pitElapsed=elapsed;f.pitApproach=approach;for(int i=0;i<16;i++)f.cars[i]=ReplayPose::from(cars[i]);frames.push_back(f);next=clock+interval;
 }
 void record(const std::array<Car,16>&cars,double dt,bool goal,bool pit=false,double elapsed=0,double approach=0){
  if(!armed||ready)return;
  if(frames.empty())push(cars,pit,elapsed,approach);
  else if(clock+1e-9>=next||goal)push(cars,pit,elapsed,approach);
  if(goal){ready=frames.size()>1;armed=false;return;}clock+=dt;
 }
 bool wait(double dt,bool musicReady){if(!ready||playing)return false;idle+=dt;musicQuiet=musicReady?musicQuiet+dt:0;if(idle<8||musicQuiet<1)return false;playing=true;playhead=0;cursor=0;return true;}
 bool tick(double dt,std::array<Car,16>&cars,bool&pit,double&elapsed,double&approach){
  if(!playing||frames.size()<2)return false;playhead=std::min(playhead+dt,frames.back().at+1);
  while(cursor+1<frames.size()-1&&frames[cursor+1].at<playhead)cursor++;
  const auto&a=frames[cursor];const auto&b=frames[cursor+1];double t=clamp((playhead-a.at)/std::max(1e-9,b.at-a.at),0,1);
  for(int i=0;i<16;i++){
   cars[i]=renderCarBetween(a.cars[i].car(),b.cars[i].car(),t);
   cars[i].damage=(t<1?a:b).cars[i].damage;
  }
  pit=a.pit;elapsed=a.pitElapsed+(b.pitElapsed-a.pitElapsed)*t;approach=a.pitApproach;
  return playhead<frames.back().at+1;
 }
 double duration()const{return frames.empty()?0:frames.back().at;}
 int shot()const{return (int(playhead/6)+viewOffset)%5;}
};
}
