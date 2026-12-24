#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
namespace apex::vr {
inline int cvt(float value){return int(std::round(value));} // observed TKCW.RDI=0, CVT.SW
constexpr double turn=6.283185307179586476925286766559;
inline int wrap16(int value){unsigned v=unsigned(value)&65535;return v<32768?int(v):int(v)-65536;}
struct Tables {
 std::array<float,256> pedal{};std::array<float,144> manual{},automatic{};
 std::array<float,512> resistance{},surfaceMany{},surfaceFew{};
 std::array<float,7> gear{};std::array<int,7> down{},up{};
 std::array<float,6> shift{};std::array<float,4> state{};bool loaded=false,crashReady=false;std::array<int,96> spin{};std::array<float,5> special{};std::array<int,114> duration{},crashPitch{},crashYaw{},crashRoll{};std::array<float,114> height{};
};
inline constexpr Tables tables{};
struct State {
 float speed=0,delta=0,force=0,traction=1;int rpm=0,displayRPM=0,gear=0,index=0;
 int steering=0,adjusted=0,load=0,correction=0,demand=0,heading=0,rotationCorrection=0;
 int spinPhase=0,spinDirection=0,spinAngle=0,pendingSpin=0,dragTimer=0,collisionTimer=0,recovery=0,deflection=0,motionHeading=0,collisionHeading=0;
 int crashRemaining=0,crashProfile=0,extraPitch=0,extraYaw=0,extraRoll=0;float crashHeight=0;
 int grip=255,steerActivity=0,shiftCounter=0,alignedFrames=0;
};
inline bool pedalsBlocked(const State&s){return s.spinPhase!=0||s.crashRemaining>0;}
}
