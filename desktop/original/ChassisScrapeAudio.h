#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
namespace apex {
// Independent presentation/audio adapter. Does not modify VR handling or tyre grip.
struct ChassisScrapeContact {
    double cooldown=0;bool touching=false;
    double tick(bool enabled,double beforeLift,double lift,double fallingVelocity,double speed,double clearance,double dt){
        cooldown=std::max(0.,cooldown-dt);
        if(!enabled||speed<8||lift>.025){touching=false;return 0;}
        bool landed=beforeLift>.00001&&lift<=.00001&&fallingVelocity<-.6;
        bool contact=clearance<.012;
        double strength=0;
        if((landed||(contact&&(!touching||cooldown<=0)))&&cooldown<=0){
            strength=std::max(landed?std::clamp((-fallingVelocity-.4)/2.2,.12,1.):0.,contact?std::clamp((.02-clearance)*9,.15,.8):0.);
            strength*=std::clamp(speed/45.,.2,1.);cooldown=.22;
        }
        touching=contact;return strength;
    }
};
struct ChassisScrapeSynth {
    struct Voice {double age=1,strength=0,duration=.2,low=0;uint32_t noise=1;};
    std::array<Voice,4> voices{};unsigned cursor=0;
    void clear(){voices={};cursor=0;}
    void trigger(double strength){if(strength<=0)return;strength=std::clamp(strength,0.,1.);auto&v=voices[cursor++%voices.size()];v={0,strength,.12+.15*strength,0,uint32_t(cursor*8191+1)};}
    double sample(double rate=22050){double out=0;
        for(auto&v:voices)if(v.age<v.duration){
            v.noise=v.noise*1664525u+1013904223u;double white=double(v.noise>>8)/8388607.5-1;
            v.low+=(1-std::exp(-2*3.141592653589793*900/rate))*(white-v.low);
            double envelope=std::min(1.,v.age/.003)*std::pow(1-v.age/v.duration,1.6);
            double rasp=(white-v.low)*(.8+.2*std::sin(v.age*2*3.141592653589793*137));
            out+=v.strength*envelope*(.85*rasp+.10*std::sin(v.age*2*3.141592653589793*2350));v.age+=1/rate;
        }
        return std::clamp(out,-1.,1.);
    }
};
}
