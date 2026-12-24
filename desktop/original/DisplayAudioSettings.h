#pragma once
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <string>
namespace apex {
struct DisplayAudioSettings {
 int renderMode=0;double bgmVolume=.75;int bgmMode=0,bgmTrack=0;bool guideVisible=true,environmentMap=true,sceneryShadows=true;int desertQuality=1;
 bool read(std::istream&in){
  std::string magic,key;int mode,real=0,musicMode=0,musicTrack=0,guide=1,environment=1,shadows=1,blur=1,quality=1;double volume;
  if(!(in>>magic)||magic.size()!=13||magic.substr(0,12)!="APEXSETTINGS")return false;
  int version=magic.back()-'0';if(version<1||version>8)return false;
  if(!(in>>key>>mode)||key!="render_mode"||mode<0||mode>2)return false;
  if(!(in>>key>>volume)||key!="bgm_volume"||!std::isfinite(volume)||volume<0||volume>1)return false;
  if(version==2&&(!(in>>key>>real)||key!="realistic"||real<0||real>1))return false;
  if(version>=3){
   if(!(in>>key>>musicMode)||key!="bgm_mode"||musicMode<0||musicMode>1)return false;
   if(!(in>>key>>musicTrack)||key!="bgm_track"||musicTrack<0||musicTrack>3)return false;
  }
  if(version>=4&&(!(in>>key>>guide)||key!="guide_visible"||guide<0||guide>1))return false;
  if(version>=5&&(!(in>>key>>environment)||key!="environment_map"||environment<0||environment>1))return false;
  if(version>=6&&(!(in>>key>>shadows)||key!="scenery_shadows"||shadows<0||shadows>1))return false;
  // Consume the retired radial blur setting in older saves.
  if(version==7&&(!(in>>key>>blur)||key!="motion_blur"||blur<0||blur>1))return false;
  if(version>=8&&(!(in>>key>>quality)||key!="desert_quality"||quality<0||quality>2))return false;
  desertQuality=quality;renderMode=0;bgmVolume=volume;bgmMode=musicMode;bgmTrack=musicTrack;guideVisible=guide;environmentMap=environment;sceneryShadows=shadows;return true;
 }
 bool save(const std::filesystem::path&path)const{std::error_code e;std::filesystem::create_directories(path.parent_path(),e);if(e)return false;auto temporary=path;temporary+=".tmp";{std::ofstream out(temporary);out<<"APEXSETTINGS8\nrender_mode "<<0<<"\nbgm_volume "<<bgmVolume<<"\nbgm_mode "<<bgmMode<<"\nbgm_track "<<bgmTrack<<"\nguide_visible "<<int(guideVisible)<<"\nenvironment_map "<<int(environmentMap)<<"\nscenery_shadows "<<int(sceneryShadows)<<"\ndesert_quality "<<desertQuality<<"\n";if(!out)return false;}std::filesystem::rename(temporary,path,e);return !e;}
};
}
