#pragma once
#include "ApexCircuit.h"
namespace apex {
inline double podiumEase(double t,double start,double end){double u=clamp((t-start)/(end-start),0,1);return u*u*(3-2*u);}
inline Vec podiumStand(int rank){return {rank==1?0.:rank==2?-1.15:1.15,rank==1?.80:rank==2?.52:.30,0};}
inline double podiumSupportHeight(Vec point,int playerRank){
 double height=.016;
 for(int rank=1;rank<=3;rank++){auto stand=podiumStand(rank);if(std::abs(point.x-stand.x)<=.55&&std::abs(point.z)<=.575)height=std::max(height,stand.y+.006);}
 auto stand=podiumStand(playerRank);
 for(int i=0;i<3;i++)if(std::abs(point.x-(stand.x+.32))<=.25&&-point.z>=.575+i*.28&&-point.z<=.855+i*.28)height=std::max(height,stand.y*(3-i)/3+.006);
 return height;
}
struct PodiumCeremonyPose {Vec driver,host,hands,medal,pendant,ribbonLeft,ribbonRight,ribbonBack,eye,target;int rank=1;double hostYaw=0,hostStartYaw=0,hostTurn=0,driverYaw=0,driverBow=0,driverWave=0,walk=0;bool awarded=false;};
inline PodiumCeremonyPose podiumCeremony(double time,int rank){
 auto stand=podiumStand(std::clamp(rank,1,3));PodiumCeremonyPose p;p.rank=std::clamp(rank,1,3);
 p.driver=stand+Vec{-.13,0,0};
 double settle=podiumEase(time,5.3,6.2);
 int side=rank==2?-1:1;
 Vec start{side*2.5,.016,-1.72},stairs{stand.x+.32,.016,-1.72},end{stand.x+.32,stand.y+.006,.25};
 if(time<1.65){double u=podiumEase(time,.25,1.65);p.host=start*(1-u)+stairs*u;}
 else {double u=podiumEase(time,1.65,2.7);p.host=stairs*(1-u)+end*u;}
 Vec toDriver=p.driver-p.host;p.hostStartYaw=std::atan2(toDriver.x,toDriver.z);p.hostTurn=settle;
 double movingYaw=side>0?-pi/2:pi/2,climbYaw=0;
 if(time<1.65)p.hostYaw=movingYaw+(climbYaw-movingYaw)*podiumEase(time,1.45,1.65);
 else {double delta=std::remainder(p.hostStartYaw-climbYaw,2*pi);p.hostYaw=climbYaw+delta*podiumEase(time,2.4,2.9);}
 if(time>=2.9)p.hostYaw=p.hostStartYaw*(1-settle)+.10*settle;
 p.driverYaw=.14+.36*podiumEase(time,2.4,3.2)*(1-podiumEase(time,5.35,6.0));
 p.driverBow=.18*podiumEase(time,3.1,3.75)*(1-podiumEase(time,4.85,5.5));
 p.driverWave=podiumEase(time,5.85,6.35);
 p.walk=(time>.25&&time<2.7)?std::sin(pi*clamp((time-.25)/2.45,0,1)):0;
 Vec carried=p.host+Vec{-.12,1.10,.22};
 auto bodyPoint=[&](Vec point){
  point.y-=1.17565;double y=point.y*std::cos(p.driverBow)-point.z*std::sin(p.driverBow),z=point.y*std::sin(p.driverBow)+point.z*std::cos(p.driverBow);
  return p.driver+Vec{point.x*std::cos(p.driverYaw)+z*std::sin(p.driverYaw),1.17565+y,-point.x*std::sin(p.driverYaw)+z*std::cos(p.driverYaw)};
 };
 Vec neck=bodyPoint({0,1.55,.025}),raised=p.driver+Vec{0,1.98,.03};
 Vec wornPendant=bodyPoint({0,1.355,.155});p.ribbonLeft=bodyPoint({-.075,1.55,.10});p.ribbonRight=bodyPoint({.075,1.55,.10});p.ribbonBack=bodyPoint({0,1.56,-.065});
 double lift=podiumEase(time,2.65,3.55),lower=podiumEase(time,3.8,4.8),release=podiumEase(time,5.05,5.7);
 Vec held=carried*(1-lift)+raised*lift;held=held*(1-lower)+neck*lower;
 Vec forward{std::sin(p.driverYaw),0,std::cos(p.driverYaw)};
 Vec heldPendant=(carried+Vec{0,-.24,.13})*(1-lift)+(p.driver+Vec{0,1.43,0}+forward*.17)*lift;
 p.pendant=heldPendant*(1-lower)+wornPendant*lower;
 // Only the ribbon passes over the head; keep the disk low, between the driver and presenter.
 double frontDistance=(p.pendant.x-p.driver.x)*forward.x+(p.pendant.z-p.driver.z)*forward.z;
 double clearance=.155+.195*podiumEase(p.pendant.y-p.driver.y,1.48,1.62)*lift;
 if(lift>0&&frontDistance<clearance)p.pendant=p.pendant+forward*(clearance-frontDistance);

 p.hands=held*(1-release)+(p.host+Vec{-.10,1.02,.14})*release;
 p.awarded=time>=4.8;p.medal=p.awarded?neck:held;
 double zoom=podiumEase(time,.8,6.3);
 p.eye=Vec{0,3.6,17}*(1-zoom)+(stand+Vec{2.15,2.0,4.0})*zoom;
 p.target=Vec{0,1.5,0}*(1-zoom)+(stand+Vec{.10,1.25,.05})*zoom;
 return p;
}
}
