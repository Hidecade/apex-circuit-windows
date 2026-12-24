#pragma once
#include "TitlePresentation.h"
namespace apex {
// Follow the rendered car, not the simulation tick ahead of it.
inline TitleCamera livePitCamera(const Track&track,const Car&rendered,double t){
 TitleShot shot{0,track.kind,t<12?4:5,0,t<12?t:t-12};
 auto view=titleCamera(track,rendered,shot,{});
 auto scripted=titlePitCar(track,0,t);
 Vec correction=track.position(rendered.s,rendered.d)-track.position(scripted.s,scripted.d);
 view.eye=view.eye+correction;view.target=view.target+correction;return view;
}
// APEX authored automatic service route. Normal VR handling resumes on release.
struct LivePitStop {
 static constexpr double repairTime=9.;
 bool active=false;double elapsed=0,approach=0,lapBase=0,startS=0,startD=0,startSpeed=0;int kind=0,completed=0;
 void reset(){active=false;elapsed=0;}
 double serviceTime(double lag=0)const{return pitMotionTime(std::max(0.,elapsed-approach-lag));}
 bool approaching()const{return elapsed<approach;}
 bool enter(const Track&track,const Car&car){
  if(active||!titlePitAuthored(track)||car.reversing||std::cos(car.heading)<.25||car.speed<1)return false;
  double u=std::fmod(car.s+track.size*100,track.size);if(u>track.size/2)u-=track.size;
  double earliest=track.clockwiseBeginner()?-110:track.kind==0&&Track::beginnerPitEntryGuide?-150:-115;
  double centre=track.pitSide()<0?track.pitEntryCenter(car.s):track.kind==0&&Track::beginnerPitEntryGuide?track.pitEntryCenter(car.s):30*pitEase(u,-115,-35);
  if(u<earliest||u> -28||car.d*track.pitSide()<track.widthAt(car.s)/2+1||car.d*track.pitSide()>36||std::abs(car.d-centre)>10.5)return false;
  if(!track.paved(car.s,car.d,1))return false;
  if(track.hasClockwisePitGuide()){
   auto pavement=track.clockwisePitAt(car.s);
   double offset=-car.d,margin=Race::boundaryExtent(car);
   if(offset-margin<std::max(0.,pavement[1]-.1)||offset+margin>pavement[2]+.1)return false;
  }
  double outer=track.pitGuideOuter(car.s);if(outer>0&&car.d+Race::boundaryExtent(car)>outer-.25)return false;
  active=true;elapsed=0;kind=car.kind;lapBase=car.s-u;startS=u;startD=car.d;startSpeed=car.speed;
  approach=.8*2*(titlePitAlong(track)-12-u)/(startSpeed+24/1.8);return true;
 }
 double cameraWeight()const{return approaching()?pitEase(elapsed,approach-1.2,approach):1-pitEase(serviceTime(),14,16);}
 void tick(const Track&track,Car&car,double dt){
  if(!active)return;elapsed+=dt;
  if(approaching()){
   double u=clamp(elapsed/approach,0,1);
   // Shorter transit, matching both entry speed and final approach speed.
   double u2=u*u,u3=u2*u,finish=titlePitAlong(track)-12,endSpeed=24/1.8;
   car.s=lapBase+(2*u3-3*u2+1)*startS+(u3-2*u2+u)*approach*startSpeed+(-2*u3+3*u2)*finish+(u3-u2)*approach*endSpeed;
   car.speed=((6*u2-6*u)*startS+(3*u2-4*u+1)*approach*startSpeed+(-6*u2+6*u)*finish+(3*u2-2*u)*approach*endSpeed)/approach;
   double localS=car.s-lapBase;
   auto lateralAt=[&](double s){double distance=std::max(0.,s-startS);if(track.pitSide()<0)return track.pitEntryCenter(s)+(startD-track.pitEntryCenter(startS))*(1-pitEase(distance,0,25));return std::max(std::min(startD,30.),track.pitEntryCenter(s)+(startD-track.pitEntryCenter(startS))*(1-pitEase(distance,0,20)));};
   car.d=lateralAt(localS);double slope=(lateralAt(localS+.01)-lateralAt(localS-.01))/.02;
   car.heading=std::atan(slope);car.wheelAngle=car.heading*.3;
   car.tireAngle+=car.speed*dt/.32;car.crashHeight=0;
  }else{
   auto pose=titlePitCar(track,0,std::min(22.,serviceTime()));car.s=lapBase+pose.s;car.d=pose.d;car.speed=pose.speed;car.heading=pose.heading;car.wheelAngle=pose.wheelAngle;car.crashHeight=pose.crashHeight;car.tireAngle=pose.tireAngle;
   if(serviceTime()>=repairTime){car.damage={};car.damageSpinTicks=0;}
   if(serviceTime()>=16){active=false;completed++;}
  }
  car.kind=kind;car.slip=0;car.yawRate=0;car.driftYaw=car.visualYaw=car.visualPitch=car.visualRoll=0;car.roll=car.pitch=0;car.roughness=0;car.vrReady=false;car.vrState=vr::State{};car.throttle=car.speed>1?1:0;car.wallContact=false;
 }
};
}
