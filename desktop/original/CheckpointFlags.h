#pragma once
#include "ApexCircuit.h"
#include "CourseScene.h"
#include "CheckpointLettering.h"
#include <map>
namespace apex {
struct CheckpointFlags {
 struct Attachment {std::array<SceneVertex,3> cloth;std::array<double,3> weight;};
 struct Part {Vec center,side,forward;double halfWidth=12,height=2.7,boldExpansion=0;bool canvas=false;std::vector<SceneTriangle> support;bool lettering=false,improved=false;int face=1,gate=0;std::vector<SceneTriangle> triangles,cloth;std::map<std::array<float,3>,Attachment> attachments;};
 std::vector<Part> parts;
 static bool animatedName(const std::string&name){return name.rfind("APEX_CHECK_FLAG_CLOTH_",0)==0||name.rfind("APEX_CHECK_FLAG_TEXT_",0)==0;}
 static double across(const Part&p,SceneVertex v){return (v.x-p.center.x)*p.side.x+(v.z-p.center.z)*p.side.z;}
 static SceneVertex wave(const Part&p,SceneVertex v,double seconds){
  double x=across(p,v),u=clamp(x/p.halfWidth,-1,1),envelope=std::max(0.,1-u*u);
  if(p.canvas){
   // A shared vertical displacement keeps the clipped vector type on the cloth.
   double t=seconds+.89*p.gate,phase=x*.86-t*3.1;
   double ripple=std::sin(phase)+.28*std::sin(2.3*phase+t*1.4);
   double lower=clamp(.5-(v.y-p.center.y)/p.height,0.,1.);
   double wind=envelope*(.22+.29*ripple+.13*std::sin(t*1.83)+lower*(.24+.16*std::sin(t*3.1)));
   v.x+=float(p.forward.x*wind);v.z+=float(p.forward.z*wind);
   v.y+=float(envelope*(-.39+.11*ripple+.045*std::sin(t*5.-x*1.6)));
   float shade=float(.93+envelope*(.087*std::cos(phase)+.042*std::cos(2.3*phase+t*1.4))-.055*lower);
   v.r*=shade;v.g*=shade;v.b*=shade;
   return v;
  }
  double d=envelope*(.25*std::sin(seconds*2.4-x*.65)+.08*std::sin(seconds*4.1-x*1.3));
  v.x+=float(p.forward.x*d);v.z+=float(p.forward.z*d);v.y-=float(.18*envelope);return v;
 }
 static bool attach(const Part&p,SceneVertex v,Attachment&result){
  double x=across(p,v),y=v.y,best=p.face<0?1e30:-1e30;bool found=false;
  for(const auto&t:p.cloth){double a=across(p,t.vertices[0]),b=across(p,t.vertices[1]),c=across(p,t.vertices[2]),ay=t.vertices[0].y,by=t.vertices[1].y,cy=t.vertices[2].y;
   double den=(by-cy)*(a-c)+(c-b)*(ay-cy);if(std::abs(den)<1e-10)continue;
   double u=((by-cy)*(x-c)+(c-b)*(y-cy))/den,w=((cy-ay)*(x-c)+(a-c)*(y-cy))/den,z=1-u-w;if(std::min({u,w,z})<-.0001)continue;
   double depth=0;std::array<double,3>weight{{u,w,z}};for(int j=0;j<3;j++)depth+=weight[j]*((t.vertices[j].x-p.center.x)*p.forward.x+(t.vertices[j].z-p.center.z)*p.forward.z);
   if(!found||(p.face<0?depth<best:depth>best)){found=true;best=depth;result={{t.vertices[0],t.vertices[1],t.vertices[2]},weight};}
  }return found;
 }
 static SceneVertex attached(const Part&p,SceneVertex v,const Attachment&a,double seconds){
  Vec position{};for(int j=0;j<3;j++){auto q=wave(p,a.cloth[j],seconds);position=position+Vec{q.x,q.y,q.z}*a.weight[j];}
  position=position+p.forward*(p.face*.035);v.x=float(position.x);v.y=float(position.y);v.z=float(position.z);return v;
 }
 // One crisp, bold vector inscription on every course. The same planar
 // outline is instanced on both sides; no low-resolution text texture.
#include "CanyonBanner.inc"
 static void legible(Part&p,uint32_t object){
  double sy=p.height*.70,sx=std::min(p.halfWidth*(p.canvas?1.39:1.76)/CheckpointLettering::width,sy*1.25);sy=std::min(sy,sx/.75);
  p.triangles.reserve(CheckpointLettering::triangles.size());
  for(auto indices:CheckpointLettering::triangles){SceneTriangle t;t.object=object;
   for(int j=0;j<3;j++){auto v=CheckpointLettering::vertices[indices[j]];auto q=p.center+p.side*((v[0]*sx+(p.canvas?.19*v[1]*sy:0))*p.face)+Vec{0,v[1]*sy,0};t.vertices[j]={float(q.x),float(q.y),float(q.z),.68f,.012f,.026f,1.f};}
   p.triangles.push_back(t);
  }
  // Match the cloth's horizontal strips. Splitting at every vertical row
  // would multiply text triangles unnecessarily; its wave depends on x.
  std::vector<double>stations;for(auto&t:p.cloth)for(auto v:t.vertices)stations.push_back(across(p,v));std::sort(stations.begin(),stations.end());std::vector<double>cuts;
  for(auto x:stations)if(cuts.empty()||x-cuts.back()>p.halfWidth/64)cuts.push_back(x);
  using Point=std::array<double,2>;std::vector<SceneTriangle>caps;
  for(const auto&t:p.triangles)for(size_t strip=1;strip<cuts.size();strip++){
   std::vector<Point>poly;double minX=1e30,maxX=-1e30;for(auto v:t.vertices){double x=across(p,v);poly.push_back({x,double(v.y)-p.center.y});minX=std::min(minX,x);maxX=std::max(maxX,x);}if(maxX<cuts[strip-1]||minX>cuts[strip])continue;
   for(int edge=0;edge<2&&!poly.empty();edge++){double boundary=cuts[strip-1+edge],sign=edge?-1:1;std::vector<Point>next;Point previous=poly.back();double dp=(previous[0]-boundary)*sign;
    for(auto current:poly){double dc=(current[0]-boundary)*sign;bool pin=dp>=-1e-9,cin=dc>=-1e-9;if(pin!=cin){double u=dp/(dp-dc);next.push_back({boundary,previous[1]+(current[1]-previous[1])*u});}if(cin)next.push_back(current);previous=current;dp=dc;}poly=std::move(next);
   }
   for(size_t j=1;j+1<poly.size();j++){std::array<Point,3>points{{poly[0],poly[j],poly[j+1]}};double area=(points[1][0]-points[0][0])*(points[2][1]-points[0][1])-(points[1][1]-points[0][1])*(points[2][0]-points[0][0]);if(std::abs(area)<1e-7)continue;SceneTriangle cap;cap.object=t.object;
    for(int k=0;k<3;k++){auto q=p.center+p.side*points[k][0]+Vec{0,points[k][1],0};cap.vertices[k]={float(q.x),float(q.y),float(q.z),.68f,.012f,.026f,1.f};}caps.push_back(cap);
   }
  }p.triangles=std::move(caps);
  for(const auto&t:p.triangles)for(auto v:t.vertices){auto key=std::array<float,3>{{v.x,v.y,v.z}};if(p.attachments.count(key))continue;Attachment a;if(attach(p,v,a))p.attachments[key]=a;}
 }
 void prepare(const CourseScene&scene,const Track&track){
  parts.clear();
  if(!scene.present)return;
  const int segments=track.kind==0?2:4;
  for(int gate=1;gate<segments;gate++){
   const double station=track.checkpointAlong(gate,segments);
   const auto road=track.at(station);
   Part banner;banner.gate=gate;banner.improved=true;
   banner.side={std::cos(road.yaw),0,-std::sin(road.yaw)};
   banner.forward={std::sin(road.yaw),0,std::cos(road.yaw)};
   // Keep the authored span and height where the existing banner fits.
   // Older park meshes can be rotated relative to the current road.
   const std::string name="APEX_CHECK_FLAG_CLOTH_"+std::to_string(gate);
   auto object=std::find(scene.names.begin(),scene.names.end(),name);
   uint32_t id=0;
   double lo=1e9,hi=-1e9,bottom=1e9,top=-1e9;
   if(object!=scene.names.end()){
    id=uint32_t(object-scene.names.begin());
    for(const auto&t:scene.triangles)if(t.object==id)for(const auto&v:t.vertices){
     double x=(v.x-road.p.x)*banner.side.x+(v.z-road.p.z)*banner.side.z;
     lo=std::min(lo,x);hi=std::max(hi,x);
     bottom=std::min(bottom,double(v.y));top=std::max(top,double(v.y));
    }
   }
   double outer=track.kind==0?road.roadWidth*.5+3.25:
      std::max(track.boundaryEdge(station,-1),track.boundaryEdge(station,1))+.35;
   outer=std::clamp(outer,road.roadWidth*.5+.65,12.25);
   banner.center=road.p+Vec{0,6.6,0};
   if(hi>lo&&std::min(hi,-lo)>road.roadWidth*.5+.3){
    outer=(hi-lo)*.5+.25;
    banner.center=road.p+banner.side*((hi+lo)*.5);
    banner.center.y=(bottom+top)*.5;
   }
   // SPECIAL checkpoint 2 is inside the 5.5 m harbour tunnel.
   if(track.kind==5&&gate==2)banner.center.y=road.p.y+4.20;
   canyonBanner(banner,scene,id,outer,road.p.y);
   banner.triangles=banner.cloth;
   parts.push_back(std::move(banner));
   const auto clothIndex=parts.size()-1;
   for(int face:{-1,1}){
    const auto& base=parts[clothIndex];
    Part text;text.gate=gate;text.lettering=text.canvas=text.improved=true;text.face=face;
    text.center=base.center;text.side=base.side;text.forward=base.forward;
    text.height=base.height;text.halfWidth=base.halfWidth;text.cloth=base.cloth;
    legible(text,id);
    parts.push_back(std::move(text));
   }
  }
 }
 SceneVertex transformed(const Part&p,SceneVertex v,double seconds)const{
  if(p.lettering&&p.improved){auto i=p.attachments.find({v.x,v.y,v.z});if(i!=p.attachments.end())return attached(p,v,i->second,seconds);Attachment a;if(attach(p,v,a))return attached(p,v,a,seconds);}
  return wave(p,v,seconds);
 }
};
}
