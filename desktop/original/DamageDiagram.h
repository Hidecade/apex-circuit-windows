#pragma once
#include "CarDamage.h"
#include <initializer_list>

namespace apex {

struct DamageInk {float r,g,b,a=1;};
struct DamagePoint {double x,y;};

inline constexpr std::array damageDisplayOrder{
    DamagePart::FrontWing,DamagePart::RearWing,DamagePart::Engine,DamagePart::FrontLeft,
    DamagePart::FrontRight,DamagePart::MiddleLeft,DamagePart::MiddleRight,
    DamagePart::RearLeft,DamagePart::RearRight,DamagePart::Body
};
inline constexpr std::array<const char*,10> damageDisplayNames{
    "FRONT WING","BODY","ENGINE","REAR WING","FR SUSP.","FL SUSP.",
    "MR SUSP.","ML SUSP.","RR SUSP.","RL SUSP."
};
inline bool damagePartVisible(DamagePart part,int kind){
    return kind==1||kind==6||(part!=DamagePart::MiddleLeft&&part!=DamagePart::MiddleRight);
}
inline int overallDamage(const CarDamage& damage,int kind){
    int total=0,count=0;
    for(auto part:damageDisplayOrder)if(damagePartVisible(part,kind)){total+=damage.at(part);++count;}
    return total?std::max(1,(total+count/2)/count):0;
}
inline DamageInk damageInk(int level){
    constexpr DamageInk colors[]={{.30f,.89f,.64f},{1,.83f,.23f},{1,.54f,.14f},{1,.24f,.26f}};
    return colors[std::clamp(level,0,3)];
}

// 100 by 190, nose at the top, driver's left on the left. The callback
// accepts a convex polygon or an open stroke in this design's coordinates.
template<class Draw>
void damageDiagram(const CarDamage& damage,int kind,Draw draw){
    using Path=std::initializer_list<DamagePoint>;
    constexpr DamageInk sky{.39f,.80f,1},grid{.42f,.79f,.96f,.72f},shadow{.018f,.085f,.15f,.8f};
    auto wire=[&](Path path,DamageInk ink,double width,bool closed){
        draw(path,shadow,width+1.65,closed);
        draw(path,ink,width,closed);
    };
    auto line=[&](Path path){wire(path,grid,1.05,false);};
    auto shapeLevel=[&](int level,Path path){
        if(level){
            const auto alert=damageInk(level);
            draw(path,{alert.r,alert.g,alert.b,.12f},5.5,true);
            draw(path,{alert.r,alert.g,alert.b,.24f},0.,true);
            wire(path,alert,1.85,true);
        }else wire(path,sky,1.55,true);
    };
    auto shape=[&](DamagePart part,Path path){shapeLevel(damage.level(part),path);};
    const double front=kind==1?38:44,rear=kind==6?160:149;
    auto axle=[&](double y,double bodyWidth){
        line({{27,y-6},{50-bodyWidth,y+5},{28,y+7}});
        line({{73,y-6},{50+bodyWidth,y+5},{72,y+7}});
    };
    axle(front,6);axle(rear,7);
    auto tyre=[&](double x,double y,DamagePart part){
        shape(part,{{x+3,y-10},{x+14,y-10},{x+17,y-7},{x+17,y+7},
                    {x+14,y+10},{x+3,y+10},{x,y+7},{x,y-7}});
        line({{x+4,y-7},{x+4,y+7}});
        line({{x+13,y-7},{x+13,y+7}});
    };
    tyre(11,front,DamagePart::FrontLeft);tyre(72,front,DamagePart::FrontRight);
    if(kind==1||kind==6){
        const double middle=kind==1?61:136;
        axle(middle,9);
        tyre(11,middle,DamagePart::MiddleLeft);tyre(72,middle,DamagePart::MiddleRight);
    }
    tyre(9,rear,DamagePart::RearLeft);tyre(74,rear,DamagePart::RearRight);
    auto wing=[&](double y,DamagePart part){
        for(int side=0;side<2;side++){
            const int level=damage.panelLevel(part,side);
            const double x=side==0?14:50;
            shapeLevel(level,{{x,y},{x+36,y},{x+36,y+14},{x,y+14}});
            wire({{x,y+5},{x+36,y+5}},level?damageInk(level):grid,1.,false);
            if(level>1)wire({{x+4,y+2},{x+14,y+6},{x+21,y+6},{x+29,y+12}},{1,.90f,.86f,.86f},1.,false);
        }
    };
    wing(9,DamagePart::FrontWing);wing(171,DamagePart::RearWing);
    const int bodyLevel=damage.level(DamagePart::Body);
    const auto bodyInk=bodyLevel?damageInk(bodyLevel):sky;
    auto panelWire=[&](int level,Path path){
        const auto ink=damageInk(level);
        wire(path,level?DamageInk{ink.r,ink.g,ink.b,.78f}:grid,1.05,false);
    };
    auto bodyLine=[&](Path path){panelWire(bodyLevel,path);};
    const int leftBody=damage.panelLevel(DamagePart::Body,0),rightBody=damage.panelLevel(DamagePart::Body,1);
    shapeLevel(leftBody,{{39,64},{16,85},{16,111},{33,139},{42,145},{35,108}});
    shapeLevel(rightBody,{{61,64},{84,85},{84,111},{67,139},{58,145},{65,108}});
    panelWire(leftBody,{{39,65},{26,94},{16,111},{35,108},{33,139}});
    panelWire(rightBody,{{61,65},{74,94},{84,111},{65,108},{67,139}});
    if(bodyLevel){
        const DamageInk tint{bodyInk.r,bodyInk.g,bodyInk.b,.24f};
        draw({{47,13},{53,13},{61,70},{39,70}},tint,0.,true);
        draw({{42.3,145},{57.7,145},{53,174},{47,174}},tint,0.,true);
    }
    wire({{47,13},{53,13},{61,70},{65,104},{58,143},{53,174},{47,174},{42,143},{35,104},{39,70}},bodyInk,1.9,true);
    bodyLine({{50,22},{42,72},{50,78},{58,72},{50,22}});
    wire({{44,83},{56,83},{60,94},{58,107},{55,113},{45,113},{42,107},{40,94}},bodyInk,1.3,true);
    wire({{45,95},{55,95},{57,100},{54,105},{46,105},{43,100}},grid,1.05,true);
    shape(DamagePart::Engine,{{44,118},{56,118},{55,142},{45,142}});
    line({{45,126},{55,126},{45,134},{55,134}});
    bodyLine({{45,146},{50,170},{55,146}});
}

} // namespace apex
