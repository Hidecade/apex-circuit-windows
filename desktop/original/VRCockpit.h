#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
namespace apex {
struct CockpitTriangle {uint32_t part=0;float rgb[3],vertices[9];};
static_assert(sizeof(CockpitTriangle)==52,"VR cockpit triangle layout");
struct VRCockpit {
 std::vector<CockpitTriangle> triangles;bool dashboard=false;
 bool loaded()const{return !triangles.empty();}
 bool read(std::istream&in,std::string&error){
  auto fail=[&](){error="Invalid local VR cockpit mesh";return false;};
  char magic[8];uint32_t count=0;
  if(!in.read(magic,8)||(std::string(magic,8)!="VRCPIT02"&&std::string(magic,8)!="VRCPIT03")||!in.read(reinterpret_cast<char*>(&count),4)||count==0||count>10000)return fail();
  std::vector<CockpitTriangle> next(count);
  if(!in.read(reinterpret_cast<char*>(next.data()),count*sizeof(CockpitTriangle)))return fail();
  for(const auto&t:next){if(t.part>(std::string(magic,8)=="VRCPIT03"?5u:2u))return fail();for(float x:t.rgb)if(!std::isfinite(x)||x<0||x>1)return fail();for(float x:t.vertices)if(!std::isfinite(x)||std::abs(x)>1)return fail();}
  if(in.peek()!=std::char_traits<char>::eof())return fail();triangles=std::move(next);dashboard=std::string(magic,8)=="VRCPIT03";error.clear();return true;
 }
 bool load(const std::filesystem::path&path,std::string&error){
  std::error_code ec;bool exists=std::filesystem::exists(path,ec);if(ec){error="Cannot inspect local cockpit mesh";return false;}
  if(!exists){triangles.clear();dashboard=false;error.clear();return true;}std::ifstream in(path,std::ios::binary);return read(in,error);
 }
};
}
