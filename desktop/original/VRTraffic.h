#pragma once
#include "VRHandling.h"
namespace apex::vr {
struct TrafficTables {
 std::array<float,512> power{};std::array<float,16> pace{};std::array<float,12> vertices{};bool loaded=false;
};
inline constexpr TrafficTables traffic{};
struct ContactSpark {
 int counter=0,side=-1;float relative=0;
 void tick(){if(counter)--counter;}
 void contact(int a,int b,float speedA,float speedB,int corner){
  if(std::abs(a-b)>55||corner<0)return;
  side=corner;relative=std::abs(speedA-speedB);if(!counter)counter=8;
 }
 bool visible(bool suppressed=false)const{return counter>0&&!suppressed&&(side==0||side==3);}
 float scaleZ()const{return 1.f+.5f*relative;}
};
}
