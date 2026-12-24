#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <vector>
namespace apex {
// Display colours from cars_new_design.blend (linear material -> sRGB).
// Keep all original black panels, stitching, logos, hair and skin outside dye UVs.
struct DriverSuit {
 struct Palette {std::array<float,3> main,accent;};
 static constexpr std::array<Palette,8> palettes{{
  {{{.865f,.070f,.112f}},{{.96f,.96f,.94f}}},
  {{{.039f,.190f,.424f}},{{1.f,.800f,.030f}}},
  {{{.94f,.94f,.92f}},{{.900f,.078f,.039f}}},
  {{{.065f,.070f,.080f}},{{.950f,.750f,.078f}}},
  {{{1.f,.849f,.051f}},{{.078f,.221f,.520f}}},
  {{{.051f,.601f,.366f}},{{1.f,.840f,.030f}}},
  {{{.051f,.172f,.461f}},{{1.f,.820f,.035f}}},
  {{{.780f,.827f,.860f}},{{.950f,.039f,.039f}}}
 }};
 std::vector<uint8_t> mask;uint32_t width=0,height=0;
 template<class Model>static uint64_t fingerprint(const Model&m){
  uint64_t h=14695981039346656037ull;
  auto add=[&](const void*p,size_t n){auto b=static_cast<const uint8_t*>(p);for(size_t j=0;j<n;j++){h^=b[j];h*=1099511628211ull;}};
  add(m.rgb.data(),m.rgb.size());for(auto&v:m.vertices)add(v.uv.data(),8);for(auto&t:m.triangles)add(t.data(),12);return h;
 }
 template<class Models>bool load(const std::filesystem::path&path,const Models&models){
  // Atomic reload: never retain a mask for an unrelated re-exported atlas.
  mask.clear();width=height=0;std::ifstream in(path,std::ios::binary);char magic[8];uint32_t w,h,n;std::array<uint64_t,3> hashes;
  auto read=[&](auto&v){return bool(in.read(reinterpret_cast<char*>(&v),sizeof(v)));};
  if(!in.read(magic,8)||std::memcmp(magic,"APXSUIT1",8)||!read(w)||!read(h)||w!=2048||h!=2048)return false;
  for(int i=0;i<3;i++)if(!read(hashes[i])||models[i].width!=w||models[i].height!=h||hashes[i]!=fingerprint(models[i]))return false;
  if(!read(n)||!n||n>w*h)return false;std::vector<uint8_t> next;next.reserve(size_t(w)*h);
  for(uint32_t i=0;i<n;i++){uint32_t run;uint8_t dye;if(!read(run)||!read(dye)||!run||dye>2||run>size_t(w)*h-next.size())return false;next.insert(next.end(),run,dye);}
  if(next.size()!=size_t(w)*h||in.peek()!=std::char_traits<char>::eof())return false;
  mask=std::move(next);width=w;height=h;return true;
 }
 template<class Models>std::vector<uint8_t> pixels(const Models&models,int actor,int kind)const{
  auto out=models[actor].rgb;if(mask.size()*3!=out.size())return out;
  const auto&base=models[0].rgb;const auto&p=palettes[std::clamp(kind,0,7)];
  for(size_t i=0;i<mask.size();i++)if(mask[i]){
   // The canonical red suit supplies fabric detail; identity pixels use actor RGB.
   if(kind==0){for(int c=0;c<3;c++)out[i*3+c]=base[i*3+c];continue;}
   float shade=float(std::max({base[i*3],base[i*3+1],base[i*3+2]}))/255.f;
   const auto&colour=mask[i]==1?p.main:p.accent;
   for(int c=0;c<3;c++)out[i*3+c]=uint8_t(std::clamp(int(colour[c]*shade*255.f+.5f),0,255));
  }return out;
 }
 // Native actors swap stands with the player. Resolve finish-order identity first.
 static int place(int actor,int playerRank){return actor==0?playerRank:(actor==playerRank-1?1:actor+1);}
};
}
