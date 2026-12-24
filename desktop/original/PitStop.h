#pragma once
#include "ApexCircuit.h"
#include "WheelRotation.h"
namespace apex {
// Original title-only choreography. Not a translation of ROM crew animation.
// Only compress the stationary interval. All props, sound cues and rigs use clip time.
inline double pitMotionTime(double elapsed){return elapsed+.5*clamp(elapsed-1.8,0.,4.8);}
inline double pitElapsedTime(double motion){return motion-clamp(motion-1.8,0.,7.2)/3.;}
inline double pitEase(double t,double a,double b){double x=clamp((t-a)/(b-a),0,1);return x*x*(3-2*x);}
enum class PitMountedWheel {None,Original,Replacement};
// Mounted wheels belong to the actual rendered car, never to the straight
// authoring-stage trajectory. Only loose tyres belong to the service scene.
inline PitMountedWheel pitMountedWheel(double time,int wheel){
 time=std::isfinite(time)?time:0;double local=time-std::max(0,wheel)*.1;
 return local<3.4?PitMountedWheel::Original:local>=6.4?PitMountedWheel::Replacement:PitMountedWheel::None;
}
inline bool pitLooseTyreVisible(double time,int wheel,bool replacement){
 return pitMountedWheel(time,wheel)!=(replacement?PitMountedWheel::Replacement:PitMountedWheel::Original);
}
struct PitStopPose {
 double time=0,carZ=0,lift=0,work=0,clear=0,jack=0;
};
inline PitStopPose pitStopPose(double t){
 t=std::isfinite(t)?clamp(t,0,12):0;
 return {t,-12*std::pow(std::max(0.,1-t/1.8),2)+4*std::pow(std::max(0.,t-9),2),
 .17*pitEase(t,2.65,3.15)*(1-pitEase(t,8,8.5)),
 pitEase(t,1.8,2.5)*(1-pitEase(t,7.7,8.5)),
 1-pitEase(t,1.5,2.2)+pitEase(t,8.2,9),
 pitEase(t,1.8,2.3)*(1-pitEase(t,8.5,9))};
}
// Integrate the title path using the same V60 wheel-angle increment as racing.
// A parked car contributes no rotation; removed/spare wheels remain separate.
inline double pitWheelRotation(double t){
 t=std::isfinite(t)?clamp(t,0,12):0;double angle=0;
 for(double a=0;a<t;){double b=std::min(t,a+Race::vrTick),dt=b-a;
  double speed=(pitStopPose(b).carZ-pitStopPose(a).carZ)/dt;
  int index=int(std::max(0.,speed)*115.19999694824219/32.);
  angle+=vr::wheelRotationRadians(index)*dt/Race::vrTick;a=b;
 }
 return angle;
}
// Mechanic travel is separate from the hands/tyre path: work feet stay planted.
struct PitMechanicPose {double approach=0,crouch=0,retreat=0,walk=0;};
inline PitMechanicPose pitMechanicPose(double t,int wheel){
 double delay=wheel*.04;
 double approach=pitEase(t-delay,1.8,2.5),retreat=pitEase(t-delay,8.2,9);
 double crouch=pitEase(t-delay,2.5,2.85)*(1-pitEase(t-delay,7.7,8.15));
 double velocity=std::abs((pitEase(t+.025-delay,1.8,2.5)-pitEase(t-.025-delay,1.8,2.5))/.05)
                +std::abs((pitEase(t+.025-delay,8.2,9)-pitEase(t-.025-delay,8.2,9))/.05);
 return {approach,crouch,retreat,clamp(velocity,0,1)};
}
// Separate removal and fitting crews: fitters hold their spare from the start.
inline PitMechanicPose pitTyreCrewPose(double t,int wheel,bool fitting){
 t-=wheel*.10;
 double approach=fitting?1:pitEase(t,1.8,2.5);
 double rise=fitting?pitEase(t,7.7,8.15):pitEase(t,4.8,5.2);
 double crouch=(fitting?pitEase(t,6.0,6.25):pitEase(t,2.5,2.85))*(1-rise);
 double a=fitting?8.2:5.25,b=fitting?9:6.1;
 double retreat=pitEase(t,a,b);
 double walk=std::abs(pitEase(t+.025,a,b)-pitEase(t-.025,a,b))/.05;
 if(!fitting)walk+=std::abs(pitEase(t+.025,1.8,2.5)-pitEase(t-.025,1.8,2.5))/.05;
 return {approach,crouch,retreat,clamp(walk,0,1)};
}
struct PitWheelPose {double offset=0,removed=0;bool visible=true,newSpare=true;double zOffset=0,raised=0;};
inline PitWheelPose pitWheelPose(double t,int wheel,double removalReach=.85){
 // Small stagger gives each pair of mechanics a distinct motion.
 t-=wheel*.10;
 double fittingOffset=t<6?.22+(removalReach-.22)*(1-pitEase(t,5.2,6)):.22*(1-pitEase(t,6.25,6.4));
 return {t<4.6?removalReach*pitEase(t,3.4,4.6):fittingOffset,
 pitEase(t,3.4,4.6), !(t>=4.6&&t<5.2),t<5.2,
 t<4.6?-.62*pitEase(t,3.4,4.6):.62*(1-pitEase(t,5.2,6)),
 t>=5.2?1-pitEase(t,6,6.25):0};
}
}
