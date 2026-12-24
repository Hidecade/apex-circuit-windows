#pragma once
#include "VRGroundEffects.h"
namespace apex {
struct VRPeopleMatrix {
 std::array<double,16> m{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
 VRPeopleMatrix operator*(const VRPeopleMatrix&b)const{VRPeopleMatrix r;r.m.fill(0);for(int c=0;c<4;c++)for(int row=0;row<4;row++)for(int k=0;k<4;k++)r.m[c*4+row]+=m[k*4+row]*b.m[c*4+k];return r;}
 Vec point(Vec p)const{return {m[0]*p.x+m[4]*p.y+m[8]*p.z+m[12],m[1]*p.x+m[5]*p.y+m[9]*p.z+m[13],m[2]*p.x+m[6]*p.y+m[10]*p.z+m[14]};}
 static VRPeopleMatrix align(Vec a,Vec b){
  double na=length(a),nb=length(b);if(na<1e-8||nb<1e-8)return {};a=a*(1/na);b=b*(1/nb);
  double dot=clamp(a.x*b.x+a.y*b.y+a.z*b.z,-1,1);Vec axis{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
  double n=length(axis);if(n<1e-8){if(dot>0)return {};axis=std::abs(a.x)<.8?Vec{0,a.z,-a.y}:Vec{-a.z,0,a.x};n=length(axis);}axis=axis*(1/n);
  double c=dot,s=std::sqrt(std::max(0.,1-dot*dot)),v=1-c,x=axis.x,y=axis.y,z=axis.z;VRPeopleMatrix r;
  r.m={c+x*x*v,y*x*v+z*s,z*x*v-y*s,0,x*y*v-z*s,c+y*y*v,z*y*v+x*s,0,x*z*v+y*s,y*z*v-x*s,c+z*z*v,0,0,0,0,1};return r;
 }
 static VRPeopleMatrix translate(Vec v){VRPeopleMatrix a;a.m[12]=v.x;a.m[13]=v.y;a.m[14]=v.z;return a;}
 static VRPeopleMatrix rotate(int axis,double units){VRPeopleMatrix a;double r=-units*pi/128,c=std::cos(r),s=std::sin(r);int x=(axis+1)%3,y=(axis+2)%3;a.m[x*4+x]=a.m[y*4+y]=c;a.m[x*4+y]=s;a.m[y*4+x]=-s;return a;}
};
struct VRPeopleBank {
 struct Model {uint32_t definition=0;std::array<Vec,16> offsets{};std::array<uint32_t,16> descriptors{};std::array<std::vector<VRGroundTriangle>,16> parts;};
 struct Pose {std::array<float,3> origin{};std::array<int8_t,27> angles{};};
 std::vector<Model> models;std::array<std::vector<Pose>,64> clips;bool loaded()const{return models.size()==6;}
 bool load(const std::filesystem::path&path,std::string&error){
  if(!std::filesystem::exists(path)){*this={};return true;}std::ifstream in(path,std::ios::binary);VRPeopleBank next;char magic[8];uint32_t n=0,c=0;
  auto fail=[&](){error="Invalid local VR people bank";return false;};
  if(!in.read(magic,8)||std::string(magic,8)!="VRPEOP01"||!in.read((char*)&n,4)||!in.read((char*)&c,4)||n!=6||c!=12)return fail();
  next.models.resize(n);for(auto&model:next.models){if(!in.read((char*)&model.definition,4))return fail();for(auto&v:model.offsets){float xyz[3];if(!in.read((char*)xyz,12))return fail();for(float f:xyz)if(!std::isfinite(f)||std::abs(f)>5)return fail();v={xyz[0],xyz[1],xyz[2]};}
   for(int i=0;i<16;i++){uint32_t count=0;if(!in.read((char*)&model.descriptors[i],4)||!in.read((char*)&count,4)||count>2000||!count)return fail();auto&mesh=model.parts[i];mesh.resize(count);if(!in.read((char*)mesh.data(),count*sizeof(VRGroundTriangle)))return fail();for(auto&t:mesh){for(float f:t.vertices)if(!std::isfinite(f)||std::abs(f)>10)return fail();for(float f:t.rgb)if(!std::isfinite(f)||f<0||f>1)return fail();for(float f:t.normal)if(!std::isfinite(f)||std::abs(f)>1.01)return fail();}}
  }
  for(uint32_t i=0;i<c;i++){uint32_t id,count;if(!in.read((char*)&id,4)||!in.read((char*)&count,4)||id>=64||count>1000||!count||!next.clips[id].empty())return fail();auto&poses=next.clips[id];poses.resize(count);for(auto&p:poses){if(!in.read((char*)p.origin.data(),12)||!in.read((char*)p.angles.data(),27))return fail();for(float f:p.origin)if(!std::isfinite(f)||std::abs(f)>100)return fail();}}
  if(in.peek()!=std::char_traits<char>::eof())return fail();*this=std::move(next);return true;
 }
 // APEX-only reach adapter. Reorients rigid source parts; never stretches vertices.
 static void reach(std::array<VRPeopleMatrix,16>&pose,int upper,int lower,int end,Vec target,Vec preferredBend={}){
  Vec s=pose[upper].point({}),e=pose[lower].point({}),w=pose[end].point({});double a=length(e-s),b=length(w-e),d=length(target-s);if(d<1e-6||a<1e-6||b<1e-6)return;
  Vec axis=(target-s)*(1/d);d=clamp(d,std::abs(a-b)+.001,a+b-.001);target=s+axis*d;
  double along=(a*a-b*b+d*d)/(2*d);Vec bend=length(preferredBend)>1e-6?preferredBend:e-s;double dot=bend.x*axis.x+bend.y*axis.y+bend.z*axis.z;bend=bend-axis*dot;
  if(length(bend)<1e-6)bend={axis.y,-axis.x,0};if(length(bend)<1e-6)bend={1,0,0};bend=bend*(1/length(bend));
  Vec elbow=s+axis*along+bend*std::sqrt(std::max(0.,a*a-along*along));
  auto first=VRPeopleMatrix::translate(s)*VRPeopleMatrix::align(e-s,elbow-s)*VRPeopleMatrix::translate(s*-1);
  for(int i:{upper,lower,end})pose[i]=first*pose[i];e=pose[lower].point({});w=pose[end].point({});
  auto second=VRPeopleMatrix::translate(e)*VRPeopleMatrix::align(w-e,target-e)*VRPeopleMatrix::translate(e*-1);
  pose[lower]=second*pose[lower];pose[end]=second*pose[end];
 }
 // Elbows stay beside/behind the torso; forearms reach forward to the wheel.
 static void reachTool(std::array<VRPeopleMatrix,16>&out,Vec target){
  reach(out,3,4,5,target+Vec{.12,0,0},{.12,-1,-.30});
  reach(out,6,7,8,target+Vec{-.12,0,0},{-.12,-1,-.30});
 }
 // Blend a standing worker into the service crouch before handling the wheel.
 std::array<VRPeopleMatrix,16> workerPose(int model,double crouch)const{
  crouch=clamp(crouch,0,1);std::array<double,27> angles{};
  for(int j=0;j<27;j++){
   double start=clips[0][0].angles[j];
   // Walking starts with relaxed arms, rather than the source idle gesture.
   if(j>=7&&j<=16)start=(j==10||j==15)?16:0;
   double delta=clips[53][0].angles[j]-start;
   if(delta>127)delta-=256;if(delta<-128)delta+=256;angles[j]=start+delta*crouch;
  }
  angles[1]=0;auto out=pose(model,53,0,false,&angles);
  double dy=(clips[0][0].origin[1]-clips[53][0].origin[1])*(1-crouch)-.12*crouch;
  for(auto&part:out)part.m[13]+=dy;
  return out;
 }
 // Compact crouched shuffle: alternating planted/return feet, rigid source limbs.
 void workingFeet(int model,std::array<VRPeopleMatrix,16>&out,double walk,double phase)const{
  auto upright=pose(model,0,0);
  for(int side=0;side<2;side++){
   int thigh=side?13:10,shin=thigh+1,foot=thigh+2;
   Vec hip=out[thigh].point({}),knee=out[shin].point({});
   auto bend=VRPeopleMatrix::translate(hip)*VRPeopleMatrix::align(knee-hip,Vec{0,-.15,.30})*VRPeopleMatrix::translate(hip*-1);
   for(int part:{thigh,shin,foot})out[part]=bend*out[part];
   double cycle=(phase+(side?pi:0))/(2*pi);cycle-=std::floor(cycle);
   double stride=(cycle<.5?.25-cycle:cycle-.75)*.48*walk;
   double lift=cycle<.5?0:std::sin((cycle-.5)*2*pi)*.09*walk;
   Vec target{side?-.14:.14,.075+lift,.04+stride};
   reach(out,thigh,shin,foot,target);
   Vec ankle=out[foot].point({});out[foot]=upright[foot];
   out[foot].m[12]=ankle.x;out[foot].m[13]=ankle.y;out[foot].m[14]=ankle.z;
  }
 }
 // APEX greeting: fixed standing root/legs, with only the free arm moving.
 // Model0 keeps its original umbrella on the opposite hand (part5).
 std::array<VRPeopleMatrix,16> standingWave(int model,double time,int index)const{
  std::array<double,27> angles{};
  for(int j=0;j<27;j++)angles[j]=clips[57][0].angles[j];
  for(int j:{0,1,2,3,4,5,6,17,18,19,20,21,22,23,24,25,26})angles[j]=0;
  auto out=pose(model,57,0,false,&angles);
  if(model==0){
   auto umbrella=out[5];Vec grip=umbrella.point({});
   reach(out,3,4,5,grip+Vec{0,.30,0});
   Vec raisedGrip=out[5].point({});out[5]=umbrella;
   out[5].m[12]=raisedGrip.x;out[5].m[13]=raisedGrip.y;out[5].m[14]=raisedGrip.z;
  }
  Vec shoulder=out[6].point({}),elbow=out[7].point({});
  auto raised=VRPeopleMatrix::translate(shoulder)*VRPeopleMatrix::align(elbow-shoulder,Vec{-.22,-.08,.03})*VRPeopleMatrix::translate(shoulder*-1);
  for(int part:{6,7,8})out[part]=raised*out[part];
  double phase=time*3.8+index*1.7;
  reach(out,6,7,8,shoulder+Vec{-.20+.055*std::sin(phase),.32,.10});
  return out;
 }
 // FF6BF3..FF70A7: original16-part hierarchy and original27 joint channels.
 // Root X/Z and heading are adapted to the title's pit placement.
 std::array<VRPeopleMatrix,16> pose(int model,int clip,double key,bool loop=true,const std::array<double,27>*observed=nullptr)const{
  const auto&data=clips[clip];std::array<VRPeopleMatrix,16> out{};if(data.empty())return out;
  key=std::max(0.,key);if(loop)key=std::fmod(key,double(data.size()));else key=std::min(key,double(data.size()-1));size_t a=size_t(key),b=loop?(a+1)%data.size():std::min(a+1,data.size()-1);double alpha=key-a;std::array<double,27> angles{};
  for(int j=0;j<27;j++){int delta=int(data[b].angles[j])-int(data[a].angles[j]);if(delta>127)delta-=256;if(delta<-128)delta+=256;angles[j]=data[a].angles[j]+delta*alpha;}if(observed)angles=*observed;else angles[1]=0;
  auto add=[&](int i,const VRPeopleMatrix&base,std::initializer_list<std::pair<int,int>> rotations){auto m=base*VRPeopleMatrix::translate(models[model].offsets[i]);for(auto r:rotations)m=m*VRPeopleMatrix::rotate(r.first,angles[r.second]);out[i]=m;};
  add(0,VRPeopleMatrix::translate({0,data[a].origin[1]*(1-alpha)+data[b].origin[1]*alpha,0}),{{2,0},{1,1},{0,2}});
  add(1,out[0],{{0,4},{1,3}});add(2,out[1],{{0,6},{1,5}});
  add(3,out[1],{{0,9},{2,7},{1,8}});add(4,out[3],{{0,10}});add(5,out[4],{{0,11}});
  add(6,out[1],{{0,14},{2,12},{1,13}});add(7,out[6],{{0,15}});add(8,out[7],{{0,16}});
  add(9,out[0],{{0,18},{2,17}});add(10,out[9],{{0,21},{2,19},{1,20}});add(11,out[10],{{0,22}});add(12,out[11],{});
  add(13,out[9],{{0,25},{2,23},{1,24}});add(14,out[13],{{0,26}});add(15,out[14],{});return out;
 }
};
}
