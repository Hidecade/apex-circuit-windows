#pragma once
#include "ApexCircuit.h"
namespace apex {
// Direction TO the sun in world coordinates. Shared by diffuse lighting,
// scenery face contrast and planar vehicle shadows; never tied to the camera.
inline Vec daylightDirection{-.65,1.,-.50};
inline std::array<float,4> daylightDiffuse{{.86f,.82f,.74f,1.f}};
inline Vec sunlightInFrame(double yaw=0,double pitch=0,double bank=0){
    const auto&s=daylightDirection;
    Vec y{std::cos(yaw)*s.x-std::sin(yaw)*s.z,s.y,std::sin(yaw)*s.x+std::cos(yaw)*s.z};
    Vec p{y.x,std::cos(pitch)*y.y+std::sin(pitch)*y.z,-std::sin(pitch)*y.y+std::cos(pitch)*y.z};
    return {std::cos(bank)*p.x+std::sin(bank)*p.y,-std::sin(bank)*p.x+std::cos(bank)*p.y,p.z};
}
inline std::array<double,16> sunlightProjection(Vec sun){
    double height=std::max(.15,sun.y);
    return {{1,0,0,0,-sun.x/height,0,-sun.z/height,0,0,0,1,0,0,0,0,1}};
}
inline double scenerySunShade(Vec normal,bool facetedRock=false){
    double magnitude=length(normal)*length(daylightDirection);
    if(magnitude<1e-10)return 1;
    double facing=(normal.x*daylightDirection.x+normal.y*daylightDirection.y+normal.z*daylightDirection.z)/magnitude;
    // A modestly stronger diffuse response exposes rock facets. Keep a small
    // directional fill on the back side instead of flattening every unlit face.
    if(facetedRock)return .42+.62*std::max(0.,facing)+.08*std::min(0.,facing);
    // Directional sky fill remains on the sun-opposed hemisphere. Clamping
    // dot(N,L) to zero made different rear-facing walls identically grey.
    // Evaluate once when static scenery is compiled; never camera-dependent.
    return .60+.40*facing;
}
// One grass response for adjoining Beginner terrain and later-added foothills.
// Broad sky fill avoids near-black green slopes; continuous directional contrast
// still describes their facets. Rock, trees and architecture keep their own light.
inline double beginnerGrassShade(Vec normal,Vec sun=daylightDirection){
    double magnitude=length(normal)*length(sun);
    if(magnitude<1e-10)return 1.;
    double facing=clamp((normal.x*sun.x+normal.y*sun.y+normal.z*sun.z)/magnitude,-1.,1.);
    return .68+.32*facing;
}
// Apply irradiance in linear light, then encode for the unorm/sRGB-authored
// vertex-colour pipeline. White plaster otherwise turns charcoal in shade.
inline double whiteWallLitChannel(double srgb,double shade){
    double linear=srgb<=.04045?srgb/12.92:std::pow((srgb+.055)/1.055,2.4);
    linear=std::max(0.,linear*shade);
    return std::min(1.,linear<=.0031308?linear*12.92:1.055*std::pow(linear,1./2.4)-.055);
}
// Broad, world-anchored tonal patches. Adjacent small faces share large regions;
// no frame/time input and no geometry/physical surface changes.
inline double sceneryEarthTone(Vec center,bool rock){
    double size=rock?85.:50.;
    double x=(center.x*.8660254-center.z*.5+center.y*.28)/size;
    double z=(center.x*.5+center.z*.8660254+center.y*.17)/size;
    int ix=int(std::floor(x)),iz=int(std::floor(z));double fx=x-ix,fz=z-iz;
    auto value=[](int a,int b){
        uint32_t h=uint32_t(a)*0x8da6b343u^uint32_t(b)*0xd8163841u^0x7e3a91d5u;
        h^=h>>16;h*=0x7feb352du;h^=h>>15;
        return double(h&65535)/65535.*2.-1.;
    };
    double n=fx+fz<=1?value(ix,iz)*(1-fx-fz)+value(ix+1,iz)*fx+value(ix,iz+1)*fz:
        value(ix+1,iz+1)*(fx+fz-1)+value(ix+1,iz)*(1-fz)+value(ix,iz+1)*(1-fx);
    // Continuous broad variation, at most +/-4%; never quantize illumination.
    return 1.+n*.04;
}

}
