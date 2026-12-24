#pragma once
#include "BackgroundMusic.h"
namespace apex {
// Original collision recording. Eight overlapping voices retain the contact
// strength supplied by existing collision logic; no physics state is changed.
struct OriginalImpactAudio {
    std::vector<double> pcm;
    struct Voice {size_t phase=0;double gain=0;bool playing=false;};
    std::array<Voice,8> voices{};size_t cursor=0;bool loaded=false;
    bool load(const std::filesystem::path&path,std::string&error){
        MusicTrack source;if(!source.read(path)||source.frames()<128){error="Invalid original impact sample: "+path.string();return false;}
        OriginalImpactAudio next;next.pcm.resize(source.frames());double mean=0,power=0,peak=0;
        for(size_t i=0;i<next.pcm.size();i++)mean+=(next.pcm[i]=(source.pcm[i*2]+double(source.pcm[i*2+1]))/65536.);
        mean/=next.pcm.size();size_t active=std::min<size_t>(11025,next.pcm.size());
        for(size_t i=0;i<next.pcm.size();i++){next.pcm[i]-=mean;peak=std::max(peak,std::abs(next.pcm[i]));if(i<active)power+=next.pcm[i]*next.pcm[i];}
        double rms=std::sqrt(power/active);if(!std::isfinite(rms)||rms<.00001){error="Silent original impact sample";return false;}
        double gain=std::min(.24/rms,.8/std::max(peak,.00001));size_t fade=std::min<size_t>(22,next.pcm.size()/4);
        for(size_t i=0;i<next.pcm.size();i++)next.pcm[i]*=gain*std::min(1.,i/double(fade))*std::min(1.,(next.pcm.size()-1-i)/double(fade));
        next.loaded=true;*this=std::move(next);error.clear();return true;
    }
    void clear(){voices={};cursor=0;}
    bool trigger(double strength){
        if(!loaded||!std::isfinite(strength)||strength<=0)return false;
        auto&v=voices[cursor++%voices.size()];v={0,std::clamp(strength,0.,1.),true};return true;
    }
    double sample(bool audible=true){
        if(!audible){clear();return 0;}if(!loaded)return 0;double sum=0;
        for(auto&v:voices)if(v.playing){sum+=pcm[v.phase++]*v.gain;if(v.phase>=pcm.size())v.playing=false;}
        return std::clamp(sum,-1.,1.);
    }
};
}
