#pragma once
#include "ApexCircuit.h"
#include <map>
namespace apex {
// Rendering only. Smooth illumination over the whole supplied character,
// retaining geometry, UVs and skinning. Weld UV seams only when rest position
// AND joint influences match, so separately moving pieces do not share normals.
struct PersonLighting {
 std::vector<float> blend,crewExposure;std::vector<uint32_t>weld;size_t groups=0;
 template<class Mesh>void prepare(const Mesh&mesh){
  blend.assign(mesh.vertices.size(),1);weld.resize(mesh.vertices.size());groups=0;
  std::map<std::vector<int64_t>,uint32_t>positions;
  for(size_t i=0;i<mesh.vertices.size();i++){
   const auto&v=mesh.vertices[i];Vec p;
   if constexpr(requires{v.point;})p=v.point;else p=v.local[0];
   std::vector<int64_t>key{std::lround(p.x*100000),std::lround(p.y*100000),std::lround(p.z*100000)};
   std::vector<std::pair<uint32_t,int64_t>>weights;
   for(size_t j=0;j<v.weight.size();j++)if(v.weight[j]>1e-7)weights.emplace_back(v.bone[j],std::lround(v.weight[j]*100000));
   std::sort(weights.begin(),weights.end());for(auto[b,w]:weights){key.push_back(b);key.push_back(w);}
   auto[it,added]=positions.emplace(std::move(key),uint32_t(positions.size()));weld[i]=it->second;
  }
  groups=positions.size();
  if constexpr(requires{mesh.jointCount;}){
   crewExposure.assign(mesh.vertices.size(),0);
   if(mesh.jointCount==66)for(size_t i=0;i<mesh.vertices.size();i++){
    const auto&v=mesh.vertices[i];
    for(size_t k=0;k<v.weight.size();k++){
     auto b=v.bone[k];
     if((b>=4&&b<=7)||(b>=11&&b<=31)||(b>=35&&b<=55))crewExposure[i]+=v.weight[k];
    }
   }
  }
 }
 template<class Mesh>std::vector<Vec>normals(const Mesh&mesh,const std::vector<Vec>&points)const{
  std::vector<Vec>sum(groups),own(points.size()),fallback(points.size()),result(points.size());std::vector<double>largest(points.size());
  for(auto&t:mesh.triangles){Vec a=points[t[1]]-points[t[0]],b=points[t[2]]-points[t[0]],n{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};double area=length(n);for(auto i:t){sum[weld[i]]=sum[weld[i]]+n;own[i]=own[i]+n;if(area>largest[i]){largest[i]=area;fallback[i]=n;}}}
  for(size_t i=0;i<points.size();i++){
   Vec n=sum[weld[i]];double magnitude=length(n);
   // Thin double-sided pieces can have opposing normals at one rest point.
   if(magnitude<1e-10){n=own[i];magnitude=length(n);}
   if(magnitude<1e-10){n=fallback[i];magnitude=length(n);}
   result[i]=magnitude>1e-10?n*(1/magnitude):Vec{0,1,0};
  }
  return result;
 }
};
}
