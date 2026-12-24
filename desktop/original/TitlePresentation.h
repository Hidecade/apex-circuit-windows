#pragma once
#include "ApexCircuit.h"
#include "PitStop.h"
#include "PitSurface.h"
#include <istream>
namespace apex {
// Authored attract direction, inspired by arcade broadcast-style cuts.
// These timings/poses are APEX choices, not decoded original title-camera data.
struct TitleShot {int stage=0,course=0,shot=0,car=0;double local=0;};
inline TitleShot titleShot(double elapsed,int firstCourse){
 elapsed=std::isfinite(elapsed)?std::max(0.,elapsed):0.;int stage=int(elapsed/46);
 double local=std::fmod(elapsed,46.);int shot=local>=36?5:std::min(4,int(local/6));
 const std::array<int,4> courses={0,1,Track::thirdCourse(),4};int count=Track::courseCount()>4?4:3,first=0;
 for(int i=0;i<count;i++)if(courses[i]==Track::resolveCourse(firstCourse))first=i;
 int course=courses[(first+stage)%count];
 return {stage,course,shot,std::array<int,6>{3,0,7,1,0,0}[shot],shot==4?local-24:shot==5?local-36:std::fmod(local,6.)};
}
// Shared world placement for pit service, exit and racing. Presentation only.
struct PitLayout {double along=80,lateral=0;int garageSide=-1;bool authored=false;
 bool read(std::istream&in){std::string magic;int flag;PitLayout next;if(!(in>>magic>>next.along>>next.lateral>>next.garageSide>>flag)||magic!="APEXPIT1"||!std::isfinite(next.along)||!std::isfinite(next.lateral)||std::abs(next.along)>10000||std::abs(next.lateral)>100||std::abs(next.garageSide)!=1||(flag!=0&&flag!=1))return false;std::string extra;if(in>>extra)return false;next.authored=flag;*this=next;return true;}
};
inline std::array<PitLayout,maxCourseCount> pitLayouts{};
inline double titlePitAlong(const Track&track){return pitLayouts.at(track.kind).along;}
inline bool titlePitRoadOpening(const Track&track,double s){if(track.pitSide()<0)return track.pitEdge(s)>track.widthAt(s)/2+.05;if((track.kind==1&&Track::intermediatePitLane)||(track.kind==2&&Track::suzukaPitLane)||(track.kind==4&&Track::kazePitLane))return track.pitEdge(s)>track.widthAt(s)/2+.05;double relative=std::fmod(s-titlePitAlong(track)+track.size,track.size);if(relative>track.size/2)relative-=track.size;return relative>-195&&relative<245;}
inline bool titlePitAuthored(const Track&track){return pitLayouts.at(track.kind).authored;}
inline double titlePitOffset(const Track&track){return titlePitAuthored(track)?pitLayouts.at(track.kind).lateral:-track.widthAt(titlePitAlong(track))/2-10;}
inline PitSurface::Pose titlePitSurface(const Track&track){return pitSurfaces[track.kind].pose(track.position(titlePitAlong(track),titlePitOffset(track)),track.at(titlePitAlong(track)).yaw);}
inline double titlePitBank(const Track&track){auto p=titlePitSurface(track);return p.valid?p.bank:track.at(titlePitAlong(track)).bank;}
inline double titlePitPitch(const Track&track){
 auto surface=titlePitSurface(track);if(surface.valid)return -surface.pitch;
 if(track.kind==0||!titlePitAuthored(track))return 0;
 double s=titlePitAlong(track);return std::atan((track.at(s+2).p.y-track.at(s-2).p.y)/4);
}
inline Vec titlePitWorld(const Track&track,Vec local){
 auto p=track.at(titlePitAlong(track));auto surface=titlePitSurface(track);Vec anchor=surface.valid?surface.position:track.position(titlePitAlong(track),titlePitOffset(track));
 if(track.kind!=0&&titlePitAuthored(track)){
  double bank=titlePitBank(track),pitch=titlePitPitch(track);Vec q{local.x*std::cos(bank)-local.y*std::sin(bank),local.x*std::sin(bank)+local.y*std::cos(bank),local.z};
  local={q.x,q.y*std::cos(pitch)+q.z*std::sin(pitch),-q.y*std::sin(pitch)+q.z*std::cos(pitch)};
 }
 return anchor+Vec{std::cos(p.yaw)*local.x+std::sin(p.yaw)*local.z,local.y,-std::sin(p.yaw)*local.x+std::cos(p.yaw)*local.z};
}
// Local vertical offset at an actor's feet; a single rigid service frame cannot
// exactly follow the authored apron facets. No mesh or skeletal edits.
inline double titlePitFloorOffset(const Track&track,Vec foot){
 auto world=titlePitWorld(track,{foot.x,0,foot.z});double height;
 if(!pitSurfaces[track.kind].height(world,height))return 0;
 double vertical=std::cos(titlePitPitch(track))*std::cos(titlePitBank(track));
 return (height-world.y-.055)/std::max(.9,vertical);
}
inline double titlePitTravel(double t){
 if(t<=12)return pitStopPose(t).carZ;
 double u=t-12,a=std::min(u,6.);return 36+24*a+4.5*a*a+78*std::max(0.,u-6);
}
inline double titlePitLateral(const Track&track,double t){return titlePitOffset(track)*(1-pitEase(t,10,16));}
inline double titlePitLaneOffset(const Track&track,double s){
 if(track.clockwiseBeginner())return track.pitEntryCenter(s);
 double along=s-titlePitAlong(track),t=along<=36?9+std::sqrt(std::max(0.,along)/4):12+(-24+std::sqrt(576+18*(along-36)))/9;
 return titlePitLateral(track,t);
}
inline Car titlePitCar(const Track&track,int stage,double t){
 t=clamp(t,0,22);Car car;car.kind=stage%2?2:0;car.s=titlePitAlong(track)+titlePitTravel(t);car.d=track.clockwiseBeginner()?(t<=9?titlePitOffset(track):titlePitLaneOffset(track,car.s)):titlePitLateral(track,t);
 double a=std::max(0.,t-.001),b=std::min(22.,t+.001),dt=std::max(.0001,b-a);
 car.speed=(titlePitTravel(b)-titlePitTravel(a))/dt;car.throttle=t>=9?1:0;
 car.heading=car.speed>.01?(track.clockwiseBeginner()&&t>9?std::atan((titlePitLaneOffset(track,car.s+.1)-titlePitLaneOffset(track,car.s-.1))/.2):std::atan2((titlePitLateral(track,b)-titlePitLateral(track,a))/dt,car.speed)):0;
 car.wheelAngle=std::atan(track.at(car.s).curve*3.1)+car.heading*.3;
 car.crashHeight=t<=12?pitStopPose(t).lift:0;
 for(double a=0;a<t;){double b=std::min(t,a+Race::vrTick),speed=(titlePitTravel(b)-titlePitTravel(a))/(b-a);int index=int(std::max(0.,speed)*115.19999694824219/32.);car.tireAngle+=vr::wheelRotationRadians(index)*(b-a)/Race::vrTick;a=b;}
 return car;
}
inline Car titlePitReturnCar(const Track&track,int stage,double t){return titlePitCar(track,stage,12+clamp(t,0,10));}
struct TitleCamera {Vec eye,target;double fov=54;};
inline TitleCamera titleCamera(const Track&track,const Car&car,const TitleShot&shot,Vec roadside){
 if(shot.shot>=4){
  double t=shot.shot==4?shot.local:12+shot.local;auto moving=titlePitCar(track,shot.stage,t);
  auto road=track.at(moving.s);Vec pos=track.position(moving.s,moving.d),f{std::sin(road.yaw),0,std::cos(road.yaw)},side{std::cos(road.yaw),0,-std::sin(road.yaw)};
  double a=.62+std::min(t,8.5)*.025,blend=pitEase(t,8.5,12);
  Vec serviceEye=titlePitWorld(track,{9*std::sin(a),3.7,9*std::cos(a)}),serviceTarget=titlePitWorld(track,{1.5,.65,0});
  if(t<=8.5){
   // One continuous car-centred orbit; staff are passed without a cutaway.
   double orbit=pi+(a-pi)*pitEase(t,.25,5.5);
   Vec eye=pos+f*(9*std::cos(orbit))+side*(9*std::sin(orbit))+Vec{0,2.7+pitEase(t,.25,5.5),0};
   Vec target=pos+side*(1.5*pitEase(t,.25,5.5))+Vec{0,.8-.15*pitEase(t,.25,5.5),0};
   return {eye,target,56};
  }
  // Orbit around the moving car instead of interpolating through its body.
  double orbit=a+(std::atan2(3.5,-10.)-a)*blend,radius=9+(std::hypot(10.,3.5)-9)*blend;
  Vec eye=pos+f*(std::cos(orbit)*radius)+side*(std::sin(orbit)*radius)+Vec{0,3.7-.7*blend,0};
  return {eye,pos+f*(8*blend)+side*(1.5*(1-blend))+Vec{0,.65+.15*blend,0},56-4*blend};
 }
 auto p=track.at(car.s);Vec pos=track.position(car.s,car.d),f{std::sin(p.yaw),0,std::cos(p.yaw)},side{std::cos(p.yaw),0,-std::sin(p.yaw)};
 if(shot.shot==0)return {pos-f*11+side*3.5+Vec{0,3,0},pos+f*3+Vec{0,.3,0},46};
 if(shot.shot==1)return {pos+f*10+side*3+Vec{0,1.5,0},pos+Vec{0,.65,0},42};
 if(shot.shot==2)return {roadside,pos+Vec{0,.8,0},49};
 double a=.4+shot.local*.16;
 return {pos-f*(24*std::cos(a))+side*(22*std::sin(a))+Vec{0,19,0},pos+f*3+Vec{0,1,0},52};
}
}
