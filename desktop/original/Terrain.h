#pragma once
#include "ApexCircuit.h"
namespace apex {
inline double smooth(double a,double b,double value){double t=clamp((value-a)/(b-a),0,1);return t*t*(3-2*t);}
struct TerrainSample {Vec p;double desert=0,roadDistance=0;};
struct Terrain {
    const Track&track;Vec glyphCenter;std::vector<double> biome;
    explicit Terrain(const Track&t):track(t),glyphCenter(t.position(t.size*.51,-70)){
        for(size_t i=0;i<t.points.size();i++)biome.push_back(desertAt((i+.5)*t.step));
    }
    double desertAt(double s)const{
        if(track.kind!=1)return 0;
        double u=std::fmod(s/track.size+10,1.0);
        return smooth(.29,.40,u)*(1-smooth(.64,.75,u));
    }
    Vec skyline(int index)const{
        double a=index*2*pi/28;
        if(track.kind!=2){double r=920+(index*41)%160;return{-340+std::cos(a)*r,-18,80+std::sin(a)*r};}
        double loX=1e30,hiX=-1e30,loZ=1e30,hiZ=-1e30;
        for(const auto&p:track.points){loX=std::min(loX,p.p.x);hiX=std::max(hiX,p.p.x);loZ=std::min(loZ,p.p.z);hiZ=std::max(hiZ,p.p.z);}
        // Every mountain's entire base stays outside the course bounding circle.
        double r=std::hypot(hiX-loX,hiZ-loZ)*.5+500+(index*41)%160;
        return{(loX+hiX)*.5+std::cos(a)*r,-18,(loZ+hiZ)*.5+std::sin(a)*r};
    }
    TerrainSample meshSample(double x,double z,double cell)const{
        auto out=sample(x,z);if(track.kind!=2)return out;
        // A heightfield vertex can be clear while the triangle spanning it
        // cuts through a road on a slope. Protect the entire cell diagonal,
        // plus the 17 m verge, using the lowest height of each nearby segment.
        double reach=17+std::sqrt(2.0)*cell;
        for(size_t i=0;i<track.points.size();i++){
            Vec a=track.points[i].p,b=track.points[(i+1)%track.points.size()].p;
            double dx=b.x-a.x,dz=b.z-a.z,t=clamp(((x-a.x)*dx+(z-a.z)*dz)/(dx*dx+dz*dz),0,1);
            if(std::hypot(x-a.x-dx*t,z-a.z-dz*t)>reach)continue;
            double clearance=track.bridge((i+.5)*track.step)?1.8:.65;
            out.p.y=std::min(out.p.y,std::min(a.y,b.y)-clearance);
        }
        return out;
    }
    TerrainSample sample(double x,double z)const{
        if(track.kind==0)return {{x,-.4,z},0,100};
        double best=1e30,roadY=0,biomeSum=0,weightSum=0,bridgeCeiling=1e30;
        for(size_t i=0;i<track.points.size();i++){
            Vec a=track.points[i].p,b=track.points[(i+1)%track.points.size()].p;
            double dx=b.x-a.x,dz=b.z-a.z;
            double t=clamp(((x-a.x)*dx+(z-a.z)*dz)/(dx*dx+dz*dz),0,1);
            double px=a.x+dx*t,pz=a.z+dz*t,d=(x-px)*(x-px)+(z-pz)*(z-pz);
            if(track.bridge((i+.5)*track.step)){
                bridgeCeiling=std::min(bridgeCeiling,a.y+(b.y-a.y)*t-1.8+std::max(0.0,std::sqrt(d)-11)*.8);
                continue; // Do not fill the lower crossing up to the bridge deck.
            }
            if(d<best){best=d;roadY=a.y+(b.y-a.y)*t;}
            double weight=1/(d+1600);weight*=weight;biomeSum+=biome[i]*weight;weightSum+=weight;
        }
        double distance=std::sqrt(best),rise=smooth(22,105,distance);
        double wave=.5+.25*std::sin(x*.021+z*.011)+.25*std::cos(z*.026-x*.008);
        double outerRise=smooth(85,240,distance);
        double gx=x-glyphCenter.x,gz=z-glyphCenter.z;
        double mound=18*std::exp(-(gx*gx+gz*gz)/(65*65));
        double h=roadY-.40+rise*(5+12*wave+outerRise*16+mound);
        double sand=clamp(biomeSum/weightSum+.045*std::sin(x*.037)*std::cos(z*.029)*smooth(12,50,distance),0,1);
        h+=rise*outerRise*(sand*7*std::sin(x*.045+z*.015)+(1-sand)*10*std::abs(std::sin(x*.018-z*.013)));
        h=std::min(h,bridgeCeiling);
        return{{x,h,z},sand,distance};
    }
    std::array<double,3> grassFacetColor(Vec p)const{
        auto c=color(sample(p.x,p.z));
        uint32_t x=uint32_t(int64_t(std::floor(p.x*10))),z=uint32_t(int64_t(std::floor(-p.z*10)));
        constexpr double shades[]={.94,.97,1.,1.03,1.06};double shade=shades[(x*73856093u^z*19349663u)%5];
        for(auto&v:c)v*=shade;c[2]*=.85;return c;
    }
    std::array<double,3> color(const TerrainSample&p)const{
        double variation=.96+.04*std::sin(p.p.x*.049+p.p.z*.023);
        return{(.22*(1-p.desert)+.76*p.desert)*variation,(.43*(1-p.desert)+.61*p.desert)*variation,(.22*(1-p.desert)+.35*p.desert)*variation};
    }
};
}
