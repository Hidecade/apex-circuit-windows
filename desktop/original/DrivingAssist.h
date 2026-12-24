#pragma once
#include "ApexCircuit.h"
#include "AssistVehicleModel.h"
namespace apex {
// Independent visual advice for authored tracks. Never used by vehicle physics/AI.
struct DrivingAssist {
 struct Sample {double lateral=0,speed=0;bool braking=false;};
 std::vector<double> grades,brakeSteps;
 std::vector<Sample> samples;std::vector<double> sBendWeight;RacingGuide visualLine;double step=0,length=0;
 const AssistVehicleModel* vehicle=nullptr;
 double lateral(const Track&t,double s)const{
  // Wider out-in-out display route; keep the traffic guide unchanged.
  double edge=std::max(0.,t.widthAt(s)/2-3.3);
  return clamp(visualLine.at(s,1),-edge,edge);
 }
 // Flatten alternating bends jointly in world space, constrained to the asphalt.
 // A smaller lateral offset alone would merely follow the S-shaped centreline.
 void straightenSBends(const Track&t){straightenPreferredLine(visualLine,t,sBendWeight);}
 void build(const Track&t,int carKind=0){
  vehicle=&AssistVehicleModel::get(carKind);
  std::vector<RacingGuide::Road> road;road.reserve(t.points.size());
  for(const auto&p:t.points)road.push_back({p.yaw,p.roadWidth});
  visualLine.build(road,t.step,3.3,9.,.085);
  straightenSBends(t);
  length=t.size;int n=std::max(32,int(std::ceil(length/3)));step=length/n;samples.assign(n,{});
  grades.assign(n,0);brakeSteps.assign(n,step);
  auto wrap=[&](int i){return(i%n+n)%n;};
  for(int i=0;i<n;i++){
   double s=i*step,span=12;
   auto a=t.position(s-span,lateral(t,s-span)),b=t.position(s,lateral(t,s)),c=t.position(s+span,lateral(t,s+span));
   double ab=std::hypot(b.x-a.x,b.z-a.z),bc=std::hypot(c.x-b.x,c.z-b.z),ac=std::hypot(c.x-a.x,c.z-a.z);
   double cross=(b.x-a.x)*(c.z-b.z)-(b.z-a.z)*(c.x-b.x);
   double curvature=2*std::abs(cross)/std::max(.001,ab*bc*ac);
   // Measured flat-road capability with the existing15% reserve. Do not apply
   // the removed heuristic bank multiplier to advice; the actual car now uses
   // original front-height crossfall. This deliberately forgoes a bank bonus.
   double advised=1;
   const double sandReserve=1-.10*t.looseSand(s,lateral(t,s));
   for(int q=AssistVehicleModel::count-1;q>=0;q--){const auto&m=vehicle->measured[q];
    if(m.speed<=vehicle->topSpeed&&m.maxCurvature*(vehicle->romModel?.85:.63)*sandReserve>=curvature){advised=m.speed;break;}
   }
   grades[i]=(c.y-a.y)/std::max(.001,ab+bc);
   // Flat-road calibration remains the baseline. Downhill gets an earlier
   // braking reserve; uphill never delays braking beyond that baseline.
   double stop=vehicle->brakeDistance(60),decel=3600/(2*std::max(1.,stop));
   brakeSteps[i]=step*clamp(1+9.81*std::min(0.,grades[i])/decel,.65,1.);
   samples[i]={lateral(t,s),advised,false};
  }
  // Periodic braking envelope anticipates the next corner across the lap seam.
  for(int pass=0;pass<2;pass++)for(int i=n-1;i>=0;i--){auto&v=samples[i].speed;double next=samples[wrap(i+1)].speed;v=std::min(v,vehicle->brakeBefore(next,brakeSteps[i]));}
  for(int pass=0;pass<2;pass++)for(int i=0;i<n;i++){double prev=samples[wrap(i-1)].speed;auto&v=samples[i].speed;v=std::min(v,vehicle->accelerateAfter(prev,step));}
  for(int i=0;i<n;i++){double a=samples[i].speed,b=samples[wrap(i+1)].speed;samples[i].braking=(a*a-b*b)/(2*step)>2;}
 }
 // Braking advice is speed-aware: project full-throttle travel toward the
 // planned zone, rather than telling a slow car to brake at the top-speed marker.
 bool brakingAt(double s,double playerS,double playerSpeed)const{
  if(!vehicle)return false;
  double ahead=std::max(0.,s-playerS);auto advice=at(s);
  if(ahead<20&&playerSpeed>at(playerS).speed+2)return true;
  return advice.braking&&vehicle->accelerateAfter(std::max(0.,playerSpeed),ahead)>=advice.speed-1;
 }
 Sample at(double s)const{
  if(samples.empty()||length<=0)return {};
  double q=std::fmod(s,length)/step;if(q<0)q+=samples.size();int i=std::min(int(samples.size())-1,int(q));double f=q-i;
  const auto&a=samples[i];const auto&b=samples[(i+1)%samples.size()];
  return {a.lateral*(1-f)+b.lateral*f,a.speed*(1-f)+b.speed*f,a.braking};
 }
};
}
