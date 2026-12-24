#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace apex {
// Player-only acoustic response after mixing the recorded loops at 22050 Hz.
// Timing is in samples so render buffer boundaries cannot retrigger a shift.
struct EngineResponse {
    double gas=0, rev=0, load=0, speed=0, slowLoad=0;
    double low=0, mid=0, airLow=0, airHigh=0, pressure=0;
    double cut=0, blip=0;
    int gear=-1, cutFrames=0;
    uint32_t noise=0xa513ba57u;

    // Track the prominent firing order in the recordings. The narrow
    // band-pass removes only part of the sustained note, following each car.
    struct OrderFilter {
        double b=0,a=0,targetB=0,targetA=0,x1=0,x2=0,y1=0,y2=0;
        void tune(double hz){
            const double angle=6.283185307179586*hz/22050.;
            const double alpha=std::sin(angle)/12.;
            targetB=alpha/(1.+alpha);
            targetA=2.*std::cos(angle)/(1.+alpha);
        }
        double band(double x){
            b+=.002*(targetB-b);
            a+=.002*(targetA-a);
            double y=b*(x-x2)+a*y1-(1.-2.*b)*y2;
            x2=x1;x1=x;y2=y1;y1=y;
            return y;
        }
    } firing;
    double targetTop=0,top=0,flutter=0,drift=0,pulse=0,previous=0,dc=0;
    double bark=0,bass=0,targetBass=0;
    uint32_t combustion=0x29bc31a7u;
    void tuneTop(double amount,double firingHz){
        targetTop=amount;
        firing.tune(firingHz);
    }
    // Audio only. In top gear the displayed RPM already accounts for
    // each car's gearing. Hysteresis avoids retriggering on small dips.
    bool atLimit=false;
    double rise=0;
    double sustainedPitch(double rpm,double throttle,int nextGear,double highSpeed){
        atLimit=nextGear==6 && highSpeed>.99 && throttle>=(atLimit?.87:.95)
                && rpm>=(atLimit?15050.:15200.);
        return std::exp2(rise*(30./1200.));
    }
    double playbackRate(){
        // Eight seconds to +30 cents, then hold without restarting.
        rise=std::clamp(rise+(atLimit?1./(22050.*8.):-1./(22050.*.6)),0.,1.);
        top+=.00095*(targetTop-top);
        if(top<1.e-6)return 1.;
        // Correlated cycle variation, shared by all bands to preserve phase.
        combustion=1664525u*combustion+1013904223u;
        flutter+=.015*(double(combustion>>8)/8388608.-1.-flutter);
        drift+=.009*(flutter-drift);
        return 1.+top*load*.105*drift;
    }

    void update(double rpm,double throttle,int nextGear=-1,double pitchLift=1.){
        targetBass=std::clamp((pitchLift-1.)/.39,0.,1.);
        gas=std::isfinite(throttle)?std::clamp(throttle,0.,1.):0.;
        rev=std::isfinite(rpm)?std::clamp((rpm-2400.)/12000.,0.,1.):0.;
        if(gear>=0 && nextGear>=0 && nextGear!=gear){
            if(nextGear>gear){
                cutFrames=660;
                blip=0;
            }else{
                cutFrames=0;
                blip=1;
            }
        }
        gear=nextGear;
        if(gear<0){cutFrames=0;blip=0;}
    }

    double process(double input){
        load+=(gas-load)*.003;
        slowLoad+=(load-slowLoad)*.00033;
        speed+=(rev-speed)*.002;
        const double lift=std::max(0.,slowLoad-load)*speed;
        cut+=((cutFrames>0?1.:0.)-cut)*(cutFrames>0?.012:.0026);
        if(cutFrames>0)--cutFrames;
        blip*=.99932;
        const double open=load+(1.-load)*blip;
        const double drive=top*open;
        if(top>1.e-6){
            const double order=firing.band(input);
            const double edge=input-previous;
            previous=input;
            // Compress only the positive pressure fronts and remove their DC.
            // The asymmetry adds upper partials to the recorded exhaust pulses.
            const double front=std::max(0.,input+.65*edge);
            const double nonlinear=front*front/(.28+front);
            dc+=.016*(nonlinear-dc);
            pulse+=.68*(nonlinear-dc-pulse);
            // Short upper-mid transient, driven by the same pressure fronts.
            bark+=.62*(edge-bark);
            input+=drive*(.24*input-.57*order-.64*pulse+.84*bark+.18*edge);
        }
        // Keep the low exhaust pulse on lift-off, open the upper band under load.
        low+=.092*(input-low);
        mid+=(.235+.24*open+.10*speed)*(input-mid);
        const double body=.90*mid+(.32-.12*open+.26*lift)*low;
        const double edge=(.16+.76*open+.18*speed)*(input-mid);
        // Modulate band-limited intake turbulence with the recording's pulse
        // envelope. Silent input must stay silent, even on a missed gear.
        noise=noise*1664525u+1013904223u;
        const double white=double(noise>>8)/8388608.-1.;
        airLow+=.22*(white-airLow);
        airHigh+=.76*(white-airHigh);
        pressure+=.045*(std::abs(input)-pressure);
        const double air=(airHigh-airLow)*pressure*(.24*open*speed*(1.-.80*drive)+.34*lift);
        // Keep exhaust weight as the faster playback shifts bass upward.
        bass+=.002*(targetBass-bass);
        double y=((body+edge+air)*(1.-.22*bass)+.49*bass*low)*(1.-cut*(.32+.34*load))*(1.+.29*blip*(1.-load));
        // Smooth knee only on large peaks, leaving space for the shift cue.
        double excess=std::abs(y)-.78;
        if(excess>0)y=std::copysign(.78+excess/(1.+excess*2.5),y);
        return y;
    }
};
}
