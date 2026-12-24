#pragma once
#include "NativePitCrew.h"
#include "PitStop.h"
#include "PodiumPresentation.h"
namespace apex {
// Native Blender ceremony. Version29 adds 70-joint/LBS actors, a20second clip,
// sparse animated bind-space corrections and a separate standing PIT wave.
struct NativePodium {
 static constexpr int maxJoints=70,actorCount=10,maxPatchVertices=2048;
 using Pose=std::array<VRPeopleMatrix,maxJoints>;
 struct Vertex {Vec point;std::array<uint32_t,8>bone;std::array<float,8>weight;std::array<float,2>uv;Vec corrective;int32_t patch=-1;};
 struct Model {uint32_t joints=0,width=0,height=0;bool shape=false,dualQuaternion=true;Pose inverseBind;std::vector<uint8_t>rgb;std::vector<Vertex>vertices;std::vector<std::array<uint32_t,3>>triangles;std::vector<uint32_t>patchVertices;std::array<std::array<uint32_t,5>,2>legs{};};
 struct ActorFrame {VRPeopleMatrix root;Pose pose;float shape=0;std::vector<Vec>patch;};
 struct Frame {std::array<ActorFrame,actorCount>actors;VRPeopleMatrix medal;std::array<Vec,51>ribbon;Vec eye,target;float fov=42;};
 struct Deformation {std::array<NativePitCrew::Dual,maxJoints>dual;Pose linear;};
 std::array<Model,actorCount>models;std::vector<Frame>frames;std::vector<std::array<ActorFrame,3>>pitWaves;std::vector<Vec>coin;std::vector<std::array<uint32_t,3>>coinTriangles;float fps=30;bool extended=false;
 bool loaded()const{return frames.size()==481||frames.size()==600;}
 double duration()const{return loaded()?(extended?20:16):8;}
 bool load(const std::filesystem::path&path,std::string&error){
  NativePodium next;std::ifstream in(path,std::ios::binary);char magic[8];uint32_t actors=0,count=0;
  auto read=[&](auto&v){return bool(in.read(reinterpret_cast<char*>(&v),sizeof(v)));};auto fail=[&](){error="Invalid native podium ceremony";return false;};
  if(!in.read(magic,8))return fail();auto version=std::string(magic,8);next.extended=version=="APXPOD29";
  if((version!="APXPOD28"&&!next.extended)||!read(actors)||!read(count)||!read(next.fps)||actors!=10||count!=(next.extended?600u:481u)||next.fps!=30)return fail();
  auto point=[&](Vec&p,float bound){float a[3];if(!in.read((char*)a,12))return false;for(float v:a)if(!std::isfinite(v)||std::abs(v)>bound)return false;p={a[0],a[1],a[2]};return true;};
  auto mat=[&](VRPeopleMatrix&m,bool root=false){float a[16];if(!in.read((char*)a,64))return false;for(int i=0;i<16;i++){if(!std::isfinite(a[i])||std::abs(a[i])>100)return false;m.m[i]=a[i];}if(std::abs(a[3])+std::abs(a[7])+std::abs(a[11])+std::abs(a[15]-1)>.0001)return false;for(int c=0;c<3;c++){double n=0;for(int r=0;r<3;r++)n+=a[c*4+r]*a[c*4+r];if(root?(n<.5||n>2):std::abs(n-1)>.002)return false;}return true;};
  size_t totalPatch=0;
  for(auto&m:next.models){uint32_t nv,nt,dq,shape,encoding,bytes,patch=0;if(!read(m.joints)||!read(nv)||!read(nt)||!read(m.width)||!read(m.height)||!read(dq)||!read(shape)||!read(encoding)||!read(bytes)||(m.joints!=28&&m.joints!=66&&!(next.extended&&m.joints==70))||!nv||nv>100000||!nt||nt>100000||m.width!=2048||m.height!=2048||(next.extended?dq>1:dq!=1)||shape>1||encoding>1||bytes>2048*2048*5)return fail();m.shape=shape;m.dualQuaternion=dq!=0;
   if(next.extended){if(!read(patch)||patch>nv||patch>maxPatchVertices)return fail();totalPatch+=patch;if(totalPatch>4096)return fail();std::array<bool,maxJoints>seen{};for(auto&leg:m.legs)for(auto&j:leg){if(!read(j)||j>=m.joints||seen[j])return fail();seen[j]=true;}}
   else for(int side=0;side<2;side++)for(int j=0;j<5;j++)m.legs[side][j]=m.joints-10+side*5+j;
   for(uint32_t j=0;j<m.joints;j++)if(!mat(m.inverseBind[j]))return fail();
   size_t size=size_t(m.width)*m.height*3;m.rgb.reserve(size);
   if(!encoding){if(bytes!=size)return fail();m.rgb.resize(size);if(!in.read((char*)m.rgb.data(),size))return fail();}
   else{if(bytes%5)return fail();for(uint32_t k=0;k<bytes;k+=5){uint16_t run;uint8_t rgb[3];if(!read(run)||!run||!in.read((char*)rgb,3)||m.rgb.size()+size_t(run)*3>size)return fail();for(int j=0;j<run;j++)m.rgb.insert(m.rgb.end(),std::begin(rgb),std::end(rgb));}if(m.rgb.size()!=size)return fail();}
   m.vertices.resize(nv);m.triangles.resize(nt);
   for(auto&v:m.vertices){if(!point(v.point,4)||!in.read((char*)v.bone.data(),32)||!in.read((char*)v.weight.data(),32)||!in.read((char*)v.uv.data(),8)||!point(v.corrective,1))return fail();double total=0;for(int k=0;k<8;k++){if(v.bone[k]>=m.joints||!std::isfinite(v.weight[k])||v.weight[k]<0||v.weight[k]>1)return fail();total+=v.weight[k];}if(std::abs(total-1)>.0001)return fail();for(float f:v.uv)if(!std::isfinite(f)||std::abs(f)>8)return fail();}
   for(auto&t:m.triangles){if(!in.read((char*)t.data(),12))return fail();for(auto i:t)if(i>=nv)return fail();}
   m.patchVertices.resize(patch);uint32_t previous=0;for(uint32_t j=0;j<patch;j++){auto&index=m.patchVertices[j];if(!read(index)||index>=nv||(j&&index<=previous))return fail();m.vertices[index].patch=int32_t(j);previous=index;}
  }
  uint32_t nv,nt;if(!read(nv)||!read(nt)||!nv||nv>2000||!nt||nt>2000)return fail();next.coin.resize(nv);next.coinTriangles.resize(nt);for(auto&p:next.coin)if(!point(p,1))return fail();for(auto&t:next.coinTriangles){if(!in.read((char*)t.data(),12))return fail();for(auto i:t)if(i>=nv)return fail();}
  auto actorFrame=[&](ActorFrame&a,int actor){const auto&m=next.models[actor];if(!mat(a.root,true))return false;for(uint32_t j=0;j<m.joints;j++)if(!mat(a.pose[j]))return false;if(!read(a.shape)||!std::isfinite(a.shape)||a.shape<0||a.shape>1.001)return false;a.patch.resize(m.patchVertices.size());for(auto&p:a.patch)if(!point(p,1))return false;return true;};
  next.frames.resize(count);for(auto&f:next.frames){for(int actor=0;actor<actorCount;actor++)if(!actorFrame(f.actors[actor],actor))return fail();if(!mat(f.medal))return fail();for(auto&p:f.ribbon)if(!point(p,30))return fail();if(!point(f.eye,100)||!point(f.target,100)||!read(f.fov)||!std::isfinite(f.fov)||f.fov<10||f.fov>90)return fail();}
  if(next.extended){uint32_t waveCount;if(!read(waveCount)||waveCount!=121)return fail();next.pitWaves.resize(waveCount);for(auto&f:next.pitWaves)for(int slot=0;slot<3;slot++)if(!actorFrame(f[slot],pitHostessActor(slot)))return fail();}
  if(in.peek()!=std::char_traits<char>::eof())return fail();*this=std::move(next);error.clear();return true;
 }
 // Apply once after validating the original driver suit atlas. The three
 // native 28-joint drivers share UVs, with hair and face in one mesh.
 void styleDrivers(const std::vector<uint8_t>&suitMask){
  if(!extended||models[0].joints!=28||models[1].joints!=28)return;
  auto&shortHair=models[0];auto&blond=models[1];
  if(shortHair.width!=2048||shortHair.height!=2048||shortHair.rgb.size()!=blond.rgb.size())return;
  // Rasterise scalp coverage in atlas space. Dilate edges slightly for
  // bilinear filtering and keep the original brow, ears and face colours.
  std::vector<uint8_t> coverage(shortHair.rgb.size()/3);
  for(auto tri:shortHair.triangles){
   const auto&a=shortHair.vertices[tri[0]],&b=shortHair.vertices[tri[1]],&c=shortHair.vertices[tri[2]];
   if(std::max({a.point.y,b.point.y,c.point.y})<1.49)continue;
   auto uv=[](const Vertex&v){return Vec{2048*v.uv[0]-.5,2048*v.uv[1]-.5,0};};
   Vec p=uv(a),q=uv(b),r=uv(c),u=q-p,v=r-p;
   double det=u.x*v.y-u.y*v.x;if(std::abs(det)<1e-7)continue;
   int bottom=std::max(0,int(std::min({p.y,q.y,r.y}))-1),top=std::min(2047,int(std::max({p.y,q.y,r.y}))+1);
   int left=std::max(0,int(std::min({p.x,q.x,r.x}))-1),right=std::min(2047,int(std::max({p.x,q.x,r.x}))+1);
   for(int y=bottom;y<=top;y++)for(int x=left;x<=right;x++){
    double s=((x-p.x)*v.y-(y-p.y)*v.x)/det,t=((y-p.y)*u.x-(x-p.x)*u.y)/det;
    if(s<-.04||t<-.04||s+t>1.04)continue;
    Vec h=a.point+(b.point-a.point)*s+(c.point-a.point)*t;
    double hairline=1.493+.129*podiumEase(h.z,-.03,.085)*(1-.44*podiumEase(std::abs(h.x),.078,.125));
    if(h.y<hairline)continue;
    for(int dy=std::max(0,y-1);dy<=std::min(2047,y+1);dy++)
     for(int dx=std::max(0,x-1);dx<=std::min(2047,x+1);dx++)coverage[2048*dy+dx]=1;
   }
  }
  for(size_t i=0;i<coverage.size();i++)if(coverage[i]&&i<suitMask.size()&&!suitMask[i]){
   auto*dark=&shortHair.rgb[i*3];auto*gold=&blond.rgb[i*3];
   if(dark[0]>160||gold[0]>145)continue;
   double shade=clamp((dark[0]+dark[1]+dark[2]-63.)/208.,0.,1.);
   // Small staggered coils, baked into the existing texture on load.
   int x=i%2048,y=i/2048;
   double dx=(x+((y/8)%2)*4)%8-3.5,dy=y%8-3.5;
   double glint=std::max(0.,1-std::abs(dx*dx+dy*dy-7.)*.18);
   double curl=12+32*shade+glint*(12-dy*3);
   dark[0]=uint8_t(curl);dark[1]=uint8_t(curl*.82);dark[2]=uint8_t(curl*.73);
   gold[0]=uint8_t(111+144*shade);gold[1]=uint8_t(65+166*shade);gold[2]=uint8_t(23+131*shade);
  }
  for(auto&v:shortHair.vertices){
   Vec&p=v.point;
   // Compress long tufts radially, keeping the forehead and ears in place.
   double crown=podiumEase(p.y,1.54+.069*podiumEase(p.z,0,.09),1.65);
   Vec offset=p-Vec{0,1.582,0};
   double radius=length(offset);
   if(crown==0||radius<.075)continue;
   double coil=.004*std::sin(345*p.x+98*p.z)*std::sin(317*p.z+160*p.y)
              +.003*std::cos(268*p.y+170*p.x-89*p.z);
   double target=.126+coil+.10*(radius-.14);
   double blend=crown*podiumEase(radius,.082,.124);
   p=p+offset*(blend*(target/radius-1));
  }
 }
 Deformation deform(int actor,const ActorFrame&frame)const{
  Deformation out;const auto&m=models[actor];for(uint32_t j=0;j<m.joints;j++){auto b=frame.pose[j]*m.inverseBind[j];out.linear[j]=b;if(m.dualQuaternion){auto q=NativePitCrew::rotation(b);out.dual[j]={q,(NativePitCrew::Quat{0,b.m[12],b.m[13],b.m[14]}*q)*.5};}}return out;
 }
 Vec skin(int actor,size_t index,const ActorFrame&f,const Deformation&d)const{const auto&m=models[actor];auto v=m.vertices[index];v.point=v.point+v.corrective*f.shape;if(v.patch>=0)v.point=v.point+f.patch[size_t(v.patch)];Vec point{};if(m.dualQuaternion)point=NativePitCrew::skin(v,d.dual);else for(size_t j=0;j<v.weight.size();j++)if(v.weight[j]>0)point=point+d.linear[v.bone[j]].point(v.point)*v.weight[j];return f.root.point(point);}
 ActorFrame blendActor(int actor,const ActorFrame&x,const ActorFrame&y,double u)const{
  ActorFrame d;d.root=PitMotion::blend(x.root,y.root,u);for(uint32_t j=0;j<models[actor].joints;j++)d.pose[j]=PitMotion::blend(x.pose[j],y.pose[j],u);d.shape=x.shape*(1-u)+y.shape*u;d.patch.resize(models[actor].patchVertices.size());for(size_t j=0;j<d.patch.size();j++)d.patch[j]=x.patch[j]*(1-u)+y.patch[j]*u;return d;
 }
 Frame sample(double time,double audienceFrame=-1)const{
  Frame out;if(!loaded())return out;double v=clamp(time,0,duration())*fps;size_t a=std::min(size_t(v),frames.size()-1),b=std::min(a+1,frames.size()-1);double u=v-a;
  // Preserve the other drivers' applause timing. Use only the planted
  // section of each background rig, before its original jumping routine.
  constexpr int rest[]={285,295,300,285,295,305};
  for(int i=0;i<actorCount;i++){
   double k=v;
   if(audienceFrame>=0&&i!=0&&i!=3){
    k=audienceFrame;
    if(i>=4&&models[i].joints==66){
     // End the greeting before the ribbon passes over the driver's head.
     double stop=rest[i-4],remaining=167+4*(i-4)-audienceFrame;
     double tail=clamp(remaining,0.,12.);
     k=stop-.74*(std::max(0.,remaining-12)+tail*tail/24.);
    }
   }
   auto l=std::min(size_t(k),frames.size()-1),r=std::min(l+1,frames.size()-1);
   out.actors[i]=blendActor(i,frames[l].actors[i],frames[r].actors[i],k-l);
  }
  out.medal=PitMotion::blend(frames[a].medal,frames[b].medal,u);for(int i=0;i<51;i++)out.ribbon[i]=frames[a].ribbon[i]*(1-u)+frames[b].ribbon[i]*u;out.eye=frames[a].eye*(1-u)+frames[b].eye*u;out.target=frames[a].target*(1-u)+frames[b].target*u;out.fov=frames[a].fov*(1-u)+frames[b].fov*u;return out;
 }
 // Retime the complete hand-off as one clip. Smoothed slopes preserve the
 // authored grasp, ribbon and neck contact, including corrective shapes.
 static double exchangeFrame(double f){
  if(f<136||f>376)return f;
  constexpr double keys[][2]={{130,130},{152,152},{161,163},{183,177},
   {202,202},{226,234},{257,263},{274,284},{298,304},{325,328},{370,370},{390,390}};
  double sum=0;
  for(int i=-6;i<=6;i++){
   double x=f+i;int j=1;
   while(keys[j][0]<x)++j;
   auto a=keys[j-1],b=keys[j];
   sum+=(7-std::abs(i))*(a[1]+(x-a[0])*(b[1]-a[1])/(b[0]-a[0]));
  }
  return sum/49;
 }
 static void pivot(ActorFrame& a,int first,int last,int axis,double angle){
  Vec p=a.pose[first].point({});
  auto r=VRPeopleMatrix::translate(p)*VRPeopleMatrix::rotate(axis,-angle*128/pi)*VRPeopleMatrix::translate(p*(-1));
  for(int j=first;j<=last;j++)a.pose[j]=r*a.pose[j];
 }
 static void applaud(ActorFrame& a,int slot,double t){
  double delay=.13*slot,phase=slot*2.31;
  double lift=podiumEase(t,9.62+delay,10.57+delay)*(1-podiumEase(t,18.5+delay,19.88));
  double beat=2*pi*((2.14+.07*slot)*t+.07*std::sin(3*t+phase))+phase;
  double opening=.5+.5*std::cos(beat);
  double pause=podiumEase(t,13+delay,13.45+delay)*(1-podiumEase(t,13.78+delay,14.12+delay));
  opening=opening*(1-pause)+.24*pause;
  if(lift>0)for(int side:{1,-1}){
   int shoulder=side==1?9:33,elbow=shoulder+1,wrist=elbow+1,last=wrist+20;
   auto pos=[&](int j){return a.pose[j].point({});};
   auto tilt=[](Vec v){return std::atan2(v.x,-v.y);};
   // Fold the forearms forward; rotate about the wrist to keep palms opposing.
   double arm=tilt(pos(elbow)-pos(shoulder)),fore=tilt(pos(wrist)-pos(elbow));
   double upper=side*(.10+.11*opening)-arm;
   double lower=-side*((slot<3?.51:.62)-.30*opening)-fore-upper;
   pivot(a,shoulder,last,2,upper*lift);
   pivot(a,elbow,last,2,lower*lift);
   pivot(a,wrist,last,2,side*(slot<3?.47:.49)*lift);
   pivot(a,elbow,last,0,-lift*(2.19+.09*std::sin(t*2+phase)+side*.045));
   pivot(a,shoulder,last,0,-lift*(.17-.13*pause));
  }
  double watch=podiumEase(t,.7+delay,4.5+delay)*(1-podiumEase(t,14+delay,17+delay));
  double turn=(slot<3?1:-1)*watch;
  pivot(a,1,55,1,.18*turn);
  pivot(a,1,55,2,.023*std::sin(1.65*t+phase));
  pivot(a,4,7,1,.36*turn+.055*std::sin(1.12*t+phase));
  pivot(a,4,7,0,-.15*watch+.045*std::sin(2.3*t+phase));
 }
 // Carry the ribbon at waist height with a neutral wrist. Work in the
 // presenter's local frame so the hold follows her turn on the stairs.
 static void carryMedal(Frame& f,double frame){
  double w=1-podiumEase(frame,125,150);
  if(w<=0)return;
  auto&a=f.actors[3];auto&m=a.root.m;
  auto local=[&](Vec d){
   auto component=[&](int i){return (m[i]*d.x+m[i+1]*d.y+m[i+2]*d.z)/
      (m[i]*m[i]+m[i+1]*m[i+1]+m[i+2]*m[i+2]);};
   return Vec{component(0),component(4),component(8)};
  };
  auto pos=[&](int j){return a.pose[j].point({});};
  auto unit=[](Vec p){return p*(1/std::max(1e-8,length(p)));};
  Vec across=pos(13)-pos(37);across.y=0;across=unit(across);
  Vec forward{-across.z,0,across.x};
  Vec rise{0,.115*w,0};
  for(int side=0;side<2;side++){
   int j=13+side*24;
   Vec outward=across*(side?-1:1);
   Vec grip=local(f.ribbon[32*side]-a.root.point({}));
   Vec shoulder=pos(j),elbow=pos(j+1),wrist=pos(j+2);
   Vec old=grip-wrist;
   Vec wanted=unit(forward-outward*.24+Vec{0,.09,0});
   auto turn=VRPeopleMatrix::align(old,unit(old)*(1-w)+wanted*w);
   auto hold=VRPeopleMatrix::translate(grip+local(rise))*turn*VRPeopleMatrix::translate(grip*(-1));
   Vec end=hold.point(wrist),axis=unit(end-shoulder);
   double upper=length(elbow-shoulder),lower=length(wrist-elbow),span=length(end-shoulder);
   double along=(upper*upper-lower*lower+span*span)/(2*std::max(.001,span));
   Vec pole=outward*.29+Vec{0,-1,0}-forward*.4;
   pole=unit(pole-axis*(axis.x*pole.x+axis.y*pole.y+axis.z*pole.z));
   Vec bent=shoulder+axis*along+pole*std::sqrt(std::max(0.,upper*upper-along*along));
   bent=elbow*(1-w)+bent*w;
   auto aim=[](Vec from,Vec to,Vec oldDirection,Vec direction){
    return VRPeopleMatrix::translate(to)*VRPeopleMatrix::align(oldDirection,direction)*VRPeopleMatrix::translate(from*(-1));
   };
   a.pose[j]=aim(shoulder,shoulder,elbow-shoulder,bent-shoulder)*a.pose[j];
   a.pose[j+1]=aim(elbow,bent,wrist-elbow,end-bent)*a.pose[j+1];
   for(int k=j+2;k<=j+22;k++)a.pose[k]=hold*a.pose[k];
  }
  for(auto&p:f.ribbon)p=p+rise;
  PitMotion::shift(f.medal,rise);
 }
 // Native 29: a 33-point loop between the grips and two nine-point
 // tails to the pendant. Work in stage space before podium rank placement.
 void guideRibbon(Frame& f,double frame)const{
  if(frame<=158||frame>=306)return;
  auto ease=[&](double a,double b){return podiumEase(frame,a,b);};
  auto mix=[](Vec a,Vec b,double t){return a*(1-t)+b*t;};
  auto&r=f.ribbon;
  Vec grip[]={r[0],r[32]};
  // Let the short span hang between the hands. Once it clears the crown
  // its centre drops behind the head, sliding down to the nape.
  double lift=ease(158,175)*(1-ease(194,213));
  double spread=ease(178,211)*(1-ease(256,274));
  double reach=ease(205,234),down=ease(230,265);
  double tuck=ease(246,268);
  double settle=.068*ease(251,264)*(1-ease(288,305));
  Vec centre{.185-.225*reach+.022*tuck,1.89+.25*ease(183,215)-.44*down,.15+.155*(1-ease(183,220))-.085*tuck};
  double half=.115+.112*ease(185,214)-.108*tuck;
  double back=ease(221,236)*(1-ease(251,270));
  double sag=.148-.084*ease(185,214)+.065*ease(226,246)-.094*tuck;
  for(int j=0;j<=32;j++){
   double u=1-j/16.,bow=1-u*u;
   double nearHand=.115*ease(208,229)*(1-ease(231,249))*u*u;
   Vec target=centre+Vec{nearHand-.195*back*(1-u*u*u*u),.012*u-sag*bow,half*u};
   Vec base=mix(grip[0],grip[1],j/32.)+Vec{.092*lift,-.12*bow,0};
   r[j]=mix(mix(r[j],base,ease(158,176)*(1-ease(231,252)))+Vec{0,-settle,0},target,spread);
  }
  Vec original=r[41];
  Vec bottom=mix(original+Vec{.092*lift,0,0},
                 Vec{.19-.021*reach-.18*down,centre.y-.31+.066*reach*(1-tuck),.31-.148*reach+.02*down},spread);
  PitMotion::shift(f.medal,bottom-original);
  for(int side=0;side<2;side++){
   // Solve to the grasp, using the forearm and closed hand as one
   // link during the lift. Keep the shoulder at the animated socket.
   auto&a=f.actors[3];int upper=13+side*24;
   auto pos=[&](int j){return a.pose[j].point({});};
   auto unit=[](Vec v){return v*(1/std::max(1.e-9,length(v)));};
   auto local=[&](Vec v){
    auto column=[&](int i){
     auto&m=a.root.m;Vec c{m[i],m[i+1],m[i+2]};
     return (c.x*v.x+c.y*v.y+c.z*v.z)/(c.x*c.x+c.y*c.y+c.z*c.z);
    };
    return Vec{column(0),column(4),column(8)};
   };
   Vec origin=a.root.point({}),s=pos(upper),b=pos(upper+1),w=pos(upper+2);
   Vec hand=local(grip[side]-origin)-w;
   Vec aim=local(r[32*side]-origin)-s;
   double liftHand=ease(165,190)*(1-ease(249,272));
   // Interpolating baked elbow flips can shorten both links.
   // Measure them once per solve from the neutral stance instead.
   auto rest=[&](int j){return frames.front().actors[3].pose[j].point({});};
   double l1=length(rest(upper+1)-rest(upper));
   double l2=length(rest(upper+2)-rest(upper+1)),palm=length(hand);
   Vec axis=unit(aim);
   Vec across=unit(s-pos(side?13:37));
   Vec pole=across*.78+Vec{0,-1,0};
   auto project=[&](Vec v,Vec n){return unit(v-n*(v.x*n.x+v.y*n.y+v.z*n.z));};
   auto elbow=[&](Vec dir,double d,double lower){
    double x=(l1*l1-lower*lower+d*d)/(2*std::max(.001,d));
    double guide=ease(158,168)*(1-ease(271,297));
    Vec bend=mix(project(b-s,dir),project(pole,dir),guide);
    return s+dir*x+unit(bend)*std::sqrt(std::max(0.,l1*l1-x*x));
   };
   double reachToGrip=clamp(length(aim),std::abs(l1-l2-palm)+.001,l1+l2+palm-.005);
   Vec straight=axis*reachToGrip+s-elbow(axis,reachToGrip,l2+palm);
   Vec fingers=unit(mix(unit(hand),unit(straight),liftHand))*palm;
   Vec arm=aim-fingers;
   double span=clamp(length(arm),std::abs(l1-l2)+.001,l1+l2-.001);
   Vec end=s+unit(arm)*span,bent=elbow(unit(arm),span,l2);
   auto rotateTo=[](Vec from,Vec to,Vec before,Vec after){
    return VRPeopleMatrix::translate(to)*VRPeopleMatrix::align(before,after)*VRPeopleMatrix::translate(from*(-1));
   };
   a.pose[upper]=rotateTo(s,s,b-s,bent-s)*a.pose[upper];
   a.pose[upper+1]=rotateTo(b,bent,w-b,end-bent)*a.pose[upper+1];
   auto hold=rotateTo(w,end,hand,fingers);
   for(int j=upper+2;j<=upper+22;j++)a.pose[j]=hold*a.pose[j];
   // Blend any unreachable displacement into the ends, leaving the
   // middle of the ribbon clear of the driver's hair.
   Vec correction=a.root.point(end+fingers)-r[32*side];
   for(int j=0;j<12;j++)r[side?32-j:j]=r[side?32-j:j]+correction*(1-podiumEase(j,0,12));
   Vec change=r[32*side]-grip[side];
   for(int j=0;j<=8;j++){
    int i=33+side*9+j;double u=j/8.;
    Vec q=r[i]+mix(change,bottom-original,u);
    double wrap=spread*reach*(1-tuck)*4*u*(1-u);
    q.x+=.049*wrap;
    q.z+=(side?-.091:.082)*wrap;
    r[i]=q;
   }
  }
 }
 Frame ceremony(double t)const{
  if(!extended||frames.size()!=600||models[0].joints!=28||models[3].joints!=70)return sample(t);
  t=clamp(t,0,duration());
  auto f=sample(exchangeFrame(t*fps)/fps,t*fps);
  carryMedal(f,t*fps);
  guideRibbon(f,t*fps);
  auto cue=[&](double a,double b,double c,double d){return podiumEase(t,a,b)*(1-podiumEase(t,c,d));};
  // The driver anticipates the bow, looks down at the medal, then acknowledges the crowd.
  auto&winner=f.actors[0];
  pivot(winner,4,7,1,.29*cue(1.2,4.4,4.85,5.65)+.24*cue(11,11.6,12.2,13.2)+.21*std::sin(1.42*t)*podiumEase(t,13,14));
  pivot(winner,4,7,0,-.27*cue(8.22,8.75,9.55,10.25)+.16*cue(4.6,5.3,5.6,6.3)+.25*cue(10.9,11.68,12,12.85)-.11*cue(13,14,18,19));
  pivot(winner,9,12,2,.075*std::sin(4.8*t)*podiumEase(t,14,14.6));
  pivot(winner,10,12,2,.16*std::sin(5.3*t)*podiumEase(t,14,14.72));
  // Keep hands locked on the ribbon while the presenter follows the collar with her eyes.
  pivot(f.actors[3],4,11,0,.16*cue(6.95,8.48,9.63,10.7)+.12*cue(11.5,11.93,12,12.47));
  for(int i=1;i<=2;i++){
   auto&a=f.actors[i];
   pivot(a,4,7,0,.09*cue(7.45+i*.2,8.9+i*.2,9.5,10.65)+.03*std::sin(t*2+i));
   pivot(a,1,17,2,.018*std::sin(t*1.86+i*3));
  }
  for(int i=4;i<10;i++)if(models[i].joints==66){
   auto&a=f.actors[i];
   if(i<=6){
    // Red attendants: the end of the wave clip crosses the ankles.
    // Keep the heels together with only a few millimetres of shoe clearance.
    const auto&standing=frames.front().actors[i];
    a.root=standing.root;
    for(int side=0;side<2;side++){
     const auto&leg=models[i].legs[side];
     for(int j=0;j<5;j++){
      auto&joint=a.pose[leg[j]];
      joint=standing.pose[leg[j]];
      double offset=j==0?0:j==1?-.002:.003;
      PitMotion::shift(joint,{side?-offset:offset,0,0});
     }
    }
   }
   applaud(a,i-4,t);
  }
  return f;
 }
 // PIT presentation uses the same repaired native queens and complete hand rigs.
 // Ping-pong through the standing wave only; never replay the medal approach.
 static int pitHostessActor(int index){constexpr int actors[]{4,7,5};return actors[(index%3+3)%3];}
 ActorFrame pitHostess(int index,double time)const{
  int actor=pitHostessActor(index);double t=std::isfinite(time)?time:0;ActorFrame frame;
  if(pitWaves.empty()){double waveTime=14-2*std::cos(t*pi/4+index*.73);frame=sample(waveTime).actors[actor];}
  else{double v=(2-2*std::cos(t*pi/4+index*.73))*fps;size_t a=std::min(size_t(v),pitWaves.size()-1),b=std::min(a+1,pitWaves.size()-1);int slot=(index%3+3)%3;frame=blendActor(actor,pitWaves[a][slot],pitWaves[b][slot],v-a);}
  // Remove ceremony placement/yaw, retain the authored stature variation.
  double scale=std::sqrt(frame.root.m[0]*frame.root.m[0]+frame.root.m[1]*frame.root.m[1]+frame.root.m[2]*frame.root.m[2]);
  frame.root={};frame.root.m[0]=frame.root.m[5]=frame.root.m[10]=scale;
  return frame;
 }
 ActorFrame serviceHostess(int index,double time)const{
  double t=pitElapsedTime(time),delay=.23*index,phase=t*1.8+index*2.1;
  auto rest=[&](double lag){return pitEase(t-lag-delay,1.25,2.42)*(1-pitEase(t-lag-delay,5.28,6.36));};
  double drop=rest(0);
  auto f=pitHostess(index,(t-.94*clamp(t-delay-2.4,0.,2.86))*(.95+.07*index));
  if(models[pitHostessActor(index)].joints!=66)return f;
  auto spin=[&](int first,int last,int axis,double angle){
   Vec pivot=f.pose[first].point({});
   auto rot=VRPeopleMatrix::translate(pivot)*VRPeopleMatrix::rotate(axis,-angle*128/pi)*VRPeopleMatrix::translate(pivot*(-1));
   for(int j=first;j<=last;j++)f.pose[j]=rot*f.pose[j];
  };
  // Swing the elbow down, then fold the forearm through the front of the body.
  auto elbow=f.pose[34];
  spin(33,34,2,drop*1.91);
  auto shift=VRPeopleMatrix::translate(f.pose[34].point({})-elbow.point({}));
  f.pose[34]=elbow;
  for(int j=34;j<=55;j++)f.pose[j]=shift*f.pose[j];
  spin(34,55,0,rest(.09)*2.52);
  spin(35,55,2,.12*(1-drop)*std::sin(phase*4));
  spin(4,7,1,.13*std::sin(phase*.52)-.17*pitEase(t,6.2,8.2));
  spin(4,7,0,.12*drop+.025*std::sin(phase));
  spin(1,55,2,.018*std::sin(phase*.71));
  return f;
 }
 static Vec stand(int rank){return {rank==2?-.9:rank==3?.9:0,rank==2?.27:rank==3?.16:.42,0};}
 static Vec rankOffset(int actor,int rank,double time){
  rank=std::clamp(rank,1,3);Vec d=stand(rank)-stand(1);if(actor==0)return d;
  if(actor==rank-1&&rank>1)return d*-1;
  if(actor==3){d.y*=podiumEase(time,2.85,4.85);return d;}return {};
 }
 Vec cameraRankOffset(int rank,double time)const{double weight=podiumEase(time,.8,6.3);if(extended)weight=weight*(1-podiumEase(time,9,11))+podiumEase(time,11,599./30);return rankOffset(0,rank,time)*weight;}
 struct Camera {Vec eye,target;};
 Camera presentationCamera(int rank,double time)const{
  auto f=sample(time);Vec offset=cameraRankOffset(rank,time);double u=podiumEase(time,.55,3.0);
  rank=std::clamp(rank,1,3);double x=rank==2?-3.8:rank==3?3.8:0;
  return {Vec{x+1.45,1.35,10.5}*(1-u)+(f.eye+offset)*u,Vec{x,.55,5.7}*(1-u)+(f.target+offset)*u};
 }
 static double support(Vec p,int rank){
  double height=0;for(int r=1;r<=3;r++){auto s=stand(r);if(std::abs(p.x-s.x)<=.425&&std::abs(p.z)<=.375)height=std::max(height,s.y);}
  auto s=stand(rank);if(std::abs(p.x-s.x-.35)<=.22){if(std::abs(p.z-1.05)<=.20)height=std::max(height,.14*s.y/.42);if(std::abs(p.z-.61)<=.24)height=std::max(height,.28*s.y/.42);}return height;
 }
 ActorFrame placed(int actor,int rank,double time,const ActorFrame&original)const{
  auto out=original;auto offset=rankOffset(actor,rank,time);PitMotion::shift(out.root,offset+Vec{0,.002,0});
  if(actor!=3||rank==1)return out;
  // The other podiums are lower: independently keep each planted shoe on its
  // corresponding tread while retaining the original foot lift and orientation.
  const auto&m=models[actor];auto dq=deform(actor,original);
  for(int side=0;side<2;side++){
   const auto&leg=m.legs[side];int upper=int(leg[0]),lower=int(leg[1]),foot=int(leg[2]);double delta=-100;
   for(size_t i=0;i<m.vertices.size();i++){
    const auto&v=m.vertices[i];if(v.point.y>.20)continue;double weight=0;for(size_t j=0;j<8;j++)if(v.bone[j]==leg[2]||v.bone[j]==leg[3]||v.bone[j]==leg[4])weight+=v.weight[j];if(weight<.5)continue;
    Vec p=skin(actor,i,original,dq);delta=std::max(delta,support(p+offset,rank)-support(p,1));
   }
   if(delta<-50)continue;Vec global{0,delta-offset.y,0},local;
   double xyz[3];for(int c=0;c<3;c++){Vec column{original.root.m[c*4],original.root.m[c*4+1],original.root.m[c*4+2]};xyz[c]=(column.x*global.x+column.y*global.y+column.z*global.z)/(length(column)*length(column));}local={xyz[0],xyz[1],xyz[2]};
   if(length(local)>1e-6)NativePitCrew::reach(out.pose,upper,lower,foot,int(leg[3]),original.pose[foot].point({})+local,int(leg[4]));
  }
  return out;
 }

};
}
