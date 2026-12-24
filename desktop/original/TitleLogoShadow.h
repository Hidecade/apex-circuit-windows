#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
namespace apex {
struct TitleLogoShadow {unsigned width=0,height=0;std::vector<unsigned char> pixels;};
// Symmetric Gaussian alpha mask, centered on the source; never displaces the logo.
inline TitleLogoShadow makeTitleLogoShadow(const std::vector<unsigned char>& rgba,unsigned width,unsigned height) {
 TitleLogoShadow out;
 if(!width||!height||width>4096||height>4096||rgba.size()!=size_t(width)*height*4)return out;
 constexpr unsigned down=4;constexpr int radius=9;constexpr double sigma=3;
 out.width=(width+down-1)/down;out.height=(height+down-1)/down;
 std::vector<double> alpha(size_t(out.width)*out.height),horizontal(alpha.size()),blurred(alpha.size());
 for(unsigned y=0;y<out.height;++y)for(unsigned x=0;x<out.width;++x){double sum=0;unsigned count=0;
  for(unsigned j=y*down;j<std::min(height,(y+1)*down);++j)for(unsigned i=x*down;i<std::min(width,(x+1)*down);++i){sum+=rgba[(size_t(j)*width+i)*4+3];++count;}
  alpha[size_t(y)*out.width+x]=sum/count;
 }
 double kernel[2*radius+1],total=0;
 for(int k=-radius;k<=radius;++k){kernel[k+radius]=std::exp(-double(k*k)/(2*sigma*sigma));total+=kernel[k+radius];}
 for(auto& value:kernel)value/=total;
 for(unsigned y=0;y<out.height;++y)for(unsigned x=0;x<out.width;++x)for(int k=-radius;k<=radius;++k){int i=int(x)+k;if(i>=0&&i<int(out.width))horizontal[size_t(y)*out.width+x]+=alpha[size_t(y)*out.width+unsigned(i)]*kernel[k+radius];}
 for(unsigned y=0;y<out.height;++y)for(unsigned x=0;x<out.width;++x)for(int k=-radius;k<=radius;++k){int j=int(y)+k;if(j>=0&&j<int(out.height))blurred[size_t(y)*out.width+x]+=horizontal[size_t(j)*out.width+x]*kernel[k+radius];}
 out.pixels.resize(alpha.size()*4,0);
 for(size_t i=0;i<alpha.size();++i)out.pixels[i*4+3]=static_cast<unsigned char>(std::clamp(std::lround(blurred[i]),0l,255l));
 return out;
}
}
