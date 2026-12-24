#pragma once
#include "OriginalImpactAudio.h"
namespace apex {
struct OriginalScrapeAudio {
    OriginalImpactAudio bank;bool loaded=false;
    bool load(const std::filesystem::path&path,std::string&error){
        if(!bank.load(path,error)){error="Invalid original chassis-scrape sample: "+path.string();return false;}loaded=true;return true;
    }
    void clear(){bank.clear();}
    void trigger(double strength){bank.trigger(strength);}
    double sample(bool audible=true){return bank.sample(audible);}
};
}
