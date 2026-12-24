#pragma once
#include <algorithm>
#include <cstdint>
namespace apex::vr {
// FE8E49..FE8E68 / FE91E5..FE9204: B4 -= clamp(index << 5,0,0xF3C).
// Original TGP matrix_rotx uses the opposite angle sign to OpenGL.
inline int wheelRotationStep(int speedIndex){return int(std::clamp<int64_t>(int64_t(speedIndex)*32,0,0xF3C));}
inline double wheelRotationRadians(int speedIndex){return wheelRotationStep(speedIndex)*(6.28318530717958647692/65536);}
}
