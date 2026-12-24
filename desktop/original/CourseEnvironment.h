#pragma once
#include "ApexCircuit.h"

namespace apex {
struct EnvironmentQuality {
    int dustBudget;
    float dustRate;
    float sunGlow;
    float groundHaze;
};

inline constexpr std::array<EnvironmentQuality,3> desertQualities{{
    {24,.55f,.23f,0}, {48,.80f,.37f,0}, {64,1.f,.43f,.0010f}
}};

struct CourseEnvironment {
    Vec sun;
    std::array<float,4> diffuse, ambient, haze;
    std::array<float,3> dust;
    float density;
    Vec wind;
};

inline constexpr CourseEnvironment Desert_GoldenHour{
    {-.824,.276,-.495}, // 16 degrees above the horizon
    {1.05f,.90f,.69f,1}, {.30f,.285f,.26f,1},
    {197.f/255,177.f/255,141.f/255,1}, {.91f,.76f,.56f},
    .0027f, {.95,0,.42}
};

inline const CourseEnvironment* courseEnvironment(int course){
    return course==1?&Desert_GoldenHour:nullptr;
}

inline const EnvironmentQuality& desertQuality(int index){
    return desertQualities[std::clamp(index,0,2)];
}
}
