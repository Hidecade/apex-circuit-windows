#pragma once
#include "CarMesh.h"
#include <filesystem>
#include <fstream>
namespace apex {
// Semantic draw mask only; the source car triangles/collision mesh stay exact.
struct CarOccupants {
 std::vector<std::vector<uint8_t>> masks;
 static uint64_t fingerprint(const CarMesh&m){uint64_t h=14695981039346656037ull;for(const auto&t:m.triangles)for(size_t i=0;i<sizeof(t);i++){h^=reinterpret_cast<const uint8_t*>(&t)[i];h*=1099511628211ull;}return h;}
 template<size_t N>bool load(const std::filesystem::path&path,const std::array<CarMesh,N>&meshes,std::string&error){
  std::ifstream in(path,std::ios::binary);char magic[8];uint32_t count=0;CarOccupants next;
  auto read=[&](auto&x){return bool(in.read(reinterpret_cast<char*>(&x),sizeof(x)));};auto fail=[&](){error="Invalid ceremony car occupant mask";return false;};
  if(!in.read(magic,8)||std::string(magic,8)!="APXOCC01"||!read(count)||count!=N)return fail();
  for(const auto&m:meshes){uint32_t triangles=0,n=0;uint64_t hash=0;if(!read(triangles)||triangles!=m.triangles.size()||!read(hash)||hash!=fingerprint(m)||!read(n)||!n||n>=triangles)return fail();std::vector<uint8_t>mask(triangles);uint32_t previous=0;
   for(uint32_t i=0;i<n;i++){uint32_t index;if(!read(index)||index>=triangles||(i&&index<=previous)||m.triangles[index].group)return fail();mask[index]=1;previous=index;}next.masks.push_back(std::move(mask));
  }if(in.peek()!=std::char_traits<char>::eof())return fail();*this=std::move(next);error.clear();return true;
 }
 bool occupied(size_t kind,size_t triangle)const{return kind<masks.size()&&triangle<masks[kind].size()&&masks[kind][triangle];}
};
}
