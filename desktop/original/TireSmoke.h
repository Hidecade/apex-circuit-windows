#pragma once
#include "GroundEffectPlacement.h"
#include <array>
#include <cstdint>

namespace apex {
// APEX visual layer only. No force, grip, spin or reference timer changes.
// World-space particles stay behind the tyres instead of following the car.
struct TireSmoke {
 struct Puff {Vec position{},velocity{};float age=1,life=0,radius=0,stretch=1,rotation=0,shade=1,density=1,growth=.95f,opacity=.55f,fadeIn=.018f,cameraFadeStart=1,cameraFadeSpan=3;std::array<float,3> tint{1,1,1};
  Vec groundNormal{0,1,0};
  double groundOffset=0;
  float groundFade=0;

  void fadeAtGround(Vec contact,Vec normal,float distance){
   groundNormal=normal;
   groundOffset=contact.x*normal.x+contact.y*normal.y+contact.z*normal.z;
   groundFade=distance;
  }
  double heightAboveGround(Vec p)const{
   return p.x*groundNormal.x+p.y*groundNormal.y+p.z*groundNormal.z-groundOffset;
  }
 };
 static constexpr size_t capacity=384;
 std::array<Puff,capacity> puffs{};
 struct Emitter {std::array<Vec,2> previous{};std::array<double,2> credit{},next{{1,1}};bool ready=false;};
 std::array<Emitter,16> emitters{};size_t cursor=0;uint32_t seed=0x41504558;
 void clear(){
  puffs.fill(Puff{});
  emitters.fill(Emitter{});
  cursor=0;seed=0x41504558;
 }
 double random(){seed=seed*1664525u+1013904223u;return double(seed>>8)/16777216.;}
 size_t alive()const{size_t n=0;for(auto&p:puffs)n+=p.age<p.life;return n;}
 void age(double dt){for(auto&p:puffs)if(p.age<p.life){p.age+=float(dt);p.position=p.position+p.velocity*dt;p.velocity=p.velocity*std::exp(-dt*.8);}}
 static double strength(const Car&c,bool active,bool referenceSmoke){
  if(!active||c.speed<4||c.roughness>.25||c.crashHeight>.18||c.crestLift>.18)return 0;
  // Reverse travel uses a PI slip convention and is not tyre slip by itself.
  double slide=clamp((std::abs(std::sin(c.slip))-.018)/.30,0,1);
  if(c.vrReady&&c.vrState.spinPhase)slide=1;
  return std::max(slide,referenceSmoke?.58:0.);
 }
 static double opponentStrength(const Car& car){
  if(car.reversing)return 0;
  // CPU cars use a separate driving model. Between collisions they can
  // scrub their tyres under combined braking and cornering load.
  const bool loadedBraking=car.speed>18&&car.acceleration<-7.5&&std::abs(car.wheelAngle)>.045;
  return strength(car,true,loadedBraking);
 }
 void emit(int car,const GroundEffectPlacement&placement,double amount,double dt,double rate=1){
  auto&e=emitters.at(car);std::array<Vec,2> now{{placement.rearWorld(0),placement.rearWorld(1)}};
  bool continuous=e.ready&&length(now[0]-e.previous[0])<8&&length(now[1]-e.previous[1])<8;
  if(amount<=0||!continuous){e={};e.previous=now;e.ready=amount>0;if(amount>0)for(auto&next:e.next)next=.7+.6*random();return;}
  double advance=dt*(22+24*amount)*rate;if(advance<=0)return;
  const Vec groundNormal=GroundContact::rotate({0,1,0},placement.yaw,placement.pitch,placement.bank);
  // Independent bounded timing for each tyre: ±30%, same mean density.
  // Interpolate the actual birth time, not a regularly spaced pair of puffs.
  for(int side=0;side<2;side++){
   e.credit[side]+=advance;
   for(int n=0;n<8&&e.credit[side]>=e.next[side];n++){
   e.credit[side]-=e.next[side];double f=clamp(1-e.credit[side]/advance,0,1);
   Vec at=e.previous[side]*(1-f)+now[side]*f;e.next[side]=.7+.6*random();
   auto&p=puffs[cursor++%capacity];p={};p.age=0;p.life=float(.65+.25*random());p.radius=float(.50+.08*random());
   p.fadeAtGround(at,groundNormal,.52f);
   p.position=at+Vec{(random()-.5)*.12,.30+(random()-.5)*.04,(random()-.5)*.12};
   p.velocity={(random()-.5)*.65,.28+.26*random(),(random()-.5)*.65};
   p.stretch=float(1.15+.5*random());p.rotation=float((random()-.5)*.9);p.shade=float(.88+.10*random());p.density=float(.60+.40*amount);
   }
  }
  e.previous=now;
 }
 static double opacity(const Puff&p){double t=p.age/p.life;return p.opacity*p.density*clamp(p.age/p.fadeIn,0,1)*std::pow(std::max(0.,1-t),1.35);}
 static double size(const Puff&p){return p.radius+p.growth*p.age;}
 // Original, seamless-edge cloud sprite; generated once, no image dependency.
 static std::array<unsigned char,128*128*4> texture(){
  std::array<unsigned char,128*128*4> out{};
  for(int y=0;y<128;y++)for(int x=0;x<128;x++){
   double u=(x-63.5)/63.5,v=(y-63.5)/63.5,r=std::sqrt(u*u+v*v);
   double cloud=clamp(1-r,0,1);cloud=cloud*cloud*(3-2*cloud);
   cloud*=.78+.12*std::sin(u*9+std::sin(v*5))+.1*std::cos(v*11-u*4);
   auto i=(y*128+x)*4;out[i]=out[i+1]=out[i+2]=255;out[i+3]=uint8_t(255*clamp(cloud,0,1));
  }return out;
 }
};
// Persistent APEX skid rubber for the same early slip, separate from the
// unchanged reference brake ribbon. No collision or vehicle state writes.
struct SlipSkidMarks {
 struct Segment {std::array<Vec,4> corners{};float age=20,opacity=0;};
 struct Anchor {std::array<Vec,2> at{};Vec across{};bool ready=false;};
 static constexpr size_t capacity=2048;std::array<Segment,capacity> segments{};
 std::array<Anchor,4> anchors{};size_t cursor=0;
 void clear(){*this=SlipSkidMarks{};}
 void age(double dt){for(auto&s:segments)if(s.age<12)s.age+=float(dt);}
 void emit(int player,const GroundEffectPlacement&p,double amount){
  auto&a=anchors.at(player);std::array<Vec,2>now{{p.rearWorld(0)+Vec{0,.025,0},p.rearWorld(1)+Vec{0,.025,0}}};
  Vec across=GroundContact::rotate({.18,0,0},p.yaw,p.pitch,p.bank);
  double distance=length(now[0]-a.at[0]);
  if(!a.ready||amount<=0||distance>5){a={now,across,amount>0};return;}
  if(distance<.6)return;
  for(int side=0;side<2;side++){auto&s=segments[cursor++%capacity];s.corners={{a.at[side]-a.across,a.at[side]+a.across,now[side]+across,now[side]-across}};s.age=0;s.opacity=float(.12+.38*amount);}
  a={now,across,true};
 }
};
}
