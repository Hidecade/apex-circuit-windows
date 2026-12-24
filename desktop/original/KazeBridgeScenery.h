#pragma once
#include "ApexCircuit.h"
#include "CourseScene.h"
#include <algorithm>

namespace apex {
// Presentation geometry around the original shared deck. The plated hanger
// seats connect cables outside the deck without changing either carriageway.
struct KazeBridgeScenery {
    struct Seat {Vec deck,foot,light;};
    struct Correction {float oldBottom=0,newBottom=0;};
    std::vector<Seat> seats;
    std::vector<Correction> corrections;
    std::vector<Vec> towers;
    Vec across;

    void prepare(const CourseScene& scene){
        *this={};
        if(scene.kind!=4)return;
        std::vector<const SceneTriangle*> deck;
        std::array<std::vector<size_t>,2> hangers;
        std::array<Vec,4> centres{};
        std::array<size_t,4> counts{};
        for(size_t i=0;i<scene.triangles.size();i++){
            const auto& t=scene.triangles[i];
            const auto& name=scene.names[t.object];
            if(name=="KAZE_SEA_BRIDGE_DECK")deck.push_back(&t);
            else if(name=="KAZE_SUSPENSION_HANGERS_-1")hangers[0].push_back(i);
            else if(name=="KAZE_SUSPENSION_HANGERS_1")hangers[1].push_back(i);
            else if(name.starts_with("KAZE_SUSPENSION_TOWER_")){
                size_t index=(name.starts_with("KAZE_SUSPENSION_TOWER_1_")?2u:0u)+(name.ends_with("_-1")?0u:1u);
                for(const auto& v:t.vertices){centres[index]=centres[index]+Vec{v.x,0,v.z};++counts[index];}
            }
        }
        if(deck.empty()||std::find(counts.begin(),counts.end(),0)!=counts.end())return;
        for(size_t i=0;i<centres.size();i++)towers.push_back(centres[i]*(1./counts[i]));
        across=towers[1]-towers[0];
        if(length(across)<1)return;
        across=across*(1./length(across));
        corrections.resize(scene.triangles.size());
        auto deckHeight=[&](Vec p){
            double top=-1e9;
            for(const auto* t:deck){
                const auto& a=t->vertices[0];const auto& b=t->vertices[1];const auto& c=t->vertices[2];
                const double ux=b.x-a.x,uz=b.z-a.z,vx=c.x-a.x,vz=c.z-a.z,det=ux*vz-uz*vx;
                if(std::abs(det)<1e-5)continue;
                const double x=p.x-a.x,z=p.z-a.z,u=(x*vz-z*vx)/det,v=(ux*z-uz*x)/det;
                if(u>=-1e-5&&v>=-1e-5&&u+v<=1.00001)top=std::max(top,a.y+u*(b.y-a.y)+v*(c.y-a.y));
            }
            return top;
        };
        constexpr size_t trianglesPerHanger=12;
        for(size_t side=0;side<hangers.size();side++){
            const auto& indices=hangers[side];
            if(indices.size()%trianglesPerHanger)continue;
            for(size_t first=0;first<indices.size();first+=trianglesPerHanger){
                float x0=1e9f,x1=-1e9f,z0=1e9f,z1=-1e9f,lo=1e9f,hi=-1e9f;
                for(size_t j=first;j<first+trianglesPerHanger;j++)for(const auto& v:scene.triangles[indices[j]].vertices){
                    x0=std::min(x0,v.x);x1=std::max(x1,v.x);z0=std::min(z0,v.z);z1=std::max(z1,v.z);
                    lo=std::min(lo,v.y);hi=std::max(hi,v.y);
                }
                if(x1-x0>.5f||z1-z0>.5f)continue;
                Vec foot{(x0+x1)*.5,lo,(z0+z1)*.5};
                const Vec light{foot.x,hi+.58,foot.z};
                Vec inside=foot+across*(side==0?2.75:-2.75);
                const double top=deckHeight(inside);
                if(top<lo-4||top>lo+.4)continue;
                inside.y=foot.y=top-.48;
                seats.push_back({inside,foot,light});
                for(size_t j=first;j<first+trianglesPerHanger;j++)corrections[indices[j]]={lo,float(foot.y)};
            }
        }
    }

    float hangerHeight(size_t triangle,float y)const{
        if(triangle>=corrections.size())return y;
        const auto& correction=corrections[triangle];
        return correction.oldBottom>0&&std::abs(y-correction.oldBottom)<.015f?correction.newBottom:y;
    }
};
}
