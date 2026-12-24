#pragma once
#include "CharacterDesign.h"
#include "PitMotion.h"
namespace apex {
// Original28 and supplied20261108 native66 skeletons. Never fit them to the
// legacy16-part bank. Each asset explicitly retains its Blender LBS/DQ method.
struct NativePitCrew {
 static constexpr int joints=70,actors=11;
 int jointCount=28,actorCount=10;bool preserveVolume=true;
 using Pose=std::array<VRPeopleMatrix,joints>;
 struct Vertex {Vec point;std::array<uint32_t,4>bone;std::array<float,4>weight;std::array<float,2>uv;};
 struct Quat {double w=1,x=0,y=0,z=0;
  Quat operator+(Quat b)const{return {w+b.w,x+b.x,y+b.y,z+b.z};}
  Quat operator*(double v)const{return {w*v,x*v,y*v,z*v};}
  Quat operator*(Quat b)const{return {w*b.w-x*b.x-y*b.y-z*b.z,w*b.x+x*b.w+y*b.z-z*b.y,w*b.y-x*b.z+y*b.w+z*b.x,w*b.z+x*b.y-y*b.x+z*b.w};}
  double dot(Quat b)const{return w*b.w+x*b.x+y*b.y+z*b.z;}
  Quat conjugate()const{return {w,-x,-y,-z};}
 };
 struct Dual {Quat real,dual{0,0,0,0};VRPeopleMatrix linearMatrix;bool linear=false;};
 std::vector<Vertex>vertices;std::vector<std::array<uint32_t,3>>triangles;
 std::vector<uint8_t>rgb;Pose inverseBind,bind;std::vector<std::array<Pose,actors>>frames;
 uint32_t width=0,height=0;float fps=30;
 bool loaded()const{return frames.size()==361&&!vertices.empty();}
 bool load(const std::filesystem::path&path,std::string&error){
  NativePitCrew next;std::ifstream in(path,std::ios::binary);char magic[8];std::array<uint32_t,8>h{};
  auto read=[&](auto&v){return bool(in.read(reinterpret_cast<char*>(&v),sizeof(v)));};auto fail=[&](){error="Invalid native PIT crew";return false;};
  if(!in.read(magic,8)||!in.read((char*)h.data(),32)||!read(next.fps))return fail();
  bool legacy=std::string(magic,8)=="APXPIT28",native=std::string(magic,8)=="APXPIT66";
  if((!legacy&&!native)||h[0]!=(legacy?28:66)||h[1]<1||h[1]>100000||h[2]<1||h[2]>100000||h[3]!=361||h[4]!=(legacy?10:11)||h[5]!=2048||h[6]!=2048||h[7]>1||(legacy&&h[7]!=1)||next.fps!=30)return fail();
  next.jointCount=h[0];next.actorCount=h[4];next.preserveVolume=h[7]!=0;
  auto mat=[&](VRPeopleMatrix&m){float a[16];if(!in.read((char*)a,64))return false;for(int i=0;i<16;i++){if(!std::isfinite(a[i])||std::abs(a[i])>100)return false;m.m[i]=a[i];}if(std::abs(a[3])+std::abs(a[7])+std::abs(a[11])+std::abs(a[15]-1)>.0001)return false;for(int c=0;c<3;c++){double n=0;for(int r=0;r<3;r++)n+=a[c*4+r]*a[c*4+r];if(std::abs(n-1)>.002)return false;}return true;};
  for(int j=0;j<next.jointCount;j++){if(!mat(next.inverseBind[j]))return fail();next.bind[j]=CharacterDesign::inverseRigid(next.inverseBind[j]);}
  next.width=h[5];next.height=h[6];next.rgb.resize(size_t(next.width)*next.height*3);if(!in.read((char*)next.rgb.data(),next.rgb.size()))return fail();
  next.vertices.resize(h[1]);next.triangles.resize(h[2]);
  for(auto&v:next.vertices){float p[3];if(!in.read((char*)p,12)||!in.read((char*)v.bone.data(),16)||!in.read((char*)v.weight.data(),16)||!in.read((char*)v.uv.data(),8))return fail();for(float f:p)if(!std::isfinite(f)||std::abs(f)>4)return fail();v.point={p[0],p[1],p[2]};double total=0;for(int k=0;k<4;k++){if(v.bone[k]>=next.jointCount||!std::isfinite(v.weight[k])||v.weight[k]<0||v.weight[k]>1)return fail();total+=v.weight[k];}if(std::abs(total-1)>.0001)return fail();for(auto f:v.uv)if(!std::isfinite(f)||std::abs(f)>8)return fail();}
  for(auto&t:next.triangles){if(!in.read((char*)t.data(),12))return fail();for(auto i:t)if(i>=next.vertices.size())return fail();}
  next.frames.resize(361);for(auto&f:next.frames)for(int a=0;a<next.actorCount;a++)for(int j=0;j<next.jointCount;j++)if(!mat(f[a][j]))return fail();
  if(in.peek()!=std::char_traits<char>::eof())return fail();*this=std::move(next);error.clear();return true;
 }
 static Quat rotation(const VRPeopleMatrix&m){
  double t=m.m[0]+m.m[5]+m.m[10];Quat q;
  if(t>0){double s=std::sqrt(t+1)*2;q={s*.25,(m.m[6]-m.m[9])/s,(m.m[8]-m.m[2])/s,(m.m[1]-m.m[4])/s};}
  else if(m.m[0]>m.m[5]&&m.m[0]>m.m[10]){double s=std::sqrt(1+m.m[0]-m.m[5]-m.m[10])*2;q={(m.m[6]-m.m[9])/s,s*.25,(m.m[4]+m.m[1])/s,(m.m[8]+m.m[2])/s};}
  else if(m.m[5]>m.m[10]){double s=std::sqrt(1+m.m[5]-m.m[0]-m.m[10])*2;q={(m.m[8]-m.m[2])/s,(m.m[4]+m.m[1])/s,s*.25,(m.m[9]+m.m[6])/s};}
  else{double s=std::sqrt(1+m.m[10]-m.m[0]-m.m[5])*2;q={(m.m[1]-m.m[4])/s,(m.m[8]+m.m[2])/s,(m.m[9]+m.m[6])/s,s*.25};}
  return q*(1/std::sqrt(q.dot(q)));
 }
 std::array<Dual,joints> deform(const Pose&pose)const{
  std::array<Dual,joints>out;for(int j=0;j<jointCount;j++){auto m=pose[j]*inverseBind[j];auto q=rotation(m);out[j]={q,(Quat{0,m.m[12],m.m[13],m.m[14]}*q)*.5,m,!preserveVolume};}return out;
 }
 template<class V,size_t N> static Vec skin(const V&v,const std::array<Dual,N>&pose){
  if(pose[0].linear){Vec p{};for(size_t i=0;i<v.weight.size();i++)if(v.weight[i]>0)p=p+pose[v.bone[i]].linearMatrix.point(v.point)*v.weight[i];return p;}
  Quat r{0,0,0,0},d{0,0,0,0};
  // Match Blender's accumulated hemisphere, not the first (possibly tiny)
  // influence. Simplification creates small joint weights at bent elbows;
  // fixing the sign to that first joint can reverse a later hand influence.
  for(size_t i=0;i<v.weight.size();i++)if(v.weight[i]>0){auto b=pose[v.bone[i]];double w=v.weight[i]*(r.dot(b.real)<0?-1:1);r=r+b.real*w;d=d+b.dual*w;}
  double n=std::sqrt(r.dot(r));r=r*(1/n);d=d*(1/n);auto p=r*Quat{0,v.point.x,v.point.y,v.point.z}*r.conjugate();auto t=(d*r.conjugate())*2;return {p.x+t.x,p.y+t.y,p.z+t.z};
 }
 Pose sample(int actor,double time)const{
  Pose p;if(!loaded())return p;double f=clamp(time,0,12)*fps;size_t a=std::min(size_t(f),frames.size()-1),b=std::min(a+1,frames.size()-1);double u=f-a;actor=std::clamp(actor,0,actorCount-1);
  for(int j=0;j<jointCount;j++)p[j]=PitMotion::blend(frames[a][actor][j],frames[b][actor][j],u);return p;
 }
 template<size_t N>static void reach(std::array<VRPeopleMatrix,N>&pose,int upper,int lower,int hand,int child,Vec target,int extra=-1,int fingerEnd=-1){
  // APEX car-variant height adapter, isolated from the stored native clip.
  auto originalEnd=pose[hand];Vec A=pose[upper].point({}),B=pose[lower].point({}),C=pose[hand].point({});double a=length(B-A),b=length(C-B),distance=length(target-A);if(distance<1e-6)return;
  Vec axis=(target-A)*(1/distance);double d=clamp(distance,std::abs(a-b)+.00001,a+b-.00001);target=A+axis*d;double h=(a*a-b*b+d*d)/(2*d);Vec bend=B-A;bend=bend-axis*(bend.x*axis.x+bend.y*axis.y+bend.z*axis.z);if(length(bend)<1e-6)bend={axis.y,-axis.x,0};if(length(bend)<1e-6)bend={1,0,0};bend=bend*(1/length(bend));Vec E=A+axis*h+bend*std::sqrt(std::max(0.,a*a-h*h));
  auto apply=[&](const VRPeopleMatrix&m,bool first){if(first)pose[upper]=m*pose[upper];pose[lower]=m*pose[lower];pose[hand]=m*pose[hand];if(fingerEnd>=child)for(int j=child;j<=fingerEnd;j++)pose[j]=m*pose[j];else{pose[child]=m*pose[child];if(extra>=0)pose[extra]=m*pose[extra];}};
  auto first=VRPeopleMatrix::translate(A)*VRPeopleMatrix::align(B-A,E-A)*VRPeopleMatrix::translate(A*-1);apply(first,true);B=pose[lower].point({});C=pose[hand].point({});auto oldHand=originalEnd;auto second=VRPeopleMatrix::translate(B)*VRPeopleMatrix::align(C-B,target-B)*VRPeopleMatrix::translate(B*-1);apply(second,false);auto end=pose[hand].point({});auto orient=VRPeopleMatrix::translate(end-oldHand.point({}))*oldHand;auto correction=orient*CharacterDesign::inverseRigid(pose[hand]);pose[hand]=orient;if(fingerEnd>=child)for(int j=child;j<=fingerEnd;j++)pose[j]=correction*pose[j];else{pose[child]=correction*pose[child];if(extra>=0)pose[extra]=correction*pose[extra];}
 }
 // Keep the front jack with its operator during the lateral clearing step.
 Pose jack(double time,int index,PitMotionFrame&props)const{
  auto pose=sample(8+index,time);
  if(index!=1||jointCount!=66)return pose;
  if(time>=8.5){
   // Four alternating quick steps. Each supporting foot remains planted.
   double walkTime=std::min(9.6,8.5+(time-8.5)*1.6);
   pose=sample(9,walkTime);
   auto start=sample(9,8.5),finish=sample(9,9.6);
   std::array<Vec,2>feet;
   for(int leg=0;leg<2;leg++){
    int foot=leg?63:58;
    Vec first=start[foot].point({}),last=finish[foot].point({});
    double a=leg?8.50:8.65,b=leg?8.80:8.95;
    double firstStep=pitEase(time,a,a+.20),secondStep=pitEase(time,b,b+.20);
    feet[leg]=first+(last-first)*(.5*(firstStep+secondStep));
    double lift=0;
    for(double begin:{a,b})if(time>begin&&time<begin+.20)
     lift=.085*std::sin(apex::pi*(time-begin)/.20);
    feet[leg].y=first.y+(last.y-first.y)*(.5*(firstStep+secondStep))+lift;
   }
   Vec initialCentre=(start[58].point({})+start[63].point({}))*.5;
   Vec centre=(feet[0]+feet[1])*.5;
   Vec travel=centre-initialCentre;
   Vec pelvisTravel=pose[0].point({})-start[0].point({});
   Vec correction{travel.x-pelvisTravel.x,0,travel.z-pelvisTravel.z};
   for(int joint=0;joint<jointCount;joint++)PitMotion::shift(pose[joint],correction);
   reach(pose,56,57,58,59,feet[0],-1,60);
   reach(pose,61,62,63,64,feet[1],-1,65);
   for(int leg=0;leg<2;leg++){
    int foot=leg?63:58,last=leg?65:60;
    auto planted=start[foot];
    Vec position=pose[foot].point({});
    planted.m[12]=position.x;planted.m[13]=position.y;planted.m[14]=position.z;
    auto rotation=planted*CharacterDesign::inverseRigid(pose[foot]);
    for(int joint=foot;joint<=last;joint++)pose[joint]=rotation*pose[joint];
   }
  }
  double carry=pitEase(time,8.15,8.45);
  double grip=pitEase(time,8.05,8.35)*(1-pitEase(time,9.45,9.90));
  Vec left=pose[11].point({}),right=pose[35].point({});
  auto tip=props.props[11].point({0,0,.5});
  // The hand trajectory supplies lateral travel. The jack stays on the floor.
  Vec delta{((left.x+right.x)*.5-tip.x)*carry,0,.42*carry};
  for(int part=0;part<3;part++)PitMotion::shift(props.props[9+part*2],delta);
  tip=props.props[11].point({0,0,.5});
  for(int arm=0;arm<2;arm++){
   int hand=arm?35:11;
   Vec wrist=pose[hand].point({});
   Vec target=tip+Vec{arm?.08:-.08,.025,-.085};
   target=wrist*(1-grip)+target*grip;
   if(arm)reach(pose,33,34,35,36,target,-1,55);
   else reach(pose,9,10,11,12,target,-1,31);
  }
  return pose;
 }
 Pose wheel(double time,int index,int role,Vec pivot,int total,const PitMotion&props)const{
  int ref=total==6?(index<4?index%2:index-2):index;double local=time-(index-ref)*.1;auto pose=sample(ref*2+role,local);Vec delta=pivot-props.reference[ref];double dy=delta.y;delta.y=0;for(auto&m:pose)PitMotion::shift(m,delta);
  double lift=pitStopPose(time).lift-pitStopPose(local).lift;double weight=role?pitEase(local-ref*.1,6,6.25):pitEase(local-ref*.1,2.5,2.85);double y=(dy+((role||local-ref*.1<3.4)?lift:0))*weight;
  if(std::abs(y)>1e-6){if(jointCount==66){reach(pose,9,10,11,12,pose[11].point({})+Vec{0,y,0},-1,31);reach(pose,33,34,35,36,pose[35].point({})+Vec{0,y,0},-1,55);}else{reach(pose,9,10,11,12,pose[11].point({})+Vec{0,y,0});reach(pose,14,15,16,17,pose[16].point({})+Vec{0,y,0});}}return pose;
 }
};
}
