#pragma once
#include "OriginalImpactAudio.h"
#include "TrafficAudio.h"
namespace apex {
// Independent presentation cue; only reads positions and velocities, never physics.
struct OriginalPassbyAudio {
    OriginalImpactAudio bank;bool loaded=false;double peakLead=.2;
    struct Voice {double phase=0,step=1,targetStep=1,left=0,right=0;bool playing=false,fired=false;};
    std::array<Voice,32> voices{};size_t triggers=0;
    bool load(const std::filesystem::path&path,std::string&error){
        OriginalPassbyAudio next;if(!next.bank.load(path,error))return false;
        // Locate the strongest 20 ms energy window to align the recorded envelope.
        double power=0,best=0;size_t peak=0,n=std::min<size_t>(441,next.bank.pcm.size());
        for(size_t i=0;i<next.bank.pcm.size();i++){double v=next.bank.pcm[i];power+=v*v;if(i>=n){double old=next.bank.pcm[i-n];power-=old*old;}if(power>best){best=power;peak=i>n/2?i-n/2:0;}}
        next.peakLead=std::clamp(peak/22050.,.03,.65);next.loaded=true;*this=std::move(next);return true;
    }
    void clear(){voices={};triggers=0;}
    bool observe(int listener,int car,Vec relative,Vec velocity,double yaw,double listenerGain=1){
        if(!loaded||listener<0||listener>=2||car<0||car>=16)return false;
        auto&v=voices[listener*16+car];double distance=length(relative),speed=length(velocity);
        if(!std::isfinite(distance)||!std::isfinite(speed))return false;
        if(distance>45){v.fired=false;v.left=v.right=0;return false;}
        auto spatial=trafficSpatial(relative,velocity,yaw);v.targetStep=spatial.pitch;
        double strength=std::clamp(speed/35.,0.,1.)*std::clamp(listenerGain,0.,1.);
        v.left=spatial.left*strength;v.right=spatial.right*strength;
        if(speed<4||v.fired||distance>35)return false;
        double time=-(relative.x*velocity.x+relative.y*velocity.y+relative.z*velocity.z)/(speed*speed);
        Vec closest=relative+velocity*std::max(0.,time);
        if(time<0||time>peakLead||length(closest)>7||std::abs(closest.y)>2.5)return false;
        v.phase=0;v.step=v.targetStep;v.playing=v.fired=true;triggers++;return true;
    }
    std::array<double,2> sample(){
        std::array<double,2>sum{};if(!loaded)return sum;
        for(auto&v:voices)if(v.playing){
            if(v.phase>=bank.pcm.size()-1){v.playing=false;continue;}
            size_t a=size_t(v.phase);double t=v.phase-a,value=bank.pcm[a]*(1-t)+bank.pcm[a+1]*t;
            sum[0]+=value*v.left;sum[1]+=value*v.right;v.step+=(v.targetStep-v.step)*.002;v.phase+=v.step;
        }
        return sum;
    }
};
}
