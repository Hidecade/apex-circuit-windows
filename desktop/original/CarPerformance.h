#pragma once
#include "VRHandling.h"
namespace apex {
// APEX vehicle profiles. Acceleration revised 2026-12-03.
// speed is gearing/equilibrium speed; acceleration and brakes remain independent.
struct CarPerformance {
 const char* type="ALL-ROUNDER";
 double speed=1,acceleration=1,response=1,grip=1,braking=1;
 bool neutralPower()const{return speed==1&&acceleration==1&&braking==1;}
};
inline constexpr std::array<CarPerformance,8> carPerformance={{
 {"ALL-ROUNDER",       1.000,1.000,1.000,1.000,1.000},
 {"CORNERING",         .985, .900,1.030,1.020,1.025},
 {"ACCEL / SPEED",     1.015,1.015, .985, .990, .990},
 {"TOP SPEED",         1.020, .840, .990, .995,1.005},
 {"ACCEL / GRIP",       .990,1.025, .995,1.015,1.010},
 {"SPEED / RESPONSE",  1.010, .970,1.020, .985, .985},
 {"STABLE / BRAKES",   1.005, .940, .985,1.025,1.030},
 {"AGILE / ACCEL",      .995,1.015,1.025,1.000, .990}
}};
inline constexpr CarPerformance neutralCarPerformance{};
inline const CarPerformance& performanceForKind(int kind,bool enabled=true){
 return enabled?carPerformance[std::clamp(kind,0,7)]:neutralCarPerformance;
}
// Five display levels, centred on red100=3. Never feeds back into physics.
inline int performanceRating(double multiplier){
 return std::clamp(3+int(std::round((multiplier*100-100)/.75)),1,5);
}
inline int accelerationRating(double multiplier){
 const double step=multiplier>=1?.0125:.05;
 return std::clamp(3+int(std::round((multiplier-1)/step)),1,5);
}
}
