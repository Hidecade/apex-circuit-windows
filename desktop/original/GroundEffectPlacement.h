#pragma once
#include "GroundContact.h"
namespace apex {
// APEX presentation adapter: share the displayed car's support and wheel mesh.
// Original animation banks and vehicle/timer calculations remain unchanged.
struct GroundEffectPlacement {
 Vec origin;double yaw=0,pitch=0,bank=0,crashHeight=0,visualPitch=0,visualRoll=0;
 std::array<Vec,2> rear{{{-.7,0,-1.75},{.7,0,-1.75}}};
 static GroundEffectPlacement from(const Car&c,const GroundContact&support,const std::vector<Vec>&wheels){
  GroundEffectPlacement out;Car display=c;if(support.raised)display.roughness=0;
  out.origin=support.position+Vec{0,roadBump(display),0};
  out.yaw=support.yaw;out.pitch=support.pitch;out.bank=support.bank;
  out.crashHeight=c.crashHeight;out.visualPitch=c.visualPitch;out.visualRoll=c.visualRoll;
  if(wheels.size()>=2){out.rear[0]=wheels[wheels.size()-2];out.rear[1]=wheels.back();}
  return out;
 }
 Vec world(Vec p)const{
  p=GroundContact::rotate(p,0,visualPitch,visualRoll)+Vec{0,crashHeight,0};
  return origin+GroundContact::rotate(p,yaw,pitch,bank);
 }
 Vec rearWorld(int side)const{return world(rear.at(side));}
 // Smoke contains two embedded reference plumes. Translate each to the
 // real rear tyre, blending only their central overlap to keep shared vertices.
 Vec smokePoint(Vec p)const{
  double t=clamp((p.x+.35)/.70,0,1);t=t*t*(3-2*t);
  Vec left=rear[0]-Vec{-.7,0,-1.75},right=rear[1]-Vec{.7,0,-1.75};
  return p+left*(1-t)+right*t;
 }
};
}
