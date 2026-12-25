#pragma once
#include "GroundSurface.h"
#include "PitSurface.h"
#include <map>
#include <functional>
namespace apex {
// APEX scenery adapter. The actual collision envelope remains authoritative.
// Fill unrepresented limits; do not invent a second, narrower driving corridor.
struct CourseBoundarySafety {
 enum Style {Steel,Panel,Concrete,Tyres};
 struct Section {double s=0,end=0;int side=0;Style style=Steel;Vec a,b;};
 std::vector<Section> sections;std::vector<SceneTriangle> triangles;
 // The rail and posts stay visible at every distance. Their small fittings
 // and underside do not need to be drawn beyond the close view.
 std::vector<size_t> nearTriangles;
 std::vector<bool> hiddenTriangles;
 bool authoredGuardrails=false;
 static Vec cross(Vec a,Vec b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
 static double dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
 static bool beginnerBarrierName(const std::string& name){
  return name.starts_with("APEX_AUTHORED_GUARDRAIL_")||name=="APEX_BEGINNER_GRANDSTAND_STEPPED_CONCRETE"
      ||name=="APEX_BOUNDARY_SAFETY_TYRE_BARRIER"||name=="COURSE_CONTINUOUS_OUTER_TYRE_ROW"
      ||name=="APEX_LAKESIDE_MESH"||name=="APEX_LAKESIDE_WEST_MESH"||name=="APEX_VISIBLE_INNER_COURSE_WALL";
 }
 static bool desertDamBarrierName(const std::string& name){
  return name=="APEX_DAM_CREST_PARAPETS"||name=="APEX_DAM_GUARD_TRANSITIONS";
 }
 struct Existing {
  std::vector<SceneTriangle> faces;std::vector<bool> tyres,steel;
  std::map<std::pair<int,int>,std::vector<size_t>> cells;
  explicit Existing(const CourseScene&scene,const std::vector<bool>&hidden,int authoredKind=-1){
   for(auto&t:scene.triangles){
    if(!hidden.empty()&&hidden[size_t(&t-scene.triangles.data())])continue;
    std::string n=scene.names[t.object];
    if(authoredKind==4&&n!="KAZE_SAFETY_WALL"&&n!="KAZE_BRIDGE_RAIL")continue;
    if(authoredKind==6&&n!="ARMCO"&&n!="WIRE_MESH"&&n!="CONCRETE_WALL"
        &&n!="FENCE_POST"&&n!="FENCE_WIRE"&&n!="CHICANE_PARK_TYRES")continue;
    if(authoredKind==0&&!beginnerBarrierName(n))continue;
    if(authoredKind==1&&!desertDamBarrierName(n))continue;
    for(auto&c:n)c=char(std::toupper(static_cast<unsigned char>(c)));
    if(n.find("SHADOW")!=std::string::npos)continue;
    bool tyre=n.find("TYRE")!=std::string::npos||n.find("TIRE")!=std::string::npos;
    if(authoredKind<0&&!tyre&&n.find("WALL")==std::string::npos&&n.find("GUARD") ==std::string::npos&&n.find("RAIL")==std::string::npos&&n.find("BARRIER")==std::string::npos&&n.find("BORE")==std::string::npos&&n.find("BUILDING")==std::string::npos)continue;
    auto&a=t.vertices[0];auto&b=t.vertices[1];auto&c=t.vertices[2];Vec normal=cross({b.x-a.x,b.y-a.y,b.z-a.z},{c.x-a.x,c.y-a.y,c.z-a.z});double magnitude=std::sqrt(dot(normal,normal));
    // The shipped tyre stacks are made of shallow bevels, not vertical faces.
    if(magnitude<1e-8||std::abs(normal.y)>(authoredKind==0&&tyre?.96:.86)*magnitude)continue;
    int x0=int(std::floor(std::min({a.x,b.x,c.x})/8)),x1=int(std::floor(std::max({a.x,b.x,c.x})/8));
    int z0=int(std::floor(std::min({a.z,b.z,c.z})/8)),z1=int(std::floor(std::max({a.z,b.z,c.z})/8));
    size_t index=faces.size();faces.push_back(t);tyres.push_back(tyre);
    steel.push_back(n=="ARMCO"||n=="KAZE_BRIDGE_RAIL"||n.find("MESH")!=std::string::npos||n=="APEX_DAM_GUARD_TRANSITIONS"||(n.starts_with("APEX_AUTHORED_GUARDRAIL_")&&!tyre&&n.find("CONCRETE")==std::string::npos));
    for(int x=x0;x<=x1;x++)for(int z=z0;z<=z1;z++)cells[{x,z}].push_back(index);
   }
  }
  bool represents(Vec ground,Vec outward)const{
   // Ray/triangle test at two body heights. A post alone cannot hide a long gap.
   // Tyre walls have a recessed, polygonal edge; accept up to 1.4m outboard.
   for(double height:{.22,.55,.85}){
    Vec origin=ground+Vec{0,height,0}-outward*.45;
    int cx=int(std::floor(ground.x/8)),cz=int(std::floor(ground.z/8));
    for(int x=cx-1;x<=cx+1;x++)for(int z=cz-1;z<=cz+1;z++){
     auto it=cells.find({x,z});if(it==cells.end())continue;
     for(auto i:it->second){const auto&v=faces[i].vertices;Vec a{v[0].x,v[0].y,v[0].z},e1{v[1].x-v[0].x,v[1].y-v[0].y,v[1].z-v[0].z},e2{v[2].x-v[0].x,v[2].y-v[0].y,v[2].z-v[0].z};
      Vec h=cross(outward,e2);double det=dot(e1,h);if(std::abs(det)<1e-10)continue;
      Vec delta=origin-a;double u=dot(delta,h)/det;if(u<-.00001||u>1.00001)continue;
      Vec q=cross(delta,e1);double b=dot(outward,q)/det;if(b<-.00001||u+b>1.00001)continue;
      double d=dot(e2,q)/det;if(d>=0&&d<=(tyres[i]?1.85:1.05))return true;
     }
    }
   }return false;
  }
 };
 static void configureBeginnerBarriers(const Track&t,const CourseScene&scene,const GroundSurfaceMap&ground){
  configureAuthoredBarriers(t,scene,ground,Track::beginnerBarrierFaces);
 }
 static void configureDesertDamBarriers(const Track&t,const CourseScene&scene,const GroundSurfaceMap&ground){
  configureAuthoredBarriers(t,scene,ground,Track::desertDamBarrierFaces);
 }
 static void configureAuthoredBarriers(const Track&t,const CourseScene&scene,const GroundSurfaceMap&ground,
                                       std::vector<std::array<Track::BarrierFace,2>>& result){
  result.clear();
  const Existing barriers(scene,{},t.kind);
  if(barriers.faces.empty())return;
  size_t count=size_t(std::ceil(t.size/.25));
  std::vector<std::array<Track::BarrierFace,2>> edges(count);
  for(size_t i=0;i<count;i++)for(int side:{-1,1}){
   double s=t.size*i/count;
   auto road=t.at(s);
   Vec right{side*std::cos(road.yaw),0,-side*std::sin(road.yaw)};
   Vec forward{std::sin(road.yaw),0,std::cos(road.yaw)};
   double inner=t.driveEdge(s,side)-.05,outer=std::max(inner+7,t.boundaryEdge(s,side)+12);
   Vec start=road.p+right*inner,end=road.p+right*outer;
   double closest=outer;
   bool tyre=false,steel=false;
   for(int x=int(std::floor(std::min(start.x,end.x)/8));x<=int(std::floor(std::max(start.x,end.x)/8));x++)
    for(int z=int(std::floor(std::min(start.z,end.z)/8));z<=int(std::floor(std::max(start.z,end.z)/8));z++){
     auto cell=barriers.cells.find({x,z});if(cell==barriers.cells.end())continue;
     for(auto index:cell->second){
      const auto& v=barriers.faces[index].vertices;
      std::array<Vec,3> points;
      std::array<double,3> along;
      for(int j=0;j<3;j++){points[j]=Vec{v[j].x,v[j].y,v[j].z}-road.p;along[j]=dot(points[j],forward);}
      if(*std::min_element(along.begin(),along.end())>0||*std::max_element(along.begin(),along.end())<0)continue;
      // Intersect the mesh with the cross-section. Check the face against
      // local ground, since the verge can sit above or below the asphalt.
      double low=1e9,high=-1e9,nearD=outer,farD=0;
      for(int j=0;j<3;j++){
       int k=(j+1)%3;
       if((along[j]<0)==(along[k]<0)&&along[j]!=0&&along[k]!=0)continue;
       double span=along[j]-along[k];
       Vec hit=points[j]+(points[k]-points[j])*(std::abs(span)>1e-9?along[j]/span:0.);
       double d=dot(hit,right);if(d<inner||d>=closest)continue;
       Vec at=t.position(s,side*d);
       double height=road.p.y+hit.y-ground.roadsideHeight(at,at.y);
       // The dam ends descend to the adjacent ground, while the parapet
       // rises above the banked road. Both belong to the same boundary.
       double minimumHeight=t.kind==1&&barriers.steel[index]?-.45:.12;
       double maximumHeight=t.kind==1?1.6:1.45;
       low=std::min(low,height);high=std::max(high,height);
       nearD=std::min(nearD,d);farD=std::max(farD,d);
       if(height>=minimumHeight&&height<=maximumHeight){closest=d;tyre=barriers.tyres[index];steel=barriers.steel[index];}
      }
      // A tall vertical mesh can straddle the entire car without an edge at body height.
      if(low<.12&&high>1.45&&farD-nearD<.25&&nearD<closest){
       closest=nearD;tyre=barriers.tyres[index];steel=barriers.steel[index];
      }
     }
    }
   if(t.kind==4&&closest>t.boundaryEdge(s,side)+.5)continue;
   if(closest<outer)edges[i][side>0]={closest,tyre,steel};
  }
  // Ignore the small spaces between adjacent stacks. The tyre wall must
  // remain solid there, but actual openings at the ends stay open.
  for(int side=0;side<2;side++){
   size_t previous=0;while(previous<count&&!edges[previous][side].distance)previous++;
   if(previous==count)continue;
   size_t first=previous;
   for(size_t i=first+1;i<=first+count;i++){
    auto& next=edges[i%count][side];
    if(next.distance==0)continue;
    auto a=edges[previous%count][side];
    if(a.tyre==next.tyre&&i-previous>1&&(i-previous)*t.size/count<=(a.tyre?2.:.76)
        &&std::abs(a.distance-next.distance)<1.5){
     for(size_t j=previous+1;j<i;j++)
      edges[j%count][side]={a.distance+(next.distance-a.distance)*(j-previous)/(i-previous),a.tyre,a.steel};
    }
    previous=i;
   }
  }
  result=std::move(edges);
 }
 static Vec base(const Track&t,const GroundSurfaceMap&ground,double s,int side,double extra=0){
  double edge=t.boundaryEdge(s,side);Vec p=t.position(s,side*(edge+extra));
  // Match the car's real support adapter, not a low decorative terrain plane.
  if(!t.bridge(s)&&(t.kind==0||t.kind==2)&&ground.authoredRoadsideSupport())p.y=ground.roadsideHeight(p,p.y);
  else if(!t.bridge(s)&&t.kind==2&&ground.suzukaSupport)p.y=ground.raisedHeight(p);
  if(t.kind==2&&side>0&&t.pitEdge(s)>t.widthAt(s)/2+.05){double y;if(pitSurfaces[t.kind].height(p,y))p.y=y-.055;}
  return p;
 }
 // The rail follows a continuous height profile; the individual posts reach
 // the actual terrain independently. Do not make its top zigzag at every
 // low-poly triangle edge. XZ stays on the collision boundary.
 struct RailProfile {
  std::array<std::vector<double>,2> heights;
  double step=1;
  RailProfile(const Track&t,const GroundSurfaceMap&ground){
   if(!((t.kind==2&&ground.intermediateRoadsideSupport)||(t.kind==0&&ground.beginnerRoadsideSupport)))return;
   int count=int(std::ceil(t.size));step=t.size/count;
   for(int side:{-1,1}){auto&h=heights[side>0];h.resize(count);std::vector<double>raw(count);
    for(int i=0;i<count;i++){
     double s=i*step;raw[i]=base(t,ground,s,side).y;
     // Beginner bank skirts can descend below the road into decorative terrain.
     // Keep the beam at least at road-centre elevation; extend posts to ground.
     if(t.kind==0){double raised=std::max(raw[i],t.at(s).p.y);raw[i]=raised+(raw[i]-raised)*t.beginnerInnerGuardWeight(s,side);}
     // At an abutment the verge can be below the elevated approach. Continue
     // the deck-height rail, with posts down to earth, rather than dipping it
     // below the road and leaving an invisible collision edge.
     if(t.bridge(s)||t.bridge(s-24)||t.bridge(s+24))raw[i]=std::max(raw[i],t.position(s,side*t.boundaryEdge(s,side)).y);
    }
    // Reject a single narrow overlapping terrain sliver before smoothing.
    auto filtered=raw;for(int i=0;i<count;i++){std::array<double,7>a;for(int j=-3;j<=3;j++)a[j+3]=raw[(i+j+count)%count];std::sort(a.begin(),a.end());filtered[i]=a[3];}
    for(int i=0;i<count;i++){
     double mean=0,weight=0;
     for(int j=-10;j<=10;j++){int k=(i+j+count)%count;double w=11-std::abs(j);mean+=filtered[k]*w;weight+=w;}
     h[i]=mean/weight;
    }
    // A bridge abutment must not create an instantaneous vertical rail.
    // Ease the height through each abutment instead of subdividing the step.
    for(int pass=0;pass<80;pass++)for(int k=0;k<count;k++){
     int i=pass%2?k:count-k-1,prev=(i+count-1)%count,next=(i+1)%count;
     double curvature=.012*step*step;
     h[i]=clamp(h[i],(h[prev]+h[next])*.5-curvature*.5,(h[prev]+h[next])*.5+curvature*.5);
    }
   }
  }
  Vec at(const Track&t,const GroundSurfaceMap&ground,double s,int side)const{
   Vec p=base(t,ground,s,side);const auto&h=heights[side>0];if(h.empty())return p;
   double at=std::fmod(s+t.size*100,t.size)/step;int i=int(at),n=int(h.size());double u=at-i;
   double a=h[(i+n-1)%n],b=h[i],c=h[(i+1)%n],d=h[(i+2)%n];
   p.y=b+.5*u*(c-a+u*(2*a-5*b+4*c-d+u*(3*(b-c)+d-a)));
   return p;
  }
 };
 void quad(Vec a,Vec b,Vec c,Vec d,std::array<float,3> color,int material){
  auto add=[&](Vec x,Vec y,Vec z){SceneTriangle t;t.object=uint32_t(material);for(int i=0;i<3;i++){Vec p=i==0?x:i==1?y:z;t.vertices[i]={float(p.x),float(p.y),float(p.z),color[0],color[1],color[2],1};}triangles.push_back(t);};add(a,b,c);add(a,c,d);
 }
 void box(Vec p,Vec forward,Vec right,double length,double width,double height,std::array<float,3> color,int material){
  Vec a=p-forward*(length/2)-right*(width/2),b=a+forward*length,c=b+right*width,d=a+right*width,h{0,height,0};
  quad(a,b,b+h,a+h,color,material);quad(b,c,c+h,b+h,color,material);quad(c,d,d+h,c+h,color,material);quad(d,a,a+h,d+h,color,material);quad(a+h,b+h,c+h,d+h,color,material);quad(d,c,b,a,color,material);
 }
 size_t rearStacks=0;
 void prepare(const Track&t,const CourseScene&scene,const GroundSurfaceMap&ground){
  authoredGuardrails=t.kind==0&&std::any_of(scene.triangles.begin(),scene.triangles.end(),[&](const auto& triangle){
   return scene.names[triangle.object].starts_with("APEX_AUTHORED_GUARDRAIL_");
  });
  rearStacks=0;sections.clear();triangles.clear();nearTriangles.clear();hiddenTriangles.assign(scene.triangles.size(),false);if(!scene.present)return;
  if(t.kind==6&&!Track::authored[6].limits.empty()){authoredGuardrails=true;return;}
  auto markNear=[&](size_t first){for(;first<triangles.size();++first)nearTriangles.push_back(first);};
  // One barrier family per interval. Reuse an original tyre's geometry as the
  // template, then place whole three-tyre stacks at the actual collision edge.
  // The preceding aggregate tyre object is hidden, never drawn behind steel.
  std::vector<SceneTriangle> candidates,tyreTemplate;Vec seed;bool haveSeed=false;
  auto tyreName=[](const std::string&n){return n.find("TYRE_CUSHION_BARRIER")!=std::string::npos;};
  for(size_t i=0;i<scene.triangles.size();i++)if(tyreName(scene.names[scene.triangles[i].object])){
   hiddenTriangles[i]=true;const auto&tr=scene.triangles[i];if(!haveSeed){seed={tr.vertices[0].x,tr.vertices[0].y,tr.vertices[0].z};haveSeed=true;}
   bool nearby=false;for(auto&v:tr.vertices)nearby|=std::abs(v.x-seed.x)<4&&std::abs(v.z-seed.z)<4&&std::abs(v.y-seed.y)<.45;if(nearby)candidates.push_back(tr);
  }
  using Key=std::array<int,3>;auto key=[](const SceneVertex&v){return Key{int(std::round(v.x*10000)),int(std::round(v.y*10000)),int(std::round(v.z*10000))};};
  std::map<Key,std::vector<size_t>> neighbours;for(size_t i=0;i<candidates.size();i++)for(auto&v:candidates[i].vertices)neighbours[key(v)].push_back(i);
  if(!candidates.empty()){std::vector<bool>visited(candidates.size());std::vector<size_t>queue{0};visited[0]=true;for(size_t n=0;n<queue.size();n++)for(auto&v:candidates[queue[n]].vertices)for(auto i:neighbours[key(v)])if(!visited[i]){visited[i]=true;queue.push_back(i);}for(auto i:queue)tyreTemplate.push_back(candidates[i]);}
  Vec lo{1e9,1e9,1e9},hi{-1e9,-1e9,-1e9};for(auto&tr:tyreTemplate)for(auto&v:tr.vertices){lo.x=std::min(lo.x,double(v.x));lo.y=std::min(lo.y,double(v.y));lo.z=std::min(lo.z,double(v.z));hi.x=std::max(hi.x,double(v.x));hi.y=std::max(hi.y,double(v.y));hi.z=std::max(hi.z,double(v.z));}
  double radius=haveSeed?std::max(hi.x-lo.x,hi.z-lo.z)*.5:1.,tyreHeight=haveSeed?hi.y-lo.y:.26;
  Vec templateCentre{(lo.x+hi.x)/2,lo.y,(lo.z+hi.z)/2};
  for(auto&tr:tyreTemplate)for(auto&v:tr.vertices){v.x-=float(templateCentre.x);v.y-=float(templateCentre.y);v.z-=float(templateCentre.z);}
  bool simpleTyre=tyreTemplate.size()>32;
  if(simpleTyre){
   // Match the existing dimensions with the same 32-triangle budget used by
   // the other courses. A shaded depressed cap suggests the central opening.
   tyreTemplate.clear();
   auto add=[&](Vec a,Vec b,Vec c,bool centre){SceneTriangle tri;for(int j=0;j<3;j++){auto p=j==0?a:j==1?b:c;float shade=centre&&j==0?.48f:1;tri.vertices[j]={float(p.x),float(p.y),float(p.z),shade,shade,shade,1};}tyreTemplate.push_back(tri);};
   for(int j=0;j<8;j++){double a=j*2*pi/8,b=(j+1)*2*pi/8;Vec loA{radius*std::cos(a),.02,radius*std::sin(a)},loB{radius*std::cos(b),.02,radius*std::sin(b)},hiA=loA+Vec{0,tyreHeight-.04,0},hiB=loB+Vec{0,tyreHeight-.04,0};add(loA,loB,hiB,false);add(loA,hiB,hiA,false);add({0,tyreHeight*.82,0},hiA,hiB,true);add({0,.02,0},loB,loA,false);}
  }
  // Remove a preceding steel/panel section only where it duplicates the tyre
  // interval. Buildings, pit dividers and bridge structures are not targets.
  for(size_t i=0;i<scene.triangles.size();i++){
   const auto&name=scene.names[scene.triangles[i].object];
   if(t.kind==1&&Track::intermediatePitLane&&name=="APEX196_PIT_OUTER_RAIL"){
    hiddenTriangles[i]=true;continue;
   }
   // Beginner: replace the entire old hand-fitted inner rail, not fragments.
   // Its terrain-following wiggles sit behind the authoritative boundary rail.
   if(t.kind==0&&(name=="APEX_VISIBLE_INNER_COURSE_WALL"||name=="APEX170_PIT_ENTRY_OUTER_RAIL")){hiddenTriangles[i]=true;continue;}
   if(name!="APEX_VISIBLE_INNER_COURSE_WALL"&&name!="APEX_BANKED_STONE_RETAINING_WALL"&&name!="SUZUKA | continuous curved cliff guardrail")continue;
   // Replace the preceding hand-fitted cliff rail as one family. Keeping
   // fragments of it makes a second, wavy rail inside the fitted shoulder.
   if(t.kind==2&&ground.intermediateRoadsideSupport&&name=="SUZUKA | continuous curved cliff guardrail"){hiddenTriangles[i]=true;continue;}
   Vec p{};for(auto&v:scene.triangles[i].vertices)p=p+Vec{v.x,v.y,v.z}*(1./3);double best=1e30,along=0;
   for(size_t n=0;n<t.points.size();n++){auto&q=t.points[n];double d=(p.x-q.p.x)*(p.x-q.p.x)+(p.z-q.p.z)*(p.z-q.p.z);if(d<best){best=d;along=n*t.step;}}
   auto q=t.at(along);along+=(p.x-q.p.x)*std::sin(q.yaw)+(p.z-q.p.z)*std::cos(q.yaw);q=t.at(along);double d=(p.x-q.p.x)*std::cos(q.yaw)-(p.z-q.p.z)*std::sin(q.yaw);int side=d<0?-1:1;
   bool inSand=t.kind==2&&t.sandProfile(along,side,true)>.999&&std::abs(d)>t.widthAt(along)/2+2&&std::abs(d)<t.boundaryEdge(along,side)+7;
   if(!tyreTemplate.empty()&&t.tyreCushion(along,side)&&(inSand||std::abs(std::abs(d)-t.boundaryEdge(along,side))<7))hiddenTriangles[i]=true;
  }
  Existing existing(scene,hiddenTriangles);
  bool bridgeBalustrade=t.kind==2&&std::find(scene.names.begin(),scene.names.end(),"SUZUKA_BRIDGE_BALUSTRADE_RAIL_-1")!=scene.names.end()&&std::find(scene.names.begin(),scene.names.end(),"SUZUKA_BRIDGE_BALUSTRADE_RAIL_1")!=scene.names.end();
  RailProfile railProfile(t,ground);
  auto pathBase=[&](double s,int side,bool tyre){return tyre?base(t,ground,s,side):railProfile.at(t,ground,s,side);};
  auto tyreSupported=[&](double s,int side){
   if(t.kind!=2||!ground.intermediateRoadsideSupport)return true;
   // A tyre stack needs a full footprint, not one point on the lip of a cliff.
   // Use a supported steel rail on narrow/steep verges instead of floating tyres.
   if(t.boundaryEdge(s,side)<t.widthAt(s)/2+3)return false;
   for(double along:{s-2,s,s+2}){Vec centre=base(t,ground,along,side,radius);std::array<double,8>h;double mean=0,sx=0,sz=0;
    for(int j=0;j<8;j++){double a=j*2*pi/8;Vec p=centre+Vec{radius*std::cos(a),0,radius*std::sin(a)};h[j]=ground.roadsideHeight(p,centre.y);mean+=h[j]/8;sx+=h[j]*std::cos(a)/(4*radius);sz+=h[j]*std::sin(a)/(4*radius);}
    bool seam=t.sandProfile(s,side,true)>.999;
    if(std::hypot(sx,sz)>(seam?.65:.5))return false;
    double lo=1e30,hi=-1e30;for(int j=0;j<8;j++){double a=j*2*pi/8,residual=h[j]-mean-sx*radius*std::cos(a)-sz*radius*std::sin(a);lo=std::min(lo,residual);hi=std::max(hi,residual);}
    if(hi-lo>(seam?.30:.065))return false;
   }return true;
  };
  std::vector<const SceneTriangle*> decks;
  for(auto&tri:scene.triangles)if(scene.names[tri.object]=="SOLID_BRIDGE_DECK_CONTINUOUS")decks.push_back(&tri);
  auto postFloor=[&](Vec p,double s,int side){
   double h=ground.roadsideHeight(p,base(t,ground,s,side).y);
   // Decks are support only for their own bridge. Putting them in the general
   // terrain lookup makes guards on the lower crossing jump to the upper level.
   if(t.bridge(s)){double deck=-1e30;for(auto*tri:decks){const auto&v=tri->vertices;
    double ax=v[1].x-v[0].x,az=v[1].z-v[0].z,bx=v[2].x-v[0].x,bz=v[2].z-v[0].z,den=ax*bz-az*bx;if(std::abs(den)<1e-8)continue;
    double dx=p.x-v[0].x,dz=p.z-v[0].z,u=(dx*bz-dz*bx)/den,w=(ax*dz-az*dx)/den;if(u<-.00001||w<-.00001||u+w>1.00001)continue;
    double y=v[0].y+(v[1].y-v[0].y)*u+(v[2].y-v[0].y)*w;if(std::abs(y-p.y)<2)deck=std::max(deck,y);
   }if(deck>-1e29)h=deck;}
   return h;
  };
  int count=int(std::ceil(t.size/2.));double step=t.size/count;
  for(int side:{-1,1})for(int i=0;i<count;i++){
   double s=i*step,end=(i+1)*step,mid=(s+end)/2;Vec centre=base(t,ground,mid,side),outward{side*std::cos(t.at(mid).yaw),0,-side*std::sin(t.at(mid).yaw)};
   // Generated roads already render their native steel rail. Authored roads
   // return before that renderer; coverage must then come from visible meshes.
   bool native=!scene.includesRoad()&&t.guardrail(mid,side);
   // An open bridge balustrade has gaps between its vertical pickets; those
   // gaps are intentional, not missing scenery to fill with roadside W beam.
   if(bridgeBalustrade&&t.bridge(mid))continue;
   bool tyre=!tyreTemplate.empty()&&t.tyreCushion(mid,side)&&!t.bridge(mid)&&tyreSupported(mid,side);
   if((authoredGuardrails||t.kind==1)&&t.authoredBarrier(mid,side).distance>0)continue;
   // Preserve the pit access and open grass verges; fill only missing hard
   // boundaries using the same coordinates as the contact solver.
   if(authoredGuardrails&&!tyre&&!t.boundaryHasBarrier(mid,side))continue;
   if(!tyre&&(native||existing.represents(centre,outward)))continue;
   // The bore itself is the visible boundary. Never plant rails inside it.
   if(t.tunnel(mid))continue;
   double u=t.pitEntryAlong(mid);bool facility=side==t.pitSide()&&u> -220&&u<350&&t.pitEdge(mid)>t.widthAt(mid)/2+.05;
   bool standFront=t.kind==2&&side<0&&(mid>5510||mid<310);
   // Course 3 retains its runoff contact limits and uses steel along them.
   const bool drawTyres=tyre&&t.kind!=2;
   Style style=drawTyres?Tyres:(facility||standFront)?Concrete:t.kind==1?Panel:t.kind==4?Concrete:Steel;
   Vec a=pathBase(s,side,drawTyres),b=pathBase(end,side,drawTyres);sections.push_back({s,end,side,style,a,b});
  }
  // Keep real facility/bridge corners sharp instead of drawing an artificial
  // diagonal through a driveable apron. Resolve a step to at most 2cm along.
  auto coarse=std::move(sections);sections.clear();
  std::function<void(Section,int)> split=[&](Section part,int depth){
   double middle=(part.s+part.end)/2;Vec mid=pathBase(middle,part.side,part.style==Tyres),delta=mid-(part.a+part.b)*.5;
   if(t.tunnel(middle)||(t.kind==1&&t.authoredBarrier(middle,part.side).distance>0))return;
   if(depth<8&&part.end-part.s>.02&&(std::abs(t.boundaryEdge(part.s,part.side)-t.boundaryEdge(part.end,part.side))>1.8||dot(delta,delta)>.08*.08)){
    auto next=part;next.s=middle;next.a=mid;part.end=middle;part.b=mid;split(part,depth+1);split(next,depth+1);
   }else sections.push_back(part);
  };for(auto part:coarse)split(part,0);
  // Merge nearly collinear pieces. Preserve bends/height changes within 4cm;
  // straight spans use at most 12m without redundant profile triangles.
  auto dense=std::move(sections);sections.clear();
  for(size_t i=0;i<dense.size();){
   size_t last=i;
   for(size_t j=i+1;j<dense.size()&&dense[j].side==dense[i].side&&dense[j].style==dense[i].style&&dense[j].end-dense[i].s<=12.01;j++){
    if(std::abs(dense[j-1].end-dense[j].s)>.001)break;
    Vec a=dense[i].a,b=dense[j].b,d=b-a;double denominator=dot(d,d);bool close=denominator>1e-8;
    for(size_t n=i;n<j&&close;n++){double u=clamp(dot(dense[n].b-a,d)/denominator,0,1);Vec error=dense[n].b-(a+d*u);close=dot(error,error)<.04*.04;}
    if(!close)break;last=j;
   }
   auto part=dense[i];part.end=dense[last].end;part.b=dense[last].b;sections.push_back(part);i=last+1;
  }
  auto rightAt=[&](double at,int side){double span=t.kind==2?1.:.10;Vec a=base(t,ground,at-span,side),b=base(t,ground,at+span,side),d=b-a;double norm=std::hypot(d.x,d.z);return norm>.001?Vec{side*d.z/norm,0,-side*d.x/norm}:Vec{side*std::cos(t.at(at).yaw),0,-side*std::sin(t.at(at).yaw)};};
  // Space stacks by actual world arc length. Uniform track-s spacing leaves
  // gaps where a runoff edge sweeps laterally or turns into a retaining corner.
  for(size_t i=0;i<sections.size();){
   if(sections[i].style!=Tyres){i++;continue;}size_t last=i;while(last+1<sections.size()&&sections[last+1].style==Tyres&&sections[last+1].side==sections[i].side&&std::abs(sections[last].end-sections[last+1].s)<.001)last++;
   int side=sections[i].side;double start=sections[i].s,end=sections[last].end;std::vector<Vec>path;std::vector<double>dist,along;
   int steps=std::max(1,int(std::ceil((end-start)/.5)));for(int j=0;j<=steps;j++){double at=start+(end-start)*j/steps;Vec p=base(t,ground,at,side,radius);double length=path.empty()?0:dist.back()+std::hypot(p.x-path.back().x,p.z-path.back().z);path.push_back(p);dist.push_back(length);along.push_back(at);}
   double total=dist.back();int stacks=std::max(1,int(std::ceil(total/(radius*1.96))));size_t cursor=1;
   for(int stack=0;stack<stacks;stack++){double atDistance=total*(stack+.5)/stacks;while(cursor+1<dist.size()&&dist[cursor]<atDistance)cursor++;double f=clamp((atDistance-dist[cursor-1])/std::max(1e-8,dist[cursor]-dist[cursor-1]),0,1);Vec centre=path[cursor-1]*(1-f)+path[cursor]*f;double at=along[cursor-1]*(1-f)+along[cursor]*f;
    // The desert fence and the runoff wall share the same contact line.
    // Omit the tyre shell entirely when the post line is in front of its centre.
    if(t.kind==1&&Track::intermediateDesert&&t.fencePanel(int(std::floor((at-Track::fenceStart)/4)))){
     auto road=t.at(at);
     double offset=side*dot(centre-road.p,{std::cos(road.yaw),0,-std::sin(road.yaw)});
     if(offset>=Track::fenceOffset){++rearStacks;continue;}
    }
    Vec xAxis{1,0,0},yAxis{0,1,0},zAxis{0,0,1};bool fitted=t.kind==2&&ground.intermediateRoadsideSupport;
    double bottom=simpleTyre?.02:0;
    if(fitted){
     // Interpolating a height between two probes can bridge a terrain crease.
     // Query each actual stack, then seat its rigid footprint on the slope.
     centre.y=ground.roadsideHeight(centre,base(t,ground,at,side,radius).y);
     double xx=0,zz=0,xh=0,zh=0;
     for(int j=0;j<8;j++){double a=j*2*pi/8,dx=radius*std::cos(a),dz=radius*std::sin(a);Vec q=centre+Vec{dx,0,dz};double h=ground.roadsideHeight(q,centre.y)-centre.y;xx+=dx*dx;zz+=dz*dz;xh+=dx*h;zh+=dz*h;}
     double sx=xh/std::max(xx,1e-9),sz=zh/std::max(zz,1e-9),slope=std::hypot(sx,sz);if(slope>.55){sx*=.55/slope;sz*=.55/slope;}
     yAxis={-sx,1,-sz};yAxis=yAxis*(1/std::sqrt(dot(yAxis,yAxis)));xAxis={1,sx,0};xAxis=xAxis*(1/std::sqrt(dot(xAxis,xAxis)));zAxis=cross(xAxis,yAxis);
     double lift=0;
     for(int j=0;j<8;j++){double a=j*2*pi/8;Vec q=centre+xAxis*(radius*std::cos(a))+zAxis*(radius*std::sin(a));lift=std::max(lift,ground.roadsideHeight(q,centre.y)-q.y);}
     centre.y+=lift+.012;
    }
    std::array<float,3>paint=int(at/7)%3==0?std::array<float,3>{.075f,.085f,.095f}:int(at/7)%2?std::array<float,3>{.70f,.075f,.045f}:std::array<float,3>{.87f,.88f,.80f};
#if defined(APEX_IOS) || defined(_WIN32)
    if(t.kind==1){
     // One continuous shell for all three tiers of rubber. The cap fan
     // starts at the axle so the renderer can recover radial coordinates.
     auto addStackFace=[&](Vec a,Vec b,Vec c){
      SceneTriangle face{};face.object=Tyres;
      int k=0;for(Vec p:{a,b,c})face.vertices[k++]={float(p.x),float(p.y),float(p.z),paint[0],paint[1],paint[2],1.f};
      triangles.push_back(face);
     };
     const double height=3*tyreHeight+.09;
     auto rim=[&](int j,double y){double a=j*2*pi/16;return centre+Vec{radius*std::cos(a),y,-radius*std::sin(a)};};
     // Probe the merged sand, keeping the original XZ collision envelope.
     auto sand=[&](Vec p){
      auto cell=ground.cells.find(GroundSurfaceMap::key(int(std::floor(p.x/32)),int(std::floor(p.z/32))));
      double y=-1e30;
      if(cell!=ground.cells.end())for(auto idx:cell->second)
       y=ground.roadsideFaceHeight(idx,p,centre.y,y);
      return y>-1e29?y:centre.y;
     };
     centre.y=sand(centre);
     std::array<Vec,16> feet;
     for(int j=0;j<16;j++){feet[j]=rim(j,0);feet[j].y=sand(feet[j])-.04;}
     // Keep the top visible where the inner shoulder rises behind a stack.
     double crownBase=centre.y;
     for(Vec p:feet)crownBase=std::max(crownBase,p.y+.04-height*.25);
     double raised=std::min(crownBase,centre.y+.60);
     // Seat the chord even where a terrain crease crosses its middle.
     for(int j=0;j<16;j++){
      Vec& a=feet[j];Vec& b=feet[(j+1)%16];
      double gap=0;
      for(int k=1;k<8;k++){
       Vec q=a+(b-a)*(k/8.);
       gap=std::max(gap,q.y-sand(q)+.025);
      }
      a.y-=gap;b.y-=gap;
     }
     centre.y=raised;
     for(int j=0;j<16;j++){
      Vec a=feet[j],b=feet[(j+1)%16],c=rim((j+1)%16,height),d=rim(j,height);
      a.y=std::min(a.y,c.y-.05);b.y=std::min(b.y,c.y-.05);
      addStackFace(a,b,c);addStackFace(a,c,d);
      addStackFace(centre+Vec{0,height,0},d,c);
     }
     continue;
    }
#endif
    for(int layer=0;layer<3;layer++)for(auto proto:tyreTemplate){proto.object=Tyres;for(auto&v:proto.vertices){float shade=simpleTyre?v.r:1;
     if(fitted){Vec q=centre+xAxis*v.x+yAxis*(v.y-bottom+layer*(tyreHeight+.035))+zAxis*v.z;v.x=float(q.x);v.y=float(q.y);v.z=float(q.z);}
     else{v.x+=float(centre.x);v.y+=float(centre.y+.02+layer*(tyreHeight+.035));v.z+=float(centre.z);}
     v.r=paint[0]*shade;v.g=paint[1]*shade;v.b=paint[2]*shade;}triangles.push_back(proto);}
   }i=last+1;
  }
  for(const auto&section:sections){double s=section.s,end=section.end;int side=section.side;Style style=section.style;Vec a=section.a,b=section.b;
   Vec right=rightAt(s,side),rightB=rightAt(end,side);
   if(style==Tyres)continue;
   // All road-facing points lie on or outside the existing collision limit.
   // Garage thresholds follow the physical edge but leave the workshop visible.
   const bool threshold=t.kind==1&&style==Concrete&&side==t.pitSide()&&
       a.x>40&&b.x>40&&a.z>=-27&&b.z<=135;
   if(style==Steel){
    const double lateral[]={.09,.02,.09,.02,.09,.09,.30,.30};const double height[]={.39,.53,.67,.81,.95,1.08,1.08,.39};
    const std::array<float,3> colors[]={{.49f,.58f,.65f},{.72f,.80f,.85f},{.42f,.51f,.59f},{.69f,.77f,.82f},{.48f,.57f,.64f},{.84f,.89f,.91f},{.32f,.41f,.48f},{.33f,.42f,.49f}};
    for(int j=0;j<8;j++){int n=(j+1)%8;quad(a+right*lateral[j]+Vec{0,height[j],0},b+rightB*lateral[j]+Vec{0,height[j],0},b+rightB*lateral[n]+Vec{0,height[n],0},a+right*lateral[n]+Vec{0,height[n],0},colors[j],style);}
    if(t.kind==2)markNear(triangles.size()-2); // Underside of the rail.
   }else{
    double width=style==Concrete?.42:.24,high=threshold?.14:style==Concrete?1.12:.99;std::array<float,3> front=style==Concrete?std::array<float,3>{.78f,.81f,.80f}:std::array<float,3>{.40f,.48f,.52f};
    Vec r=right*width,rB=rightB*width,h{0,high,0},down{0,-.18,0};
    if(t.kind==2&&style==Concrete){
     Vec trim{0,high-.10,0};std::array<float,3> white{.88f,.90f,.88f},red{.65f,.045f,.025f};
     quad(a+down,b+down,b+trim,a+trim,white,style);quad(b+rB+down,a+r+down,a+r+trim,b+rB+trim,white,style);
     quad(a+trim,b+trim,b+h,a+h,red,style);quad(b+rB+trim,a+r+trim,a+r+h,b+rB+h,red,style);quad(a+h,b+h,b+rB+h,a+r+h,red,style);
    }else{quad(a+down,b+down,b+h,a+h,front,style);quad(b+rB+down,a+r+down,a+r+h,b+rB+h,front,style);quad(a+h,b+h,b+rB+h,a+r+h,{.90f,.91f,.87f},style);}
    quad(a+down,a+h,a+r+h,a+r+down,front,style);quad(b+rB+down,b+rB+h,b+h,b+down,front,style);
   }
   if(threshold||(t.kind==2&&style==Concrete))continue; // Clean solid facility walls; no steel posts through red cap.
   for(double at=std::ceil((s-1e-6)/6)*6;at<end-1e-6;at+=6){Vec p=railProfile.at(t,ground,at,side),r=rightAt(at,side),f{std::sin(t.at(at).yaw),0,std::cos(t.at(at).yaw)};
    Vec foot=p+r*.39;
    if((t.kind==2&&ground.intermediateRoadsideSupport)||(t.kind==0&&ground.beginnerRoadsideSupport))foot.y=postFloor(foot,at,side);
    // Embed the footing slightly, extending the post rather than moving the rail.
    double footY=foot.y-.14;
    box({foot.x,footY,foot.z},f,r,.20,.20,std::max(.3,p.y+1.22-footY),{.35f,.43f,.47f},style);
    const size_t smallParts=triangles.size()-2; // Include the buried post base.
    box({foot.x,foot.y-.13,foot.z},f,r,.45,.45,.12,{.48f,.52f,.51f},style);
    if(int(std::round(at/6))%3==0)box(p+r*.008+Vec{0,.84,0},f,r,.19,.025,.14,side>0?std::array<float,3>{1,.64f,.12f}:std::array<float,3>{.96f,.96f,.88f},style);
    if(t.kind==2&&style==Steel)markNear(smallParts);
   }
  }
 }
};
}
