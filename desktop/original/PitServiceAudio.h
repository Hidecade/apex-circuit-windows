#pragma once
#include "BackgroundMusic.h"
namespace apex {
// Original APEX crew choreography, not decoded VR timing or vehicle behavior.
struct PitServiceAudio {
    std::array<MusicTrack,3> clips;bool loaded=false,ready=false;
    struct Gun {size_t cursor=0;double gain=0;bool started=false,working=false;};
    struct Shot {size_t cursor=0;bool playing=false;};
    std::array<Gun,8> guns{};Shot jack,go;
    uint32_t fired=0;bool jackFired=false,goFired=false;
    int wrenchSerial=0,jackSerial=0,goSerial=0;double previous=0,duck=0;
    static constexpr double jackTime=8.45,goTime=8.7;
    static constexpr double goGain=.7071067811865476; // -3.01 dB, pit release voice only.
    bool load(const std::filesystem::path&root,std::string&error){
        PitServiceAudio next;const char*names[]={"pit_wrench.wav","pit_jack.wav","pit_go_voice.wav"};
        for(int i=0;i<3;i++)if(!next.clips[i].read(root/names[i])||next.clips[i].frames()<128){error="Invalid original pit audio: "+(root/names[i]).string();return false;}
        next.loaded=true;*this=std::move(next);error.clear();return true;
    }
    void clear(){ready=false;guns={};jack={};go={};fired=0;jackFired=goFired=false;wrenchSerial=jackSerial=goSerial=0;previous=duck=0;}
    void observe(bool active,double time,int wheelCount,bool audible=true){
        if(!active||!std::isfinite(time)){clear();return;}
        if(ready&&time<previous-.001)clear();
        wheelCount=std::clamp(wheelCount,0,8);
        bool fresh=!ready;
        for(int i=0;i<8;i++)guns[i].working=false;
        for(int pass=0;pass<2;pass++)for(int i=0;i<wheelCount;i++){
            double start=(pass?6.5:2.85)+i*.1,end=(pass?7.7:3.4)+i*.1;
            uint32_t bit=1u<<(pass*8+i);
            if(time>=start&&!(fired&bit)){
                fired|=bit;guns[i]={};
                if(!fresh&&audible&&time-start<.25&&time<end&&loaded){guns[i]={0,0,true,true};wrenchSerial++;}
            }
            if(guns[i].started&&time>=start&&time<end)guns[i].working=true;
        }
        if(time>=jackTime&&!jackFired){jackFired=true;if(!fresh&&audible&&time-jackTime<.25&&loaded){jack={0,true};jackSerial++;}}
        if(time>=goTime&&!goFired){goFired=true;if(!fresh&&audible&&time-goTime<.25&&loaded){go={0,true};goSerial++;}}
        previous=time;ready=true;
        if(!audible){guns={};jack={};go={};duck=0;}
    }
    static double shot(const MusicTrack&clip,Shot&v){
        if(!v.playing)return 0;
        double out=(clip.pcm[v.cursor*2]+double(clip.pcm[v.cursor*2+1]))/65536.;
        if(++v.cursor>=clip.frames())v.playing=false;return out;
    }
    std::array<double,2> sample(bool audible=true){
        if(!audible){guns={};jack={};go={};duck=0;return {};}
        if(!loaded)return {};
        double mechanical=0;
        for(auto&v:guns){double target=v.working&&v.cursor<clips[0].frames()?1:0;v.gain+=(target-v.gain)*.008;
            if(v.gain>.00001&&v.cursor<clips[0].frames()){
                mechanical+=(clips[0].pcm[v.cursor*2]+double(clips[0].pcm[v.cursor*2+1]))/65536.*v.gain*.28;v.cursor++;
            }
        }
        mechanical+=shot(clips[1],jack);
        duck+=((go.playing?1.:0.)-duck)*(go.playing?.003:.0002);
        return {mechanical,shot(clips[2],go)*goGain};
    }
    double musicGain()const{return 1-.6*duck;}
};
}
