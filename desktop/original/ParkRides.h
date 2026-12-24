#pragma once
#include "CourseScene.h"
#include <algorithm>
#include <map>
#include <string_view>
namespace apex {
// Original park scenery only. World Y is up.
struct ParkRides {
 static constexpr double period=180;
 using Point=std::array<double,3>;
 struct Mounts {
  Point hub{},axis{};
  std::array<Point,8> cabins{};
  bool read(std::istream&in){
   std::string magic;
   auto readPoint=[&](Point&p){
    for(double&v:p)if(!(in>>v)||!std::isfinite(v)||std::abs(v)>10000)return false;
    return true;
   };
   if(!(in>>magic)||magic!="APXFERRIS1"||!readPoint(hub)||!readPoint(axis))return false;
   const double length=std::hypot(axis[0],axis[1],axis[2]);
   if(std::abs(length-1)>1e-5)return false;
   for(double&v:axis)v/=length;
   for(auto&cabin:cabins)if(!readPoint(cabin))return false;
   in>>std::ws;
   return in.eof();
  }
 };
 struct Part {int prototype=-1;bool rotor=false;Point anchor{};std::vector<SceneTriangle> triangles,farTriangles;};
 Mounts mounts{};bool authoredMounts=false;
 Point hub{},axis{0,0,1};std::vector<Part> parts;
 // Material chunks of a replacement cabin must share one suspension point.
 static std::string group(const std::string& n){
  constexpr std::string_view rotor="APEX_PARK_FERRIS_ROTOR";
  constexpr std::string_view cabin="APEX_PARK_FERRIS_CABIN_";
  if(n==rotor||(n.starts_with(rotor)&&n.size()>rotor.size()&&n[rotor.size()]=='_'))
   return std::string(rotor);
  if(n.starts_with(cabin)&&n.size()>=cabin.size()+2)
   return n.substr(0,cabin.size()+2);
  return {};
 }
 static bool animatedName(const std::string& n){
  return n=="APEX_PARK_FERRIS_ROTOR"||n.starts_with("APEX_PARK_FERRIS_ROTOR_")||
         n.starts_with("APEX_PARK_FERRIS_CABIN_");
 }
 void prepare(const CourseScene&s){
  parts.clear();hub={};axis={0,0,1};if(s.kind!=0)return;
  std::vector<int> objectPart(s.names.size(),-1);
  std::map<std::string,int> indices;
  std::vector<std::string> groups;
  bool castleWheel=false;
  for(size_t i=0;i<s.names.size();i++){
   auto key=group(s.names[i]);
   if(key.empty())continue;
   auto [it,inserted]=indices.emplace(key,int(parts.size()));
   if(inserted){
    groups.push_back(key);
    Part part;part.rotor=key=="APEX_PARK_FERRIS_ROTOR";
    parts.push_back(std::move(part));
   }
   objectPart[i]=it->second;
  }
  for(const auto&t:s.triangles){
   int i=objectPart[t.object];
   if(i<0)continue;
   castleWheel|=s.names[t.object].size()>groups[size_t(i)].size();
   parts[size_t(i)].triangles.push_back(t);
  }

  double rotorRadius=0;
  for(auto&part:parts){
   if(part.triangles.empty())continue;
   std::array<double,3> lo{{1e9,1e9,1e9}},hi{{-1e9,-1e9,-1e9}};
   for(const auto&t:part.triangles)for(const auto&v:t.vertices){
    double xyz[]={v.x,v.y,v.z};
    for(int k=0;k<3;k++){lo[k]=std::min(lo[k],xyz[k]);hi[k]=std::max(hi[k],xyz[k]);}
   }
   for(int k=0;k<3;k++)part.anchor[k]=(lo[k]+hi[k])/2;
   if(part.rotor){hub=part.anchor;rotorRadius=(hi[0]-lo[0])/2;}
   else part.anchor[1]=hi[1];
  }
  if(authoredMounts){
   hub=mounts.hub;
   axis=mounts.axis;
   for(size_t i=0;i<parts.size();i++){
    if(parts[i].rotor||parts[i].triangles.empty())continue;
    const auto&name=groups[i];
    const unsigned number=(name[name.size()-2]-'0')*10+(name.back()-'0');
    if(number<mounts.cabins.size())parts[i].anchor=mounts.cabins[number];
   }
  }else if(castleWheel&&rotorRadius>0){
   // Pivots lie inside the wheel rim, at its eight hanger crossbars.
   const double hangerRadius=rotorRadius*(.58425/.5924);
   for(size_t i=0;i<parts.size();i++){
    if(parts[i].rotor||parts[i].triangles.empty())continue;
    const auto&name=groups[i];
    const int number=(name[name.size()-2]-'0')*10+(name.back()-'0');
    const double angle=number*6.2831853071795864769/8;
    parts[i].anchor={hub[0]+hangerRadius*std::cos(angle),hub[1]+hangerRadius*std::sin(angle),hub[2]};
   }
  }
  std::erase_if(parts,[](const Part&part){return part.triangles.empty();});
  // Reuse the authored roof, floor, flag and hanger. Replace the small
  // balcony rails and columns with a continuous octagonal window drum.
  if(authoredMounts)for(auto& part:parts){
   if(part.rotor)continue;
   const auto [x,y,z]=part.anchor;
   SceneTriangle ivory{},blue{},gold{};
   double low=1e4,high=-1e4,radiusMax=0;
   for(const auto& t:part.triangles){
    const auto& name=s.names[t.object];
    if(name.ends_with("_IVORY_PAINT")){
     ivory=t;
     for(const auto& v:t.vertices){
      low=std::min(low,v.y-y);high=std::max(high,v.y-y);
      radiusMax=std::max(radiusMax,std::hypot(v.x-x,v.z-z));
     }
    }
    if(name.ends_with("_ROYAL_BLUE"))blue=t;
    if(name.ends_with("_GOLD"))gold=t;
   }
   if(!ivory.object||!blue.object||!gold.object||std::abs(low+5.81)>.1||
      std::abs(high+.42)>.1||std::abs(radiusMax-3.45)>.18)continue;
   for(const auto& t:part.triangles){
    double mid=(t.vertices[0].y+t.vertices[1].y+t.vertices[2].y)/3.-y;
    if(t.object!=ivory.object&&(t.object!=gold.object||mid>-.84||mid<-5.8))
     part.farTriangles.push_back(t);
   }
   auto band=[&](const SceneTriangle& material,double bottom,double top,double radius){
    auto point=[&](int i,double h){
     double a=i*6.283185307179586/8.;
     auto v=material.vertices[0];
     v.x=float(x+radius*std::cos(a));v.y=float(y+h);v.z=float(z+radius*std::sin(a));
     return v;
    };
    for(int i=0;i<8;++i){
     auto a=point(i,bottom),b=point(i,top),c=point(i+1,top),d=point(i+1,bottom);
     part.farTriangles.push_back({material.object,{a,b,c}});
     part.farTriangles.push_back({material.object,{a,c,d}});
    }
   };
   band(ivory,-5.86,-4.18,3.08);
   band(blue,-4.18,-1.26,3.08);
   band(ivory,-1.26,-.40,3.08);
  }
  // Modular wheel: CABIN_00 supplies the mesh for all authored mounts.
  if(authoredMounts && parts.size()==2){
   for(int i=0;i<2;i++){
    if(parts[i].rotor || !parts[1-i].rotor ||
       group(s.names[parts[i].triangles.front().object])!="APEX_PARK_FERRIS_CABIN_00")continue;
    for(size_t j=1;j<mounts.cabins.size();j++){
     Part p;p.prototype=i;p.anchor=mounts.cabins[j];parts.push_back(std::move(p));
    }
    break;
   }
  }
 }
 const std::vector<SceneTriangle>& geometry(const Part&p,bool distant)const{
  const auto&source=p.prototype<0?p:parts[p.prototype];
  return distant&&!source.farTriangles.empty()?source.farTriangles:source.triangles;
 }
 struct Rotation {double c,s;};
 Rotation rotation(double seconds)const{
  double angle=std::fmod(seconds,period)*6.2831853071795864769/period;
  return {std::cos(angle),std::sin(angle)};
 }
 SceneVertex transformed(const Part&p,SceneVertex v,double seconds)const{return transformed(p,v,rotation(seconds));}
 SceneVertex transformed(const Part&p,SceneVertex v,Rotation r)const{
  const auto [c,s]=r;
  if(p.prototype>=0){
   const auto& origin=parts[p.prototype].anchor;
   v.x+=float(p.anchor[0]-origin[0]);v.y+=float(p.anchor[1]-origin[1]);v.z+=float(p.anchor[2]-origin[2]);
  }
  const Point pivot=p.rotor?Point{v.x,v.y,v.z}:p.anchor;
  const double x=pivot[0]-hub[0],y=pivot[1]-hub[1],z=pivot[2]-hub[2];
  const auto [a,b,d]=axis;
  const double parallel=(a*x+b*y+d*z)*(1-c);
  // Rotate a wheel vertex or just the cabin's attachment point around the axle.
  v.x+=float((c-1)*x+s*(b*z-d*y)+a*parallel);
  v.y+=float((c-1)*y+s*(d*x-a*z)+b*parallel);
  v.z+=float((c-1)*z+s*(a*y-b*x)+d*parallel);
  return v;
 }
};
}
