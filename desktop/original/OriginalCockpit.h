#pragma once
#include "ApexCircuit.h"
#include <cstdint>
namespace apex {
// APEX original Blender glove/wheel mesh, independent of the reference format.
struct OriginalCockpitVertex {float position[3],normal[3],rgb[3];};
struct OriginalCockpitTriangle {uint32_t part;OriginalCockpitVertex vertices[3];};
static_assert(sizeof(OriginalCockpitTriangle)==112);
struct OriginalCockpit {
 std::vector<OriginalCockpitTriangle> triangles;
 bool worldSpace=false;
 std::array<float,3> steeringPivot{},needlePivot{};
 std::array<float,5> gearRect{}; // x, y, z, width, height, in car-local metres.
 bool loaded()const{return !triangles.empty();}
 bool read(std::istream&in,std::string&error){
  auto fail=[&](){error="Invalid original cockpit mesh";return false;};
  char magic[8];uint32_t count=0;
  if(!in.read(magic,8)||(std::string(magic,8)!="APXCP001"&&std::string(magic,8)!="APXCP002")||!in.read((char*)&count,4)||count<1||count>16000)return fail();
  bool world=std::string(magic,8)=="APXCP002";
  std::array<float,11> header{};
  if(world){
   if(!in.read((char*)header.data(),sizeof(header)))return fail();
   for(float x:header)if(!std::isfinite(x)||std::abs(x)>1)return fail();
   if(header[9]<=.001||header[10]<=.001||header[9]>.15||header[10]>.15)return fail();
  }
  std::vector<OriginalCockpitTriangle>next(count);if(!in.read((char*)next.data(),next.size()*sizeof(next[0])))return fail();
  std::array<size_t,5> parts{};
  for(const auto&t:next){if(t.part>(world?4:2))return fail();++parts[t.part];for(const auto&v:t.vertices){
   for(float x:v.position)if(!std::isfinite(x)||std::abs(x)>1)return fail();
   double n=0;for(float x:v.normal){if(!std::isfinite(x)||std::abs(x)>1.001)return fail();n+=x*x;}if(std::abs(n-1)>.01)return fail();
   for(float x:v.rgb)if(!std::isfinite(x)||x<0||x>1)return fail();
  }}
  if(!parts[0]||!parts[1]||!parts[2]||(world&&(!parts[3]||!parts[4]))||in.peek()!=std::char_traits<char>::eof())return fail();
  triangles=std::move(next);worldSpace=world;
  if(world){std::copy_n(header.begin(),3,steeringPivot.begin());std::copy_n(header.begin()+3,3,needlePivot.begin());std::copy_n(header.begin()+6,5,gearRect.begin());}
  error.clear();return true;
 }
 bool load(const std::filesystem::path&path,std::string&error){std::ifstream in(path,std::ios::binary);return read(in,error);}
 // Input is positive left. Viewed forwards along car +Z, screen right is -X;
 // rotating about world +Z therefore needs the opposite sign to the old overlay.
 static double steeringTurn(double steer){return -clamp(steer,-1,1)*127*128*vr::turn/65536;}
 // Clockwise from the driver's view after the proper Blender->car rotation.
 static double needleTurn(double rpm){return (clamp(rpm,0,18000)-3500)/18000*270*pi/180;}
 Vec posed(Vec p,uint32_t part,double steering,double rpm)const{
  if(part==3)return p;
  const auto&pivot=part==4?needlePivot:steeringPivot;double a=part==4?needleTurn(rpm):steering;
  p=p-Vec{pivot[0],pivot[1],pivot[2]};double cs=std::cos(a),sn=std::sin(a);
  return {pivot[0]+cs*p.x-sn*p.y,pivot[1]+sn*p.x+cs*p.y,pivot[2]+p.z};
 }
 // Display-only projection and steering; never modifies car physics or inputs.
 static Vec project(Vec p,double turn,double width,double aspectScale){
  double cs=std::cos(turn),sn=std::sin(turn),x=cs*p.x-sn*p.y,y=sn*p.x+cs*p.y;
  constexpr double pitch=-.19634954084936207;
  double up=std::cos(pitch)*y-std::sin(pitch)*p.z,depth=.68+std::sin(pitch)*y+std::cos(pitch)*p.z;
  // Both gloves fit at full lock. Cockpit HUD is placed to the lower left.
  return {width*.5+x/depth*480*aspectScale,510-up/depth*480,depth};
 }
 static std::array<float,3> shade(const OriginalCockpitVertex&v,double turn){
  double cs=std::cos(turn),sn=std::sin(turn),nx=cs*v.normal[0]-sn*v.normal[1],ny=sn*v.normal[0]+cs*v.normal[1];
  double diffuse=std::max(0.,-.36*nx+.58*ny-.73*v.normal[2]);
  double light=.72+.28*diffuse;std::array<float,3>rgb{};
  for(int k=0;k<3;k++){double x=v.rgb[k];double srgb=x<=.0031308?12.92*x:1.055*std::pow(x,1/2.4)-.055;rgb[k]=float(srgb*light);}return rgb;
 }
};
}
