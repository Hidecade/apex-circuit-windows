#pragma once
#include "ApexCircuit.h"
namespace apex {
// APEX V1 presentation only. Keep displayed chassis wobble out of the camera.
// Physical travel/body heading and genuine terrain/jump height still follow the car.
inline Car cockpitSupportCar(const Car&c){
 Car stable=c;stable.driftYaw=stable.visualYaw=stable.visualPitch=stable.visualRoll=0;
 stable.roll=stable.pitch=0;stable.heading=stable.slip=0;return stable;
}
// Follow the interpolated spin, but leave collision shake and slip-display
// corrections on the chassis. extraYaw is removed from the shared visualYaw.
inline double cockpitBodyYaw(const Car&c){
 double spin=c.vrReady?angle(c.visualYaw+c.vrState.extraYaw*vr::turn/65536):0;
 return angle(c.heading+c.slip+spin);
}
// Impacts still move the chassis. Steering and grip loss add no vibration.
inline Vec cockpitImpactVibration(double time,double impact){
 double hit=clamp(impact,0,1);
 return {.006*hit*std::sin(time*61),0,.009*hit*std::sin(time*49)};
}
inline double cockpitSteeringShare(const Car&c){
 double steering=clamp(std::abs(c.steer)/.10,0,1);
 return .5*steering*steering*(3-2*steering);
}
// One sample per driver per frame, including frames reusing the mirror texture.
// Filter the steering share together with drift so centring the wheel cannot
// abruptly transfer an existing slide from the camera back to the nose.
struct CockpitYawFilter {
 double value=0,previous=0,drift=0,previousDrift=0,look=0,previousLook=0;
 bool ready=false;
 double sample(const Car&c,double dt,bool reset=false){
  double target=angle(c.heading+c.slip),turn=cockpitSteeringShare(c)*c.driftYaw;
  if(reset||!ready){
   value=previous=target;drift=previousDrift=c.driftYaw;look=previousLook=turn;
   ready=true;return value;
  }
  if(dt<=0)return value;
  auto smooth=[&](double& current,double& last,double next,double tau){
   double centred=angle(last+.5*angle(next-last));last=next;
   current=angle(current+angle(centred-current)*(1-std::exp(-std::min(dt,.1)/tau)));
  };
  smooth(value,previous,target,.04+.14*clamp(std::abs(c.driftYaw)/.12,0,1));
  smooth(drift,previousDrift,c.driftYaw,.10);
  smooth(look,previousLook,turn,.10);
  return value;
 }
 void applyBody(Car& display)const{
  display.heading=angle(value-display.slip);
  display.driftYaw=drift;
 }
};
// Chase views only. Smooth the road-relative body angle, never the road
// heading or impact/spin animation. Limit lag even at full steering lock.
// Integrate a linearly moving target over the actual display interval.
// 75 ms matches the old 60 Hz lag without alternating on missed refreshes.
struct ChaseOffsets {
 Vec eye{},target{};
 bool valid=false;
 void step(Vec& filteredEye,Vec& filteredTarget,Vec nextEye,Vec nextTarget,double dt,bool reset){
  if(reset||!valid||dt>.15){
   filteredEye=nextEye;filteredTarget=nextTarget;
  }else if(dt>0){
   const double x=dt/.075, gain=-std::expm1(-x);
   auto follow=[&](Vec current,Vec last,Vec next){
    return current+(last-current)*gain+(next-last)*(1-gain/x);
   };
   filteredEye=follow(filteredEye,eye,nextEye);
   filteredTarget=follow(filteredTarget,target,nextTarget);
  }
  eye=nextEye;target=nextTarget;valid=true;
 }
};
struct ChaseYawFilter {
 double yaw=0;
 bool ready=false;
 double sample(const Car& c,double dt,bool reset,bool impact){
  const double target=angle(c.heading+c.slip+c.driftYaw);
  if(reset||!ready||impact||c.vrState.collisionTimer||c.vrState.crashRemaining||c.vrState.spinPhase||dt>.15){
   yaw=target;ready=true;return 0;
  }
  const double error=angle(yaw-target);
  const double follow=clamp((std::abs(error)-.012)/.04,0.,1.);
  const double tau=.075-.061*follow;
  const double correction=clamp(error*std::exp(-std::max(0.,dt)/tau),-.012,.012);
  yaw=angle(target+correction);
  return correction;
 }
};
struct CockpitView {Vec anchor,eye,target;};
inline CockpitView cockpitView(const Track&t,const Car&c,Vec ground,double steadyHeading=std::numeric_limits<double>::quiet_NaN(),double filteredLook=std::numeric_limits<double>::quiet_NaN()){
 const auto road=t.at(c.s);double yaw=road.yaw+cockpitBodyYaw(c);
 if(std::isfinite(steadyHeading))yaw+=angle(steadyHeading-c.heading-c.slip);
 double steady=std::isfinite(steadyHeading)?steadyHeading:c.heading+c.slip;
 yaw+=std::isfinite(filteredLook)?filteredLook:cockpitSteeringShare(c)*angle(c.heading+c.slip+c.driftYaw-steady);
 Vec forward{std::sin(yaw),0,std::cos(yaw)};
 double grade=(t.at(c.s+2).p.y-t.at(c.s-2).p.y)/4;
 CockpitView out;out.anchor=ground+Vec{0,c.crashHeight+c.crestLift,0};
 out.eye=out.anchor-forward*.30+Vec{0,1.05,0};
 out.target=out.eye+forward*40+Vec{0,grade*40-6,0};return out;
}
}
