#pragma once
#include "PersonPose.h"
namespace apex {
// Private reference torso/limbs plus independently authored appearance parts.
// Rigid part-local vertices follow the existing podium and pit motion matrices.
struct PeopleDesign {
 using Pose=std::array<VRPeopleMatrix,16>;
 struct Vertex {Vec position;std::array<float,2>uv;};
 struct Triangle {uint32_t part=0;int32_t texture=-1;uint32_t tint=0;std::array<float,3>rgb;std::array<Vertex,3>vertices;};
 struct Texture {uint32_t width=0,height=0,tint=0;std::vector<uint8_t>rgb;};
 std::array<std::vector<Triangle>,3>models;std::vector<Texture>textures;
 bool loaded()const{return textures.size()==4&&!models[0].empty()&&!models[1].empty()&&!models[2].empty();}
 bool load(const std::filesystem::path&path,std::string&error){
  PeopleDesign next;std::ifstream in(path,std::ios::binary);char magic[8];uint32_t models=0,textures=0,privateReference=0;
  auto read=[&](auto&v){return bool(in.read(reinterpret_cast<char*>(&v),sizeof(v)));};auto fail=[&](){error="Invalid APEX people design";return false;};
  if(!in.read(magic,8)||std::string(magic,8)!="APXPEO01"||!read(models)||!read(textures)||!read(privateReference)||models!=3||textures!=4||privateReference!=1)return fail();
  next.textures.resize(textures);for(auto&t:next.textures){if(!read(t.width)||!read(t.height)||!read(t.tint)||t.width!=1024||t.height!=1024||t.tint>1)return fail();t.rgb.resize(size_t(t.width)*t.height*3);if(!in.read(reinterpret_cast<char*>(t.rgb.data()),t.rgb.size()))return fail();}
  auto finite=[](float x,double bound){return std::isfinite(x)&&std::abs(x)<=bound;};
  for(auto&m:next.models){uint32_t count=0;if(!read(count)||count<1||count>20000)return fail();m.resize(count);
   for(auto&t:m){if(!read(t.part)||!read(t.texture)||!read(t.tint)||!in.read(reinterpret_cast<char*>(t.rgb.data()),12)||t.part>=16||t.texture< -1||t.texture>=int(textures)||t.tint>1)return fail();for(float x:t.rgb)if(!finite(x,1)||x<0)return fail();
    for(auto&v:t.vertices){float p[3];if(!in.read(reinterpret_cast<char*>(p),12)||!in.read(reinterpret_cast<char*>(v.uv.data()),8))return fail();for(float x:p)if(!finite(x,3))return fail();for(float x:v.uv)if(!finite(x,8))return fail();v.position={p[0],p[1],p[2]};}
   }
  }
  if(in.peek()!=std::char_traits<char>::eof())return fail();*this=std::move(next);error.clear();return true;
 }
 static Vec point(const Triangle&t,int corner,const Pose&pose){return pose[t.part].point(t.vertices[corner].position);}
 static std::array<uint8_t,3> recolour(std::array<uint8_t,3>pixel,std::array<float,3>team){
  if(pixel[0]>90&&pixel[0]>int(pixel[1])*2&&pixel[0]>int(pixel[2])*2){double red=pixel[0]/224.;for(int c=0;c<3;c++)pixel[c]=uint8_t(std::clamp(std::lround(team[c]*red*255),0l,255l));}return pixel;
 }
};
}
