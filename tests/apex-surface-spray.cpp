#include "../desktop/original/ApexCircuit.h"
#include "../desktop/original/ApexSurfaceTrail.h"
#include "../desktop/original/DesertDust.h"
#include <cassert>
using namespace apex;
int main(){
    Car car;car.speed=50;
    for(auto kind:{GroundKind::Grass,GroundKind::Soil}){
        SurfaceTrail t;
        int last=-1,shortest=100,longest=0;
        bool inward=false,outward=false;
        for(int i=0;i<720;++i){
            int slot=t.chip;
            t.step({},kind,car,1./120);
            if(slot==t.chip)continue;
            if(last>=0){
                shortest=std::min(shortest,i-last);
                longest=std::max(longest,i-last);
            }
            last=i;
            auto& f=t.chips[slot];
            const double scale=kind==GroundKind::Grass?1.:.85;
            assert(f.size>=.019*scale&&f.size<=.050*scale);
            inward|=f.v.x<0;outward|=f.v.x>0;
        }
        assert(inward&&outward&&longest-shortest>=3);
        for(auto& f:t.chips)assert(f.size>0&&f.grass==(kind==GroundKind::Grass));
        auto& d=t.dust[(t.puff+15)%16];
        assert(d.age<d.life&&d.opacity>0);
        assert((d.opacity<.5)==(kind==GroundKind::Grass));
        assert(d.opacity>.4&&d.velocity.y>1.6&&d.velocity.z<0&&d.velocity.x>0);
        SurfaceTrail left;
        left.step({},kind,car,.02,true,0,-1);
        assert(left.dust[0].velocity.x<0);
        SurfaceTrail right;
        right.step({},kind,car,.02);
        assert(left.delay!=right.delay&&left.chips[0].phase!=right.chips[0].phase);
        for(int i=0;i<120;++i)t.step({},GroundKind::Paved,car,1./120);
        for(auto& f:t.chips)assert(f.left<=0);
        for(auto& p:t.dust)assert(p.age>=p.life);
    }
    // Track displacement in the wheel frame, including a quarter-turn of the car.
    for(auto kind:{GroundKind::Grass,GroundKind::Soil})for(int side:{-1,1}){
        SurfaceTrail t;
        int count=0,wide=0;
        for(int i=0;i<2400;++i){
            int slot=t.chip;
            t.step({50.*i/120,0,0},kind,car,1./120,true,pi/2,side);
            if(slot==t.chip)continue;
            ++count;
            auto& f=t.chips[slot];
            assert(f.v.x>0&&f.v.x<car.speed);
            wide+=-side*f.v.z>car.speed*.1;
        }
        assert(wide>.55*count);
    }
    car.speed=10./3.6;
    for(auto kind:{GroundKind::Soil,GroundKind::Grass}){
        SurfaceTrail pair[2];
        int alive=0,wide=0,high=0;
        for(int frame=0;frame<240;++frame)for(int k=0;k<2;++k){
            double side=k?1:-1;
            auto& t=pair[k];
            t.step({side*.7,0,frame*car.speed/60.},kind,car,1./60,true,0,side);
            if(frame<120)continue;
            for(auto& f:t.chips)if(f.left>0){
                ++alive;
                wide+=side*f.p.x>1.6;
                high+=f.p.y>.75;
            }
        }
        printf("10km/h %s active %.1f wide %.1f high %.1f\n",kind==GroundKind::Soil?"sand":"grass",alive/120.,wide/120.,high/120.);
        assert(alive>120*95&&wide>120*10&&high>120*5);
    }
    car.speed=50;
    SurfaceTrail front;
    front.frontStep(0,{},GroundKind::Paved,car,.016,0,-1,0);
    assert(!front.frontCursor);
    front.frontStep(0,{-1,0,2},GroundKind::Grass,car,.016,0,-1,0);
    int n=front.frontCursor;
    assert(n>0&&front.frontChips[0].grass&&front.frontChips[0].p.z>1.8);
    front.frontStep(1,{-1,0,1},GroundKind::Soil,car,.016,0,-1,0);
    assert(front.frontCursor>n&&!front.frontChips[n].grass&&front.frontChips[n].size<=.0425);
    assert(!front.chip&&!front.puff);
    for(int frame=0;frame<60;++frame)front.step({},GroundKind::Paved,car,1./60);
    for(auto& f:front.frontChips)assert(f.left<=0);
    SurfaceTrail desert;
    desert.step({},GroundKind::Soil,car,.02,false);
    assert(desert.chip>=4&&desert.puff==0);
    for(int side:{0,1}){
        DesertDust clouds;
        auto quality=desertQuality(0);
        for(int n=0;n<30;++n)
            clouds.emit(0,side,{},{0,1,0},GroundKind::Soil,car,quality,1./30,0,pi/2);
        assert(clouds.cursor>0);
        auto wake=clouds.puffs[0].velocity-Desert_GoldenHour.wind;
        assert(wake.x<-1&&wake.y>.8&&(side?wake.z<0:wake.z>0));
        clouds.age(4,quality.dustBudget);
        for(auto& p:clouds.puffs)assert(p.age>=p.life);
    }
    SurfaceTrail idle;car.speed=0;
    idle.step({},GroundKind::Grass,car,.02);
    assert(!idle.chip&&!idle.puff);
}
