#pragma once
#include "PersonPose.h"
namespace apex {
// Private local character reference + independently authored garment/UV detail.
// Mesh vertices support blended skinning at the connected waist.
struct SideHostess {
 struct Vertex {Vec position;std::array<float,2>uv{};std::array<float,3>rgb{};std::array<uint32_t,4>bone{};std::array<float,4>weight{};};
 struct Triangle {int32_t texture=-1;std::array<Vertex,3>vertices;};
 using Pose=std::array<VRPeopleMatrix,16>;
 struct Model {std::vector<Triangle>triangles;std::vector<Pose>frames;Pose inverseBind;};
 struct Texture {uint32_t width=0,height=0;std::vector<uint8_t>rgb;};
 std::array<Model,3>models;std::array<Texture,2>textures;float fps=30;uint32_t count=0;
 bool loaded()const{return count==201&&!models[0].triangles.empty()&&models[0].frames.size()==count;}
 double duration()const{return loaded()?(count-1)/double(fps):0.;}
 bool load(const std::filesystem::path&path,std::string&error){
  SideHostess next;std::ifstream in(path,std::ios::binary);char magic[8];uint32_t modelCount=0,joints=0,textureCount=0,privateReference=0;
  auto read=[&](auto&v){return bool(in.read(reinterpret_cast<char*>(&v),sizeof(v)));};
  auto fail=[&](){error="Invalid APEX side-hostess mesh";return false;};
  if(!in.read(magic,8)||std::string(magic,8)!="APXRQ002"||!read(modelCount)||!read(next.count)||!read(joints)||!read(textureCount)||!read(privateReference)||!read(next.fps)||modelCount!=3||next.count!=201||joints!=16||textureCount!=2||privateReference!=1||next.fps!=30)return fail();
  for(auto&t:next.textures){if(!read(t.width)||!read(t.height)||t.width!=1024||t.height!=1024)return fail();t.rgb.resize(size_t(t.width)*t.height*3);if(!in.read(reinterpret_cast<char*>(t.rgb.data()),t.rgb.size()))return fail();}
  auto finite=[](float x,double bound){return std::isfinite(x)&&std::abs(x)<=bound;};
  for(auto&m:next.models){
   for(auto&matrix:m.inverseBind){float a[16];if(!in.read(reinterpret_cast<char*>(a),64))return fail();for(int i=0;i<16;i++){if(!finite(a[i],5))return fail();matrix.m[i]=a[i];}if(std::abs(a[3])+std::abs(a[7])+std::abs(a[11])+std::abs(a[15]-1)>.0001)return fail();for(int c=0;c<3;c++)for(int d=c;d<3;d++){double dot=0;for(int r=0;r<3;r++)dot+=a[c*4+r]*a[d*4+r];if(std::abs(dot-(c==d?1.:0.))>.002)return fail();}}

   uint32_t triangles=0;if(!read(triangles)||!triangles||triangles>10000)return fail();m.triangles.resize(triangles);
   for(auto&t:m.triangles){
    if(!read(t.texture)||t.texture< -1||t.texture>1)return fail();
    for(auto&v:t.vertices){
     float p[3];if(!in.read(reinterpret_cast<char*>(p),12)||!in.read(reinterpret_cast<char*>(v.uv.data()),8)||!in.read(reinterpret_cast<char*>(v.rgb.data()),12)||!in.read(reinterpret_cast<char*>(v.bone.data()),16)||!in.read(reinterpret_cast<char*>(v.weight.data()),16))return fail();
     for(float x:p)if(!finite(x,5))return fail();v.position={p[0],p[1],p[2]};
     for(float x:v.uv)if(!finite(x,8))return fail();for(float x:v.rgb)if(!finite(x,1)||x<0)return fail();
     double total=0;for(int i=0;i<4;i++){if(v.bone[i]>=16||!finite(v.weight[i],1)||v.weight[i]<0)return fail();total+=v.weight[i];}if(std::abs(total-1)>.0001)return fail();
    }
   }
   m.frames.resize(next.count);
   for(auto&pose:m.frames)for(auto&matrix:pose){float a[16];if(!in.read(reinterpret_cast<char*>(a),64))return fail();for(int i=0;i<16;i++){if(!finite(a[i],5))return fail();matrix.m[i]=a[i];}if(std::abs(a[3])+std::abs(a[7])+std::abs(a[11])+std::abs(a[15]-1)>.0001)return fail();for(int c=0;c<3;c++)for(int d=c;d<3;d++){double dot=0;for(int r=0;r<3;r++)dot+=a[c*4+r]*a[d*4+r];if(std::abs(dot-(c==d?1.:0.))>.002)return fail();}}
  }
  if(in.peek()!=std::char_traits<char>::eof())return fail();*this=std::move(next);error.clear();return true;
 }
 Pose pose(int model,double time)const{
  if(!loaded())return {};time=std::isfinite(time)?std::max(0.,time):0.;double f=std::fmod(time,duration())*fps;
  uint32_t a=std::min(uint32_t(f),count-1),b=std::min(a+1,count-1);double u=f-a;auto&m=models[std::clamp(model,0,2)];Pose out;
  for(int i=0;i<16;i++){out[i]=blendPersonOrientation(m.frames[a][i],m.frames[b][i],u);for(int j=12;j<15;j++)out[i].m[j]=m.frames[a][i].m[j]*(1-u)+m.frames[b][i].m[j]*u;}return out;
 }
 Pose retarget(int model,const Pose&parts)const{Pose result;const auto&rest=models[std::clamp(model,0,2)].inverseBind;for(int i=0;i<16;i++)result[i]=parts[i]*rest[i];return result;}
 static Vec skin(const Vertex&v,const Pose&pose){Vec out{};for(int i=0;i<4;i++)if(v.weight[i]>0)out=out+pose[v.bone[i]].point(v.position)*v.weight[i];return out;}
};
}
