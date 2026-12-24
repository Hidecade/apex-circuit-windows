#pragma once
#include "BackgroundMusic.h"
#include "EngineResponse.h"
namespace apex {
// Four user stable recordings, with source pitch/timbre retained.
// Anchors follow recorded pitch ratios to avoid two-note crossfade beating.
struct OriginalEngineAudio {
    static constexpr double rate=22050;
    static constexpr int bandCount=4;
    inline static constexpr std::array<double,bandCount> anchors{6300,9000,11700,14400};
    inline static constexpr std::array<double,bandCount> roots{94.5,135,175.5,216};
    // Independent sound-design offsets by car kind; stable throughout a race.
    inline static constexpr std::array<double,8> pitchSemitones{0.,-1.,.35,-.7,.7,-.35,1.,.15};
    static double carPitchRatio(int kind){return std::exp2(pitchSemitones[std::clamp(kind,0,7)]/12.);}
    static double highRPMPitchRatio(double rpm){
        double t=std::clamp((rpm-9000.)/5400.,0.,1.);
        return std::exp2((2./12.)*t*t*(3-2*t));
    }

    // Copy the original pitch interval once more in the upper rev range.
    // Cap only the extra interval, leaving overrun and drafting audible.
    static double playerPitchLift(double rpm){
        constexpr double start=11700.;
        const double r=std::clamp(rpm,start,15358.);
        return (r/start)*(highRPMPitchRatio(r)/highRPMPitchRatio(start));
    }

