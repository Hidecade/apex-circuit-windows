#pragma once
#include "GroundContact.h"
#include <set>
namespace apex {
// Presentation-only support for the actual posed mesh. Never changes VR events,
// planar movement, speed, collision impulses or the authored route.
struct CrashSupportMesh {
 std::vector<std::array<float,3>> pivots;
 std::vector<std::vector<Vec>> groups;
 void prepare(const CarMesh&mesh){
  pivots=mesh.pivots;groups.assign(pivots.size()+1,{});
  std::vector<std::set<std::array<float,3>>> unique(groups.size());
  for(const auto&t:mesh.triangles)for(int i=0;i<3;i++)unique[t.group].insert({t.vertices[i*3],t.vertices[i*3+1],t.vertices[i*3+2]});
  for(size_t g=0;g<groups.size();g++)for(auto p:unique[g])groups[g].push_back({p[0],p[1],p[2]});
 }
 static bool active(const Car&c){return c.vrState.crashRemaining>0||std::abs(c.visualYaw)>1e-6||std::abs(c.visualPitch)>1e-6||std::abs(c.visualRoll)>1e-6;}
 // Matches the body and steered/spinning wheel OpenGL matrix order exactly.
 Vec localPoint(const Car&c,size_t group,Vec p)const{
  if(group==0){p=GroundContact::rotate(p,0,c.pitch,0);p=GroundContact::rotate(p,0,0,c.roll);}
  else{
   p=GroundContact::rotate(p,0,c.tireAngle,0);
   if(group<=pivots.size()-2)p=GroundContact::rotate(p,c.wheelAngle*(c.kind==1&&group>2?.78:1),0,0);
   auto v=pivots[group-1];p=p+Vec{v[0],v[1],v[2]};
  }
  return Vec{0,c.crashHeight,0}+GroundContact::rotate(p,0,c.visualPitch,c.visualRoll);
 }
 // Project near the known route station: do not jump to a different road at a
 // crossover or to the other carriageway of the shared bridge.
 static double surfaceHeight(const Track&t,const Car&c,Vec world,const GroundSurfaceMap*map,bool raised){
  double s=c.s;
  for(int i=0;i<3;i++){auto r=t.at(s);s+=(world.x-r.p.x)*std::sin(r.yaw)+(world.z-r.p.z)*std::cos(r.yaw);}
  auto r=t.at(s);double d=(world.x-r.p.x)*std::cos(r.yaw)-(world.z-r.p.z)*std::sin(r.yaw);
  double h=t.position(s,d).y;
  if(map&&map->authoredRoadsideSupport()&&std::abs(d)>t.widthAt(s)/2)return map->roadsideHeight(world,h);
  if(map&&map->intermediateRoadsideSupport&&std::abs(d)>t.widthAt(s)/2-.2)return std::max(h,map->roadsideHeight(world,h));
  if(map&&(t.kind==0||t.kind==2)&&(raised||!t.paved(s,d,0)))h=map->raisedHeight({world.x,h,world.z});
  return h;
 }
 // The first projection station is identical for every mesh point. Reuse it;
 // the final road sample also already contains the height/bank for position().
 static double preparedSurfaceHeight(const Track&t,const Car&c,Vec world,const GroundSurfaceMap*map,bool raised,const Point&first,double firstSin,double firstCos,GroundSurfaceMap::SupportQuery*query){
  double s=c.s;s+=(world.x-first.p.x)*firstSin+(world.z-first.p.z)*firstCos;
  for(int i=1;i<3;i++){auto r=t.at(s);s+=(world.x-r.p.x)*std::sin(r.yaw)+(world.z-r.p.z)*std::cos(r.yaw);}
  auto r=t.at(s);double d=(world.x-r.p.x)*std::cos(r.yaw)-(world.z-r.p.z)*std::sin(r.yaw);
  double h=r.p.y+std::tan(r.bank)*d;
  if(map&&map->authoredRoadsideSupport()&&std::abs(d)>t.widthAt(s)/2)return query->roadsideHeight(world,h);
  if(map&&map->intermediateRoadsideSupport&&std::abs(d)>t.widthAt(s)/2-.2)return std::max(h,query->roadsideHeight(world,h));
  if(map&&(t.kind==0||t.kind==2)&&(raised||!t.paved(s,d,0)))h=query->height({world.x,h,world.z});return h;
 }
 double lift(const Track&t,const Car&c,const GroundContact&contact,const GroundSurfaceMap*map)const{
  if(!active(c)||groups.empty())return 0;
  std::optional<GroundSurfaceMap::SupportQuery> query;if(map)query.emplace(*map);
  Car display=c;if(contact.raised)display.roughness=0;
  Vec origin=contact.position+Vec{0,roadBump(display),0};double lift=0;auto first=t.at(c.s);double firstSin=std::sin(first.yaw),firstCos=std::cos(first.yaw);bool reference=GroundSurfaceMap::referenceSupportQueries;
  for(size_t g=0;g<groups.size();g++){
   auto transformed=[&](Vec p){return GroundContact::rotate(localPoint(c,g,p),contact.yaw,contact.pitch,contact.bank);};
   Vec offset=transformed({0,0,0}),x=transformed({1,0,0})-offset,y=transformed({0,1,0})-offset,z=transformed({0,0,1})-offset;
   for(auto p:groups[g]){
    Vec world=reference?origin+transformed(p):origin+offset+x*p.x+y*p.y+z*p.z;
    double floor=reference?surfaceHeight(t,c,world,map,contact.raised):preparedSurfaceHeight(t,c,world,map,contact.raised,first,firstSin,firstCos,query?&*query:nullptr);
    lift=std::max(lift,floor+.012-world.y);
   }
  }
  return lift;
 }
};
}
