#pragma once
#include "BackgroundMusic.h"
#include "GroundSurface.h"
namespace apex {
// Read-only audio contact probes, matching the existing four physics probes.
struct SurfaceAudioContacts {double soil=0,grass=0;};
inline SurfaceAudioContacts surfaceAudioContacts(const Track&t,const Car&c,const GroundSurfaceMap&map){
    double body=c.heading+c.slip;SurfaceAudioContacts hit;
    for(double axle:{1.28,-1.85})for(int side:{-1,1}){
        double s=c.s+axle*std::cos(body)-side*1.1*std::sin(body);
        double d=c.d+axle*std::sin(body)+side*1.1*std::cos(body);
        auto kind=map.sample(t,s,d).kind;hit.soil+=(kind==GroundKind::Soil)*.25;hit.grass+=(kind==GroundKind::Grass)*.25;
    }
    return hit;
}
inline double gravelContactFraction(const Track&t,const Car&c,const GroundSurfaceMap&map){return surfaceAudioContacts(t,c,map).soil;}
struct OriginalGravelAudio {
    static constexpr double mixGain=3.; // +6.02dB from the initial1.5 mix.
    std::vector<double> pcm;size_t fade=0;bool loaded=false;
    struct Voice {double phase=0,gain=0,target=0;};std::array<Voice,2>voices{};
    bool load(const std::filesystem::path&path,std::string&error){
        MusicTrack source;if(!source.read(path)||source.frames()<4410){error="Invalid original gravel sample: "+path.string();return false;}
        OriginalGravelAudio next;next.pcm.resize(source.frames());double mean=0,power=0,peak=0;
        for(size_t i=0;i<next.pcm.size();i++)mean+=(next.pcm[i]=(source.pcm[i*2]+double(source.pcm[i*2+1]))/65536.);
        mean/=next.pcm.size();for(auto&v:next.pcm){v-=mean;power+=v*v;peak=std::max(peak,std::abs(v));}
        double rms=std::sqrt(power/next.pcm.size());if(!std::isfinite(rms)||rms<.00001){error="Silent original gravel sample";return false;}
        double gain=std::min(.18/rms,.7/std::max(peak,.00001));for(auto&v:next.pcm)v*=gain;
        next.fade=0; // Offline preparation already bakes and levels the wrap.
        next.loaded=true;*this=std::move(next);error.clear();return true;
    }
    void clearVoices(){voices={};}
    void configure(int player,double soil,double speed){
        voices[player&1].target=std::isfinite(soil)&&std::isfinite(speed)?std::clamp(soil,0.,1.)*std::sqrt(std::clamp(std::abs(speed)/10.,0.,1.)):0;
    }
    double at(double phase)const{
        if(!loaded)return 0;double n=pcm.size();if(phase>=n)phase=fade+std::fmod(phase-n,n-fade);
        auto linear=[&](double p){size_t i=size_t(p),j=(i+1)%pcm.size();return pcm[i]+(pcm[j]-pcm[i])*(p-i);};
        double v=linear(phase);if(fade&&phase>=n-fade){double t=(phase-(n-fade))/fade;v=v*std::cos(t*1.5707963267948966)+linear(phase-(n-fade))*std::sin(t*1.5707963267948966);}return v;
    }
    double sample(int player,bool audible=true){
        auto&v=voices[player&1];if(!audible){v={};return 0;}if(!loaded)return 0;
        v.gain+=(v.target-v.gain)*(v.target>v.gain?.006:.0015);if(v.target==0&&v.gain<.00001){v.phase=0;return 0;}
        double out=at(v.phase)*v.gain;if(++v.phase>=pcm.size())v.phase=fade+std::fmod(v.phase-pcm.size(),pcm.size()-fade);return out;
    }
};
}
