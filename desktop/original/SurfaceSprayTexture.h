#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
namespace apex {
// Two pebble and two blade variants. Transparent margins isolate linear sampling.
struct SurfaceSprayTexture {
    static constexpr int tile=64, width=4*tile;
    static auto pixels(){
        std::array<uint8_t,width*tile*4> rgba{};
        auto sat=[](double x){return std::clamp(x,0.,1.);};
        uint32_t seed=9173;
        for(int j=0;j<tile;++j)for(int i=0;i<width;++i){
            double x=(i%tile+.5)*2/tile-1,y=(j+.5)*2/tile-1;
            int k=i/tile;
            seed=1664525u*seed+1013904223u;
            double grain=(seed>>24)/255.-.5;
            double r,g,b,a;
            if(k<2){
                double t=std::atan2(y,x)+k*1.7;
                double edge=.833+.062*std::sin(3*t)+.035*std::cos(5*t)+.025*std::sin(7*t);
                double d=std::hypot(x,y)/edge;
                double z=std::sqrt(sat(1-d*d));
                double seams=std::sin(17*x+8*y+2*std::cos(y*9))*.045;
                double l=.32+.53*sat(.63*z+.65*y-.43*x)+grain*.22+seams;
                if(y<-.22+.26*x)l*=.78;
                r=l*(k?.85:1.48);g=l*(k?.69:1.24);b=l*(k?.41:.72);
                a=sat((1-d)*24);
            }else{
                double h=sat((y+.94)/1.88);
                double curve=(k==2?1:-1)*(.99*h*h-.32);
                double w=(.43+.21*std::sin(h*4))*(1-h*h);
                double u=(x-curve)/std::max(.018,w);
                double rib=.24*sat(1-std::abs(u)*6);
                double l=.52+.38*h+(u<0?.12:-.09)+rib+.045*std::sin(u*17)+grain*.06;
                r=l*(k==2?.54:.41);g=l*(k==2?.81:.72);b=l*.13;
                a=sat((w-std::abs(x-curve))*28)*sat((.94-std::abs(y))*32);
            }
            auto p=rgba.data()+4*(j*width+i);
            p[0]=255*sat(r);p[1]=255*sat(g);p[2]=255*sat(b);p[3]=255*a;
        }
        return rgba;
    }
};
}
