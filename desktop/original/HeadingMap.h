#pragma once
#include "ApexCircuit.h"
namespace apex {
// Hold the last driving heading through the ROM spin animation. Each local
// player owns an independent instance; race reset discards the saved heading.
struct HeadingMapRotation {
 double heading=0;bool ready=false;
 double sample(const Track&track,const Car&car){
  double driving=track.at(car.s).yaw+car.heading+car.slip;
  bool spinning=car.vrState.spinPhase!=0||car.vrState.pendingSpin!=0;
  if(!ready||!spinning){heading=driving;ready=true;}
  return heading;
 }
};
// Camera-right for our +Z-forward, +Y-up world is -X at heading zero.
// Keep this basis shared by track points and markers to avoid a mirrored HUD.
struct HeadingMap {
 double sn=0,cs=1,minX=0,maxX=0,minY=0,maxY=0,scale=1,cx=0,cy=0;
 std::array<double,2> local(Vec p)const{return{-cs*p.x+sn*p.z,-sn*p.x-cs*p.z};}
 HeadingMap(const Track&track,double heading,double x,double y,double w,double h):sn(std::sin(heading)),cs(std::cos(heading)){
  minX=minY=1e20;maxX=maxY=-1e20;
  for(auto&p:track.points){auto q=local(p.p);minX=std::min(minX,q[0]);maxX=std::max(maxX,q[0]);minY=std::min(minY,q[1]);maxY=std::max(maxY,q[1]);}
  scale=std::min(std::max(1.0,w-24)/std::max(1.0,maxX-minX),std::max(1.0,h-24)/std::max(1.0,maxY-minY));cx=x+w*.5;cy=y+h*.5;
 }
 std::array<double,2> at(Vec p)const{auto q=local(p);return{cx+(q[0]-(minX+maxX)*.5)*scale,cy+(q[1]-(minY+maxY)*.5)*scale};}
};
}
