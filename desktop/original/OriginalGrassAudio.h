#pragma once
#include "OriginalGravelAudio.h"
namespace apex {
// Identical leveled-loop player, distinct material and slightly softer mix.
struct OriginalGrassAudio {
    static constexpr double mixGain=2.3;
    OriginalGravelAudio bank;bool loaded=false;
    bool load(const std::filesystem::path&path,std::string&error){
        if(!bank.load(path,error)){error="Invalid original grass sample: "+path.string();return false;}
        loaded=true;return true;
    }
    void clearVoices(){bank.clearVoices();}
    void configure(int player,double grass,double speed){bank.configure(player,grass,speed);}
    double sample(int player,bool audible=true){return bank.sample(player,audible);}
};
}
