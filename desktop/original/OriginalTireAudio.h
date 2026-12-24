#pragma once
#include "BackgroundMusic.h"
namespace apex {
// User-supplied light-slip screech; stable loop, lowered by one semitone.
// Audio presentation only; never writes vehicle state.
struct OriginalTireAudio {
    static constexpr double rate=22050;
    static constexpr double pitchStep=.9438743126816935; // 2^(-1/12), -1 semitone.
    std::vector<double> pcm;
    size_t fade=0;
    struct Voice {double phase=0,gain=0,target=0;};
    std::array<Voice,2> voices{};
    bool loaded=false;
    bool load(const std::filesystem::path&path,std::string&error){
        MusicTrack source;
        if(!source.read(path)||source.frames()<size_t(rate*1.7)){
            error="Invalid original tire sample: "+path.string();return false;
        }
        OriginalTireAudio next;
        size_t first=size_t(rate*.9),last=size_t(rate*1.65);
        next.pcm.resize(last-first);double mean=0,power=0,peak=0;
        for(size_t i=0;i<next.pcm.size();i++)mean+=(next.pcm[i]=(source.pcm[(first+i)*2]+double(source.pcm[(first+i)*2+1]))/65536.);
        mean/=next.pcm.size();
        for(auto&v:next.pcm){v-=mean;power+=v*v;peak=std::max(peak,std::abs(v));}
        double rms=std::sqrt(power/next.pcm.size());
        if(!std::isfinite(rms)||rms<.00001){error="Silent original tire sample";return false;}
        double gain=std::min(.20/rms,.65/std::max(.00001,peak));
        for(auto&v:next.pcm)v*=gain;
        next.fade=size_t(rate*.08);next.loaded=true;*this=std::move(next);error.clear();return true;
    }
    void clearVoices(){voices={};}
    // Preserve original demand-control trigger; spin supplements its former cue.
    static double intensity(int control,bool spinning,double speed,double roughness){
        if(!std::isfinite(speed)||!std::isfinite(roughness)||roughness>.25)return 0;
        double demand=std::clamp(std::abs(control-8)/7.,0.,1.);
        return std::max(demand,spinning?.9:0.)*std::clamp(std::abs(speed)/12.,0.,1.);
    }
    void configure(int player,double intensity){voices[player&1].target=std::isfinite(intensity)?std::clamp(intensity,0.,1.):0;}
    double at(double phase)const{
        if(!loaded)return 0;
        const double n=pcm.size();
        if(phase>=n)phase=fade+std::fmod(phase-n,n-fade);
        auto linear=[&](double p){size_t i=size_t(p),j=std::min(i+1,pcm.size()-1);return pcm[i]+(pcm[j]-pcm[i])*(p-i);};
        double value=linear(phase);
        if(phase>=n-fade){double t=(phase-(n-fade))/fade;
            value=value*std::cos(t*1.5707963267948966)+linear(phase-(n-fade))*std::sin(t*1.5707963267948966);}
        return value;
    }
    double sample(int player,bool audible=true){
        auto&v=voices[player&1];if(!audible){v={};return 0;}if(!loaded)return 0;
        v.gain+=(v.target-v.gain)*(v.target>v.gain?.006:.0015);
        if(v.gain<.00001&&v.target==0){v.phase=0;return 0;}
        double value=at(v.phase)*v.gain;
        v.phase+=pitchStep;
        if(v.phase>=pcm.size())v.phase=fade+std::fmod(v.phase-pcm.size(),pcm.size()-fade);
        return value;
    }
};
}
