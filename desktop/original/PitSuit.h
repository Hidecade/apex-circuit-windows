#pragma once
#include "DriverSuit.h"
#include <cmath>
namespace apex {
// UV garment mask made from the supplied worker's actual geometry/bone weights.
// Head, cap, hair, hands, boots, skin and logos are outside dye regions.
struct PitSuit {
 std::vector<uint8_t>mask;uint32_t width=0,height=0;
 template<class Model>bool load(const std::filesystem::path&path,const Model&m){
  *this={};std::ifstream in(path,std::ios::binary);char magic[8];uint32_t w,h,n;uint64_t hash;
  auto read=[&](auto&v){return bool(in.read(reinterpret_cast<char*>(&v),sizeof(v)));};
  if(!in.read(magic,8)||std::memcmp(magic,"APXPITS1",8)||!read(w)||!read(h)||w!=m.width||h!=m.height||w!=2048||h!=2048||!read(hash)||hash!=DriverSuit::fingerprint(m)||!read(n)||!n||n>w*h)return false;
  std::vector<uint8_t>next;next.reserve(size_t(w)*h);
  for(uint32_t i=0;i<n;i++){uint32_t run;uint8_t dye;if(!read(run)||!read(dye)||!run||dye>2||run>size_t(w)*h-next.size())return false;next.insert(next.end(),run,dye);}
  if(next.size()!=size_t(w)*h||in.peek()!=std::char_traits<char>::eof())return false;mask=std::move(next);width=w;height=h;return true;
 }
 template<class Model>std::vector<uint8_t>pixels(const Model&m,int kind)const{
  auto out=m.rgb;if(mask.size()*3!=out.size())return out;const auto&p=DriverSuit::palettes[std::clamp(kind,0,7)];
  for(size_t i=0;i<mask.size();i++)if(mask[i]){
   float light=float(std::max({m.rgb[i*3],m.rgb[i*3+1],m.rgb[i*3+2]}))/255.f;
   float shade=mask[i]==1?std::clamp(.48f+.60f*std::sqrt(light),0.f,1.f):light;
   const auto&colour=mask[i]==1?p.main:p.accent;
   for(int c=0;c<3;c++)out[i*3+c]=uint8_t(std::clamp(int(colour[c]*shade*255+.5f),0,255));
  }return out;
 }
};
}
