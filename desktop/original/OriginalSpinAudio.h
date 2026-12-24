#pragma once
#include "BackgroundMusic.h"
namespace apex {
// Dedicated spin cue. Play once on entry to the actual spin state, not on slip.
struct OriginalSpinAudio {
    std::vector<double> pcm;
    struct Voice {size_t phase=0;double gain=0;bool spinning=false,playing=false;};
    std::array<Voice,2> voices{};
    bool loaded=false;
    bool load(const std::filesystem::path&path,std::string&error){
        MusicTrack source;if(!source.read(path)||source.frames()<2205){error="Invalid original spin sample: "+path.string();return false;}
        OriginalSpinAudio next;next.pcm.resize(source.frames());double mean=0,peak=0,power=0;
        for(size_t i=0;i<next.pcm.size();i++)mean+=(next.pcm[i]=(source.pcm[i*2]+double(source.pcm[i*2+1]))/65536.);
        mean/=next.pcm.size();size_t active=std::min<size_t>(33075,next.pcm.size());
        for(size_t i=0;i<next.pcm.size();i++){next.pcm[i]-=mean;peak=std::max(peak,std::abs(next.pcm[i]));if(i<active)power+=next.pcm[i]*next.pcm[i];}
        double rms=std::sqrt(power/active);if(!std::isfinite(rms)||rms<.00001){error="Silent original spin sample";return false;}
        double gain=std::min(.22/rms,.75/std::max(.00001,peak));size_t fade=std::min<size_t>(220,next.pcm.size()/4);
        for(size_t i=0;i<next.pcm.size();i++)next.pcm[i]*=gain*std::min(1.,i/double(fade))*std::min(1.,(next.pcm.size()-1-i)/double(fade));
        next.loaded=true;*this=std::move(next);error.clear();return true;
    }
    void clearVoices(){voices={};}
    // A confirmed spin is an event, not an asphalt-friction intensity.
    // Keep its audible level independent of surface and post-impact speed.
    bool observeSpin(int player,bool spinning,bool enabled=true){
        auto&v=voices[player&1];if(!enabled){v={};return false;}
        bool start=loaded&&spinning&&!v.spinning;
        if(start){v.phase=0;v.gain=.9;v.playing=true;}
        v.spinning=spinning;return start;
    }
    double sample(int player,bool audible=true){
        auto&v=voices[player&1];if(!audible){v={};return 0;}
        if(!loaded||!v.playing)return 0;
        double value=pcm[v.phase++]*v.gain;if(v.phase>=pcm.size())v.playing=false;
        return value;
    }
};
}
