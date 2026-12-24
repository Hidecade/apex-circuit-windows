#pragma once
#include "ApexCircuit.h"
#include "CourseScene.h"
#include <cstdlib>
namespace apex {
struct CoasterRide {
 struct Frame {Vec position,right{1,0,0},up{0,1,0},forward{0,0,1};double speed=0;};
 struct CarPart {int car=0;std::vector<SceneTriangle> local;};
 std::vector<Vec> path,railRights;std::vector<double> distances,times;std::vector<CarPart> cars;double totalLength=0,period=0,top=0;bool authoredInversion=false;
 struct Motion {
  std::vector<std::array<Frame,4>> poses;
  double fps=0;
  bool load(const std::filesystem::path&path){
   std::ifstream in(path);std::string tag,extra;size_t count=0;Motion next;
   if(!(in>>tag>>next.fps>>count)||tag!="APEXCOASTER1"||!std::isfinite(next.fps)||next.fps<12||next.fps>120||count<8||count>20000)return false;
   next.poses.resize(count);
   for(auto&row:next.poses)for(auto&frame:row){
    for(auto*v:{&frame.position,&frame.right,&frame.forward})
     for(auto*x:{&v->x,&v->y,&v->z})if(!(in>>*x)||!std::isfinite(*x)||std::abs(*x)>5000)return false;
    if(std::abs(length(frame.right)-1)>.02||std::abs(length(frame.forward)-1)>.02||std::abs(dot(frame.right,frame.forward))>.02)return false;
   }
   if(in>>extra)return false;
   *this=std::move(next);return true;
  }
 } motion;
 static int currentCar(const std::string&name){
  for(const std::string prefix:{"CASTLE_LEFT_COASTER_CAR_","CASTLE_LEFT_COASTER_WHEELS_"})
   if(name.size()==prefix.size()+1&&name.compare(0,prefix.size(),prefix)==0&&name.back()>='0'&&name.back()<='3')return name.back()-'0';
  return -1;
 }
 static bool animatedName(const std::string&n){return currentCar(n)>=0||n.rfind("APEX_PARK_COASTER_CAR_",0)==0;}
 static double dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
 static Vec cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
 static Vec unit(Vec v){return v*(1/std::max(1e-12,length(v)));}
 bool ready()const{return (!motion.poses.empty()||(path.size()>=8&&period>0))&&cars.size()==4;}
 double speedAt(double y)const{return clamp(std::sqrt(49+19.62*std::max(0.,top-y)),7,20);}
 Frame atDistance(double s)const{
  Frame frame;if(path.size()<8||totalLength<=0)return frame;
  s=std::fmod(s+totalLength*100,totalLength);size_t i=std::min(path.size()-1,size_t(std::upper_bound(distances.begin(),distances.end(),s)-distances.begin()-1));
  double u=(s-distances[i])/(distances[i+1]-distances[i]);size_t n=path.size();Vec a=path[(i+n-1)%n],b=path[i],c=path[(i+1)%n],d=path[(i+2)%n];
  frame.position=(b*2+(c-a)*u+(a*2-b*5+c*4-d)*(u*u)+(b*3-a-c*3+d)*(u*u*u))*.5;
  frame.forward=unit(((c-a)+(a*2-b*5+c*4-d)*(2*u)+(b*3-a-c*3+d)*(3*u*u))*.5);
  if(authoredInversion&&railRights.size()==n){
   // Cross-ties carry the authored roll through vertical/inverted sections.
   // Project the interpolated rail axis onto the actual spline tangent plane.
   Vec right=railRights[i]*(1-u)+railRights[(i+1)%n]*u;
   right=right-frame.forward*dot(right,frame.forward);frame.right=unit(right);
  }else frame.right=unit(cross({0,1,0},frame.forward));
  frame.up=unit(cross(frame.forward,frame.right));frame.speed=speedAt(frame.position.y);return frame;
 }
 Frame pose(double seconds,int car=0)const{
  if(!motion.poses.empty()){
   double t=std::fmod(std::max(0.,seconds)*motion.fps,double(motion.poses.size()));
   size_t i=size_t(t),j=(i+1)%motion.poses.size();double u=t-i;
   const auto&a=motion.poses[i].at(size_t(car));const auto&b=motion.poses[j].at(size_t(car));
   Frame out;out.position=a.position*(1-u)+b.position*u;
   out.forward=unit(a.forward*(1-u)+b.forward*u);
   Vec r=a.right*(1-u)+b.right*u;
   out.right=unit(r-out.forward*dot(r,out.forward));out.up=unit(cross(out.forward,out.right));
   out.speed=length(b.position-a.position)*motion.fps;return out;
  }
  if(path.size()<8||period<=0)return {};
  double t=std::fmod(seconds+times[18%path.size()]+period*100,period);size_t i=std::min(path.size()-1,size_t(std::upper_bound(times.begin(),times.end(),t)-times.begin()-1));
  double s=distances[i]+(distances[i+1]-distances[i])*(t-times[i])/(times[i+1]-times[i]);return atDistance(s-car*2.35);
 }
 void prepare(const CourseScene&scene){
  path.clear();railRights.clear();distances.clear();times.clear();cars.clear();totalLength=period=top=0;authoredInversion=false;if(scene.kind!=0)return;
  if(!motion.poses.empty()){
   period=double(motion.poses.size())/motion.fps;
   for(const auto&row:motion.poses)for(const auto&frame:row)
    authoredInversion|=cross(frame.forward,frame.right).y<-.35;
   std::array<CarPart,4> parts;
   for(auto t:scene.triangles){
    int car=currentCar(scene.names[t.object]);if(car<0)continue;
    auto frame=pose(0,car);
    for(auto&v:t.vertices){
     Vec d=Vec{v.x,v.y,v.z}-frame.position;
     v.x=float(dot(d,frame.right));v.y=float(dot(d,frame.up));v.z=float(dot(d,frame.forward));
    }
    parts[car].car=car;parts[car].local.push_back(t);
   }
   for(auto&part:parts)if(!part.local.empty())cars.push_back(std::move(part));
   return;
  }
  auto found=std::find(scene.names.begin(),scene.names.end(),"RICH_PARK_ROLLERCOASTER_ADJACENT");if(found==scene.names.end())return;uint32_t object=uint32_t(found-scene.names.begin());std::vector<const SceneTriangle*> mesh;
  for(const auto&t:scene.triangles)if(t.object==object)mesh.push_back(&t);
  // Independently authored track consists of box beams: a yellow cross-tie
  // every station. Their existing ordered geometry is the route authority.
  for(size_t k=0;k+11<mesh.size();k+=12){
   const auto&c=mesh[k]->vertices[0];if(!(c.r>.85&&c.g>.5&&c.g<.8&&c.b<.09))continue;
   Vec center{};for(size_t j=0;j<12;j++)for(const auto&v:mesh[k+j]->vertices)center=center+Vec{v.x,v.y,v.z}*(1./36);path.push_back(center);top=std::max(top,center.y);
   const auto&a=mesh[k]->vertices[0];const auto&b=mesh[k]->vertices[1];railRights.push_back(unit({b.x-a.x,b.y-a.y,b.z-a.z}));
  }
  if(path.size()<8){path.clear();return;}
  for(size_t i=0;i<path.size();i++){
   Vec tangent=unit(path[(i+1)%path.size()]-path[(i+path.size()-1)%path.size()]);
   authoredInversion|=cross(tangent,railRights[i]).y<-.35;
  }
  distances.push_back(0);times.push_back(0);
  for(size_t i=0;i<path.size();i++){auto b=path[(i+1)%path.size()];double ds=length(b-path[i]);totalLength+=ds;period+=ds/speedAt((path[i].y+b.y)*.5);distances.push_back(totalLength);times.push_back(period);}
  for(size_t object=0;object<scene.names.size();object++)if(animatedName(scene.names[object])){
   int car=std::atoi(scene.names[object].c_str()+std::string("APEX_PARK_COASTER_CAR_").size());if(car<0||car>3)continue;CarPart part;part.car=car;auto frame=pose(0,car);
   for(auto t:scene.triangles)if(t.object==object){for(auto&v:t.vertices){Vec d=Vec{v.x,v.y,v.z}-frame.position;v.x=float(dot(d,frame.right));v.y=float(dot(d,frame.up));v.z=float(dot(d,frame.forward));}part.local.push_back(t);}
   if(!part.local.empty())cars.push_back(std::move(part));
  }
 }
 static SceneVertex transform(SceneVertex v,const Frame&frame){Vec p=frame.position+frame.right*v.x+frame.up*v.y+frame.forward*v.z;v.x=float(p.x);v.y=float(p.y);v.z=float(p.z);return v;}
};
}
