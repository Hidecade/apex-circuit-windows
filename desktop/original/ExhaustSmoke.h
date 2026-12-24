#pragma once
#include "TireSmoke.h"
namespace apex {
// APEX presentation-only throttle blips. It does not write RPM, engine sound,
// speed, grip or the tyre-smoke random stream.
struct ExhaustSmoke {
 using Puff=TireSmoke::Puff;static constexpr size_t capacity=96;
 struct Emitter {double lastGas=0,rise=0,burst=0,cooldown=0,credit=0,next=1;bool ready=false;};
 std::array<Puff,capacity> puffs{};std::array<Emitter,4> emitters{};size_t cursor=0;uint32_t seed=0x45584854;
 void clear(){*this=ExhaustSmoke{};}
 double random(){seed=seed*1664525u+1013904223u;return double(seed>>8)/16777216.;}
 size_t alive()const{size_t n=0;for(auto&p:puffs)n+=p.age<p.life;return n;}
 void age(double dt){for(auto&p:puffs)if(p.age<p.life){p.age+=float(dt);p.position=p.position+p.velocity*dt;p.velocity=p.velocity*std::exp(-dt*1.2);}}
 // Locate the single metal exhaust lip above the rear light. The dark
 // gearbox faces on either side of the centreline are not exhaust outlets.
 static std::vector<Vec> ports(const CarMesh&mesh){
  double left=1,right=-1,bottom=1,top=0,rear=0;
  for(const auto&t:mesh.triangles){
   if(t.group||t.normal[2]>-.7||std::min({t.rgb[0],t.rgb[1],t.rgb[2]})<.6)continue;
   const auto&v=t.vertices;
   bool rim=true;
   for(int i=0;i<9;i+=3)
    if(std::abs(v[i])>.09||v[i+1]<.39||v[i+1]>.56||v[i+2]>-2.1)rim=false;
   if(!rim)continue;
   for(int i=0;i<9;i+=3){
    left=std::min(left,double(v[i]));right=std::max(right,double(v[i]));
    bottom=std::min(bottom,double(v[i+1]));top=std::max(top,double(v[i+1]));
    rear=std::min(rear,double(v[i+2]));
   }
  }
  if(left>-.04||right<.04||top-bottom<.08)return {};
  return {{(left+right)*.5,(bottom+top)*.5,rear-.012}};
 }
 static Vec bodyPoint(Vec point,const Car&c,const GroundEffectPlacement&p){return p.world(GroundContact::rotate(GroundContact::rotate(point,0,c.pitch,0),0,0,c.roll));}
 void tick(int player,const Car&c,const GroundEffectPlacement&p,const std::vector<Vec>&outlets,double gas,bool active,double dt){
  auto&e=emitters.at(player);if(!active||outlets.empty()){e={};return;}
  gas=std::isfinite(gas)?clamp(gas,0,1):0;e.cooldown=std::max(0.,e.cooldown-dt);e.burst=std::max(0.,e.burst-dt);
  e.rise=std::max(0.,e.rise*std::exp(-dt/.16)+gas-e.lastGas);e.lastGas=gas;e.ready=true;
  if(gas<.08){e.burst=e.credit=0;return;}
  if(e.rise>.12&&e.cooldown<=0&&gas>.18){e.burst=.28+.10*gas;e.cooldown=.22;e.rise=0;e.next=.8+.4*random();e.credit=e.next;}
  if(e.burst<=0){e.credit=0;return;}
  e.credit+=dt*(12+14*gas);
  for(int n=0;n<4&&e.credit>=e.next;n++){
   e.credit-=e.next;e.next=.8+.4*random();
   for(auto port:outlets){
    auto&q=puffs[cursor++%capacity];q={};q.age=0;q.life=float(.42+.14*random());q.radius=float(.095+.04*random());q.growth=.71f;q.opacity=.52f;q.fadeIn=.016f;q.cameraFadeStart=.12f;q.cameraFadeSpan=.5f;
    q.position=bodyPoint(port,c,p);Vec backwards=bodyPoint(port+Vec{0,.24,-2.4-gas*2.6},c,p)-q.position;
    q.velocity=backwards+Vec{(random()-.5)*.65,.14+random()*.32,(random()-.5)*.54};q.stretch=float(1.1+.25*random());q.rotation=float(random()*pi);q.shade=float(.72+.12*random());q.density=float(.7+.3*gas);
   }
  }
 }
};
}
