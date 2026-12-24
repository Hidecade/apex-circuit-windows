#pragma once
#include "CarDamage.h"
#include "CarMesh.h"
#include <filesystem>
#include <fstream>

namespace apex {
struct DamageTriangle {
    std::array<float,3> rgb{},normal{};
    std::array<float,9> position{};
    std::array<float,6> uv{};
    float image=-1;
};
static_assert(sizeof(DamageTriangle)==88);

// Clip each panel through the centreline and interpolate all vertex data so
// the left and right halves can be selected independently at render time.
struct DamagePanelVertex {
    std::array<float,3> position,normal;
    std::array<float,2> uv;
};
template<class Draw>
void drawDamagePanelHalf(const std::array<DamagePanelVertex,3>& triangle,int side,Draw draw){
    if(side<0){for(const auto& vertex:triangle)draw(vertex);return;}
    const float direction=side==0?1.f:-1.f;
    if(triangle[0].position[0]==0&&triangle[1].position[0]==0&&triangle[2].position[0]==0){
        if(side==0)for(const auto& vertex:triangle)draw(vertex);
        return;
    }
    std::array<DamagePanelVertex,4> polygon{};
    size_t count=0;
    for(size_t i=0;i<3;i++){
        const auto& a=triangle[i];
        const auto& b=triangle[(i+1)%3];
        const float da=a.position[0]*direction,db=b.position[0]*direction;
        if(da>=0)polygon[count++]=a;
        if(da*db>=0)continue;
        const float t=da/(da-db);
        DamagePanelVertex edge{};
        for(size_t j=1;j<3;j++)edge.position[j]=std::lerp(a.position[j],b.position[j],t);
        for(size_t j=0;j<3;j++)edge.normal[j]=std::lerp(a.normal[j],b.normal[j],t);
        for(size_t j=0;j<2;j++)edge.uv[j]=std::lerp(a.uv[j],b.uv[j],t);
        polygon[count++]=edge;
    }
    for(size_t i=1;i+1<count;i++){draw(polygon[0]);draw(polygon[i]);draw(polygon[i+1]);}
}

struct CarDamageMesh {
    unsigned wheelCount=0;
    std::vector<uint8_t> bodyParts; // Zero is fixed, otherwise DamagePart + 1.
    using Stages=std::array<std::vector<DamageTriangle>,3>;
    std::array<std::array<Stages,2>,size_t(DamagePart::Count)> replacements;
    bool loaded()const{return !bodyParts.empty();}
    static bool hasSide(size_t part){return part==0||part==1||part==3;}
    static DamagePart wheelPart(size_t wheel,size_t count){
        if(count==4&&wheel>=2)wheel+=2;
        return static_cast<DamagePart>(size_t(DamagePart::FrontRight)+wheel);
    }
    static uint64_t fingerprint(const CarMesh&mesh){
        uint64_t hash=14695981039346656037ull;
        const auto* bytes=reinterpret_cast<const uint8_t*>(mesh.triangles.data());
        for(size_t i=0;i<mesh.triangles.size()*sizeof(MeshTriangle);++i)
            hash=(hash^bytes[i])*1099511628211ull;
        return hash;
    }
    bool read(std::istream&stream,const CarMesh&mesh){
        CarDamageMesh next;
        auto read=[&](auto& value){return bool(stream.read(reinterpret_cast<char*>(&value),sizeof(value)));};
        char tag[8];
        uint64_t checksum=0;
        uint32_t count=0,entries=0;
        next.wheelCount=unsigned(mesh.pivots.size());
        if(!stream.read(tag,8)||std::string(tag,8)!="APXDMG01"||!read(checksum)||
           checksum!=fingerprint(mesh)||!read(count)||count!=mesh.triangles.size()||
           !read(entries)||entries!=(7+next.wheelCount)*3||!count)return false;
        next.bodyParts.resize(count);
        if(!stream.read(reinterpret_cast<char*>(next.bodyParts.data()),count))return false;
        std::array<unsigned,4> masks{};
        for(size_t n=0;n<count;n++){
            const auto part=next.bodyParts[n];
            const auto wheel=mesh.triangles[n].group;
            if(wheel){
                if(part!=uint8_t(wheelPart(wheel-1,next.wheelCount))+1)return false;
            }else if(part>4)return false;
            else if(part)++masks[part-1];
        }
        if(std::any_of(masks.begin(),masks.end(),[](unsigned n){return n==0;}))return false;
        for(unsigned n=0;n<entries;n++){
            uint8_t part=0,level=0;
            int8_t side=0;
            uint32_t triangles=0;
            if(!read(part)||part>=size_t(DamagePart::Count)||!read(side)||
               (hasSide(part)?side!=1&&side!=-1:side!=0)||!read(level)||level<1||level>3||
               !read(triangles)||!triangles||triangles>12000)return false;
            if(next.wheelCount==4&&(part==size_t(DamagePart::MiddleLeft)||part==size_t(DamagePart::MiddleRight)))return false;
            auto& list=next.replacements[part][side>0][level-1];
            if(!list.empty())return false;
            list.resize(triangles);
            if(!stream.read(reinterpret_cast<char*>(list.data()),triangles*sizeof(DamageTriangle)))return false;
            for(const auto&t:list){
                if(!std::isfinite(t.image)||std::floor(t.image)!=t.image||t.image< -1||
                   t.image>=double(mesh.liveryImages.size()))return false;
                double norm=0;
                for(float v:t.normal){if(!std::isfinite(v))return false;norm+=v*v;}
                if(norm<.95||norm>1.05)return false;
                for(float v:t.rgb)if(!std::isfinite(v)||v<0||v>1)return false;
                for(float v:t.uv)if(!std::isfinite(v)||v<0||v>1)return false;
                for(float v:t.position)if(!std::isfinite(v)||std::abs(v)>10)return false;
            }
        }
        if(stream.peek()!=std::char_traits<char>::eof())return false;
        *this=std::move(next);
        return true;
    }
};
}
