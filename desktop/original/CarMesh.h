#pragma once
#include <array>
#include <cstdint>
#include <cmath>
#include <istream>
#include <string>
#include <vector>
namespace apex {
struct MeshTriangle {uint8_t group=0,tint=0;uint16_t reserved=0;float rgb[3],normal[3],vertices[9];};
static_assert(sizeof(MeshTriangle)==64,"APEXCAR1 triangle layout");
struct CarLiveryImage {uint32_t width=0,height=0;std::vector<uint8_t>rgb;};
struct CarLiveryFace {int image=-1;std::array<float,6>uv{};};
struct CarMesh {
    std::vector<CarLiveryImage> liveryImages;
    std::vector<CarLiveryFace> liveryFaces;
    std::vector<std::array<float,9>> cornerNormals;
    std::vector<std::array<float,3>> pivots;std::vector<MeshTriangle> triangles;
    bool read(std::istream&stream,std::string&error){
        auto fail=[&](const char*message){error=message;triangles.clear();cornerNormals.clear();liveryImages.clear();liveryFaces.clear();return false;};
        cornerNormals.clear();liveryImages.clear();liveryFaces.clear();
        char magic[8];uint32_t count=0;
        if(!stream.read(magic,8)||(std::string(magic,8)!="APEXCAR1"&&std::string(magic,8)!="APEXCAR2"))return fail("Invalid car mesh signature");
        if(!stream.read(reinterpret_cast<char*>(&count),4)||count==0||count>50000)return fail("Invalid triangle count");
        uint32_t wheels=4;if(std::string(magic,8)=="APEXCAR2"&&(!stream.read(reinterpret_cast<char*>(&wheels),4)||(wheels!=4&&wheels!=6)))return fail("Invalid wheel count");
        pivots.resize(wheels);
        if(!stream.read(reinterpret_cast<char*>(pivots.data()),wheels*12))return fail("Missing wheel pivots");
        for(auto&p:pivots)for(float f:p)if(!std::isfinite(f)||std::abs(f)>10)return fail("Invalid wheel pivot");
        triangles.resize(count);
        if(!stream.read(reinterpret_cast<char*>(triangles.data()),count*sizeof(MeshTriangle)))return fail("Truncated car mesh");
        std::array<int,7> groups{};
        for(auto&t:triangles){
            if(t.group>wheels||t.tint>18||(t.tint>1&&t.group!=0)||t.reserved)return fail("Invalid car mesh group");
            groups[t.group]++;
            for(float f:t.rgb)if(!std::isfinite(f)||f<0||f>1)return fail("Invalid material color");
            double norm=0;for(float f:t.normal){if(!std::isfinite(f))return fail("Invalid normal");norm+=f*f;}
            if(norm<.95||norm>1.05)return fail("Non-unit mesh normal");
            for(float f:t.vertices)if(!std::isfinite(f)||std::abs(f)>10)return fail("Invalid mesh vertex");
        }
        for(size_t i=0;i<=wheels;i++)if(groups[i]==0)return fail("Missing car body or wheel");
        auto read=[&](auto&value){return bool(stream.read(reinterpret_cast<char*>(&value),sizeof(value)));};
        auto readTag=[&](std::string&tag){
            tag.clear();
            if(stream.peek()==std::char_traits<char>::eof())return true;
            char magic[8];
            if(!stream.read(magic,8))return false;
            tag.assign(magic,8);
            return true;
        };
        std::string tag;
        if(!readTag(tag))return fail("Invalid car extension");
        if(tag=="APXCN001"){
            cornerNormals.resize(count);
            if(!stream.read(reinterpret_cast<char*>(cornerNormals.data()),count*sizeof(cornerNormals[0])))return fail("Truncated corner normals");
            for(const auto&normals:cornerNormals)for(int vertex=0;vertex<3;vertex++){
                double norm=0;
                for(int axis=0;axis<3;axis++){float value=normals[vertex*3+axis];if(!std::isfinite(value))return fail("Invalid corner normal");norm+=value*value;}
                if(norm<.95||norm>1.05)return fail("Non-unit corner normal");
            }
            if(!readTag(tag))return fail("Invalid car extension");
        }
        if(tag=="APXLV001"){
            uint32_t images,faces;
            if(!read(images)||!read(faces)||!images||images>32||!faces||faces>count)
                return fail("Invalid car livery counts");
            liveryImages.resize(images);
            for(auto& image:liveryImages){
                if(!read(image.width)||!read(image.height)||!image.width||!image.height||image.width>512||image.height>512)
                    return fail("Invalid car livery image size");
                image.rgb.resize(size_t(image.width)*image.height*3);
                if(!stream.read(reinterpret_cast<char*>(image.rgb.data()),image.rgb.size()))
                    return fail("Truncated car livery image");
            }
            liveryFaces.resize(count);
            for(uint32_t i=0;i<faces;++i){
                uint32_t triangle,image;
                if(!read(triangle)||!read(image)||triangle>=count||image>=images||liveryFaces[triangle].image!=-1)
                    return fail("Invalid car livery triangle");
                auto& face=liveryFaces[triangle];
                face.image=int(image);
                if(!read(face.uv))return fail("Truncated car livery UV");
                for(float uv:face.uv)if(!std::isfinite(uv)||uv<0||uv>1)return fail("Invalid car livery UV");
            }
            if(!readTag(tag))return fail("Invalid car extension");
        }
        if(!tag.empty())return fail("Trailing car mesh data");
        error.clear();return true;
    }
};
}