    struct Clip {
        std::vector<double> pcm;size_t fade=0;double sourceRMS=0;
        bool load(const std::filesystem::path&path){
            MusicTrack source;if(!source.read(path)||source.frames()<2205)return false;
            pcm.resize(source.frames());double mean=0;
            for(size_t i=0;i<pcm.size();i++)mean+=(pcm[i]=(source.pcm[i*2]+double(source.pcm[i*2+1]))/65536.);
            mean/=pcm.size();double sum=0,peak=0;
            for(auto&v:pcm){v-=mean;sum+=v*v;peak=std::max(peak,std::abs(v));}
            sourceRMS=std::sqrt(sum/pcm.size());if(sourceRMS<.00001||!std::isfinite(sourceRMS))return false;
            // Floating voice headroom retains the approved narrow-pulse crest;
            // the final stereo mixer applies master gain and PCM limiting.
            double gain=std::min(.24/sourceRMS,1.25/std::max(.00001,peak));
            for(auto&v:pcm)v*=gain;
            fade=0;return true; // Offline splice is already baked; do not crossfade twice.
        }
        double at(double phase)const{
            phase=std::fmod(std::max(0.,phase),double(pcm.size()));
            size_t i=size_t(phase),j=(i+1)%pcm.size();
            return pcm[i]+(pcm[j]-pcm[i])*(phase-i);
        }
    };
    struct Voice {
        EngineResponse response;
        std::array<double,bandCount> phase{},step{1,1,1,1},targetStep{1,1,1,1},weight{1,0,0,0},targetWeight{1,0,0,0};
        double gain=.6,targetGain=.6,octaveGain=0,targetOctaveGain=0;bool ready=false;
    };
    std::array<Clip,bandCount> clips;std::array<Voice,16> voices{};std::array<double,bandCount-1> correlation{};bool loaded=false;
    bool load(const std::filesystem::path&root,std::string&error){
        OriginalEngineAudio next;const char*names[]={"engine_low.wav","engine_medium.wav","engine_high.wav","engine_max.wav"};
        for(int i=0;i<bandCount;i++)if(!next.clips[i].load(root/names[i])){error="Invalid original engine sample: "+(root/names[i]).string();return false;}
        // Average a long interval of the real waveforms, including sidebands
        // and noise; a few projected cycles no longer represent their energy.
        for(int i=0;i<bandCount-1;i++){double ab=0,aa=0,bb=0;for(int k=0;k<65536;k++){
            double a=next.clips[i].at(next.clips[i].fade+(k/65536.)*160*rate/roots[i]);
            double b=next.clips[i+1].at(next.clips[i+1].fade+(k/65536.)*160*rate/roots[i+1]);
            ab+=a*b;aa+=a*a;bb+=b*b;
        }next.correlation[i]=std::clamp(ab/std::sqrt(std::max(1e-12,aa*bb)),-.1,1.);}
        next.loaded=true;*this=std::move(next);error.clear();return true;
    }
    void clearVoices(){voices={};}
    void configure(int index,double rpm,double throttle,double pitch=1,int kind=0,double highSpeedBlend=0){
        configureVoice(voices[index&15],index,rpm,throttle,pitch,kind,highSpeedBlend);
    }
    void configureVoice(Voice&v,int index,double rpm,double throttle,double pitch=1,int kind=0,double highSpeedBlend=0)const{
        rpm=std::isfinite(rpm)?std::clamp(rpm,900.,18000.):900.;
        throttle=std::isfinite(throttle)?std::clamp(throttle,0.,1.):0.;pitch=std::isfinite(pitch)?std::clamp(pitch,.6,1.6):1;
        pitch*=carPitchRatio(kind); // Compose type offset with Doppler, not RPM.
        pitch*=highRPMPitchRatio(rpm);
        int a=0;while(a<bandCount-2&&rpm>=anchors[a+1])++a;double t=std::clamp((rpm-anchors[a])/(anchors[a+1]-anchors[a]),0.,1.);t=t*t*(3-2*t);
        double blendGain=1/std::sqrt(std::max(.45,(1-t)*(1-t)+t*t+2*correlation[a]*t*(1-t)));
        v.targetWeight={};v.targetWeight[a]=(1-t)*blendGain;v.targetWeight[a+1]=t*blendGain;
        for(int i=0;i<bandCount;i++)v.targetStep[i]=std::clamp(rpm/anchors[i],.05,5.)*pitch;
        v.targetGain=.6+.4*throttle;
        v.targetOctaveGain=.70*std::clamp(highSpeedBlend,0.,1.);
        if(!v.ready&&loaded){for(int i=0;i<bandCount;i++)v.phase[i]=clips[i].fade+std::fmod((index+1)*.61803398875,1.)*(rate/roots[i]);v.step=v.targetStep;v.weight=v.targetWeight;v.gain=0;v.ready=true;}
    }
    void configurePlayer(int index,double rpm,double throttle,int kind,double highSpeedBlend,int gear){
        auto& v=voices[index&15];
        if(!std::isfinite(rpm))rpm=900.;
        highSpeedBlend=std::isfinite(highSpeedBlend)?std::clamp(highSpeedBlend,0.,1.):0.;
        const double lift=playerPitchLift(rpm);
        const double pitch=lift*v.response.sustainedPitch(rpm,throttle,gear,highSpeedBlend);
        configureVoice(v,index,rpm,throttle,pitch,kind,highSpeedBlend);
        v.response.update(rpm,throttle,gear,lift);
        double t=std::clamp((rpm-11600.)/3300.,0.,1.);
        double top=highSpeedBlend*t*t*(3.-2.*t);
        v.response.tuneTop(top,4.*roots.back()*v.targetStep.back());
        // At full pace the duplicate octave otherwise masks the original exhaust.
        v.targetOctaveGain*=1.-.78*top;
    }
    double samplePlayer(int index){
        auto& v=voices[index&15];
        const double playback=v.response.playbackRate();
        return v.response.process(sampleVoice(v,index,playback));
    }
    double sample(int index){
        return sampleVoice(voices[index&15],index);
    }
    double sampleVoice(Voice&v,int index,double playback=1.)const{
        if(!loaded)return 0;if(!v.ready)configureVoice(v,index,4000,0);
        double out=0;v.gain+=(v.targetGain-v.gain)*.002;
        v.octaveGain+=(v.targetOctaveGain-v.octaveGain)*.0006;
        for(int i=0;i<bandCount;i++){
            v.step[i]+=(v.targetStep[i]-v.step[i])*.002;v.weight[i]+=(v.targetWeight[i]-v.weight[i])*.002;
            const auto& clip=clips[i];
            if(v.weight[i]>.00001){
                double sample=clip.at(v.phase[i]);
                if(v.octaveGain>.00001){
                    // One octave above the same loop, with the existing RPM and car pitch.
                    const double phase=clip.fade+2.*(v.phase[i]-clip.fade);
                    const double octave=(clip.at(phase)+clip.at(phase+v.step[i]))*.5;
                    sample+=octave*v.octaveGain;
                }
                out+=sample*v.weight[i];
            }
            v.phase[i]+=v.step[i]*playback;double n=clips[i].pcm.size();if(v.phase[i]>=n)v.phase[i]=clips[i].fade+std::fmod(v.phase[i]-n,n-clips[i].fade);
        }
        return out*v.gain;
    }
};
}
