#pragma once
#include "ApexCircuit.h"
#include <optional>
#include <limits>
namespace apex {
// Presentation-only passage timestamps; never feed this history back into AI.
struct RaceTiming {
    static constexpr int count=512;
    static constexpr double spacing=20;
    struct Stamp {long long marker=std::numeric_limits<long long>::min();double time=0;};
    struct Trace {std::array<Stamp,count> stamps{};double s=0,time=0;bool ready=false;};
    std::array<Trace,16> traces{};
    double clock=-1;
    void clear(){traces={};clock=-1;}
    static int slot(long long marker){return int((marker%count+count)%count);}
    void tick(const std::array<Car,16>&cars,double now){
        if(now<clock)clear();
        if(now==clock)return;
        clock=now;
        for(size_t i=0;i<cars.size();i++){
            auto&t=traces[i];double s=cars[i].s;
            if(t.ready&&now>t.time&&s>=t.s&&s-t.s<400){
                auto begin=static_cast<long long>(std::floor(t.s/spacing))+1;
                auto end=static_cast<long long>(std::floor(s/spacing));
                for(auto marker=begin;marker<=end;marker++){
                    double time=t.time+(now-t.time)*(marker*spacing-t.s)/(s-t.s);
                    t.stamps[slot(marker)]={marker,time};
                }
            }else if(t.ready&&(s<t.s||s-t.s>=400))t.stamps={};
            t.s=s;t.time=now;t.ready=true;
        }
    }
    std::optional<double> gap(int car,int leader)const{
        if(car==leader)return 0;
        const auto&t=traces[car];if(!t.ready)return {};
        auto marker=static_cast<long long>(std::floor(t.s/spacing));
        const auto&a=t.stamps[slot(marker)];const auto&b=traces[leader].stamps[slot(marker)];
        if(a.marker!=marker||b.marker!=marker||a.time<b.time)return {};
        return a.time-b.time;
    }
};
}
