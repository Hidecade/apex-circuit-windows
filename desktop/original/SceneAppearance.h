#pragma once
#include "ApexCircuit.h"
namespace apex {
inline constexpr std::array<float,3> sceneSky{{.8084f,.9118f,1.f}};
struct TunnelLight {double interior=0,lamp=0;};
inline int tunnelSections(double length){return int(std::ceil(length*.18/8));}
inline double tunnelLampSpacing(double length){return length*.18/tunnelSections(length)*4;}
inline int tunnelLampCount(double length){return (tunnelSections(length)-1)/4+1;}
inline double tunnelLampAlong(double length,int lamp){return length*.70+.4+lamp*tunnelLampSpacing(length);}
inline double softStep(double value){double t=clamp(value,0,1);return t*t*(3-2*t);}
inline TunnelLight tunnelLighting(double length,double along,double lateral,double height){
    double s=std::fmod(along,length);if(s<0)s+=length;
    double start=length*.70,end=length*.88;
    if(s<=start||s>=end)return {};
    double interior=softStep((s-start)/12)*softStep((end-s)/12);
    int lamp=int(std::round((s-start-.4)/tunnelLampSpacing(length)));
    lamp=std::max(0,std::min(tunnelLampCount(length)-1,lamp));
    double ds=s-tunnelLampAlong(length,lamp),dx=std::abs(lateral)-3.8,dy=8.85-height;
    double glow=1.65*std::exp(-ds*ds/90)/(1+dx*dx/70+dy*dy/140);
    return {interior,clamp(glow,0,1.35)*interior};
}
// Project once while compiling authored scenery; never a per-frame mesh search.
inline TunnelLight tunnelWorldLighting(const Track&t,Vec point,Vec* coords=nullptr){
 if(t.kind!=1)return {};double best=1e20,along=0,lateral=0,height=0;
 int first=int(t.size*.70/t.step)-1,last=int(t.size*.88/t.step)+1;
 for(int i=std::max(0,first);i<=std::min(last,int(t.points.size())-2);i++){
  Vec a=t.points[i].p,b=t.points[i+1].p,d=b-a,q=point-a;double norm=d.x*d.x+d.z*d.z;
  double f=norm>0?clamp((q.x*d.x+q.z*d.z)/norm,0,1):0;Vec hit=a+d*f;
  double dist=(point.x-hit.x)*(point.x-hit.x)+(point.z-hit.z)*(point.z-hit.z);
  if(dist<best){best=dist;along=(i+f)*t.step;auto road=t.at(along);lateral=(point.x-hit.x)*std::cos(road.yaw)-(point.z-hit.z)*std::sin(road.yaw);height=point.y-hit.y-std::tan(road.bank)*lateral;}
 }
 if(coords)*coords={(along-tunnelLampAlong(t.size,0))/tunnelLampSpacing(t.size),height,lateral};
 if(best>11*11||height<-.5||height>9.3||!t.tunnel(along))return {};
 return tunnelLighting(t.size,along,lateral,height);
}
inline bool tunnelPresentationCamera(const Track&t,const Car&car,Vec&eye,Vec&target){
 if(t.kind!=1&&t.kind!=5)return false;double s=std::fmod(car.s+t.size*100,t.size);
 if(!t.tunnel(s)&&!t.tunnel(s-12)&&!t.tunnel(s+12))return false;
 double begin=t.kind==5?Track::authored[5].tunnelWalls.front()[0]:.70,end=t.kind==5?Track::authored[5].tunnelWalls.back()[0]:.88;
 double behind=clamp(s-9,t.size*begin+1.5,t.size*end-1.5);
 eye=t.position(behind,clamp(car.d*.15,-1.2,1.2))+Vec{0,2.6,0};
 target=t.position(clamp(s+18,t.size*begin+3,t.size*end+10),0)+Vec{0,1.5,0};return true;
}
inline std::array<double,3> tunnelSurface(std::array<double,3> color,TunnelLight light){
    const double base[]={.40,.42,.44},warm[]={.85,.58,.24};
    for(int i=0;i<3;i++)color[i]*=1+(base[i]-1)*light.interior+warm[i]*light.lamp;
    return color;
}
inline std::array<double,3> vividScene(std::array<double,3> color){
    // Scenery keeps the original subdued palette; brightness belongs to cars.
    return color;
}
struct RoadWear {double lateral=0,halfWidth=0,opacity=0;};
inline RoadWear roadWear(const Track&track,double s,int trace){
    // Permanent, deterministic rubber from earlier races, separate from live
    // skid marks. Periodic functions make the start/finish seam continuous.
    double u=2*pi*s/track.size,curve=track.at(s).curve;
    int pair=trace/2;double phase=pair*1.91;
    double line=clamp(-curve*180,-3.4,3.4)+.55*std::sin(3*u+phase);
    double lateral=line+(pair-1)*.64+(trace%2?1.02:-1.02);
    double patch=softStep((std::sin(17*u+phase)+.25)/1.1);
    double corner=clamp(std::abs(curve)*65,0,1);
    double width=.15+.025*std::sin(11*u+trace);
    return {clamp(lateral*track.widthAt(s)/14,-track.widthAt(s)/2+.6,track.widthAt(s)/2-.6),width,(.10+.38*corner)*(.20+.80*patch)};
}
struct RailPoint {double lateral,height;};
// Corrugated road-facing steel, top/back/bottom surfaces: never a single sheet.
inline constexpr std::array<RailPoint,8> railProfile{{
    {10.50,.42},{10.42,.54},{10.50,.66},{10.42,.78},
    {10.50,.90},{10.50,1.04},{10.72,1.04},{10.72,.42}
}};
}
