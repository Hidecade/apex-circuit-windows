#pragma once
#include "GroundSurface.h"
#include "CarMesh.h"
#include "PitSurface.h"
namespace apex {
// Authored roadside presentation support, separate from longitudinal/lateral VR simulation.
struct GroundContact {
 // Legacy raised flag denotes authored support, including lowering to real ground.
 Vec position;double yaw=0,pitch=0,bank=0,crashLift=0;bool raised=false;
 static Vec rotate(Vec p,double yaw,double pitch,double bank){
  Vec r{std::cos(bank)*p.x-std::sin(bank)*p.y,std::sin(bank)*p.x+std::cos(bank)*p.y,p.z};
  Vec q{r.x,std::cos(pitch)*r.y-std::sin(pitch)*r.z,std::sin(pitch)*r.y+std::cos(pitch)*r.z};
  return{std::cos(yaw)*q.x+std::sin(yaw)*q.z,q.y,-std::sin(yaw)*q.x+std::cos(yaw)*q.z};
 }
 static std::vector<Vec> contacts(const CarMesh&mesh){
  std::vector<double> radii(mesh.pivots.size());
  for(const auto&t:mesh.triangles)if(t.group)for(int i=0;i<3;i++)radii[t.group-1]=std::max(radii[t.group-1],std::hypot(double(t.vertices[i*3+1]),double(t.vertices[i*3+2])));
  std::vector<Vec> out;for(size_t i=0;i<mesh.pivots.size();i++){const auto&p=mesh.pivots[i];out.push_back({p[0],p[1]-radii[i],p[2]});}return out;
 }
 static double roadsideHeight(const Track&t,const Car&c,Vec world,const GroundSurfaceMap&map,bool*offRoad=nullptr){
  double s=c.s;for(int i=0;i<3;i++){auto r=t.at(s);s+=(world.x-r.p.x)*std::sin(r.yaw)+(world.z-r.p.z)*std::cos(r.yaw);}
  auto r=t.at(s);double d=(world.x-r.p.x)*std::cos(r.yaw)-(world.z-r.p.z)*std::sin(r.yaw);bool off=std::abs(d)>t.pavedEdge(s,d<0?-1:1);if(offRoad)*offRoad=off;
  double h=r.p.y+std::tan(r.bank)*d;
  // At a curved source-mesh edge, a wheel can straddle the rendered grass
  // a few centimetres before the interpolated native width test changes.
  if(!off&&map.intermediateRoadsideSupport&&std::abs(d)>t.widthAt(s)/2-.2)return std::max(h,map.roadsideHeight(world,h));
  return off?map.roadsideHeight(world,h):h;
 }
 static PitSurface::Pose clockwisePitContact(const Track& track,const Car& car,Vec position,double yaw){
  const auto& surface=pitSurfaces[track.kind];
  auto height=[&](Vec world,double& result){
   double station=car.s;
   for(int i=0;i<3;i++){
    auto point=track.at(station);
    station+=(world.x-point.p.x)*std::sin(point.yaw)+(world.z-point.p.z)*std::cos(point.yaw);
   }
   auto point=track.at(station);
   double lateral=(world.x-point.p.x)*std::cos(point.yaw)-(world.z-point.p.z)*std::sin(point.yaw);
   double road=point.p.y+std::tan(point.bank)*lateral;
   double edge=track.pavedEdge(station,track.pitSide());
   double beyond=lateral*track.pitSide()-edge;
   result=road;
   if(beyond<=0)return false;
   world.y=road;
   double pit;
   if(!surface.height(world,pit))return false;
   // Match the track contact at the seam, then settle onto the pit mesh.
   double blend=clamp(beyond/2.,0.,1.);
   blend=blend*blend*(3-2*blend);
   result=road+blend*(pit-.055-road);
   return true;
  };
  PitSurface::Pose out;
  out.position=position;
  bool onPit=height(position,out.position.y);
  if(!onPit&&car.d*track.pitSide()>track.pavedEdge(car.s,track.pitSide()))return out;
  Vec right{std::cos(yaw),0,-std::sin(yaw)},forward{std::sin(yaw),0,std::cos(yaw)};
  double left,rightHeight,front,rear;
  bool leftPit=height(position-right*.75,left);
  bool rightPit=height(position+right*.75,rightHeight);
  bool frontPit=height(position+forward*.75,front);
  bool rearPit=height(position-forward*.75,rear);
  out.pitch=-std::atan((front-rear)/1.5);
  out.bank=std::atan((rightHeight-left)*std::cos(out.pitch)/1.5);
  out.valid=onPit||leftPit||rightPit||frontPit||rearPit;
  return out;
 }
 static GroundContact resolve(const Track&t,const Car&c,const std::vector<Vec>&wheels,const GroundSurfaceMap*map){
  GroundContact out;auto road=t.at(c.s);double body=displayBodyYaw(c);
  out.position=Track::positionAt(road,c.d);out.yaw=road.yaw+body;
  double grade=(t.kind==0||t.kind==5||(t.kind==2&&map&&map->intermediateRoadsideSupport))?(t.position(c.s+2,c.d).y-t.position(c.s-2,c.d).y)/4:(t.at(c.s+2).p.y-t.at(c.s-2).p.y)/4;
  // Express the road normal in the yawed car frame: a sideways car on a bank
  // needs pitch as well as roll. Reusing road.bank rotates the slope with it.
  Vec normal=rotate({-std::tan(road.bank),1,-grade},-body,0,0);
  double norm=std::sqrt(normal.x*normal.x+normal.y*normal.y+normal.z*normal.z);
  out.pitch=std::atan2(normal.z,normal.y);out.bank=-std::asin(clamp(normal.x/norm,-1,1));
  double pitSideDistance=c.d*t.pitSide(),halfWidth=road.roadWidth/2;
  bool clockwiseJunction=t.clockwiseBeginner()&&pitSideDistance>halfWidth-4&&t.pitEdge(c.s)>halfWidth;
  if((t.kind==2&&pitSideDistance>halfWidth)||clockwiseJunction){
   auto pit=clockwiseJunction?clockwisePitContact(t,c,out.position,out.yaw):pitSurfaces[t.kind].pose(out.position,out.yaw);
   if(pit.valid){out.position=pit.position;out.pitch=pit.pitch;out.bank=pit.bank;out.raised=true;return out;}
   // The roadside map may include a raised verge beneath the pit junction.
   // Use the road plane for a car whose centre is still on the main track.
   if(clockwiseJunction&&pitSideDistance<=t.pavedEdge(c.s,t.pitSide()))return out;
  }
  if(!map||(t.kind!=0&&t.kind!=2)||wheels.empty())return out;
  // Keep the road and both crossover levels on their authored driving plane.
  // Only the off-road tyre envelope can engage Suzuka earth support; decks,
  // roofs, stand seats and remote mountains are never support candidates.
  if(t.kind==2&&!map->intermediateRoadsideSupport&&Track::suzukaPitLane&&c.d>t.widthAt(c.s)/2&&t.paved(c.s,c.d,0))return out;
  if(t.kind==2&&std::abs(c.d)+1.5<t.widthAt(c.s)/2)return out;
  bool authoredRoadside=map->authoredRoadsideSupport();
  if(authoredRoadside){
   if(std::abs(c.d)+4<t.widthAt(c.s)/2)return out;
   bool anyOffRoad=false;for(auto p:wheels){bool off=false;roadsideHeight(t,c,out.position+rotate(p,out.yaw,out.pitch,out.bank),*map,&off);anyOffRoad|=off;}
   if(!anyOffRoad)return out;
  }
  // Fit a world-height plane through the tyre supports in the yaw-aligned frame.
  double matrix[3][4]{};
  for(auto p:wheels){
   auto q=rotate(p,0,out.pitch,out.bank);Vec world=out.position+rotate(p,out.yaw,out.pitch,out.bank);
   double h=authoredRoadside?roadsideHeight(t,c,world,*map):map->raisedHeight(world);out.raised|=authoredRoadside?std::abs(h-world.y)>.001:h>world.y+.001;
   double x[3]={1,q.x,q.z};for(int i=0;i<3;i++){for(int j=0;j<3;j++)matrix[i][j]+=x[i]*x[j];matrix[i][3]+=x[i]*(h-out.position.y);}
  }
  if(!out.raised)return out;
  for(int i=0;i<3;i++){
   int pivot=i;for(int j=i+1;j<3;j++)if(std::abs(matrix[j][i])>std::abs(matrix[pivot][i]))pivot=j;
   if(std::abs(matrix[pivot][i])<1e-9)return out;
   for(int k=0;k<4;k++)std::swap(matrix[i][k],matrix[pivot][k]);
   double divisor=matrix[i][i];for(int k=i;k<4;k++)matrix[i][k]/=divisor;
   for(int j=0;j<3;j++)if(j!=i){double f=matrix[j][i];for(int k=i;k<4;k++)matrix[j][k]-=matrix[i][k]*f;}
  }
  out.position.y+=authoredRoadside?matrix[0][3]:std::max(0.,matrix[0][3]);out.pitch=-std::atan(matrix[2][3]);out.bank=std::atan(matrix[1][3]*std::cos(out.pitch));
  // A rigid chassis cannot fit a crease exactly: support every tyre and the belly above it.
  std::vector<Vec> supports=wheels;for(double x:{-.65,0.,.65})for(double z:{-1.5,0.,1.5})supports.push_back({x,.12,z});
  for(int pass=0;pass<3;pass++){
   double lift=authoredRoadside?-1e30:0;for(auto p:supports){Vec q=out.position+rotate(p,out.yaw,out.pitch,out.bank);double h=authoredRoadside?roadsideHeight(t,c,q,*map):map->raisedHeight(q);lift=std::max(lift,h-q.y);}
   out.position.y+=lift;
  }
  out.position.y+=.012;return out;
 }
};
}
