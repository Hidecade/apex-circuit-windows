#pragma once
#include "ApexCircuit.h"
#include "CourseScene.h"
#include <unordered_map>
#include <cctype>
#include <optional>
namespace apex {
enum class GroundKind {Paved,Soil,Grass};
struct GroundHit {GroundKind kind=GroundKind::Grass;double height=0;bool authored=false;};
// Authored terrain lookup for surface effects and isolated earth support/boundaries.
struct GroundSurfaceMap {
 inline static bool cacheSupportQueries=true;
 inline static bool referenceSupportQueries=false; // Isolated regression/benchmark only.
 struct Face {SceneTriangle triangle;bool raisedVerge=false;std::array<int,4> supportGrid{};std::optional<GroundKind> bakedGroundKind;};
 struct SupportNode {double x0=0,x1=0,z0=0,z1=0;size_t begin=0,count=0;int left=-1,right=-1;};
 std::vector<size_t> supportFaces;std::vector<SupportNode> supportNodes;
 std::vector<size_t> roadsideFaces;std::vector<SupportNode> roadsideNodes;
 inline static bool referenceRoadsideQueries=false; // Isolated exact-result comparison only.
 std::array<double,4> supportBounds(size_t i)const{
  const auto&v=faces[i].triangle.vertices;
  double ex=2.0001e-5*(std::abs(v[1].x-v[0].x)+std::abs(v[2].x-v[0].x))+1e-9;
  double ez=2.0001e-5*(std::abs(v[1].z-v[0].z)+std::abs(v[2].z-v[0].z))+1e-9;
  return {std::min({v[0].x,v[1].x,v[2].x})-ex,std::max({v[0].x,v[1].x,v[2].x})+ex,std::min({v[0].z,v[1].z,v[2].z})-ez,std::max({v[0].z,v[1].z,v[2].z})+ez};
 }
 int buildSpatial(size_t begin,size_t end,std::vector<size_t>&indices,std::vector<SupportNode>&nodes){
  SupportNode node;node.x0=node.z0=1e100;node.x1=node.z1=-1e100;
  for(size_t n=begin;n<end;n++){auto b=supportBounds(indices[n]);node.x0=std::min(node.x0,b[0]);node.x1=std::max(node.x1,b[1]);node.z0=std::min(node.z0,b[2]);node.z1=std::max(node.z1,b[3]);}
  int index=int(nodes.size());nodes.push_back(node);
  if(end-begin<=8){nodes[index].begin=begin;nodes[index].count=end-begin;}
  else {size_t middle=(begin+end)/2;bool x=node.x1-node.x0>=node.z1-node.z0;
   std::nth_element(indices.begin()+begin,indices.begin()+middle,indices.begin()+end,[&](size_t a,size_t b){auto aa=supportBounds(a),bb=supportBounds(b);return x?aa[0]+aa[1]<bb[0]+bb[1]:aa[2]+aa[3]<bb[2]+bb[3];});
   int left=buildSpatial(begin,middle,indices,nodes),right=buildSpatial(middle,end,indices,nodes);nodes[index].left=left;nodes[index].right=right;
  }return index;
 }
 int buildSupport(size_t begin,size_t end){return buildSpatial(begin,end,supportFaces,supportNodes);}
 double supportHeight(size_t i,Vec p,double h)const{
  const auto&v=faces[i].triangle.vertices;
  double ax=v[1].x-v[0].x,az=v[1].z-v[0].z,bx=v[2].x-v[0].x,bz=v[2].z-v[0].z,px=p.x-v[0].x,pz=p.z-v[0].z,den=ax*bz-az*bx;
  double u=(px*bz-pz*bx)/den,w=(ax*pz-az*px)/den;if(u<-.00001||w<-.00001||u+w>1.00001)return h;
  double y=v[0].y+(v[1].y-v[0].y)*u+(v[2].y-v[0].y)*w;
  return y<=p.y+(suzukaSupport?64.:3.)&&y>=p.y-3.0?std::max(h,y):h;
 }
std::vector<Face> faces;bool nativeVerge=false,suzukaSupport=false,beginnerRoadsideSupport=false,intermediateRoadsideSupport=false;
 bool authoredRoadsideSupport()const{return beginnerRoadsideSupport||intermediateRoadsideSupport;}
 std::unordered_map<int64_t,std::vector<size_t>> cells;
 static int64_t key(int x,int z){return int64_t((uint64_t(uint32_t(x))<<32)|uint32_t(z));}
 static bool groundName(const std::string&name){
  std::string n=name;for(auto&c:n)c=char(std::toupper(static_cast<unsigned char>(c)));
  // "Forest landscape" and "KAZE_LANDSCAPE_TREE_*" are tree instances,
  // not terrain. Their sloping crowns must never support a car or a guard.
  if(n.find("TREE")!=std::string::npos||n.rfind("FOREST LANDSCAPE",0)==0||n.find("MOUNTAIN")!=std::string::npos||n.find("BARRIER")!=std::string::npos||n.find("WATER")!=std::string::npos||n.find("ROOF")!=std::string::npos||n.find("SEAM")!=std::string::npos)return false;
  return n=="SPECIAL_UNIFIED_CITY_TERRAIN"||n=="TERRAIN"||n.find("SOIL")!=std::string::npos||n.find("GRASS")!=std::string::npos||n.find("GROUND")!=std::string::npos||n.find("LANDSCAPE")!=std::string::npos||n.find("RUNOFF")!=std::string::npos||n.find("VERGE")!=std::string::npos||n.find("PIT_LANE")!=std::string::npos;
 }
 static bool suzukaGround(const std::string&n){return n=="SUZUKA_UNIFIED_TERRAIN"||n=="LOW_POLY_GRASS_LANDSCAPE"||n=="RICH_SUZUKA_INLAND_EXTENSION"||n=="APEX_WIDE_SOIL_RUNOFF"||n=="VR_GREEN_THEN_SOIL_-1"||n=="VR_GREEN_THEN_SOIL_1"||n=="SEAM79_SUZUKA_CONTINUOUS_EMBANKMENTS"||n=="APEX197_STAND_EARTH_FOUNDATION";}
 void prepare(const CourseScene&s){
  faces.clear();cells.clear();supportFaces.clear();supportNodes.clear();roadsideFaces.clear();roadsideNodes.clear();suzukaSupport=s.kind==2&&s.includesRoad();nativeVerge=s.present&&!s.includesRoad();
  beginnerRoadsideSupport=s.kind==0&&nativeVerge&&std::find(s.names.begin(),s.names.end(),"APEX_COMPACT_GRASS_VERGE")!=s.names.end();
  // The polished Suzuka scene has a unified, visible roadside too. Its old
  // terrain-first marker was removed when the ground meshes were consolidated.
  // A raise-only bank extension leaves both guards and off-road cars in midair.
  intermediateRoadsideSupport=s.kind==2&&suzukaSupport&&
   (std::find(s.names.begin(),s.names.end(),"APEX_INTERMEDIATE_TERRAIN_FIRST")!=s.names.end()||
    std::find(s.names.begin(),s.names.end(),"SUZUKA_UNIFIED_TERRAIN")!=s.names.end());
  for(const auto&t:s.triangles){
   if(!groundName(s.names[t.object])&&!(suzukaSupport&&suzukaGround(s.names[t.object]))&&!(beginnerRoadsideSupport&&(s.names[t.object]=="PIT_WALL_MEDIAN_SLOPE"||s.names[t.object]=="APEX59_PIT_WORK_APRON"||s.names[t.object]=="APEX59_PIT_FAST_LANE"))&&!(intermediateRoadsideSupport&&(s.names[t.object]=="APEX199_PIT_ROAD"||s.names[t.object]=="APEX199_PIT_WORK_APRON")))continue;
   const auto&a=t.vertices[0];const auto&b=t.vertices[1];const auto&c=t.vertices[2];double determinant=(b.x-a.x)*(c.z-a.z)-(b.z-a.z)*(c.x-a.x);if(std::abs(determinant)<1e-6)continue;
   int x0=int(std::floor(std::min({a.x,b.x,c.x})/32)),x1=int(std::floor(std::max({a.x,b.x,c.x})/32)),z0=int(std::floor(std::min({a.z,b.z,c.z})/32)),z1=int(std::floor(std::max({a.z,b.z,c.z})/32));
   if(int64_t(x1-x0+1)*(z1-z0+1)>16384)continue;
   const auto flags=s.look.at(&t-s.triangles.data()).flags;
   std::optional<GroundKind> bakedGroundKind;
   // Baked surfaces store UVs in the scene color fields. Surface type for
   // tire effects comes from the original vertex colors at export time.
   if(s.kind==1&&SceneLook::canyonBake(flags))
    bakedGroundKind=(flags&0x10u)?GroundKind::Grass:(flags&0x20u)?GroundKind::Soil:GroundKind::Paved;
   size_t i=faces.size();faces.push_back({t,(s.names[t.object]=="APEX186_RAISED_GRASS_VERGES"||(suzukaSupport&&suzukaGround(s.names[t.object]))),{x0,x1,z0,z1},bakedGroundKind});for(int x=x0;x<=x1;x++)for(int z=z0;z<=z1;z++)cells[key(x,z)].push_back(i);
  }
  for(size_t i=0;i<faces.size();i++)if(faces[i].raisedVerge)supportFaces.push_back(i);
  if(!supportFaces.empty())buildSupport(0,supportFaces.size());
  if(authoredRoadsideSupport()){for(size_t i=0;i<faces.size();i++)roadsideFaces.push_back(i);if(!roadsideFaces.empty())buildSpatial(0,roadsideFaces.size(),roadsideFaces,roadsideNodes);}
 }
 // Real visible roadside, allowed above or below the extended bank plane.
 // Road/roof/bridge geometry is excluded by groundName(); callers retain the
 // native road plane on paved surfaces. The local cell prevents remote terrain
 // from becoming support, and the height window excludes unrelated levels.
 double roadsideFaceHeight(size_t i,Vec p,double fallback,double highest)const{const auto&v=faces[i].triangle.vertices;
   double ax=v[1].x-v[0].x,az=v[1].z-v[0].z,bx=v[2].x-v[0].x,bz=v[2].z-v[0].z,px=p.x-v[0].x,pz=p.z-v[0].z,den=ax*bz-az*bx;
   double u=(px*bz-pz*bx)/den,w=(ax*pz-az*px)/den;if(u<-.00001||w<-.00001||u+w>1.00001)return highest;
   double y=v[0].y+(v[1].y-v[0].y)*u+(v[2].y-v[0].y)*w;
   if(std::abs(y-fallback)<=12.)highest=std::max(highest,y);
  return highest;
 }
 double roadsideHeight(Vec p,double fallback)const{
  if(!authoredRoadsideSupport())return fallback;
  auto cell=cells.find(key(int(std::floor(p.x/32)),int(std::floor(p.z/32))));if(cell==cells.end())return fallback;
  double highest=-1e30;
  auto visit=[&](size_t i){highest=roadsideFaceHeight(i,p,fallback,highest);};
  if(referenceRoadsideQueries||roadsideNodes.empty()){for(size_t i:cell->second)visit(i);}
  else if(!roadsideNodes.empty()){
   const int cx=int(std::floor(p.x/32)),cz=int(std::floor(p.z/32));
   std::array<int,128> stack{};int top=0;stack[top++]=0;
   while(top){const auto&node=roadsideNodes[stack[--top]];
    if(p.x<node.x0||p.x>node.x1||p.z<node.z0||p.z>node.z1)continue;
    if(node.count){for(size_t n=node.begin;n<node.begin+node.count;n++){size_t i=roadsideFaces[n];const auto&grid=faces[i].supportGrid;
     // Preserve the preceding cell membership and barycentric/height windows.
     if(cx>=grid[0]&&cx<=grid[1]&&cz>=grid[2]&&cz<=grid[3])visit(i);
    }}else{stack[top++]=node.left;stack[top++]=node.right;}
   }
  }
  return highest>-1e29?highest:fallback;
 }
 // Exact world-space support query, restricted to named ground meshes.
 double raisedHeightReference(Vec p)const{
  double h=p.y;auto cell=cells.find(key(int(std::floor(p.x/32)),int(std::floor(p.z/32))));if(cell==cells.end())return h;
  for(size_t i:cell->second)if(faces[i].raisedVerge)h=supportHeight(i,p,h);return h;
 }
 double raisedHeight(Vec p)const{
  if(referenceSupportQueries)return raisedHeightReference(p);
  if(supportNodes.empty())return p.y;
  int cellX=int(std::floor(p.x/32)),cellZ=int(std::floor(p.z/32));
  double h=p.y;std::array<int,128> stack{};int top=0;stack[top++]=0;
  while(top){const auto&node=supportNodes[stack[--top]];if(p.x<node.x0||p.x>node.x1||p.z<node.z0||p.z>node.z1)continue;
   if(node.count){for(size_t n=node.begin;n<node.begin+node.count;n++){size_t face=supportFaces[n];const auto&grid=faces[face].supportGrid;if(cellX>=grid[0]&&cellX<=grid[1]&&cellZ>=grid[2]&&cellZ<=grid[3])h=supportHeight(face,p,h);}}
   else {stack[top++]=node.left;stack[top++]=node.right;}
  }return h;
 }
 // One posed-mesh query owns its candidate cache. Keep the exact BVH leaf
 // bounds and legacy cell test; only repeated tree walks are eliminated.
 struct SupportQuery {
  const GroundSurfaceMap&map;
  std::unordered_map<int64_t,std::vector<int>> leaves,roadsideLeaves;
  explicit SupportQuery(const GroundSurfaceMap&m):map(m){}
  double roadsideHeight(Vec p,double fallback){
   if(referenceRoadsideQueries||!cacheSupportQueries||map.roadsideNodes.empty())return map.roadsideHeight(p,fallback);
   int x=int(std::floor(p.x/2)),z=int(std::floor(p.z/2));
   auto inserted=roadsideLeaves.try_emplace(key(x,z));auto&bucket=inserted.first->second;
   if(inserted.second){
    double x0=double(x)*2,z0=double(z)*2;
    std::array<int,128> stack{};int top=0;stack[top++]=0;
    while(top){int i=stack[--top];const auto&n=map.roadsideNodes[i];
     if(n.x1<x0||n.x0>x0+2||n.z1<z0||n.z0>z0+2)continue;
     if(n.count)bucket.push_back(i);else{stack[top++]=n.left;stack[top++]=n.right;}
    }
   }
   double h=-1e30;int cx=int(std::floor(p.x/32)),cz=int(std::floor(p.z/32));
   for(int i:bucket){const auto&n=map.roadsideNodes[i];
    if(p.x<n.x0||p.x>n.x1||p.z<n.z0||p.z>n.z1)continue;
    for(size_t j=n.begin;j<n.begin+n.count;j++){size_t face=map.roadsideFaces[j];const auto&g=map.faces[face].supportGrid;
     if(cx>=g[0]&&cx<=g[1]&&cz>=g[2]&&cz<=g[3])h=map.roadsideFaceHeight(face,p,fallback,h);
    }
   }return h>-1e29?h:fallback;
  }
  double height(Vec p){
   if(referenceSupportQueries||!cacheSupportQueries)return map.raisedHeight(p);
   if(map.supportNodes.empty())return p.y;
   int x=int(std::floor(p.x/2)),z=int(std::floor(p.z/2));
   auto inserted=leaves.try_emplace(key(x,z));auto&bucket=inserted.first->second;
   if(inserted.second){
    double x0=double(x)*2,z0=double(z)*2;
    std::array<int,128> stack{};int top=0;stack[top++]=0;
    while(top){int i=stack[--top];const auto&n=map.supportNodes[i];
     if(n.x1<x0||n.x0>x0+2||n.z1<z0||n.z0>z0+2)continue;
     if(n.count)bucket.push_back(i);else{stack[top++]=n.left;stack[top++]=n.right;}
    }
   }
   double h=p.y;int cellX=int(std::floor(p.x/32)),cellZ=int(std::floor(p.z/32));
   for(int i:bucket){const auto&n=map.supportNodes[i];
    if(p.x<n.x0||p.x>n.x1||p.z<n.z0||p.z>n.z1)continue;
    for(size_t j=n.begin;j<n.begin+n.count;j++){size_t face=map.supportFaces[j];const auto&g=map.faces[face].supportGrid;
     if(cellX>=g[0]&&cellX<=g[1]&&cellZ>=g[2]&&cellZ<=g[3])h=map.supportHeight(face,p,h);
    }
   }return h;
  }
 };
 // Authored collision envelope: steep earth is a wall, not a vertical driving surface.
 void configureTerrainLimits(const Track&t)const{
  Track::suzukaSandLimits.clear();Track::suzukaSandTyres.clear();
  Track::suzukaTerrainLimits.clear();if(t.kind!=2||!suzukaSupport)return;
  Track::suzukaTerrainLimits.resize(t.points.size());
  auto earthHeight=[&](Vec p){return intermediateRoadsideSupport?roadsideHeight(p,p.y):raisedHeight(p);};
  for(size_t i=0;i<t.points.size();i++)for(int side:{-1,1}){
   double s=i*t.step,half=t.widthAt(s)/2,limit=t.standardBoundaryEdge(s,side),previous=earthHeight(t.position(s,side*half)),last=half;
   for(double d=half+.5;d<=limit;d+=.5){
    double h=earthHeight(t.position(s,side*d));
    // Local terrain edits can create a steep descent or a ridge along the
    // road as well as an uphill face. Keep the full accessible verge gentle.
    double ahead=earthHeight(t.position(s+3,side*d)),behind=earthHeight(t.position(s-3,side*d));
    double slopeAcross=(h-previous)/.5,slopeAlong=(ahead-behind)/6;
    if(d>half+1.5&&(std::hypot(slopeAcross,slopeAlong)>.5||h-previous>.55||h-t.position(s,side*d).y>.7*(d-half)+.6)){limit=std::max(half+1.5,last-.25);break;}
    previous=h;last=d;
   }
   Track::suzukaTerrainLimits[i][side>0]=limit;
  }
  {
   // New independent terrain adapter: start a steep-earth boundary smoothly
   // before the obstacle, never extend it past the measured unsafe surface.
   const size_t count=t.points.size();
   for(int side=0;side<2;side++){
    std::vector<double> extra(count),raw(count);
    for(size_t i=0;i<count;i++)raw[i]=Track::suzukaTerrainLimits[i][side];
    // Interpolation must not exceed either neighbouring measured limit.
    // Seed with the adjacent minimum before the conservative slope filter.
    for(size_t i=0;i<count;i++)extra[i]=std::max(1.5,std::min({raw[(i+count-1)%count],raw[i],raw[(i+1)%count]})-t.widthAt(i*t.step)/2);
    for(size_t k=0;k<count*2;k++){size_t i=k%count,p=(i+count-1)%count;extra[i]=std::min(extra[i],extra[p]+.15*t.step);}
    for(size_t k=count*2;k-->0;){size_t i=k%count,n=(i+1)%count;extra[i]=std::min(extra[i],extra[n]+.15*t.step);}
    auto original=extra;
    for(size_t i=0;i<count;i++){double mean=0;for(int j=-2;j<=2;j++)mean+=original[(i+count+j)%count]*(3-std::abs(j))/9.;extra[i]=std::min(extra[i],mean);Track::suzukaTerrainLimits[i][side]=t.widthAt(i*t.step)/2+extra[i];}
   }
  }
  configureSandBoundary(t);
  configureShoulderBoundary(t);
 }
 // Road-relative steel path. A binary terrain/material classification is
 // useful for finding a sand wall, but must not alternately pull a steel rail
 // between the shoulder and the old terrain envelope every few metres.
 void configureShoulderBoundary(const Track&t)const{
  if(t.kind!=2||!intermediateRoadsideSupport||Track::suzukaSandLimits.empty())return;
  const int count=int(Track::suzukaSandLimits.size());double step=t.size/count;
  auto edges=Track::suzukaSandLimits;
  for(int side:{-1,1}){
   std::vector<bool> fixed(count,false);std::vector<double> extra(count),fitted(count,3.1);
   for(int i=0;i<count;i++){
    double s=i*step;extra[i]=edges[i][side>0]-t.widthAt(s)/2;
    // Keep the tyre wall and a short end margin exactly anchored. Facilities
    // and the actual bridge deck retain their verified collision limits.
    // Its approaches are joined by the same long smooth transition below.
    bool tyre=false;for(int j=-3;j<=3;j++)tyre|=t.sandProfile(s+j*step,side,true)>.999;
    fixed[i]=tyre||t.bridge(s)||t.tunnel(s)||(side==t.pitSide()&&t.pitEntryAlong(s)>-220&&t.pitEntryAlong(s)<350);
    if(fixed[i])fitted[i]=extra[i];
   }
   auto slope=[&](int i,int direction){int j=(i+direction*6+count)%count;return (extra[j]-extra[i])/(direction*6*step);};
   auto hermite=[](double a,double b,double da,double db,double u,double length){
    // Monotone end tangents: no local reversal or bulge in a joining span.
    double delta=(b-a)/length;if(std::abs(delta)<1e-9)return a;
    da=delta*clamp(da/delta,0,3);db=delta*clamp(db/delta,0,3);
    double magnitude=std::hypot(da/delta,db/delta);if(magnitude>3){da*=3/magnitude;db*=3/magnitude;}
    double u2=u*u,u3=u2*u;return (2*u3-3*u2+1)*a+(u3-2*u2+u)*length*da+(-2*u3+3*u2)*b+(u3-u2)*length*db;
   };
   int first=-1;for(int i=0;i<count;i++)if(fixed[i]){first=i;break;}
   if(first>=0){int cursor=first+1,finish=first+count;
    while(cursor<finish){if(fixed[cursor%count]){cursor++;continue;}
     int start=cursor;while(cursor<finish&&!fixed[cursor%count])cursor++;
     int left=(start-1)%count,right=cursor%count;double length=(cursor-start+1)*step,blend=std::min(65.,length/2);
     for(int j=start;j<cursor;j++){
      double d=(j-start+1)*step,value=3.1;
      if(length<=130.)value=hermite(extra[left],extra[right],slope(left,-1),slope(right,1),d/length,length);
      else if(d<blend)value=hermite(extra[left],3.1,slope(left,-1),0,d/blend,blend);
      else if(length-d<blend)value=hermite(3.1,extra[right],0,slope(right,1),(d-(length-blend))/blend,blend);
      fitted[j%count]=value;
     }
    }
   }
   for(int i=0;i<count;i++)edges[i][side>0]=t.widthAt(i*step)/2+fitted[i];
  }
  Track::suzukaSandLimits=std::move(edges);
 }
 // Follow the *visible* flat runoff, rather than curvature-derived runoffExtra.
 // The latter predates the polished terrain and often ends several metres
 // inside its sand. No additional terrain mesh or overlaid sand is needed.
 void configureSandBoundary(const Track&t)const{
  if(t.kind!=2||!intermediateRoadsideSupport)return;
  const int count=int(std::ceil(t.size));const double step=t.size/count;
  std::vector<std::array<double,2>> edges(count),weights(count);
  for(int side:{-1,1}){
   std::vector<double> raw(count),weight(count),old(count);
   for(int i=0;i<count;i++){
    double s=i*step,half=t.widthAt(s)/2;old[i]=t.boundaryEdge(s,side);raw[i]=old[i];
    if(t.bridge(s)||t.bridge(s-10)||t.bridge(s+10)||t.tunnel(s)||(side==t.pitSide()&&t.pitEntryAlong(s)>-220&&t.pitEntryAlong(s)<350))continue;
    bool soil=false,safe=true;double first=0,last=0,lastHeight=0;
    for(double d=half+2;d<=half+60;d+=.5){
     auto hit=sample(t,s,side*d);
     if(!hit.authored){if(soil)break;continue;}
     if(hit.kind==GroundKind::Soil){
      if(!soil){if(d>half+6)break;soil=true;first=d;}else if(std::abs(hit.height-lastHeight)>.25)safe=false;
      last=d;lastHeight=hit.height;
     }else if(soil){
      if(hit.kind==GroundKind::Grass&&safe&&last-first>=3){
       double lo=last,hi=d;
       for(int j=0;j<8;j++){double mid=(lo+hi)/2;auto h=sample(t,s,side*mid);if(h.authored&&h.kind==GroundKind::Soil)lo=mid;else hi=mid;}
       // Centre straddles the seam, 35cm into sand, with its inner face
       // defining the collision boundary. Keep the tyre's .85m radius.
       raw[i]=(lo+hi)/2-.35-.85;weight[i]=1;
      }break;
     }
    }
   }
   // Short transitions join the unchanged cliff/bridge/facility rail. Keep
   // the central portion exactly on the seam; never globally shrink runoffs.
   for(int pass=0;pass<2;pass++)for(int k=0;k<count*2;k++){int i=pass?k%count:count-1-k%count,n=pass?(i+count-1)%count:(i+1)%count;weight[i]=std::min(weight[i],weight[n]+step/20.);}
   for(int i=0;i<count;i++){double w=weight[i],ease=w*w*(3-2*w);edges[i][side>0]=old[i]+(raw[i]-old[i])*ease;weights[i][side>0]=w;}
  }
  Track::suzukaSandLimits=std::move(edges);Track::suzukaSandTyres=std::move(weights);
 }
 GroundHit sample(const Track&t,double s,double d)const{
  Vec p=t.position(s,d);if(t.paved(s,d,0))return{GroundKind::Paved,p.y,false};
  double extra=t.runoffExtra(s,d<0?-1:1),lateral=std::abs(d)-t.widthAt(s)/2;
  GroundHit out{(t.kind==1&&Track::intermediateDesert)||(extra>.05&&lateral>=1.6&&lateral<=8+extra)?GroundKind::Soil:GroundKind::Grass,p.y,false};
  auto found=cells.find(key(int(std::floor(p.x/32)),int(std::floor(p.z/32))));if(found==cells.end())return out;
  double highest=-1e30;
  for(size_t i:found->second){
   const auto&v=faces[i].triangle.vertices;double ax=v[1].x-v[0].x,az=v[1].z-v[0].z,bx=v[2].x-v[0].x,bz=v[2].z-v[0].z,px=p.x-v[0].x,pz=p.z-v[0].z,den=ax*bz-az*bx;
   double u=(px*bz-pz*bx)/den,w=(ax*pz-az*px)/den;if(u<-.0001||w<-.0001||u+w>1.0001)continue;
   double y=v[0].y+(v[1].y-v[0].y)*u+(v[2].y-v[0].y)*w;
   if(y>p.y+(authoredRoadsideSupport()?12.:faces[i].raisedVerge?(suzukaSupport?64.0:2.0):1.0)||y<p.y-(authoredRoadsideSupport()?12.:6.)||y<highest)continue;
   double r=v[0].r+(v[1].r-v[0].r)*u+(v[2].r-v[0].r)*w,g=v[0].g+(v[1].g-v[0].g)*u+(v[2].g-v[0].g)*w,b=v[0].b+(v[1].b-v[0].b)*u+(v[2].b-v[0].b)*w;
   GroundKind kind=g>r*1.12&&g>b*1.15?GroundKind::Grass:r>g*1.04&&r>b*1.12?GroundKind::Soil:GroundKind::Paved;
   out={faces[i].bakedGroundKind.value_or(kind),y,true};highest=y;
  }
  // The native road renderer overlays a banked grass verge above Terrain.
  // Emit above that visible surface rather than underneath the authoring ground.
  if(nativeVerge&&!beginnerRoadsideSupport&&out.kind==GroundKind::Grass&&!t.bridge(s)&&std::abs(d)>=t.widthAt(s)*7.7/14&&std::abs(d)<=t.widthAt(s)*17/14)
   out.height=std::max(out.height,p.y-.18);
  return out;
 }
 // Course 2 has a native verge over the authored desert. Reconnect its
 // outside edge to the authored ground under the road shoulder.
 Vec desertVergePoint(const Track&t,double s,int side,double v)const{
  double u=t.pitEntryAlong(s);
  double entry=clamp((-130-u)/30,0,1),exit=clamp((u-310)/30,0,1);
  double blend=side<0||!Track::intermediatePitLane?1:std::max(entry,exit);
  blend=blend*blend*(3-2*blend);
  double nominal=7.7+v*(9.3-7.0*blend);
  double d=side*nominal*t.widthAt(s)/14;
  Vec point=t.position(s,d);
  double nativeHeight=point.y+.02-.20*(nominal-7.7)/9.3;
  double oldHeight=point.y+.02-.20*v;
  if(v<=0||blend<=0){point.y=oldHeight;return point;}
  auto earth=sample(t,s,d);
  // Keep the curb seam pinned. Outside it, prevent the sand from piercing
  // the grass, then land the outer edge slightly inside the ground.
  double height=nativeHeight;
  if(earth.authored){
   double innerSupport=earth.height+.10;
   double settle=clamp((v-.55)/.45,0,1);
   settle=settle*settle*(3-2*settle);
   height=std::max(height,innerSupport)*(1-settle)+(earth.height-.015)*settle;
  }
  point.y=oldHeight+(height-oldHeight)*blend;
  return point;
 }
};
}
