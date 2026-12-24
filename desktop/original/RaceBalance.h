#pragma once
namespace apex {
// Legacy base-pace API stays identity. OpponentBattle is a separate, explicit
// APEX race-direction layer added at user request on 2026-11-03;
// both player and computer acceleration still use the ROM model.
inline float balancedOpponentPace(float romPace,int){return romPace;}
}
