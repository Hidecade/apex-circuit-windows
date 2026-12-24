#pragma once

#include "CourseBoundarySafety.h"

namespace apex {

// Decorative scenery follows the existing guard line without entering the driveable ground.
struct Course3Roadside {
    struct Face {std::array<Vec,3> points; float tone; bool foliage;};
    static constexpr double start=.396, end=.463;
    std::vector<Face> faces;

    void build(const Track& track,const GroundSurfaceMap& ground){
        faces.clear();
        if(track.kind!=2||!ground.intermediateRoadsideSupport)return;

        auto point=[&](double s,int side,double clearance,double height){
            Vec p=track.position(s,side*(track.boundaryEdge(s,side)+clearance));
            p.y=ground.roadsideHeight(p,p.y)+height;
            return p;
        };
        auto quad=[&](Vec a,Vec b,Vec c,Vec d,float tone){
            faces.push_back({{a,b,c},tone,false});
            faces.push_back({{a,c,d},tone,false});
        };
        auto shelf=[&](double station,double progress){
            const double s=track.size*station;
            const double fade=clamp(std::min(progress,1.-progress)*8.,0.,1.);
            const double relief=fade*(6.8+2.6*std::sin(progress*8.)+
                                       1.7*std::sin(progress*23.)+.7*std::sin(progress*67.));
            const double cleft=.78*std::sin(progress*44.)+.48*std::sin(progress*113.);
            return std::array<Vec,7>{
                point(s,-1,2.5+.25*cleft,-.28),point(s,-1,3.1+.72*cleft,relief*.18),
                point(s,-1,3.5+.80*cleft,relief*.42),point(s,-1,4.65+.81*cleft,relief*.51),
                point(s,-1,4.35+cleft,relief*.79),point(s,-1,6.1+.9*cleft,relief),
                point(s,-1,17.+cleft,-.29)};
        };
        constexpr int slices=31;
        auto previous=shelf(start,0.);
        for(int i=1;i<=slices;++i){
            const double progress=double(i)/slices;
            const auto next=shelf(start+(.426-start)*progress,progress);
            for(size_t layer=0;layer+1<next.size();++layer){
                constexpr std::array<float,6> tones{.87f,1.f,.78f,.94f,.93f,1.07f};
                const float tone=tones[layer]*float(.97+.07*std::sin(i*1.87+layer*.64));
                quad(previous[layer],next[layer],next[layer+1],previous[layer+1],tone);
            }
            previous=next;
        }

        // Irregular rings make the individual boulders and low crowns readable in silhouette.
        auto clump=[&](Vec center,double width,double depth,double height,double phase,bool foliage){
            constexpr int sides=6;
            std::array<Vec,sides> base,shoulder;
            const Vec top=center+Vec{width*.14*std::cos(phase),height,depth*.17*std::sin(phase)};
            for(int i=0;i<sides;++i){
                const double angle=phase+i*2.*pi/sides;
                const double shape=.84+.22*std::sin(i*2.3+phase);
                const double x=std::cos(angle)*width*shape,z=std::sin(angle)*depth*shape;
                base[i]=center+Vec{x*.86,-.15,z*.86};
                shoulder[i]=center+Vec{x,height*(.47+.09*std::sin(angle*3.+phase)),z};
            }
            for(int i=0;i<sides;++i){
                const int n=(i+1)%sides;
                const float tone=float(.88+.16*std::sin(i*2.44+phase));
                faces.push_back({{base[i],base[n],shoulder[n]},tone,foliage});
                faces.push_back({{base[i],shoulder[n],shoulder[i]},tone,foliage});
                faces.push_back({{shoulder[i],shoulder[n],top},tone,foliage});
            }
        };
        for(int i=0;i<32;++i){
            const double s=track.size*(.401+.00145*i);
            const double phase=i*2.39996;
            const double size=.31+.32*(.5+.5*std::sin(phase*1.7));
            clump(point(s,-1,1.75+.45*std::sin(phase),-.10),size,size*.79,size*.90,phase,false);
            const int side=i%5==0?-1:1;
            auto shrub=point(s,side,3.6+1.5*std::sin(phase),-.14);
            clump(shrub,.67+size,.68+size*.45,1.12+size,phase,true);
            clump(shrub+Vec{.55,-.08,-.27},.61,.56,.90,phase+.75,true);
        }
    }
};
}
