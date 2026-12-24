#pragma once
#include "BackgroundMusic.h"
namespace apex {
// Independent original announcer, driven by existing race progress only.
struct RaceVoiceAudio {
    static constexpr double checkpointGain=.7071067811865476; // -3.01 dB, checkpoint only.
    std::array<MusicTrack,2> clips;bool loaded=false;
    int current=-1,lastChecks=0,lastLap=1,serial=0;size_t cursor=0;
    bool finalAnnounced=false;double duck=0;
    bool load(const std::filesystem::path&root,std::string&error){
        RaceVoiceAudio next;
        for(int i=0;i<2;i++){auto path=root/(i?"final_lap_voice.wav":"checkpoint_voice.wav");if(!next.clips[i].read(path)||next.clips[i].frames()<1102){error="Invalid race voice: "+path.string();return false;}}
        next.loaded=true;*this=std::move(next);error.clear();return true;
    }
    void clear(){current=-1;cursor=0;lastChecks=0;lastLap=1;serial=0;finalAnnounced=false;duck=0;}
    int observe(bool racing,int checks,int lap,int laps,bool audible=true){
        if(!racing){clear();lastChecks=checks;lastLap=lap;return -1;}
        bool final=laps>1&&lap>=laps&&lastLap<laps&&!finalAnnounced;
        bool checkpoint=checks>lastChecks;
        lastChecks=std::max(lastChecks,checks);lastLap=lap;
        if(final)finalAnnounced=true;
        if(!audible){current=-1;cursor=0;duck=0;return -1;}
        if(!loaded)return -1;
        int event=final?1:checkpoint&&current<0?0:-1;
        if(event>=0){current=event;cursor=0;serial++;}
        return event;
    }
    double sample(bool audible=true){
        if(!audible){current=-1;cursor=0;duck=0;return 0;}
        bool playing=loaded&&current>=0;
        duck+=((playing?1.:0.)-duck)*(playing?.003:.0002);
        if(!playing)return 0;
        auto&clip=clips[current];double out=(clip.pcm[cursor*2]+double(clip.pcm[cursor*2+1]))/65536.*(current==0?checkpointGain:1.);
        if(++cursor>=clip.frames()){current=-1;cursor=0;}
        return out;
    }
    double musicGain()const{return 1-.6*duck;}
};
}
