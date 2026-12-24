#pragma once
#include "ApexCircuit.h"
#include "CourseScene.h"
#include <map>
namespace apex {
// Surface adapter for the redesigned course2 PIT. Presentation/support only;
// longitudinal/lateral simulation and authored floor vertices are untouched.
struct PitSurface {
 std::vector<SceneTriangle> faces;std::map<std::pair<int,int>,std::vector<size_t>> cells;
 void prepare(const CourseScene&s){
  faces.clear();cells.clear();if((s.kind!=0&&s.kind!=2&&s.kind!=6)||!s.look.ready())return;
  for(auto&t:s.triangles){auto&n=s.names[t.object];if(s.kind==0?n!="PIT_CLOCKWISE_ASPHALT":(n!="APEX199_PIT_ROAD"&&n!="APEX199_PIT_WORK_APRON"))continue;
   auto&a=t.vertices[0];auto&b=t.vertices[1];auto&c=t.vertices[2];if(std::abs((b.x-a.x)*(c.z-a.z)-(b.z-a.z)*(c.x-a.x))<1e-8)continue;
   size_t index=faces.size();faces.push_back(t);
   int x0=int(std::floor(std::min({a.x,b.x,c.x})/16)),x1=int(std::floor(std::max({a.x,b.x,c.x})/16));
   int z0=int(std::floor(std::min({a.z,b.z,c.z})/16)),z1=int(std::floor(std::max({a.z,b.z,c.z})/16));
   for(int x=x0;x<=x1;x++)for(int z=z0;z<=z1;z++)cells[{x,z}].push_back(index);
  }
 }
 bool height(Vec p,double&out)const{
  auto it=cells.find({int(std::floor(p.x/16)),int(std::floor(p.z/16))});if(it==cells.end())return false;
  bool found=false;double highest=-1e30;
  for(auto i:it->second){auto&v=faces[i].vertices;double ax=v[1].x-v[0].x,az=v[1].z-v[0].z,bx=v[2].x-v[0].x,bz=v[2].z-v[0].z,den=ax*bz-az*bx;
   double x=p.x-v[0].x,z=p.z-v[0].z,u=(x*bz-z*bx)/den,w=(ax*z-az*x)/den;if(u<-.00001||w<-.00001||u+w>1.00001)continue;
   double y=v[0].y+u*(v[1].y-v[0].y)+w*(v[2].y-v[0].y);if(std::abs(y-p.y)<5&&y>highest){highest=y;out=y;found=true;}
  }return found;
 }
 struct Pose {Vec position;double pitch=0,bank=0;bool valid=false;};
 Pose pose(Vec p,double yaw)const{
  Pose out;out.position=p;double centre;if(!height(p,centre))return out;
  Vec right{std::cos(yaw),0,-std::sin(yaw)},front{std::sin(yaw),0,std::cos(yaw)};
  double a=centre,b=centre,c=centre,d=centre;height(p+right*.5,a);height(p-right*.5,b);height(p+front*.5,c);height(p-front*.5,d);
  out.position.y=centre-.055;out.pitch=-std::atan(c-d);out.bank=std::atan((a-b)*std::cos(out.pitch));out.valid=true;return out;
 }
};
inline std::array<PitSurface,maxCourseCount> pitSurfaces;
}
