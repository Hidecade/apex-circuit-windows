#pragma once
#include "RacingGuide.h"
namespace apex {
// Shared authored-course geometry only: does not change speed or vehicle physics.
template<class TrackType>
void straightenPreferredLine(RacingGuide&line,const TrackType&t,std::vector<double>&weights){
 using Position=decltype(t.position(0.));

  int n=int(line.offsets.size());weights.assign(n,0);
  auto corners=line.corners;
  for(auto&c:corners){double shift=std::floor(c.apex/t.size)*t.size;c.entry-=shift;c.apex-=shift;c.exit-=shift;}
  std::sort(corners.begin(),corners.end(),[](auto a,auto b){return a.apex<b.apex;});
  for(size_t j=0;j<corners.size();j++){
   auto a=corners[j],b=corners[(j+1)%corners.size()];
   if(j+1==corners.size()){b.entry+=t.size;b.apex+=t.size;b.exit+=t.size;}
   if(a.sign==b.sign||b.apex-a.apex>450||b.entry-a.exit>35)continue;
   double begin=a.entry,end=b.exit;
   for(int i=0;i<n;i++){
    double at=i*t.step+std::round(((begin+end)*.5-i*t.step)/t.size)*t.size;
    double weight=RacingGuide::smooth((at-begin)/45)*RacingGuide::smooth((end-at)/45);
    weights[i]=std::max(weights[i],weight);
   }
  }
  auto wrap=[&](int i){return(i%n+n)%n;};
  std::vector<Position> centre(n),side(n),path(n);std::vector<double> edge(n);
  for(int i=0;i<n;i++){
   auto road=t.at(i*t.step);centre[i]=road.p;side[i]={std::cos(road.yaw),0,-std::sin(road.yaw)};
   edge[i]=std::max(0.,road.roadWidth/2-3.3);path[i]=centre[i]+side[i]*line.offsets[i];
  }
  // Projected coordinate descent minimizes the squared world-space second
  // difference. Endpoints/isolated turns stay fixed; touching road limits is safe.
  for(int pass=0;pass<2000;pass++)for(int k=0;k<n;k++){
   int i=pass%2?n-1-k:k;if(weights[i]<=0)continue;
   Position target=(path[wrap(i-1)]+path[wrap(i+1)])*(4./6.)-(path[wrap(i-2)]+path[wrap(i+2)])*(1./6.);
   Position delta=target-centre[i];double d=std::clamp(delta.x*side[i].x+delta.z*side[i].z,-edge[i],edge[i]);
   auto&current=line.offsets[i];current+=(d-current)*(.7*weights[i]);
   path[i]=centre[i]+side[i]*current;
  }

}
}
