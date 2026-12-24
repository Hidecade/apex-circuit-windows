#pragma once
#include "OriginalImpactAudio.h"
namespace apex {
// Reuse the recorded one-shot player, with a quieter gear-specific level.
struct OriginalGearAudio {
    OriginalImpactAudio bank;std::array<int,2> previous{-1,-1};bool loaded=false;
    bool load(const std::filesystem::path&path,std::string&error){
        OriginalImpactAudio next;if(!next.load(path,error)){error="Invalid original gear-shift sample: "+path.string();return false;}
        for(auto&v:next.pcm)v*=.5;bank=std::move(next);previous={-1,-1};loaded=true;error.clear();return true;
    }
    void clearVoices(){bank.clear();previous={-1,-1};}
    bool observeGear(int player,int gear,bool enabled=true){
        auto&old=previous[player&1];if(!enabled||gear<0||gear>6){old=-1;return false;}
        bool changed=old>=0&&old!=gear;old=gear;return changed&&bank.trigger(.7);
    }
    double sample(bool audible=true){if(!audible)previous={-1,-1};return bank.sample(audible);}
};
}
