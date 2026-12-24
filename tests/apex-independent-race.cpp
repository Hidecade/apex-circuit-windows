#include "../desktop/original/ApexCircuit.h"
#include "../desktop/original/ApexSurfaceTrail.h"
#include <cassert>
#include <cstdio>
using namespace apex;
int main(){
 std::string e;
 assert(!vr::tables.loaded&&!vr::traffic.loaded);
 assert(Track::loadAuthored("ApexAssets/courses",e));
 for(int k=0;k<carKindCount;++k){
  CarMesh mesh;std::ifstream in(std::filesystem::path("ApexAssets")/carAssets[k],std::ios::binary);
  assert(mesh.read(in,e));Race::configureCollisionMesh(k,mesh);
  Race r;r.phase=Phase::Racing;r.manual[0]=true;
  Car& c=r.cars[0];c={};c.kind=k;r.nonContact=true;
  for(auto&p:r.track.points){p.curve=p.yaw=p.bank=0;p.roadWidth=100;}
  for(int n=0;n<7800;n++){
   if(c.vrState.rpm>15000)r.shift(0,1);
   c.s=100;c.d=c.heading=c.slip=0;r.move(c,{0,1,0},1./120,0);
  }
  printf("MT %d %.2f\n",k,c.speed*3.6);
  assert(c.vrState.gear==6&&std::abs(c.speed/91/performanceForKind(k).speed-1.01)<.001);
 }
 Race impact;Car spin;spin.s=50;spin.impactMotion.start(45,1,2);
 double peak=0;
 for(int i=0;i<240;i++){impact.move(spin,{},1./120);peak=std::max(peak,spin.crashHeight);}
 assert(peak>.5&&spin.crashHeight==0&&spin.visualYaw==0);
 SurfaceTrail t;Car car;car.speed=30;car.slip=.2;
 t.step({},GroundKind::Grass,car,.01);int first=t.chip;assert(first>=4&&first<=6);
 t.step({},GroundKind::Soil,car,.05);assert(t.chip>first&& !t.chips[first].grass);
 Track::intermediateDesert=Track::intermediatePitLane=true;
 for(int id:Track::raceCourseIds()){
  Race r;r.track=Track(id);r.reset(3,1,false);r.phase=Phase::Racing;
  double worst=1e6,best=0;
  for(int n=0;n<120*60;++n)r.tick({},1./120);
  for(int i=1;i<16;i++){
   auto& c=r.cars[i];assert(std::isfinite(c.s+c.speed+c.d));
   worst=std::min(worst,c.s);best=std::max(best,c.s);
  }
  assert(worst>500);
  printf("course %d opponents after 60s min %.1f max %.1f\n",id,worst,best);fflush(stdout);
 }
}
