#pragma once
#include "PersonPose.h"
namespace apex {
// User-supplied characters. Each influence is stored in its existing motion-part
// coordinates; no reference-person geometry is included in this new bank.
struct CharacterDesign {
 using Pose=std::array<VRPeopleMatrix,16>;
 struct Vertex {std::array<uint32_t,4>bone{};std::array<float,4>weight{};std::array<Vec,4>local{};std::array<float,2>uv{};};
 struct Model {uint32_t texture=0;std::vector<Vertex>vertices;std::vector<std::array<uint32_t,3>>triangles;};
 struct Texture {uint32_t width=0,height=0;std::vector<uint8_t>rgb;};
 std::array<Model,4>models;std::array<Texture,4>textures;bool ready=false;
 bool loaded()const{return ready;}
 bool load(const std::filesystem::path&path,std::string&error){
  CharacterDesign next;std::ifstream in(path,std::ios::binary);char magic[8];uint32_t modelsCount,texturesCount,joints;
  auto read=[&](auto&v){return bool(in.read(reinterpret_cast<char*>(&v),sizeof(v)));};auto fail=[&](){error="Invalid supplied character bank";return false;};
  if(!in.read(magic,8)||std::string(magic,8)!="APXCHR01"||!read(modelsCount)||!read(texturesCount)||!read(joints)||modelsCount!=4||texturesCount!=4||joints!=16)return fail();
  for(auto&t:next.textures){if(!read(t.width)||!read(t.height)||t.width!=2048||t.height!=2048)return fail();t.rgb.resize(size_t(t.width)*t.height*3);if(!in.read(reinterpret_cast<char*>(t.rgb.data()),t.rgb.size()))return fail();}
  auto finite=[](float x,float bound){return std::isfinite(x)&&std::abs(x)<=bound;};
  for(auto&m:next.models){uint32_t vertices,triangles;if(!read(m.texture)||m.texture>=4||!read(vertices)||!read(triangles)||vertices<1||vertices>100000||triangles<1||triangles>60000)return fail();m.vertices.resize(vertices);m.triangles.resize(triangles);
   for(auto&v:m.vertices){if(!in.read(reinterpret_cast<char*>(v.bone.data()),16)||!in.read(reinterpret_cast<char*>(v.weight.data()),16))return fail();double total=0;for(int k=0;k<4;k++){if(v.bone[k]>=16||!finite(v.weight[k],1)||v.weight[k]<0)return fail();total+=v.weight[k];float a[3];if(!in.read(reinterpret_cast<char*>(a),12))return fail();for(float x:a)if(!finite(x,4))return fail();v.local[k]={a[0],a[1],a[2]};}if(std::abs(total-1)>.0001||!in.read(reinterpret_cast<char*>(v.uv.data()),8))return fail();for(float x:v.uv)if(!finite(x,8))return fail();}
   for(auto&t:m.triangles){if(!in.read(reinterpret_cast<char*>(t.data()),12))return fail();for(auto i:t)if(i>=vertices)return fail();}
  }
  if(in.peek()!=std::char_traits<char>::eof())return fail();next.ready=true;*this=std::move(next);error.clear();return true;
 }
 static Vec skin(const Vertex&v,const Pose&pose){Vec out{};for(int i=0;i<4;i++)if(v.weight[i]>0)out=out+pose[v.bone[i]].point(v.local[i])*v.weight[i];return out;}
 static VRPeopleMatrix inverseRigid(const VRPeopleMatrix&a){VRPeopleMatrix r;for(int c=0;c<3;c++)for(int row=0;row<3;row++)r.m[c*4+row]=a.m[row*4+c];auto t=r.point({-a.m[12],-a.m[13],-a.m[14]});r.m[12]=t.x;r.m[13]=t.y;r.m[14]=t.z;return r;}
};
}
