#pragma once
#include <algorithm>
#include <array>

// Session-local, indexed by driver and internal camera (View 1, 2, 3, 0).
struct WheelViewTrim {
    int vertical=0, longitudinal=0;
    void step(int up,int forward){
        vertical=std::clamp(vertical+std::clamp(up,-1,1),-10,10);
        longitudinal=std::clamp(longitudinal+std::clamp(forward,-1,1),-10,10);
    }
    double lift(int camera)const{
        return vertical*(camera==0?.005:camera==3?.04:.08);
    }
    double advance(int camera)const{
        return longitudinal*(camera==0?.005:camera==3?.06:.12);
    }
};
using WheelViewTrims=std::array<std::array<WheelViewTrim,4>,2>;
