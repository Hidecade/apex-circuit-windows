#pragma once
#include "ApexCircuit.h"
namespace apex {
// Procedural exhaust only. Impacts, tire squeal and gravel keep their own EQ.
struct EngineVoice {
    double phase=0,frequency=90,low1=0,low2=0;
    static double firingFrequency(double speed,double throttle){
        const double ratios[]={7.2,5.2,4.0,3.2,2.65,2.25};
        speed=std::abs(speed);int gear=speed<18?0:speed<29?1:speed<40?2:speed<52?3:speed<64?4:5;
        return clamp(speed/(2*pi*.45)*60*ratios[gear]*4.5+throttle*950,3800,16000)/60*4;
    }
    double sample(double firingHz,double throttle,double speed,double noise){
        // Follow RPM changes smoothly; the master phase is the bass root, so
        // subharmonics remain continuous when the firing phase wraps.
        frequency+=(firingHz*.25-frequency)*.002;
        phase+=frequency/22050;phase-=std::floor(phase);double a=phase*2*pi;
        double exhaust=.46*std::sin(a)+.32*std::sin(a*2)+.20*std::sin(a*4)
            +.065*std::sin(a*8)+.025*std::sin(a*12);
        double raw=(.45+.55*clamp(throttle,0,1))*exhaust+noise*(std::abs(speed)/80*.07+throttle*.03);
        // Two-pole ~900 Hz exhaust roll-off: retain the engine's low body,
        // suppress the old bright harmonics without muffling other effects.
        const double alpha=1-std::exp(-2*pi*900/22050);
        low1+=alpha*(raw-low1);low2+=alpha*(low1-low2);return low2;
    }
};
}
