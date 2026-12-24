#pragma once
#include "GroundEffectPlacement.h"
#include "GroundSurface.h"
#include "TireSmoke.h"
namespace apex {
// Wheel samples stored in world space so trails stay on the surface during turns.
struct SurfaceTrail {
 struct Mark { Vec a,b;double left=0; };
 struct Chip { Vec p,v;bool grass=false;double left=0,phase=0,size=0; };
 static constexpr int dustCount=16;
 std::array<TireSmoke::Puff,dustCount> dust{};
 int puff=0;double dustDelay=0;
 std::array<Mark,128> marks{};
 std::array<Chip,96> chips{};
 std::array<Chip,48> frontChips{};
 int frontCursor=0;
 std::array<double,2> frontDelay{};
 uint32_t frontSeed=0;
 int mark=0,chip=0;
 Vec last{};bool sliding=false;
 double delay=0;
 // Local visual stream, independent of handling and AI.
 uint32_t seed=0;
 template<size_t N> static void advance(std::array<Chip,N>& pool,double dt){
    for(auto&f:pool)if(f.left>0){f.left-=dt;f.p=f.p+f.v*dt;f.v.y-=(f.grass?10:17)*dt;
        const double drag=1./(1.+dt*(f.grass?4.:2.));
        f.v.x*=drag;f.v.z*=drag;
        if(f.grass){
            double flutter=.85*std::sin(f.phase+19*f.left)*dt;
            f.p.x+=flutter*std::cos(f.phase);f.p.z+=flutter*std::sin(f.phase);
        }}
 }
 template<size_t N> static void emitChips(std::array<Chip,N>& chips,int& chip,double& delay,uint32_t& seed,
        Vec p,GroundKind ground,const Car& c,double dt,double yaw,double side,unsigned player,bool front){
    const bool grass=ground==GroundKind::Grass,loose=grass||ground==GroundKind::Soil;
    auto sample=[&](){seed=1664525u*seed+1013904223u;return (seed>>8)/16777216.;};
    // Debris is visible at walking speed, independently of smoke and skid thresholds.
    if(!loose||c.speed<.55||c.crashHeight>=.04||c.crestLift>=.08)delay=0;
    else if((delay-=dt)<=0){
        if(!seed)seed=0xaced1234u+0x9e3779b9u*(2*player+(side>0));
        const double pace=clamp(c.speed/65.,0.,1.);
        const double kick=clamp(c.speed/2.75,.2,1.);
        const int count=front?1+int(kick*2*sample()):1+int(kick*(3+3*sample()));
        for(int i=0;i<count;++i){
            const double lateral=side*kick*(9.+11.*pace)*(.22+.78*sample())*(sample()<(front?.08:.23)?-.65:1.);
            const double carry=c.speed*(.35+.3*sample())-kick*(.4+3.2*sample());
            const double lift=(grass?1.75+2.95*sample():2.2+4.1*sample())*kick*(front?.68:1.);
            const Vec velocity=GroundContact::rotate({lateral,lift,carry},yaw,0,0);
            const Vec start=p+GroundContact::rotate({.38*(sample()-.5),.025,-.16*sample()},yaw,0,0);
            chips[chip]={start,velocity,grass,2*lift/(grass?10:17),2*pi*sample(),(.019+.031*sample())*(grass?1.:.85)};
            chip=(chip+1)%chips.size();
        }
        delay=(front?.019:.008)+.040*sample();
    }
 }
 void frontStep(unsigned axle,Vec p,GroundKind ground,const Car& c,double dt,double yaw,double side,unsigned player){
    emitChips(frontChips,frontCursor,frontDelay.at(axle),frontSeed,p,ground,c,dt,yaw,side,player+4,true);
 }
 void step(Vec p,GroundKind ground,const Car& c,double dt,bool sandCloud=true,double yaw=0,double side=1,unsigned player=0){
    for(auto&m:marks)m.left-=dt;
    advance(chips,dt);
    advance(frontChips,dt);
    for(auto& smoke:dust)if(smoke.age<smoke.life){
        smoke.age+=dt;smoke.position=smoke.position+smoke.velocity*dt;
    }
    bool grass=ground==GroundKind::Grass,loose=grass||ground==GroundKind::Soil;
    bool rolling=c.speed>4&&c.crashHeight<.04&&c.crestLift<.08;
    dustDelay-=dt;
    if(rolling&&loose&&(grass||sandCloud)&&dustDelay<=0){
        auto& d=dust[puff];puff=(puff+1)%dustCount;
        double speed=clamp(c.speed/50.,.15,1.);
        d={};d.age=0;d.life=grass?.64f:.85f;
        const double kick=speed*(1+.35*std::abs(std::sin(c.slip)));
        const double swirl=std::sin(chip*2.4+side);
        d.position=p+Vec{0,.22,0};
        d.velocity=GroundContact::rotate({side*(4.8+2.4*swirl)*kick,
            .64+(grass?1.15:1.85)*kick,-(2.9+swirl)*kick},yaw,0,0);
        d.cameraFadeStart=1.35f;d.cameraFadeSpan=3.1f;
        d.rotation=chip*2.4;d.radius=.21+.32*speed;d.growth=grass?1.22f:1.84f;
        d.opacity=(grass?.43:.76)*speed;d.stretch=1.24f;
        d.tint=grass?std::array<float,3>{.68f,.64f,.43f}:std::array<float,3>{.91f,.77f,.55f};
        d.fadeAtGround(p,{0,1,0},.15f);
        dustDelay=.045;
    }
    emitChips(chips,chip,delay,seed,p,ground,c,dt,yaw,side,player,false);
    bool slip=rolling&&!loose&&(std::abs(c.slip)>.085||c.acceleration< -19);
    if(!slip||!sliding){last=p;sliding=slip;return;}
    double length=std::hypot(p.x-last.x,p.z-last.z);
    if(length<.35)return;
    if(length<3){marks[mark]={last,p,1.8};mark=(mark+1)%marks.size();}
    last=p;
 }
};
}
