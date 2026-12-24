#pragma once
#include "CarPerformance.h"
#include <cstdint>

namespace apex {
enum class DamagePart {
    // Keep the mesh and network slot order. In the car frame +X is driver's left.
    FrontWing, Body, Engine, RearWing, FrontRight, FrontLeft, MiddleRight, MiddleLeft, RearRight, RearLeft, Count
};

struct CarDamage {
    std::array<uint8_t,static_cast<size_t>(DamagePart::Count)> parts{};

    // Left (+X) and right (-X) retain their own visible damage levels.
    static constexpr std::array sidedPanels{DamagePart::FrontWing,DamagePart::Body,DamagePart::RearWing};
    std::array<std::array<uint8_t,2>,sidedPanels.size()> panelSides{};
    // Wheel slots measure suspension impact. Tread wear and cosmetic marks
    // have independent lifetimes and do not add to the collision damage total.
    uint8_t tyreScuffs=0;
    double frontTreadWear=0,rearTreadWear=0;

    int at(DamagePart part)const {return parts[static_cast<size_t>(part)];}
    static int severityLevel(int value){return value>=60?3:value>=30?2:value>0?1:0;}
    static size_t panelIndex(DamagePart part){return part==DamagePart::RearWing?2:size_t(part);}
    int level(DamagePart part)const {return severityLevel(at(part));}
    int panelLevel(DamagePart part,int side)const{
        const auto& wear=panelSides[panelIndex(part)];
        // Preset/synthetic damage can specify an aggregate value alone.
        return (wear[0]||wear[1])?severityLevel(wear[side]):level(part);
    }
    void addPanel(DamagePart part,double amount,double lateral){
        auto& wear=panelSides[panelIndex(part)];
        if(!wear[0]&&!wear[1]&&at(part))wear.fill(uint8_t(at(part)));
        const int increment=int(std::lround(amount));
        for(int side=0;side<2;side++)
            if(std::abs(lateral)<=.10||(lateral<0)==(side==1))
                wear[side]=uint8_t(std::min(100,int(wear[side])+increment));
        add(part,amount);
    }
    double wear(DamagePart part)const {return at(part)/100.;}
    void add(DamagePart part,double amount){
        auto& value=parts[static_cast<size_t>(part)];
        value=uint8_t(std::min(100,int(value)+int(std::lround(amount))));
    }
    static DamagePart tyre(double along,double lateral,int kind){
        if(kind==6&&along<-.50&&along>-1.73)return lateral>0?DamagePart::MiddleLeft:DamagePart::MiddleRight;
        if(along<-.50)return lateral>0?DamagePart::RearLeft:DamagePart::RearRight;
        if(kind==1&&along<1.07)return lateral>0?DamagePart::MiddleLeft:DamagePart::MiddleRight;
        return lateral>0?DamagePart::FrontLeft:DamagePart::FrontRight;
    }
    static unsigned tyreBit(DamagePart part){return 1u<<(size_t(part)-size_t(DamagePart::FrontRight));}
    bool tyreScuffed(DamagePart part)const {return (tyreScuffs&tyreBit(part))||at(part)>0;}
    void strikeWheel(double along,double lateral,double closing,int kind){
        const auto part=tyre(along,lateral,kind);
        tyreScuffs|=uint8_t(tyreBit(part));
        const double load=std::clamp((closing-9.)/23.,0.,1.);
        add(part,65*load);
    }
    void wearTyres(double distance,double slide,double lock){
        frontTreadWear=std::min(1.,frontTreadWear+distance*(1./29000+.00019*slide+.00024*lock));
        rearTreadWear=std::min(1.,rearTreadWear+distance*(1./26000+.00038*slide+.00004*lock));
    }
    // Course-space contact is projected into local chassis coordinates first.
    void strike(double along,double lateral,double closing,bool tyreOnly,int kind){
        const double severity=std::clamp((closing-4.)/24.,0.,1.);
        if(severity<=0)return;
        if(tyreOnly){
            strikeWheel(along,lateral,closing,kind);
        }else if(along>1.58){
            addPanel(DamagePart::FrontWing,79*severity,lateral);
            addPanel(DamagePart::Body,22*severity*severity,lateral);
        }else if(along<-1.55){
            addPanel(DamagePart::RearWing,79*severity,lateral);
            if(std::abs(lateral)<.90&&closing>12)
                add(DamagePart::Engine,75*severity*severity*std::min(1.,(closing-12)/10));
            addPanel(DamagePart::Body,20*severity*severity,lateral);
        }else{
            addPanel(DamagePart::Body,72*severity,lateral);
            if(along<-.85&&std::abs(lateral)<.90&&closing>18)
                add(DamagePart::Engine,42*severity*severity*std::min(1.,(closing-18)/10));
            if(std::abs(lateral)>.72&&std::abs(along)>.45)strikeWheel(along,lateral,closing*.78,kind);
        }
    }
    static double aero(double speed){
        const double t=std::clamp((speed-24.)/45.,0.,1.);
        return t*t*(3.-2.*t);
    }
    double frontTyres(int kind=0)const {
        const double middle=kind==1?std::max(wear(DamagePart::MiddleLeft),wear(DamagePart::MiddleRight)):0.;
        return .65*std::max({wear(DamagePart::FrontLeft),wear(DamagePart::FrontRight),middle})
            +.35*std::min(wear(DamagePart::FrontLeft),wear(DamagePart::FrontRight));
    }
    double rearTyres(int kind=0)const {
        const double left=std::max(wear(DamagePart::RearLeft),kind==6?wear(DamagePart::MiddleLeft):0.);
        const double right=std::max(wear(DamagePart::RearRight),kind==6?wear(DamagePart::MiddleRight):0.);
        return .65*std::max(left,right)+.35*std::min(left,right);
    }
    double rearLoss(double speed,int kind=0)const {
        const double damage=.30*wear(DamagePart::RearWing)*aero(speed)+.36*rearTyres(kind);
        return damage+.20*rearTreadWear*(1-damage);
    }
    double frontPull(double speed,double brake,int kind)const {
        const double left=std::max(wear(DamagePart::FrontLeft),kind==1?wear(DamagePart::MiddleLeft):0.);
        const double right=std::max(wear(DamagePart::FrontRight),kind==1?wear(DamagePart::MiddleRight):0.);
        return (left-right)*std::clamp((speed-5.)/15.,0.,1.)*(.004+.002*brake);
    }
    double frontAuthority(double speed,int kind=0)const {
        return (1-.16*wear(DamagePart::FrontWing)*aero(speed)-.11*frontTyres(kind))*(1-.11*frontTreadWear);
    }
    CarPerformance performance(CarPerformance spec,double speed,bool opponent=false,int kind=0)const {
        spec.speed*=(1-.13*wear(DamagePart::Engine))*(1-.045*wear(DamagePart::Body));
        spec.acceleration*=1-.29*wear(DamagePart::Engine);
        spec.response*=1-.30*wear(DamagePart::FrontWing)*aero(speed)-.16*frontTyres(kind);
        spec.braking*=(1-.16*std::max(frontTyres(kind),rearTyres(kind)))*(1-.10*frontTreadWear);
        if(opponent)spec.grip*=(1-rearLoss(speed,kind))*frontAuthority(speed,kind);
        return spec;
    }
};
}
