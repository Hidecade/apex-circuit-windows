#pragma once
#include "CarMesh.h"
#include <vector>
#include <cmath>
namespace apex {
struct BodyNameVertex {float x,y,z,u,v;};
struct BodyNameTriangle {BodyNameVertex vertex[3];uint8_t tint;float luminance;int side;};
inline bool oldRearWingName(const MeshTriangle&t){return t.tint>=2&&t.tint<=17&&(t.vertices[2]+t.vertices[5]+t.vertices[8])/3< -1.5&&(t.vertices[1]+t.vertices[4]+t.vertices[7])/3>.9;}
inline bool rearWingTop(const MeshTriangle&t){return !t.group&&(t.tint<=1||t.tint==18)&&t.normal[1]>.65&&(t.vertices[2]+t.vertices[5]+t.vertices[8])/3< -1.85&&(t.vertices[1]+t.vertices[4]+t.vertices[7])/3>.95&&std::abs((t.vertices[0]+t.vertices[3]+t.vertices[6])/3)<.75;}
inline std::array<double,4> rearWingNameBounds(const CarMesh&mesh){
 std::array<double,4>b{{10,-10,10,-10}};for(auto&t:mesh.triangles)if(rearWingTop(t))for(int i=0;i<3;i++){auto p=t.vertices+3*i;b[0]=std::min(b[0],double(p[0]));b[1]=std::max(b[1],double(p[0]));b[2]=std::min(b[2],double(p[2]));b[3]=std::max(b[3],double(p[2]));}return b;
}
inline std::vector<BodyNameTriangle> wingNameGlyph(const CarMesh&mesh,double x0,double x1,double z0,double z1,double u0,double u1,double v0,double v1){
 std::vector<BodyNameTriangle>out;
 for(auto&t:mesh.triangles)if(rearWingTop(t)){
  std::vector<BodyNameVertex>p;for(int i=0;i<3;i++){auto v=t.vertices+3*i;p.push_back({v[0],v[1],v[2],0,0});}
  for(int plane=0;plane<4&&!p.empty();plane++){
   auto dist=[&](auto&a){return plane==0?a.x-std::min(x0,x1):plane==1?std::max(x0,x1)-a.x:plane==2?a.z-std::min(z0,z1):std::max(z0,z1)-a.z;};
   std::vector<BodyNameVertex>q;auto a=p.back();double da=dist(a);for(auto b:p){double db=dist(b);if((da>=0)!=(db>=0)){double f=da/(da-db);q.push_back({float(a.x+(b.x-a.x)*f),float(a.y+(b.y-a.y)*f),float(a.z+(b.z-a.z)*f),0,0});}if(db>=0)q.push_back(b);a=b;da=db;}p=std::move(q);
  }
  for(auto&q:p){q.y+=.004f;q.u=float(u0+(u1-u0)*(q.x-x0)/(x1-x0));q.v=float(v0+(v1-v0)*(q.z-z0)/(z1-z0));}
  for(size_t i=1;i+1<p.size();i++)out.push_back({{p[0],p[i],p[i+1]},t.tint,.2126f*t.rgb[0]+.7152f*t.rgb[1]+.0722f*t.rgb[2],0});
 }return out;
}
// Clip a glyph onto the actual sidepod triangles. No floating rectangular
// plate, mirrored letters, or modifications to the source car mesh.
inline std::vector<BodyNameTriangle> bodyNameGlyph(const CarMesh&mesh,int side,
 double z0,double z1,double y0,double y1,double u0,double u1,double v0,double v1){
 std::vector<BodyNameTriangle>out;
 for(const auto&t:mesh.triangles){
  if(t.group||side*t.normal[0]<.45||t.tint>1&&t.tint<18)continue;
  std::vector<BodyNameVertex>p;
  for(int i=0;i<3;i++){auto q=t.vertices+3*i;p.push_back({q[0],q[1],q[2],0,0});}
  double meanX=(p[0].x+p[1].x+p[2].x)/3;if(side*meanX<.30)continue;
  for(int plane=0;plane<4&&!p.empty();plane++){
   auto distance=[&](const BodyNameVertex&a){return plane==0?a.z-std::min(z0,z1):plane==1?std::max(z0,z1)-a.z:plane==2?a.y-y0:y1-a.y;};
   auto mix=[](const BodyNameVertex&a,const BodyNameVertex&b,double f){return BodyNameVertex{float(a.x+(b.x-a.x)*f),float(a.y+(b.y-a.y)*f),float(a.z+(b.z-a.z)*f),0,0};};
   std::vector<BodyNameVertex>q;auto a=p.back();double da=distance(a);
   for(auto b:p){double db=distance(b);if((da>=0)!=(db>=0))q.push_back(mix(a,b,da/(da-db)));if(db>=0)q.push_back(b);a=b;da=db;}p=std::move(q);
  }
  for(auto&q:p){q.x+=side*.0035f;q.u=float(u0+(u1-u0)*(q.z-z0)/(z1-z0));q.v=float(v1+(v0-v1)*(q.y-y0)/(y1-y0));}
  for(size_t i=1;i+1<p.size();i++)out.push_back({{p[0],p[i],p[i+1]},t.tint,.2126f*t.rgb[0]+.7152f*t.rgb[1]+.0722f*t.rgb[2],side});
 }
 return out;
}
}
