#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <istream>
#include <ostream>
#include <string>
#include <vector>
#include "SceneLook.h"
namespace apex {
struct SceneVertex {float x,y,z,r,g,b,a;};
struct SceneTriangle {uint32_t object=0;SceneVertex vertices[3];};
static_assert(sizeof(SceneTriangle)==88,"APEXSCN1 little-endian triangle");
struct CourseScene {
    SceneLook look;bool present=false;uint32_t kind=0;std::vector<std::string> names;std::vector<SceneTriangle> triangles;
    bool read(std::istream&in,int expected,std::string&error){
        CourseScene next;auto fail=[&](const char*s){error=s;return false;};
        char magic[8];uint32_t count=0,objects=0;
        if(!in.read(magic,8)||std::string(magic,8)!="APEXSCN1"||!in.read(reinterpret_cast<char*>(&next.kind),4)||next.kind!=uint32_t(expected)||!in.read(reinterpret_cast<char*>(&objects),4)||!in.read(reinterpret_cast<char*>(&count),4)||objects>8192||count>1500000||(count&&objects==0))return fail("Invalid background scene header");
        for(uint32_t i=0;i<objects;i++){uint32_t length=0;if(!in.read(reinterpret_cast<char*>(&length),4)||length==0||length>256)return fail("Invalid background object name");std::string name(length,' ');if(!in.read(name.data(),length))return fail("Truncated background name");next.names.push_back(name);}
        next.triangles.resize(count);if(count&&!in.read(reinterpret_cast<char*>(next.triangles.data()),size_t(count)*sizeof(SceneTriangle)))return fail("Truncated background geometry");
        for(const auto&t:next.triangles){if(t.object>=objects)return fail("Invalid background object index");for(const auto&v:t.vertices){for(float f:{v.x,v.y,v.z})if(!std::isfinite(f)||std::abs(f)>10000)return fail("Invalid background coordinate");for(float f:{v.r,v.g,v.b,v.a})if(!std::isfinite(f)||f<0||f>1)return fail("Invalid background color");}}
        if(in.peek()!=std::char_traits<char>::eof())return fail("Trailing background data");
        next.present=true;*this=std::move(next);error.clear();return true;
    }
    bool includesRoad()const{for(const auto&name:names)if(name.rfind("SUZUKA_ROAD_",0)==0||name.rfind("APEX_ROAD_",0)==0)return true;return false;}
    bool write(std::ostream&out)const{
        uint32_t objects=uint32_t(names.size()),count=uint32_t(triangles.size());out.write("APEXSCN1",8);out.write(reinterpret_cast<const char*>(&kind),4);out.write(reinterpret_cast<const char*>(&objects),4);out.write(reinterpret_cast<const char*>(&count),4);
        for(const auto&name:names){uint32_t n=uint32_t(name.size());out.write(reinterpret_cast<const char*>(&n),4);out.write(name.data(),n);}out.write(reinterpret_cast<const char*>(triangles.data()),size_t(count)*sizeof(SceneTriangle));return bool(out);
    }
};
}
