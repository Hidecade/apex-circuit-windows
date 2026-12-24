#pragma once
namespace apex {
// Legacy diagnostic API only. Stylised rendering has been removed.
// Old saved modes and diagnostic requests always resolve to normal lighting.
struct ToonRenderer {
 static constexpr bool enabled=false,carsOnly=false,maskDrawing=false,attempted=false,available=false;
 unsigned passes=0;
 int mode()const{return 0;}
 void setMode(int){} void cycle(int=1){}
 const char*modeName()const{return "OFF";}
 void release(){}
};
}
