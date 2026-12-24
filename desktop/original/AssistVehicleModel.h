#pragma once
#include "ApexCircuit.h"
namespace apex {
// Runtime test-bench measurements of the same player move() used in a race.
// No owner data or independently invented grip/brake constants are embedded.
struct AssistVehicleModel {
 static constexpr int count=48,steerSteps=24;
 struct Measurement {double speed=0,brakeDistance=0,accelDistance=1e8,maxCurvature=0;std::array<double,steerSteps+1> curvature{};};
 std::array<Measurement,count> measured{};
 bool ready=false,romModel=false;int kind=0;double topSpeed=0;
 static AssistVehicleModel& get(int kind=0){
  static std::array<AssistVehicleModel,carKindCount> models;
  auto&m=models[std::clamp(kind,0,carKindCount-1)];
  if(!m.ready||m.romModel!=vr::tables.loaded)m.measure(kind);
  return m;
 }
 void measure(int carKind){
  kind=carKind;romModel=vr::tables.loaded;topSpeed=0;
  Race bench; // Same enabled per-kind performance layer as normal racing.
  // Flat isolated dynamometer: hold road projection, never touch the live race.
  for(auto&p:bench.track.points){p.curve=0;p.bank=0;p.yaw=0;p.p.y=0;p.roadWidth=40;}
  auto project=[](Car&c){c.s=100;c.d=0;c.heading=0;};
  for(int i=0;i<count;i++){
   auto&m=measured[i];m=Measurement{};m.speed=1+2*i;
   Car c;c.kind=kind;c.speed=m.speed;double elapsed=0;
   while(c.speed>.5&&elapsed<15){
    project(c);c.slip=0;double prior=c.speed;bench.move(c,{0,0,1},1./120,-1);
    m.brakeDistance+=(prior+c.speed)*.5/120;elapsed+=1./120;
   }
   for(int q=1;q<=steerSteps;q++){
    double curvature=1e9;bool stable=true;
    for(int sign:{-1,1}){
     Car turn;turn.kind=kind;turn.speed=m.speed;double yaw=0,minGrip=1,maxSlip=0;int samples=0;
     for(int n=0;n<300;n++){
      project(turn);turn.speed=m.speed; // Constant-speed steering test bench only.
      bench.move(turn,{sign*q/double(steerSteps),.4,0},1./120,-1);
      if(n>=120){yaw+=sign*turn.yawRate;minGrip=std::min(minGrip,turn.rearGrip);maxSlip=std::max(maxSlip,std::abs(turn.slip));samples++;}
     }
     stable&=minGrip>=.80&&maxSlip<=.07;
     curvature=std::min(curvature,std::max(0.,yaw/samples/m.speed));
    }
    if(stable){m.curvature[q]=curvature;m.maxCurvature=std::max(m.maxCurvature,curvature);}
   }
  }
  Car accelerating;accelerating.kind=kind;accelerating.speed=0;double distance=0;
  measured[0].accelDistance=0;int next=1;
  for(int n=0;n<120*60;n++){
   project(accelerating);accelerating.slip=0;double prior=accelerating.speed;bench.move(accelerating,{0,1,0},1./120,-1);
   distance+=(prior+accelerating.speed)*.5/120;topSpeed=std::max(topSpeed,accelerating.speed);
   while(next<count&&accelerating.speed>=measured[next].speed){measured[next].accelDistance=distance;next++;}
  }
  if(kind==0){
   std::array<Race::CornerCapability,count> values{};
   for(int i=0;i<count;i++)values[i]={measured[i].speed<=topSpeed?measured[i].speed:0.,measured[i].maxCurvature*.85};
   Race::configureOpponentCorners(values,romModel);
  }
  ready=true;
 }
 double interpolate(double speed,bool braking)const{
  double f=clamp((speed-1)/2,0,count-1.);int i=std::min(count-2,int(f));double t=f-i;
  double a=braking?measured[i].brakeDistance:measured[i].accelDistance,b=braking?measured[i+1].brakeDistance:measured[i+1].accelDistance;
  return a+(b-a)*t;
 }
 double brakeDistance(double speed)const{return speed<=0?0:interpolate(speed,true);}
 double brakingPotential(double speed)const{return brakeDistance(speed)*1.10+std::max(0.,speed)*.20;}
 double inverse(double distance,bool braking)const{
  double lo=0,hi=braking?measured.back().speed:topSpeed;
  for(int n=0;n<24;n++){double m=(lo+hi)*.5;double d=braking?brakingPotential(m):interpolate(m,false);if(d<distance)lo=m;else hi=m;}
  return (lo+hi)*.5;
 }
 double brakeBefore(double nextSpeed,double distance)const{return inverse(brakingPotential(nextSpeed)+distance,true);}
 double accelerateAfter(double speed,double distance)const{return std::min(topSpeed,inverse(interpolate(speed,false)+distance,false));}
 double cornerSpeed(double curvature)const{
  for(int i=count-1;i>=0;i--)if(measured[i].speed<=topSpeed&&measured[i].maxCurvature*.85>=curvature)return measured[i].speed;
  return 1;
 }
 double steerFor(double speed,double curvature)const{
  if(std::abs(curvature)<1e-8)return 0;
  int i=std::clamp(int(std::round((speed-1)/2)),0,count-1);const auto&m=measured[i];
  double desired=std::abs(curvature),previous=0,previousSteer=0,bestSteer=0,bestCurvature=0;
  for(int q=1;q<=steerSteps;q++){
   double k=m.curvature[q];if(k<=previous)continue;
   double input=q/double(steerSteps);
   if(k>=desired)return std::copysign(previousSteer+(input-previousSteer)*(desired-previous)/(k-previous),curvature);
   previous=k;previousSteer=input;if(k>bestCurvature){bestCurvature=k;bestSteer=input;}
  }
  return std::copysign(bestSteer,curvature);
 }
};
}
