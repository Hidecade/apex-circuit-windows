#pragma once
#include "PersonPose.h"
namespace apex {
// Authored companion-driver poses. Stage-space transforms keep planted feet
// independent of the player/presenter medal choreography.
struct PodiumReactions {
 using Pose=std::array<VRPeopleMatrix,16>;
 std::vector<Pose> frames;uint32_t count=0;float fps=30;
 bool loaded()const{return count>1&&frames.size()==3*count;}
 double duration()const{return loaded()?(count-1)/double(fps):0.;}
 bool load(const std::filesystem::path&path,std::string&error){
  PodiumReactions next;std::ifstream in(path,std::ios::binary);char magic[8];uint32_t takes=0,joints=0;
  auto fail=[&](){error="Invalid APEX podium reactions";return false;};
  if(!in.read(magic,8)||std::string(magic,8)!="APXPODR1"||!in.read((char*)&next.fps,4)||!in.read((char*)&next.count,4)||!in.read((char*)&takes,4)||!in.read((char*)&joints,4)||next.fps!=30||next.count<2||next.count>1200||takes!=3||joints!=16)return fail();
  next.frames.resize(takes*next.count);
  for(auto&pose:next.frames)for(auto&m:pose){
   float a[16];if(!in.read((char*)a,sizeof(a)))return fail();
   for(int i=0;i<16;i++){if(!std::isfinite(a[i])||std::abs(a[i])>30)return fail();m.m[i]=a[i];}
   if(std::abs(a[3])+std::abs(a[7])+std::abs(a[11])+std::abs(a[15]-1)>.0001)return fail();
   for(int c=0;c<3;c++)for(int d=c;d<3;d++){double dot=0;for(int r=0;r<3;r++)dot+=a[c*4+r]*a[d*4+r];if(std::abs(dot-(c==d?1.:0.))>.002)return fail();}
  }
  if(in.peek()!=std::char_traits<char>::eof())return fail();*this=std::move(next);return true;
 }
 Pose sample(int rank,double time)const{
  if(!loaded())return {};if(!std::isfinite(time))time=0;
  double f=clamp(time,0,duration())*fps;uint32_t a=std::min(uint32_t(f),count-1),b=std::min(a+1,count-1);double u=f-a;
  auto&from=frames[(std::clamp(rank,1,3)-1)*count+a];auto&to=frames[(std::clamp(rank,1,3)-1)*count+b];Pose out;
  for(int joint=0;joint<16;joint++){out[joint]=blendPersonOrientation(from[joint],to[joint],u);for(int i=12;i<15;i++)out[joint].m[i]=from[joint].m[i]*(1-u)+to[joint].m[i]*u;}
  return out;
 }
};
}
