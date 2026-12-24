#pragma once
#include "VRPeople.h"
namespace apex {
// Blend rigid joint orientations without the axis flips of linear basis blending.
inline VRPeopleMatrix blendPersonOrientation(const VRPeopleMatrix&a,const VRPeopleMatrix&b,double t){
 auto quaternion=[](const VRPeopleMatrix&m){
  std::array<double,4> q{};double trace=m.m[0]+m.m[5]+m.m[10];
  if(trace>0){double s=std::sqrt(trace+1)*2;q={s*.25,(m.m[6]-m.m[9])/s,(m.m[8]-m.m[2])/s,(m.m[1]-m.m[4])/s};}
  else if(m.m[0]>m.m[5]&&m.m[0]>m.m[10]){double s=std::sqrt(1+m.m[0]-m.m[5]-m.m[10])*2;q={(m.m[6]-m.m[9])/s,s*.25,(m.m[4]+m.m[1])/s,(m.m[8]+m.m[2])/s};}
  else if(m.m[5]>m.m[10]){double s=std::sqrt(1+m.m[5]-m.m[0]-m.m[10])*2;q={(m.m[8]-m.m[2])/s,(m.m[4]+m.m[1])/s,s*.25,(m.m[9]+m.m[6])/s};}
  else {double s=std::sqrt(1+m.m[10]-m.m[0]-m.m[5])*2;q={(m.m[1]-m.m[4])/s,(m.m[8]+m.m[2])/s,(m.m[9]+m.m[6])/s,s*.25};}
  return q;
 };
 auto from=quaternion(a),to=quaternion(b);double dot=0;for(int i=0;i<4;i++)dot+=from[i]*to[i];if(dot<0)for(auto&v:to)v=-v;
 t=clamp(t,0,1);std::array<double,4>q{};double norm=0;for(int i=0;i<4;i++){q[i]=from[i]*(1-t)+to[i]*t;norm+=q[i]*q[i];}for(auto&v:q)v/=std::sqrt(norm);
 auto out=a;double w=q[0],x=q[1],y=q[2],z=q[3];
 out.m[0]=1-2*(y*y+z*z);out.m[1]=2*(x*y+z*w);out.m[2]=2*(x*z-y*w);
 out.m[4]=2*(x*y-z*w);out.m[5]=1-2*(x*x+z*z);out.m[6]=2*(y*z+x*w);
 out.m[8]=2*(x*z+y*w);out.m[9]=2*(y*z-x*w);out.m[10]=1-2*(x*x+y*y);
 return out;
}
}
