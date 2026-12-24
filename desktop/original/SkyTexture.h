#pragma once
#include <array>
#include <cstdint>
#include <istream>
#include <string>
#include <vector>
namespace apex {
// RGB8 latitude panorama: bottom=horizon, top=zenith, longitude wraps.
struct SkyTexture {
    uint32_t width=0,height=0;std::vector<unsigned char> pixels;
    bool read(std::istream&in,std::string&error){
        SkyTexture next;char magic[8];
        auto fail=[&](const char*message){error=message;return false;};
        if(!in.read(magic,8)||std::string(magic,8)!="APEXSKY1"||!in.read(reinterpret_cast<char*>(&next.width),4)||!in.read(reinterpret_cast<char*>(&next.height),4)||next.width<128||next.width>8192||next.height<64||next.height>4096||uint64_t(next.width)*next.height>16000000)return fail("Invalid sky bitmap header");
        next.pixels.resize(size_t(next.width)*next.height*3);
        if(!in.read(reinterpret_cast<char*>(next.pixels.data()),next.pixels.size()))return fail("Truncated sky bitmap");
        if(in.peek()!=std::char_traits<char>::eof())return fail("Trailing sky bitmap data");
        *this=std::move(next);error.clear();return true;
    }
};
}
