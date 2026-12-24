#pragma once
#include "CourseScene.h"
#include <algorithm>
#include <limits>
#include <unordered_map>
namespace apex {
// Authored appearance only: never changes vehicle physics or other courses.
struct NightScenery {
    struct Lamp {std::array<float,3> position,color;};
    bool enabled=false;std::vector<Lamp> lamps;
    inline static constexpr std::array<float,3> sky{{.035f,.057f,.107f}};
    inline static constexpr std::array<float,4> diffuse{{.46f,.50f,.66f,1}};
    inline static constexpr std::array<float,4> ambient{{.22f,.25f,.34f,1}};
    static bool streetlight(const std::string& name){return name.starts_with("KAZE_DAY_GLOW_ROAD_");}
    inline static constexpr float reach=67.f;
    inline static constexpr float roadReach=45.f;
    std::unordered_map<uint64_t,std::vector<size_t>> lampCells;
    static int cell(float coordinate){return int(std::floor(coordinate/64.f));}
    static uint64_t key(int x,int z){return (uint64_t(uint32_t(x))<<32)|uint32_t(z);}
    void prepare(const CourseScene&scene){
        enabled=false;lamps.clear();lampCells.clear();
        if(scene.kind!=4)return;
        struct Bounds {float lo[3]={1e9f,1e9f,1e9f},hi[3]={-1e9f,-1e9f,-1e9f};bool seen=false;};
        std::vector<Bounds> boxes(scene.names.size());
        for(const auto&t:scene.triangles){
            if(!streetlight(scene.names[t.object]))continue;
            auto& b=boxes[t.object];
            for(const auto&v:t.vertices){
                const float p[]={v.x,v.y,v.z};
                for(int k=0;k<3;k++){b.lo[k]=std::min(b.lo[k],p[k]);b.hi[k]=std::max(b.hi[k],p[k]);}
            }
            b.seen=true;
        }
        for(size_t i=0;i<boxes.size();i++)if(boxes[i].seen){
            const auto& b=boxes[i];
            const bool bridge=scene.names[i].starts_with("KAZE_DAY_GLOW_ROAD_BRIDGE_");
            Lamp lamp{{(b.lo[0]+b.hi[0])*.5f,b.lo[1],(b.lo[2]+b.hi[2])*.5f},
                      bridge?std::array{.83f,.92f,1.f}:std::array{1.f,.89f,.71f}};
            const auto [x,y,z]=lamp.position;
            for(int u=cell(x-reach);u<=cell(x+reach);u++)
                for(int v=cell(z-reach);v<=cell(z+reach);v++)
                    lampCells[key(u,v)].push_back(lamps.size());
            lamps.push_back(lamp);
        }
        enabled=!lamps.empty();
    }
    float illumination(float x,float y,float z,float radius=reach)const{
        const auto found=lampCells.find(key(cell(x),cell(z)));
        if(found==lampCells.end())return 0;
        float sum=0;
        for(size_t i:found->second){
            const auto [lx,ly,lz]=lamps[i].position;
            const float dx=x-lx,dz=z-lz,drop=ly-y;
            const float radial=std::max(0.f,1.f-(dx*dx+dz*dz)/(radius*radius));
            const float down=std::clamp((drop+1.f)/4.f,0.f,1.f)*std::clamp((21.f-drop)/8.f,0.f,1.f);
            sum+=radial*radial*down*.64f;
        }
        return std::min(sum,1.f);
    }
};
}
