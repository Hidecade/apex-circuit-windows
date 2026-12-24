#pragma once
#include <array>
#include <vector>
#include <fstream>
#include <filesystem>
#include <cmath>
#include <cstdint>
#include <cstring>
namespace apex {
// Baked albedo/contact AO remain in APEXSCN1. Sidecar adds per-face material
// response without tessellation; tied to the exact merged scene bytes.
struct SceneLook {
 struct Material {uint32_t flags=0;float scale=1;};
 // Texture layer, UV mode, and surface response are the only payload bits.
 static bool canyonMaterial(uint32_t flags){return (flags&~0x1f0100b4u)==0x60000000u;}
 static unsigned canyonLayer(uint32_t flags){return ((flags>>24)&31u)|((flags>>11)&32u);}
 static bool canyonBake(uint32_t flags){return canyonMaterial(flags)&&canyonLayer(flags)>=10;}
 static bool monacoFacade(uint32_t flags){return (flags&0xffe0ffffu)==0x56000080u;}
 static unsigned monacoLayer(uint32_t flags){return (flags>>16)&31u;}
 std::vector<Material> materials;std::vector<uint16_t> faces;
 std::array<float,3> sun{{-.65f,1,-.5f}},diffuse{{1,1,1}};float exposure=0;
 bool ready()const{return !faces.empty();}
 bool load(const std::filesystem::path&path,const std::filesystem::path&scene,size_t triangles){
  *this={};SceneLook next;std::ifstream in(path,std::ios::binary),source(scene,std::ios::binary);
  auto read=[&](auto&v){return bool(in.read(reinterpret_cast<char*>(&v),sizeof(v)));};
  char magic[8];uint64_t expected;uint32_t count,materials,runs;
  if(!in.read(magic,8)||std::memcmp(magic,"APXLOOK1",8)||!read(expected)||!read(count)||count!=triangles||!read(materials)||!materials||materials>65535||!read(runs)||!runs||runs>count)return false;
  uint64_t hash=14695981039346656037ull;char block[65536];if(!source)return false;
  while(source){source.read(block,sizeof(block));for(std::streamsize i=0;i<source.gcount();i++){hash^=uint8_t(block[i]);hash*=1099511628211ull;}}
  if(hash!=expected)return false;
  for(auto&v:next.sun)if(!read(v)||!std::isfinite(v)||std::abs(v)>2)return false;
  float magnitude=0;for(auto v:next.sun)magnitude+=v*v;if(magnitude<.9||magnitude>1.1||next.sun[1]<=0)return false;
  for(auto&v:next.diffuse)if(!read(v)||!std::isfinite(v)||v<0||v>1)return false;
  if(!read(next.exposure)||!std::isfinite(next.exposure)||std::abs(next.exposure)>4)return false;
  next.materials.resize(materials);for(auto&m:next.materials){if(!read(m.flags)||!read(m.scale)||!std::isfinite(m.scale)||m.scale<0||m.scale>10000||(m.flags&0xff00)!=0||(m.flags&1))return false;}
  next.faces.reserve(count);for(uint32_t i=0;i<runs;i++){uint32_t run;uint16_t id;if(!read(run)||!run||!read(id)||id>=materials||run>count-next.faces.size())return false;next.faces.insert(next.faces.end(),run,id);}
  if(next.faces.size()!=count||in.peek()!=std::char_traits<char>::eof())return false;
  *this=std::move(next);return true;
 }
 Material at(size_t index)const{return ready()?materials[faces[index]]:Material{};}
};
}
