#pragma once
#include "PersonPose.h"
namespace apex {
// Independent authored Blender motion. Existing local character geometry stays separate.
struct PodiumMotionFrame {
 std::array<std::array<VRPeopleMatrix,16>,2> actors{};
 VRPeopleMatrix medal;
 std::array<Vec,4> ribbon{};
};
struct PodiumMotion {
 std::vector<PodiumMotionFrame> frames;uint32_t count=0;float fps=30;
 bool loaded()const{return count>1&&frames.size()==3*count;}
 double duration()const{return loaded()?(count-1)/double(fps):8.;}
 bool load(const std::filesystem::path&path,std::string&error){
  PodiumMotion next;std::ifstream in(path,std::ios::binary);char magic[8];uint32_t takes=0,joints=0;
  auto fail=[&](){error="Invalid APEX podium animation";return false;};
  if(!in.read(magic,8)||std::string(magic,8)!="APEXPOD1"||!in.read((char*)&next.fps,4)||!in.read((char*)&next.count,4)||!in.read((char*)&takes,4)||!in.read((char*)&joints,4)||next.fps!=30||next.count<2||next.count>1200||takes!=3||joints!=16)return fail();
  next.frames.resize(takes*next.count);
  auto matrix=[&](VRPeopleMatrix&m){float a[16];if(!in.read((char*)a,sizeof(a)))return false;for(int i=0;i<16;i++){if(!std::isfinite(a[i])||std::abs(a[i])>30)return false;m.m[i]=a[i];}if(std::abs(a[3])+std::abs(a[7])+std::abs(a[11])+std::abs(a[15]-1)>.0001)return false;for(int c=0;c<3;c++)for(int d=c;d<3;d++){double dot=0;for(int r=0;r<3;r++)dot+=a[c*4+r]*a[d*4+r];if(std::abs(dot-(c==d?1.:0.))>.002)return false;}return true;};
  for(auto&frame:next.frames){for(auto&actor:frame.actors)for(auto&m:actor)if(!matrix(m))return fail();if(!matrix(frame.medal))return fail();for(auto&p:frame.ribbon){float a[3];if(!in.read((char*)a,12))return fail();for(float v:a)if(!std::isfinite(v)||std::abs(v)>30)return fail();p={a[0],a[1],a[2]};}}
  if(in.peek()!=std::char_traits<char>::eof())return fail();*this=std::move(next);return true;
 }
 PodiumMotionFrame sample(int rank,double time)const{
  if(!loaded())return {};double f=clamp(time,0,duration())*fps;uint32_t a=std::min(uint32_t(f),count-1),b=std::min(a+1,count-1);double u=f-a;
  auto&from=frames[(std::clamp(rank,1,3)-1)*count+a];auto&to=frames[(std::clamp(rank,1,3)-1)*count+b];PodiumMotionFrame out;
  auto blend=[&](const VRPeopleMatrix&x,const VRPeopleMatrix&y){auto m=blendPersonOrientation(x,y,u);for(int i=12;i<15;i++)m.m[i]=x.m[i]*(1-u)+y.m[i]*u;return m;};
  for(int actor=0;actor<2;actor++)for(int joint=0;joint<16;joint++)out.actors[actor][joint]=blend(from.actors[actor][joint],to.actors[actor][joint]);out.medal=blend(from.medal,to.medal);
  for(int i=0;i<4;i++)out.ribbon[i]=from.ribbon[i]*(1-u)+to.ribbon[i]*u;return out;
 }
};
// Keep the established camera/overlays aligned to the longer authored choreography.
inline double podiumLegacyTime(double time){
 constexpr double authored[]={0,.25,2.85,3.25,5.35,5.85,10.65};constexpr double legacy[]={0,.25,1.58,1.82,2.83,3.2,8};
 for(int i=1;i<7;i++)if(time<=authored[i])return legacy[i-1]+(legacy[i]-legacy[i-1])*clamp((time-authored[i-1])/(authored[i]-authored[i-1]),0,1);return 8;
}
}
