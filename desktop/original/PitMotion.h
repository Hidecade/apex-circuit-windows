#pragma once
#include "PersonPose.h"
#include "PitStop.h"
namespace apex {
struct PitMotionFrame {std::array<std::array<VRPeopleMatrix,16>,10> actors;std::array<VRPeopleMatrix,18> props;VRPeopleMatrix car;std::array<float,4> gunVisible{};};
struct PitWheelMotion {std::array<std::array<VRPeopleMatrix,16>,2> actors;VRPeopleMatrix oldTyre,newTyre,gun;bool gunVisible=false;};
struct PitMotion {
 std::vector<PitMotionFrame> frames;std::array<Vec,4> reference{};float fps=30;
 bool loaded()const{return frames.size()==361;}
 bool load(const std::filesystem::path&path,std::string&error){
  PitMotion next;std::ifstream in(path,std::ios::binary);char magic[8];uint32_t count=0,actors=0,joints=0,props=0;
  auto fail=[&](){error="Invalid APEX PIT animation";return false;};
  if(!in.read(magic,8)||std::string(magic,8)!="APEXPIT1"||!in.read((char*)&next.fps,4)||!in.read((char*)&count,4)||!in.read((char*)&actors,4)||!in.read((char*)&joints,4)||!in.read((char*)&props,4)||next.fps!=30||count!=361||actors!=10||joints!=16||props!=18)return fail();
  for(auto&p:next.reference){float a[3];if(!in.read((char*)a,12))return fail();for(float v:a)if(!std::isfinite(v)||std::abs(v)>10)return fail();p={a[0],a[1],a[2]};}
  auto matrix=[&](VRPeopleMatrix&m,bool rigid){float a[16];if(!in.read((char*)a,64))return false;for(int i=0;i<16;i++){if(!std::isfinite(a[i])||std::abs(a[i])>100)return false;m.m[i]=a[i];}if(std::abs(a[3])+std::abs(a[7])+std::abs(a[11])+std::abs(a[15]-1)>.0001)return false;for(int c=0;c<3;c++){double n=0;for(int r=0;r<3;r++)n+=a[c*4+r]*a[c*4+r];if(rigid?std::abs(n-1)>.002:n<1e-6||n>25)return false;}return true;};
  next.frames.resize(count);for(auto&f:next.frames){for(auto&actor:f.actors)for(auto&m:actor)if(!matrix(m,true))return fail();for(auto&m:f.props)if(!matrix(m,false))return fail();if(!matrix(f.car,true)||!in.read((char*)f.gunVisible.data(),16))return fail();for(float v:f.gunVisible)if(v!=0&&v!=1)return fail();}
  if(in.peek()!=std::char_traits<char>::eof())return fail();*this=std::move(next);return true;
 }
 static VRPeopleMatrix blend(const VRPeopleMatrix&a,const VRPeopleMatrix&b,double u){
  auto x=a,y=b;double sx[3],sy[3];for(int c=0;c<3;c++){sx[c]=sy[c]=0;for(int r=0;r<3;r++){sx[c]+=x.m[c*4+r]*x.m[c*4+r];sy[c]+=y.m[c*4+r]*y.m[c*4+r];}sx[c]=std::sqrt(sx[c]);sy[c]=std::sqrt(sy[c]);for(int r=0;r<3;r++){x.m[c*4+r]/=sx[c];y.m[c*4+r]/=sy[c];}}
  auto out=blendPersonOrientation(x,y,u);for(int c=0;c<3;c++)for(int r=0;r<3;r++)out.m[c*4+r]*=sx[c]*(1-u)+sy[c]*u;for(int i=12;i<15;i++)out.m[i]=a.m[i]*(1-u)+b.m[i]*u;return out;
 }
 PitMotionFrame sample(double time)const{
  if(!loaded())return {};double v=clamp(time,0,12)*fps;size_t a=std::min(size_t(v),frames.size()-1),b=std::min(a+1,frames.size()-1);double u=v-a;PitMotionFrame out;
  for(int i=0;i<10;i++)for(int j=0;j<16;j++)out.actors[i][j]=blend(frames[a].actors[i][j],frames[b].actors[i][j],u);for(int i=0;i<18;i++)out.props[i]=blend(frames[a].props[i],frames[b].props[i],u);out.car=blend(frames[a].car,frames[b].car,u);out.gunVisible=frames[a].gunVisible;return out;
 }
 static void shift(VRPeopleMatrix&m,Vec d){m.m[12]+=d.x;m.m[13]+=d.y;m.m[14]+=d.z;}
 // APEX adapter: the independently authored six-wheel car has two small front axles.
 PitWheelMotion wheel(double time,int index,Vec pivot,int total)const{
  int ref=total==6?(index<4?index%2:index-2):index;double local=time-(index-ref)*.1;auto f=sample(local);PitWheelMotion out;Vec d=pivot-reference[ref];double dy=d.y;double liftDelta=pitStopPose(time).lift-pitStopPose(local).lift;d.y=0;
  for(int role=0;role<2;role++){
   out.actors[role]=f.actors[ref*2+role];for(auto&m:out.actors[role])shift(m,d);
   double weight=role?pitEase(local-ref*.1,6,6.25):pitEase(local-ref*.1,2.5,2.85);
   if(std::abs(dy)+std::abs(liftDelta)>1e-6)for(auto limb:std::array<std::array<int,3>,2>{{{3,4,5},{6,7,8}}}){
    auto&pose=out.actors[role];auto hand=pose[limb[2]];VRPeopleBank::reach(pose,limb[0],limb[1],limb[2],hand.point({})+Vec{0,(dy+((role||local-ref*.1<3.4)?liftDelta:0))*weight,0});auto p=pose[limb[2]].point({});hand.m[12]=p.x;hand.m[13]=p.y;hand.m[14]=p.z;pose[limb[2]]=hand;
   }
  }
  out.oldTyre=f.props[ref];shift(out.oldTyre,d+Vec{0,dy+(local-ref*.1<3.4?liftDelta:0),0});if(local<1.8||time<1.8)shift(out.oldTyre,{0,0,pitStopPose(time).carZ-pitStopPose(local).carZ});
  out.newTyre=f.props[4+ref];shift(out.newTyre,d+Vec{0,(dy+liftDelta)*pitEase(local-ref*.1,6,6.25),0});if(time>9||local>9)shift(out.newTyre,{0,0,pitStopPose(time).carZ-pitStopPose(local).carZ});
  out.gun=f.props[14+ref];shift(out.gun,d+Vec{0,dy+liftDelta,0});out.gunVisible=f.gunVisible[ref]>.5;return out;
 }
};
}
