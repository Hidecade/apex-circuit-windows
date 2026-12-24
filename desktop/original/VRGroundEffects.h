#pragma once
// Effect lighting/colour translation adapted from MAME model1_v.cpp.
// Copyright (c) Olivier Galibert. BSD-3-Clause: Legal/RuntimeNotices/MAME-BSD-3-Clause.txt.
#include "ApexCircuit.h"
#include "GroundSurface.h"
#include "GroundEffectPlacement.h"
#include "ApexSurfaceTrail.h"
namespace apex {
struct VRGroundTriangle {uint32_t flags;float rgb[3],normal[3],vertices[9];};
static_assert(sizeof(VRGroundTriangle)==64,"VR ground mesh record");
struct VRGroundSystem {
 std::array<std::array<SurfaceTrail,2>,4> trails{};
 std::array<std::vector<Vec>,carKindCount> wheelContacts;
 void clear(){
  // Asset loading runs on a small worker stack. Reset in place, one element at a time.
  for(auto& pair:trails)for(auto& t:pair){
   t.marks.fill({});t.chips.fill({});t.dust.fill({});
   t.frontChips.fill({});t.frontCursor=0;t.frontSeed=0;t.frontDelay.fill(0);
   t.seed=0;t.puff=t.mark=t.chip=0;t.dustDelay=t.delay=0;t.last={};t.sliding=false;
  }
 }
 void tick(const Track&track,const std::array<Car,16>&cars,double dt,bool racing,const GroundSurfaceMap*map,int players=1){
  GroundSurfaceMap fallback;
  for(int i=0;i<players;i++){
   const auto&c=cars[i];
    if(!racing||i>=4)continue;
    const auto& wheels=wheelContacts.at(c.kind);
    auto placement=GroundEffectPlacement::from(c,GroundContact::resolve(track,c,wheels,map),wheels);
    const auto road=track.at(c.s);
    const double sy=std::sin(road.yaw),cy=std::cos(road.yaw);
    auto surfaceAt=[&](Vec p){
     double dx=p.x-road.p.x,dz=p.z-road.p.z;
     return (map?*map:fallback).sample(track,c.s+dx*sy+dz*cy,dx*cy-dz*sy).kind;
    };
    for(int side=0;side<2;++side){
     Vec p=placement.rearWorld(side);
     trails[i][side].step(p,surfaceAt(p),c,dt,track.kind!=1,placement.yaw,placement.rear[side].x<0?-1.:1.,i);
    }
    // The last pair is the rear axle. Six-wheel cars have two front axles.
    for(size_t w=0;w+2<wheels.size()&&w<4;++w){
     const Vec p=placement.world(wheels[w]);
     const int side=wheels[w].x<0?0:1;
     trails[i][side].frontStep(w/2,p,surfaceAt(p),c,dt,placement.yaw,side?1.:-1.,i);
    }
  }
 }
};
}
