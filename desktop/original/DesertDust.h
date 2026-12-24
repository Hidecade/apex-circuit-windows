#pragma once
#include "CourseEnvironment.h"
#include "TireSmoke.h"

namespace apex {
struct DesertDust {
    static constexpr size_t layerCapacity=64,capacity=2*layerCapacity;
    std::array<TireSmoke::Puff,capacity> puffs{};
    std::array<std::array<double,2>,16> credits{};
    uint32_t seed=0x44555354;
    size_t cursor=0,pavementCursor=0;
    double sampleTime=0;

    void clear(){*this=DesertDust{};}

    void age(double dt,size_t budget){
        for(size_t i=0;i<capacity;i++){
            auto& p=puffs[i];
            if(i%layerCapacity>=budget){p.life=0;continue;}
            if(p.age>=p.life)continue;
            p.age+=float(dt);
            p.position=p.position+p.velocity*dt;
            p.velocity=p.velocity+Vec{std::sin(p.rotation+2*p.age)*.12,0,std::cos(p.rotation+2*p.age)*.09}*dt;
        }
    }

    double random(){
        seed=seed*1664525u+1013904223u;
        return double(seed>>8)/16777216.;
    }

    void emit(int driver,int side,Vec contact,Vec normal,GroundKind surface,const Car& car,
              const EnvironmentQuality& quality,double dt,double roadSand=0,double yaw=0){
        auto& credit=credits[driver][side];
        const double slip=std::abs(std::sin(car.slip));
        const double rolling=clamp((car.speed-2)/36.,0,1);
        const double wheelspin=clamp(car.throttle,0,1)*clamp((30-car.speed)/27.,0,1);
        const bool pavedDust=surface==GroundKind::Paved&&roadSand>.08&&car.speed>5;
        if((surface!=GroundKind::Soil&&!pavedDust)||car.crashHeight>.18||car.crestLift>.18||
           (rolling<=0&&wheelspin<=.35)){
            credit=0;
            return;
        }
        const double strength=clamp(.72*rolling+.35*slip+.25*wheelspin,0,1);
        // Wider deposits catch both rear tires for longer. Account for that when tuning the plume.
        const double rate=pavedDust?1.60*(2.2+14*strength)*roadSand:2.+16*strength;
        credit+=dt*quality.dustRate*rate;
        while(credit>=1.){
            credit-=1.;
            const size_t slot=pavedDust?layerCapacity+pavementCursor++%quality.dustBudget:cursor++%quality.dustBudget;
            auto& p=puffs[slot];
            p={};p.age=0;p.life=float(2.0+1.4*random());
            p.fadeAtGround(contact,normal,.60f);
            p.position=contact+Vec{0,.30,0};
            p.velocity=Desert_GoldenHour.wind+Vec{(random()-.5)*.55,.22+.38*random(),(random()-.5)*.55};
            p.rotation=float((random()-.5)*2);p.radius=float(.50+.32*random());
            p.stretch=float(1.18+.45*random());p.growth=.84f;p.fadeIn=.11f;
            p.shade=float(.88+.12*random());p.density=float(.56+.44*strength);p.opacity=.70f;
            p.cameraFadeStart=1.6f;p.cameraFadeSpan=4.f;p.tint=Desert_GoldenHour.dust;
            if(pavedDust){
                // Let a passing car's wake rise into the following car's view.
                p.life*=.70f;p.radius*=2.20f;p.growth=.76f;p.opacity=.48f;
                p.position.y+=.24;p.velocity.y+=.31;
                p.cameraFadeStart=1.5f;p.cameraFadeSpan=4.5f;
            }else{
                // Kick the off-road cloud outward without obscuring the racing line on paved deposits.
                p.velocity=p.velocity+GroundContact::rotate({(side?1.:-1.)*(3.4+2.8*random())*strength,
                    .95*strength,-2.2*strength},yaw,0,0);
                p.radius*=1.36f;p.growth=1.18f;p.opacity=.81f;p.fadeIn=.055f;
            }
        }
    }
};
}
