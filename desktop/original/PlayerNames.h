#pragma once
#include <array>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <algorithm>
#include <cctype>
namespace apex {
struct PlayerNames {
 std::array<std::string,4> local{{"DRIVER","Ralph","Luckey","Tom"}};
 // Names belong to race entries, not the repeated eight vehicle liveries.
 static std::array<std::string,16> raceLabels(const std::array<int,16>& kinds,const std::array<std::string,4>& humans,int count){
  constexpr const char* defaults[]={"DRIVER","Ralph","Luckey","zen_nif","Kato","Fu","Tamura","Tom"};
  constexpr const char* extras[]={"Alex","Blake","Casey","Dylan","Evan","Felix","Glen","Hugo","Ivan","Jules","Kai","Leon","Milo","Noah","Oscar","Remy"};
  std::array<std::string,16> result{};count=std::clamp(count,1,4);
  for(int i=0;i<count;i++)result[i]=humans[i];
  auto same=[](const std::string&a,const std::string&b){if(a.size()!=b.size())return false;for(size_t i=0;i<a.size();i++)if(std::tolower((unsigned char)a[i])!=std::tolower((unsigned char)b[i]))return false;return true;};
  auto used=[&](const std::string&name){for(const auto&v:result)if(same(v,name))return true;return false;};
  for(int i=count;i<16;i++){
   std::string name=defaults[std::clamp(kinds[i],0,7)];
   if(used(name))for(const auto* extra:extras)if(!used(extra)){name=extra;break;}
   result[i]=name;
  }
  return result;
 }
 static std::string clean(std::string_view text){std::string out;for(unsigned char c:text){if((c>='A'&&c<='Z')||(c>='a'&&c<='z'))out.push_back(char(c));if(out.size()==8)break;}return out;}
 bool set(int player,std::string_view value){if(player<0||player>=int(local.size())||value.empty()||value.size()>8||clean(value)!=value)return false;local[player]=std::string(value);return true;}
 void load(const std::filesystem::path&path){std::error_code ec;auto n=std::filesystem::file_size(path,ec);if(ec||n>64)return;std::ifstream in(path);std::string magic,a,b,extra;if(!(in>>magic>>a>>b)||(magic!="APEXNAMES1"&&magic!="APEXNAMES2")||(in>>extra))return;if(magic=="APEXNAMES1"&&a=="Hidecade")a="DRIVER";PlayerNames candidate;if(candidate.set(0,a)&&candidate.set(1,b))*this=candidate;}
 bool save(const std::filesystem::path&path)const{std::error_code ec;std::filesystem::create_directories(path.parent_path(),ec);if(ec)return false;auto temp=path;temp+=".tmp";{std::ofstream out(temp);out<<"APEXNAMES2\n"<<local[0]<<'\n'<<local[1]<<'\n';if(!out)return false;}std::filesystem::rename(temp,path,ec);return !ec;}
};
}
