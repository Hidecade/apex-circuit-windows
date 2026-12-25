// Original game code; supports optional locally imported Blender scenes.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include <filesystem>
#include <fstream>
#include <limits>
#include "VRTraffic.h"
#include "RaceBalance.h"
#include "ApexDrive.h"
#include "OpponentBattle.h"
#include "RacingGuide.h"
#include "PreferredLine.h"
#include "WheelRotation.h"
#include "CarMesh.h"
#include "CarPerformance.h"
#include "CarDamage.h"
namespace apex {
constexpr int carKindCount=8;
constexpr int maxCourseCount=7;
constexpr const char* carNames[]={"ROSSO / A1", "SIX-WHEEL / A2", "RED & WHITE / A3", "BLACK & GOLD / A4", "YELLOW / A5", "MULTICOLOR / A6", "BLUE & YELLOW / A7", "SILVER / A8"};
constexpr const char* carAssets[]={"apex-classic-01.mesh","apex-classic-02.mesh","apex-classic-03.mesh","apex-classic-04.mesh","apex-classic-05.mesh","apex-classic-06.mesh","apex-classic-07.mesh","apex-classic-08.mesh"};
constexpr double pi=3.14159265358979323846;
inline double clamp(double x,double a,double b){return std::max(a,std::min(b,x));}
inline double angle(double x){return std::abs(x)>pi?std::remainder(x,2*pi):x;}
struct Vec {double x=0,y=0,z=0;Vec operator+(Vec b)const{return{x+b.x,y+b.y,z+b.z};}Vec operator-(Vec b)const{return{x-b.x,y-b.y,z-b.z};}Vec operator*(double k)const{return{x*k,y*k,z*k};}};
inline double length(Vec v){return std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z);}
struct Point {Vec p;double yaw=0,curve=0,roadWidth=14,bank=0,runoffLeft=0,runoffRight=0;};
struct AuthoredTrack {std::vector<std::array<double,2>> limits;double checkpoint=.5;std::vector<std::array<double,4>> clockwisePit;std::vector<std::pair<double,double>> clockwisePitGuide;std::vector<Vec> points;std::vector<double> widths,banks;std::vector<std::array<double,2>> pavement;std::vector<std::array<double,3>> tunnelWalls;double bridgeStart=0,bridgeEnd=0;std::vector<std::pair<double,double>> bridgeRanges;};
struct Track {
    int kind=1;std::string name="FOREST / GEOGLYPH CIRCUIT";double size=0,step=0,width=14,bridgeStart=0,bridgeEnd=0;std::vector<Point> points;std::vector<std::array<double,2>> pavementSides;bool variableWidth=false;RacingGuide racingGuide,preferredGuide;std::vector<std::pair<double,double>> bridgeRanges;
    inline static std::array<AuthoredTrack,maxCourseCount> authored{};
    inline static std::vector<std::array<double,2>> suzukaTerrainLimits;
    // Distances to the road-facing surfaces of authored barriers.
    // Zero marks an opening. The ordinary envelope handles those sections.
    struct BarrierFace {double distance=0;bool tyre=false,steel=false;};
    inline static std::vector<std::array<BarrierFace,2>> beginnerBarrierFaces;
    inline static std::vector<std::array<BarrierFace,2>> desertDamBarrierFaces;
    inline static std::vector<std::array<BarrierFace,2>> kazeFaces,clubFaces;
    BarrierFace authoredBarrier(double s,int side)const{
        auto base=baseBarrier(s,side);
        if(kind!=4&&kind!=6)return base;
        auto face=sampleFace(kind==4?kazeFaces:clubFaces,s,side);
        return face.distance>0&&(!base.distance||face.distance<base.distance)?face:base;
    }
    BarrierFace baseBarrier(double s,int side)const{
        if(kind==6&&!authored[6].limits.empty()){
            const auto& rows=authored[6].limits;
            double u=std::fmod(s/size+100.,1.)*rows.size();
            size_t i=size_t(u)%rows.size();
            double a=rows[i][side>0],b=rows[(i+1)%rows.size()][side>0];
            return {a+(b-a)*(u-std::floor(u)),false,true};
        }
        if(kind!=0&&kind!=1)return {};
        const auto& rows=kind==0?beginnerBarrierFaces:desertDamBarrierFaces;
        return sampleFace(rows,s,side);
    }
    BarrierFace sampleFace(const std::vector<std::array<BarrierFace,2>>& rows,double s,int side)const{
        if(rows.empty())return {};
        double station=std::fmod(s/size+100.,1.)*rows.size();
        size_t i=size_t(station)%rows.size(),j=(i+1)%rows.size();
        auto a=rows[i][side>0],b=rows[j][side>0];
        double u=station-std::floor(station);
        if(a.distance>0&&b.distance>0&&a.tyre==b.tyre&&std::abs(a.distance-b.distance)<1)
            return {a.distance+(b.distance-a.distance)*u,a.tyre,u<.5?a.steel:b.steel};
        return u<.5?a:b;
    }
    // Authored sand/grass seam, computed from the visible terrain at load time.
    // These are APEX scenery/collision coordinates, not vehicle handling data.
    inline static std::vector<std::array<double,2>> suzukaSandLimits,suzukaSandTyres;
    double sandProfile(double s,int side,bool tyres=false)const{
        const auto&rows=tyres?suzukaSandTyres:suzukaSandLimits;
        if(kind!=2||rows.empty())return 0;
        double f=std::fmod(s+size*100,size)/size*rows.size();size_t i=size_t(f)%rows.size(),j=(i+1)%rows.size();double u=f-std::floor(f);
        double b=rows[i][side>0],c=rows[j][side>0];
        if(tyres)return b*(1-u)+c*u;
        // Shape-preserving C1 interpolation. A linear metre-by-metre profile
        // leaves little kinks even after its large-scale path has been fitted.
        double a=rows[(i+rows.size()-1)%rows.size()][side>0],d=rows[(j+1)%rows.size()][side>0];
        auto tangent=[](double x,double y){return x*y>0?2*x*y/(x+y):0.;};
        double m0=tangent(b-a,c-b),m1=tangent(c-b,d-c),u2=u*u,u3=u2*u;
        return (2*u3-3*u2+1)*b+(u3-2*u2+u)*m0+(-2*u3+3*u2)*c+(u3-u2)*m1;
    }
    inline static bool beginnerPitLane=false,beginnerPitDivider=false,beginnerPitEntryGuide=false,intermediateDesert=false,intermediatePitLane=false,suzukaPitLane=false,kazePitLane=false,kazePitDivider=false,beginnerGrandPrix=false,beginnerInfield=false;
    static bool loadAuthored(const std::filesystem::path&directory,std::string&error){
        std::array<AuthoredTrack,maxCourseCount> next{};
        for(int kind=0;kind<maxCourseCount;kind++){
            if(kind==3)continue; // Removed course ID remains reserved.
            auto path=directory/("course-"+std::to_string(kind)+".track");
            std::error_code ec;bool present=std::filesystem::exists(path,ec);
            if(ec){error="Cannot inspect course: "+path.string();return false;}
            if(!present)continue; // Older installations keep the built-in courses.
            std::ifstream input(path);std::string magic;int fileKind=-1,count=0;double width=0;
            auto fail=[&](){error="Invalid authored course: "+path.string();return false;};
            auto&def=next[kind];
            if(!(input>>magic>>fileKind>>count>>width>>def.bridgeStart>>def.bridgeEnd)||(magic!="APEXTRACK1"&&magic!="APEXTRACK2"&&magic!="APEXTRACK3"&&magic!="APEXTRACK4")||fileKind!=kind||count<16||count>16384||width!=14)return fail();
            if(!std::isfinite(def.bridgeStart)||!std::isfinite(def.bridgeEnd)||def.bridgeStart<0||def.bridgeEnd>1||def.bridgeEnd<def.bridgeStart)return fail();
            if(magic=="APEXTRACK4"){
                int intervals=0;if(!(input>>intervals)||intervals<1||intervals>8)return fail();
                for(int i=0;i<intervals;i++){double a,b;if(!(input>>a>>b)||!std::isfinite(a)||!std::isfinite(b)||a<0||b>1||a>=b||(i&&a<=next[kind].bridgeRanges.back().second))return fail();def.bridgeRanges.push_back({a,b});}
                if(std::abs(def.bridgeRanges.front().first-def.bridgeStart)>1e-9||std::abs(def.bridgeRanges.front().second-def.bridgeEnd)>1e-9)return fail();
            }
            def.points.resize(count);if(magic!="APEXTRACK1")def.widths.resize(count);if(magic=="APEXTRACK3"||magic=="APEXTRACK4")def.banks.resize(count);
            double minX=1e20,maxX=-1e20,minZ=1e20,maxZ=-1e20,perimeter=0;
            for(size_t index=0;index<def.points.size();index++){auto&p=def.points[index];if(!(input>>p.x>>p.y>>p.z))return fail();if(!def.widths.empty()&&(!(input>>def.widths[index])||!std::isfinite(def.widths[index])||def.widths[index]<(kind==5?6:8)||def.widths[index]>40))return fail();if(!def.banks.empty()&&(!(input>>def.banks[index])||!std::isfinite(def.banks[index])||std::abs(def.banks[index])>.45))return fail();for(double value:{p.x,p.y,p.z})if(!std::isfinite(value)||std::abs(value)>5000)return fail();minX=std::min(minX,p.x);maxX=std::max(maxX,p.x);minZ=std::min(minZ,p.z);maxZ=std::max(maxZ,p.z);}
            for(int i=0;i<count;i++){Vec d=def.points[(i+1)%count]-def.points[i];double segment=length(d);if(segment<.001||segment>200||std::hypot(d.x,d.z)<.001)return fail();perimeter+=segment;}
            if(kind==6){
                auto limits=path;limits.replace_extension(".limits");
                std::ifstream source(limits);
                def.limits.resize(count);
                if(def.widths.empty())return fail();
                for(int i=0;i<count;++i)for(double& edge:def.limits[i])
                    if(!(source>>edge)||!std::isfinite(edge)||edge<def.widths[i]*.5||edge>120)return fail();
                if(!(source>>std::ws).eof())return fail();
            }
            auto pavementPath=path;pavementPath.replace_extension(".pavement");std::error_code pavementError;
            if(std::filesystem::exists(pavementPath,pavementError)){
                std::ifstream paved(pavementPath);std::string tag;int course=-1,rows=0;
                if(def.widths.empty()||!(paved>>tag>>course>>rows)||tag!="APEXPAVE1"||course!=kind||rows!=count)return fail();
                def.pavement.resize(count);
                for(size_t i=0;i<def.pavement.size();i++){auto&e=def.pavement[i];if(!(paved>>e[0]>>e[1])||!std::isfinite(e[0])||!std::isfinite(e[1])||e[0]<0||e[1]<0||e[0]>12||e[1]>12||def.widths[i]+e[0]+e[1]>40)return fail();}
                std::string tail;if(paved>>tail)return fail();
            }else if(pavementError)return fail();
            if(kind==0){
                auto routePath=path;routePath.replace_extension(".route");
                if(std::filesystem::exists(routePath)){
                    std::ifstream route(routePath);std::string tag,tail;int rows=0;
                    if(!(route>>tag>>def.checkpoint>>rows)||(tag!="APEXROUTE1"&&tag!="APEXROUTE2")||!std::isfinite(def.checkpoint)||def.checkpoint<=.1||def.checkpoint>=.9||rows<2||rows>512)return fail();
                    int guideRows=0;
                    if(tag=="APEXROUTE2"&&(!(route>>guideRows)||guideRows<3||guideRows>512))return fail();
                    def.clockwisePit.resize(rows);double previous=-1000;
                    for(auto&v:def.clockwisePit){
                        for(auto&x:v)if(!(route>>x)||!std::isfinite(x))return fail();
                        if(v[0]<=previous||std::abs(v[0])>250||v[1]<-3||v[1]>=v[2]||v[2]>55||v[3]<0||v[3]>35)return fail();
                        previous=v[0];
                    }
                    previous=-1000;
                    for(int i=0;i<guideRows;i++){
                        double s,d;
                        if(!(route>>s>>d)||!std::isfinite(s)||!std::isfinite(d)||std::abs(s)>250||s<=previous||d< -55||d>0)return fail();
                        def.clockwisePitGuide.emplace_back(s,d);
                        previous=s;
                    }
                    if(guideRows&&(def.clockwisePitGuide.front().first>=0||def.clockwisePitGuide.back().first<=0
                        ||def.clockwisePitGuide.front().second!=0||def.clockwisePitGuide.back().second!=0))return fail();
                    if(route>>tail)return fail();
                }
            }
            auto wallPath=path;wallPath.replace_extension(".tunnel");std::error_code wallError;
            if(std::filesystem::exists(wallPath,wallError)){
                std::ifstream walls(wallPath);std::string tag,tail;int id=-1,rows=0;
                if((kind!=1&&kind!=5)||!(walls>>tag>>id>>rows)||tag!="APEXTUN1"||id!=kind||rows<2||rows>4096)return fail();
                def.tunnelWalls.resize(rows);double previous=-1;
                for(auto&v:def.tunnelWalls){if(!(walls>>v[0]>>v[1]>>v[2])||!std::isfinite(v[0])||!std::isfinite(v[1])||!std::isfinite(v[2])||v[0]<=previous||v[0]<(kind==5?0:.69)||v[0]>(kind==5?1:.89)||v[1]<(kind==5?5:8)||v[1]>15||v[2]<(kind==5?5:8)||v[2]>15)return fail();previous=v[0];}
                if(walls>>tail)return fail();
            }else if(wallError)return fail();
            std::string extra;if(input>>extra)return fail();
            if(perimeter<500||perimeter>20000||(maxX-minX+680)*(maxZ-minZ+680)>16000000)return fail();
        }
        authored=std::move(next);error.clear();return true;
    }
    bool useAuthored(){
        const auto&def=authored[kind];if(def.points.empty())return false;
        std::vector<double> distances(def.points.size()+1,0);
        for(size_t i=0;i<def.points.size();i++)distances[i+1]=distances[i]+length(def.points[(i+1)%def.points.size()]-def.points[i]);
        pavementSides=def.pavement;variableWidth=!def.widths.empty();int samples=variableWidth?int(def.points.size()):768;size=distances.back();step=size/samples;bridgeStart=def.bridgeStart*size;bridgeEnd=def.bridgeEnd*size;bridgeRanges.clear();for(auto r:def.bridgeRanges)bridgeRanges.push_back({r.first*size,r.second*size});points.clear();
        // APEXTRACK2 rows correspond to the exported road cross-sections.
        // Preserve their indices so width, height and painted geometry coincide.
        if(variableWidth){
            for(size_t i=0;i<def.points.size();i++)points.push_back({def.points[i],0,0,def.widths[i],def.banks.empty()?0:def.banks[i]});
            updateDirections();return true;
        }
        size_t segment=0;
        for(int i=0;i<samples;i++){
            double along=i*step;while(segment+1<def.points.size()&&distances[segment+1]<along)segment++;
            double t=(along-distances[segment])/(distances[segment+1]-distances[segment]);
            double width=variableWidth?def.widths[segment]*(1-t)+def.widths[(segment+1)%def.widths.size()]*t:14;
            points.push_back({def.points[segment]*(1-t)+def.points[(segment+1)%def.points.size()]*t,0,0,width});
        }
        updateDirections();return true;
    }
    void updateDirections(){
        int n=int(points.size());
        for(int i=0;i<n;i++){Vec tangent=points[(i+1)%n].p-points[(i+n-1)%n].p;points[i].yaw=std::atan2(tangent.x,tangent.z);}
        for(int i=0;i<n;i++)points[i].curve=angle(points[(i+1)%n].yaw-points[(i+n-1)%n].yaw)/(2*step);
        // APEX course safety layout, not a decoded VR collision/AI field.
        auto smooth=[](double a,double b,double x){double t=clamp((x-a)/(b-a),0,1);return t*t*(3-2*t);};
        for(int i=0;i<n;i++)for(int side:{-1,1}){
            double s=i*step,extra=0,protectedDistance=std::min(s,size-s);
            for(int j=-int(90/step)-1;j<=int(90/step)+1;j++){
                double at=s+j*step;if(tunnel(at)||bridge(at))protectedDistance=std::min(protectedDistance,std::abs(j*step));
                int k=(i+j+n*2)%n;double bend=-side*points[k].curve;
                double ramp=1-smooth(0,60,std::abs(j*step));
                extra=std::max(extra,20*smooth(.003,.009,bend)*ramp);
            }
            extra*=smooth(35,90,protectedDistance);
            // Do not put a run-off through another part of the circuit.
            for(int j=0;j<n&&extra>.01;j++){
                double along=std::min(std::abs(j-i),n-std::abs(j-i))*step;if(along<120)continue;
                Vec delta=points[j].p-points[i].p;if(std::abs(delta.y)>5)continue;
                double lateral=side*(delta.x*std::cos(points[i].yaw)-delta.z*std::sin(points[i].yaw));if(lateral<=0)continue;
                double clear=std::hypot(delta.x,delta.z)-points[j].roadWidth/2-3-(points[i].roadWidth/2+8);
                extra=std::min(extra,std::max(0.,clear));
            }
            // APEX authored Beginner1 start straight: continuous stand-side rail,
            // no tiny escape-area remnant immediately after the start gate.
            if(variableWidth&&(kind==0||kind==5)&&side<0&&s<100)extra=0;
            // Course 2, village approach outside shoulder (768 authored samples).
            if(kind==1&&n==768&&side>0&&i>=378&&i<=427)extra=0;
            if(extra<.05)extra=0;
            (side<0?points[i].runoffLeft:points[i].runoffRight)=extra;
        }
        std::vector<RacingGuide::Road> guideRoad;guideRoad.reserve(points.size());
        for(const auto&p:points)guideRoad.push_back({p.yaw,p.roadWidth});
        racingGuide.build(guideRoad,step);
        preferredGuide.build(guideRoad,step,3.3,9.,.085);
        std::vector<double> weights;straightenPreferredLine(preferredGuide,*this,weights);
        // Existing guide controller can move laterally 2.2m/s: keep its route
        // feasible at the original fastest opponent pace, without slowing cars.
        auto lower=preferredGuide.offsets,upper=lower;int count=int(lower.size());
        for(int pass=0;pass<2;pass++){
            for(int i=0;i<count;i++){int j=(i+count-1)%count;lower[i]=std::min(lower[i],lower[j]+.024*step);upper[i]=std::max(upper[i],upper[j]-.024*step);}
            for(int i=count-1;i>=0;i--){int j=(i+1)%count;lower[i]=std::min(lower[i],lower[j]+.024*step);upper[i]=std::max(upper[i],upper[j]-.024*step);}
        }
        for(int i=0;i<count;i++)preferredGuide.offsets[i]=(lower[i]+upper[i])*.5;
    }
    static int courseCount(){return !authored[6].points.empty()?7:!authored[5].points.empty()?6:!authored[4].points.empty()?5:3;}
    // Legacy ID 2 resolves to Renewal regardless of its menu position.
    static int thirdCourse(){return authored[6].points.empty()?2:6;}
    static int resolveCourse(int id){
        if(id==5 && authored[5].points.empty())return 0;
        return id==2?thirdCourse():id;
    }
    static std::vector<int> raceCourseIds(){
        std::vector<int> ids{0,1};
        if(!authored[4].points.empty())ids.push_back(4);
        ids.push_back(thirdCourse());
        if(!authored[5].points.empty())ids.push_back(5);
        return ids;
    }
    static int nextRaceCourse(int current,int direction){
        auto ids=raceCourseIds();
        auto it=std::find(ids.begin(),ids.end(),resolveCourse(current));
        int index=it==ids.end()?0:int(it-ids.begin());
        return ids[(index+direction+int(ids.size()))%ids.size()];
    }
    static std::vector<int> practiceCourseIds(){return raceCourseIds();}
    static int nextPracticeCourse(int current,int direction){return nextRaceCourse(current,direction);}
    explicit Track(int choice=1):kind(int(clamp(choice,0,courseCount()-1))){
        if(kind==0)name=beginnerInfield?"PARK / INFIELD CIRCUIT":beginnerGrandPrix?"COASTAL GRAND PRIX":"STADIUM OVAL";else if(kind==2)name="RIDGE PARK CIRCUIT";else if(intermediateDesert)name="DESERT / OASIS CIRCUIT";
        if(kind==3 || (kind==5 && authored[5].points.empty()))kind=0; // Never restore the removed course from old assets.
        if(kind==5)name="MONACO / SPECIAL";
        if(kind==6)name="Club ERA CIRCUIT";
        if(kind==4)name="KAZE NO UMI GRAND PRIX";
        if(useAuthored())return;
        std::vector<Vec> knots={{0,0,0},{0,0,390},{-170,0,610},{-480,0,570},{-710,0,350},{-640,0,70},{-430,0,-70},{-580,0,-330},{-250,0,-470},{-30,0,-280}};
        if(kind==0){name="STADIUM OVAL";knots={{0,0,0},{0,0,420},{-50,0,540},{-170,0,590},{-290,0,540},{-340,0,420},{-340,0,0},{-290,0,-120},{-170,0,-170},{-50,0,-120}};}
        if(kind==0){
            // Reverse the oval, not the intermediate course. Put the grid at
            // the other end of the same straight so the opening run stays straight.
            std::reverse(knots.begin(),knots.end());
            std::rotate(knots.begin(),knots.end()-2,knots.end());
        }
        int bridgeFrom=-1,bridgeTo=-1;
        if(kind==2){
            // Hand-built driving approximation from the official course guide,
            // not a surveyed model. Pixel-like plan coordinates are converted below.
            name="RIDGE PARK CIRCUIT";
            knots={{1070,12,576},{1210,6,655},{1325,2,732},{1332,0,788},{1307,0,810},{1263,1,794},
                {1205,3,756},{1168,6,735},{1134,9,720},{1103,11,726},{1068,14,742},{1030,17,735},
                {991,21,701},{959,24,703},{938,27,678},{941,30,625},{925,31,586},{887,33,565},
                {846,35,567},{812,34,598},{774,31,681},{743,26,732},{704,22,752},{678,18,756},
                {664,15,730},{645,13,707},{610,12,687},{563,10,670},{532,9,660},
                {540,12,583},{547,15,528},{535,15,510},{520,15,518},{507,17,581},{498,19,631},
                {458,20,659},{382,22,675},{303,25,677},{227,27,665},{166,29,636},
                {133,30,591},{104,30,576},{79,30,592},{68,30,628},{88,30,660},{135,31,680},
                {207,32,696},{310,30,710},{423,26,713},{530,19,711},{616,18.5,705},{678,22,676},
                {726,31,612},{766,31,548},{791,27,513},{816,24,506},{835,22,518},{853,20,499},
                {873,19,488},{920,18,499},{980,16,533}};
            for(size_t i=0;i<knots.size();i++){
                if(knots[i].x==423)bridgeFrom=int(i);
                if(knots[i].x==726)bridgeTo=int(i);
                knots[i].x-=1070;knots[i].z=576-knots[i].z;
            }
        }
        std::vector<Vec> raw;int n=int(knots.size());
        for(int i=0;i<n;i++)for(int j=0;j<128;j++){
            double t=j/128.0,t2=t*t,t3=t2*t;Vec a=knots[(i+n-1)%n],b=knots[i],c=knots[(i+1)%n],d=knots[(i+2)%n];
            raw.push_back((b*2+(c-a)*t+(a*2-b*5+c*4-d)*t2+(b*3-a-c*3+d)*t3)*.5);
        }
        raw.push_back(raw.front());std::vector<double> dist(raw.size(),0);
        for(size_t i=1;i<raw.size();i++)dist[i]=dist[i-1]+length(raw[i]-raw[i-1]);
        if(kind==2){double scale=5807.0/dist.back();for(auto&p:raw)p=p*scale;for(auto&d:dist)d*=scale;bridgeStart=dist[bridgeFrom*128];bridgeEnd=dist[bridgeTo*128];}
        size=dist.back();int samples=768;step=size/samples;size_t k=1;
        for(int i=0;i<samples;i++){
            double target=i*step;while(k+1<raw.size()&&dist[k]<target)k++;
            double t=(target-dist[k-1])/(dist[k]-dist[k-1]);Vec p=raw[k-1]*(1-t)+raw[k]*t;
            // Periodic, gentle crests/dips: continuous height and slope at lap wrap.
            double u=2*pi*target/size;if(kind!=2)p.y=kind==0?.6*std::sin(u)*std::sin(u):7*std::sin(2*u)+3*std::sin(3*u)+1.5*std::sin(5*u);points.push_back({p});
        }
        updateDirections();
    }
    Point at(double s)const{
        s=std::fmod(s,size);if(s<0)s+=size;if(s>=size)s=0;double f=s/step;int i=std::min(int(points.size())-1,int(f)),j=(i+1)%points.size();f=clamp(f-i,0,1);
        const auto&a=points[i];const auto&b=points[j];return{a.p*(1-f)+b.p*f,a.yaw+angle(b.yaw-a.yaw)*f,a.curve*(1-f)+b.curve*f,a.roadWidth*(1-f)+b.roadWidth*f,a.bank*(1-f)+b.bank*f,a.runoffLeft*(1-f)+b.runoffLeft*f,a.runoffRight*(1-f)+b.runoffRight*f};
    }
    static Vec lateralAxis(const Point&p){return {std::cos(p.yaw),std::tan(p.bank),-std::sin(p.yaw)};}
    static Vec positionAt(const Point&p,double d){return p.p+lateralAxis(p)*d;}
    Vec position(double s,double d=0)const{return positionAt(at(s),d);}
    bool tunnel(double s)const{double u=std::fmod(s/size+10,1.0);return kind==5&&!authored[5].tunnelWalls.empty()?u>=authored[5].tunnelWalls.front()[0]&&u<=authored[5].tunnelWalls.back()[0]:kind==1&&u>.70&&u<.88;}
    bool bridge(double s)const{double u=std::fmod(s+size*100,size);if(kind!=2&&kind!=4&&kind!=6&&!((kind==0||kind==5)&&!bridgeRanges.empty()))return false;if(!bridgeRanges.empty()){for(auto r:bridgeRanges)if(u>=r.first&&u<=r.second)return true;return false;}return u>=bridgeStart&&u<=bridgeEnd;}
    double widthAt(double s)const{return at(s).roadWidth;}
    // Authored paved runoff can widen one side without moving the main route or barriers.
    double pavementExtra(double s,int side)const{
        if(pavementSides.size()!=points.size())return 0;
        double f=std::fmod(s+size*100,size)/step;int i=int(f)%int(points.size()),j=(i+1)%int(points.size());double t=f-i;int k=side>0;
        return pavementSides[i][k]*(1-t)+pavementSides[j][k]*t;
    }
    double pavedEdge(double s,int side)const{return widthAt(s)/2+pavementExtra(s,side);}
    double pavedWidthAt(double s)const{return widthAt(s)+pavementExtra(s,-1)+pavementExtra(s,1);}

    // Wind-blown deposits on the authored desert asphalt. Position is in
    // course coordinates so the visible sand and tire contact agree on banks.
    struct SandDeposit {double fraction,halfLength;int side;double widthFraction;};
    inline static constexpr std::array<SandDeposit,7> desertSand{{
        {.157,38,-1,.64}, {.211,50,1,.67}, {.417,43,1,.66},
        {.515,38,-1,.65}, {.587,49,-1,.68}, {.676,40,1,.66}, {.894,37,-1,.64},
    }};
    const SandDeposit* looseSandDeposit(double station,double margin=0)const{
        if(kind!=1||!intermediateDesert||size<=0)return nullptr;
        const double s=station-size*std::floor(station/size);
        for(const auto& patch:desertSand)
            if(std::abs(s-patch.fraction*size)<patch.halfLength+margin&&!tunnel(s))return &patch;
        return nullptr;
    }
    double looseSand(double station,double lateral)const{
        const auto* patch=looseSandDeposit(station);
        if(!patch)return 0;
        const double width=widthAt(station);
        const double fromEdge=width*.5-patch->side*lateral;
        if(fromEdge<-.001)return 0;
        const double s=station-size*std::floor(station/size);
        const double x=(s-patch->fraction*size)/patch->halfLength;
        const double extent=width*patch->widthFraction*(1-x*x)*
            (.91+.09*std::cos(x*14)+.08*std::sin(x*21+x*x*7));
        if(extent<=fromEdge)return 0;
        const double t=clamp((extent-fromEdge)/2.25,0,1);
        return t*t*(3-2*t);
    }

    bool clockwiseBeginner()const{return kind==0&&!authored[0].clockwisePit.empty();}
    bool hasClockwisePitGuide()const{return clockwiseBeginner()&&!authored[0].clockwisePitGuide.empty();}
    int pitSide()const{return clockwiseBeginner()||kind==6?-1:1;}
    double checkpointAlong(int gate,int segments)const{return size*(clockwiseBeginner()&&gate==1?authored[0].checkpoint:double(gate)/segments);}
    int checkpointCount(double s,int segments)const{
        if(s<=0)return 0;
        if(!clockwiseBeginner())return int(s/(size/segments));
        int lap=int(s/size);
        return lap*segments+(s-lap*size>=checkpointAlong(1,segments));
    }
    std::array<double,4> clockwisePitAt(double s)const{
        if(!clockwiseBeginner())return {};
        const auto& rows=authored[0].clockwisePit;double u=pitEntryAlong(s);
        if(u<rows.front()[0]||u>rows.back()[0])return {};
        auto end=std::lower_bound(rows.begin(),rows.end(),u,[](const auto&row,double v){return row[0]<v;});
        if(end==rows.begin())return *end;
        auto a=*(end-1), b=*end;double blend=(u-a[0])/(b[0]-a[0]);
        return {u,a[1]+(b[1]-a[1])*blend,a[2]+(b[2]-a[2])*blend,a[3]&&b[3]?a[3]+(b[3]-a[3])*blend:0.};
    }
    double driveEdge(double s,int side)const{return std::max(pavedEdge(s,side),side==pitSide()?pitEdge(s):0.);}
    // Independent park pit apron: positive lateral is inside the start straight.
    double pitEdge(double s)const{
        if(clockwiseBeginner())return std::max(widthAt(s)/2,clockwisePitAt(s)[2]);
        if(kind==6){
            double u=pitEntryAlong(s);
            return u>=-145&&u<330?authoredBarrier(s,-1).distance:widthAt(s)/2;
        }
        if(kind==5){
            double u=pitEntryAlong(s),half=widthAt(s)/2;if(u< -115||u>310)return half;
            auto ease=[](double t){t=clamp(t,0,1);return t*t*(3-2*t);};
            double d=pitEntryCenter(s);
            if(u>=-35){double along=u-80,t=along<=36?9+std::sqrt(std::max(0.,along)/4):12+(-24+std::sqrt(576+18*(along-36)))/9;d=30*(1-ease((t-10)/6));}
            double pad=28*ease((u+35)/20)*(1-ease((u-120)/65));
            return std::max({half,d>0?d+4.2:half,half+pad});
        }
        if(kind==4&&kazePitLane){
            double u=pitEntryAlong(s),half=widthAt(s)/2;if(u<=-130||u>=330)return half;
            auto ease=[](double t){t=clamp(t,0,1);return t*t*(3-2*t);};
            return half+(44-half)*std::min(ease((u+130)/95),ease((330-u)/50));
        }
        if((kind==1&&intermediatePitLane)||(kind==2&&suzukaPitLane)||(kind==4&&kazePitLane)){
            double u=pitEntryAlong(s);if(u< -115||u>310)return widthAt(s)/2;
            double d=pitEntryCenter(s);
            if(u>=-35){double along=u-80,t=along<=36?9+std::sqrt(std::max(0.,along)/4):12+(-24+std::sqrt(576+18*(along-36)))/9;
                double a=clamp((t-10)/6,0,1);d=30*(1-a*a*(3-2*a));}
            return std::max({widthAt(s)/2,d+4.2,u>=-28&&u<=140?(kind==2?39.5:44.):0.});
        }
        if(kind!=5&&(kind!=0||!beginnerPitLane))return widthAt(s)/2;
        double u=pitEntryAlong(s);
        if(kind==0&&beginnerPitEntryGuide&&u<0){
            auto ease=[](double t){t=clamp(t,0,1);return t*t*t*(10+t*(-15+6*t));};
            double half=widthAt(s)/2;
            if(u< -180)return half;
            return half+(43-half)*ease((u+180)/145);
        }
        if(u < -85||u>280)return widthAt(s)/2;
        double t=u<0?(u+85)/85:u>210?(280-u)/70:1.;
        t=clamp(t,0,1);t=t*t*(3-2*t);
        return widthAt(s)/2+(43-widthAt(s)/2)*t;
    }
    double pitEntryAlong(double s)const{double u=std::fmod(s+size*100,size);return u>size/2?u-size:u;}
    double pitEntryCenter(double s)const{
        double u=pitEntryAlong(s);
        if(hasClockwisePitGuide()){
            const auto& guide=authored[0].clockwisePitGuide;
            if(u<=guide.front().first||u>=guide.back().first)return 0;
            auto b=std::lower_bound(guide.begin(),guide.end(),u,[](const auto& point,double along){return point.first<along;});
            auto a=b-1;
            auto slope=[&](auto point){
                if(point==guide.begin()||point==guide.end()-1)return 0.;
                return ((point+1)->second-(point-1)->second)/((point+1)->first-(point-1)->first);
            };
            double span=b->first-a->first,t=(u-a->first)/span,q=t*t*(3-2*t);
            return a->second*(1-q)+b->second*q+span*t*(1-t)*((1-t)*slope(a)-t*slope(b));
        }
        if(clockwiseBeginner()){
            auto row=clockwisePitAt(s);
            double q=clamp((u-65)/70,0,1);
            return -std::max(0.,std::min(31.,(row[1]+row[2])*.5))*(1-q*q*(3-2*q));
        }
        if(kind==0&&beginnerPitEntryGuide){double t=clamp((u+180)/145,0,1);return 30*t*t*t*(10+t*(-15+6*t));}
        double t=clamp((u+115)/80,0,1);return pitSide()*30*t*t*(3-2*t);
    }
    double pitGuideOuter(double s)const{
        double u=pitEntryAlong(s);if(kind!=0||!beginnerPitEntryGuide||u< -125||u> -28)return 0;
        double target=std::max(widthAt(s)/2+6.,pitEntryCenter(s)+6.);
        double t=clamp((u+125)/30,0,1),q=t*t*t*(10+t*(-15+6*t));
        double start=beginnerNearGuardEdge(s)+.16;
        double guide=start*(1-q)+target*q;
        // Connect to the work-apron perimeter before the old guide terminates.
        double u2=clamp((u+65)/37,0,1),blend=u2*u2*u2*(10+u2*(-15+6*u2));
        return guide+(start-guide)*blend;
    }
    bool pitDivider(double s,double reach=0)const{if(clockwiseBeginner())return clockwisePitAt(s)[3]>0;if(!((kind==0&&beginnerPitDivider)||(kind==1&&intermediatePitLane)||(kind==2&&suzukaPitLane)||kind==6||(kind==4&&kazePitLane&&kazePitDivider)))return false;double u=std::fmod(s+size*100,size);if(u>size/2)u-=size;return u>=(kind==0&&beginnerPitEntryGuide?-65:-28)-reach&&u<=110+reach;}
    double pitDividerLateral(double s=0)const{if(clockwiseBeginner())return -clockwisePitAt(s)[3];return kind==4&&kazePitLane?18:kind==6?-20.21:kind==2&&suzukaPitLane?20:12;}
    bool paved(double s,double d,double allowance=.7)const{return d>=-driveEdge(s,-1)-allowance&&d<=driveEdge(s,1)+allowance;}
    double offRoad(double s,double d)const{return clamp((std::abs(d)+1.05-(driveEdge(s,d>=0?1:-1)+.7))/1.7,0,1);}
    double preferredD(double s,int profile)const{
        double edge=std::max(0.,widthAt(s)/2-3.3);
        double variation=(((profile*7)%5)-2)*.15;
        return clamp(preferredGuide.at(s,1)+variation,-edge,edge);
    }
    double racingD(double s,int profile)const{
        const double limit=std::max(0.,widthAt(s)/2-2.1);
        return clamp(racingGuide.at(s,profile),-limit,limit);
    }
    double racingYaw(double s,int profile)const{Vec d=position(s+8,racingD(s+8,profile))-position(s-8,racingD(s-8,profile));return std::atan2(d.x,d.z);}

    double runoffExtra(double s,int side)const{if(kind>=3)return 0;auto p=at(s);return side<0?p.runoffLeft:p.runoffRight;}
    // Original beginner scenery: tyre walls only surround gentle escape areas.
    // Steep grass keeps the existing soft course envelope, without a hidden wall.
    bool tyreCushion(double s,int side)const{
        if((kind==6||kind==4)&&authoredBarrier(s,side).tyre)return true;
        if(kind==0&&!beginnerBarrierFaces.empty())return authoredBarrier(s,side).tyre;
        if(kind==2&&!suzukaSandTyres.empty())return sandProfile(s,side,true)>.999;
        if(runoffExtra(s,side)<=.05)return false;
        if(kind!=0)return true;
        double grade=(at(s+4).p.y-at(s-4).p.y)/8;
        return std::hypot(std::tan(at(s).bank),grade)<=std::tan(8*pi/180);
    }
    bool guardrail(double s,int side)const{
        if(kind==6)return true;
        if(kind==5)return !(side>0&&pitEntryAlong(s)>-115&&pitEntryAlong(s)<310);
        if((kind==0||kind==5)&&bridge(s))return true; // Explicit elevated deck has continuous safety rails.
        if(kind==4)return !(side>0&&kazePitLane&&pitEntryAlong(s)>-130&&pitEntryAlong(s)<330); // Kaze coastal safety wall / pit opening.
        if(side==pitSide()&&pitEdge(s)>widthAt(s)/2+.05)return false;
        if(runoffExtra(s,side)>.05)return false;
        if(variableWidth&&kind==2)return bridge(s);
        double wrapped=std::fmod(s,size);if(wrapped<0)wrapped+=size;
        int section=int(std::floor(wrapped/step+1e-8))%int(points.size());double center=(section+.5)*step;
        if(tunnel(center))return false;
        // Center is already wrapped and its section is known. Match at()'s
        // interpolation, including rounding, even for in-place course edits.
        const double fraction=clamp(center/step-section,0,1);
        const double curve=points[section].curve*(1-fraction)+points[(section+1)%points.size()].curve*fraction;
        const double u=center/size;
        if(kind==2)return bridge(center)||center<650||(std::abs(curve)>.002&&side*curve<0);
        if(kind==0||kind==5)return side<0?(u<.30||u>.78||std::abs(curve)>.0025):(u>.32&&u<.57);
        return center<220||std::abs(center-size*.70)<18||std::abs(center-size*.79)<18
            ||(std::abs(curve)>.0018&&side*curve<0);
    }
    double terrainEdge(double s,int side)const{
        if(kind==2&&suzukaPitLane&&side==pitSide()&&pitEdge(s)>widthAt(s)/2+.05)return 1e20;
        if(kind!=2||suzukaTerrainLimits.size()!=points.size())return 1e20;
        double f=std::fmod(s+size*100,size)/step;int i=int(f)%int(points.size()),j=(i+1)%int(points.size());double u=f-i;return suzukaTerrainLimits[i][side>0]*(1-u)+suzukaTerrainLimits[j][side>0]*u;
    }
    bool terrainWall(double s,int side)const{return terrainEdge(s,side)<standardBoundaryEdge(s,side)-.05;}
    // User-authored infield guard alignment. Preserve the central sand escape
    // areas, and blend into them before changing the shared collision envelope.
    double beginnerInnerGuardWeight(double s,int side)const{
        if(kind!=0||side!=1||clockwiseBeginner())return 0;
        s=std::fmod(s+size*100,size);
        auto ease=[](double u){u=clamp(u,0,1);return u*u*u*(10+u*(-15+6*u));};
        return std::max(1-ease((s-1000)/80),ease((s-1550)/80));
    }
    double beginnerNearGuardEdge(double s)const{
        double a=pavedEdge(s,1)+3.5,b=pitEdge(s)+.4;
        double u=pitEntryAlong(s);
        if(!authored[0].points.empty()&&u>105&&u<400){
            // Measured authored exit-pavement edge (u110..190); the old 43m
            // work-apron envelope continued far into empty grass beyond it.
            double q=std::min(u,205.)-180;
            double outside=.00095*q*q-.162*q+11.879+1.5;
            double t=clamp((u-105)/40,0,1),ease=t*t*t*(10+t*(-15+6*t));
            b=43.4+(outside-43.4)*ease;
        }
        double blend=std::max(0.,1.5-std::abs(a-b));
        return std::max(a,b)+blend*blend/6.;
    }
    static constexpr int fenceStart=680,fencePanels=38;
    static constexpr double fenceOffset=11.7;
    bool fencePanel(int i)const{
        double s=fenceStart+4*i;
        return i>=0&&i<fencePanels&&!bridge(s)&&!bridge(s+4);
    }
    double boundaryEdge(double s,int side)const{
        double edge=unfencedEdge(s,side);
        if(kind==1&&intermediateDesert&&edge>fenceOffset-.055){
            double along=std::fmod(s+size,size)-fenceStart;
            if(fencePanel(int(std::floor(along/4))))return fenceOffset-.055;
        }
        return edge;
    }
    double unfencedEdge(double s,int side)const{
        if(auto face=authoredBarrier(s,side);face.distance>0)return face.distance;
        if(kind==2&&!suzukaSandLimits.empty())return sandProfile(s,side);
        if(side>0)if(const double outer=pitGuideOuter(s);outer>0)return outer-.16;
        double pitLimit=0;
        if(side==pitSide())if(const double pit=pitEdge(s);pit>widthAt(s)/2+.05)pitLimit=pit+.4;
        double edge=std::max(standardBoundaryEdge(s,side),pitLimit);
        if(kind==1&&side>0&&intermediatePitLane){
            // Carry the outside rail from the paved approach around the work
            // apron, then ease it back to the verge past the exit.
            double u=pitEntryAlong(s);
            if(u>-53&&u<190){
                auto ease=[](double x){x=clamp(x,0,1);return x*x*(3-2*x);};
                double apron=ease((u+53)/25)*(1-ease((u-140)/50));
                double verge=16.5*widthAt(s)/14;
                edge=std::max(edge,verge+(44.4-verge)*apron);
            }
        }
        if(kind==2&&side>0&&suzukaPitLane){
            // Round the outside of the service apron, without cutting into it.
            // Its rectangular work area must not turn into a 5/15m zigzag in
            // the perimeter rail. Keep collision and visible geometry together.
            double u=pitEntryAlong(s);
            if(u>-90&&u<230){
                auto ease=[](double x){x=clamp(x,0,1);return x*x*x*(10+x*(-15+6*x));};
                double blend=u< -28?ease((u+90)/62):u<=140?1:1-ease((u-140)/90);
                double verge=widthAt(s)/2+8;
                edge=std::max(edge,verge+(39.9-verge)*blend);
            }
        }
        double terrain=terrainEdge(s,side);
        if(kind==2&&side>0&&suzukaPitLane){
            // Blend the terrain limit out before the apron. Switching it off
            // only when pitEdge exceeds half-width reintroduces a lateral step.
            double u=pitEntryAlong(s);
            if(u>-170&&u<310){
                auto ease=[](double x){x=clamp(x,0,1);return x*x*x*(10+x*(-15+6*x));};
                double blend=std::min(ease((u+170)/60),ease((310-u)/60));
                if(blend>=1-1e-9)return edge;
                if(terrain<edge)terrain+=(edge-terrain)*blend;
            }
        }
        double closer=beginnerInnerGuardWeight(s,side);
        if(closer>0)edge+=(std::min(edge,beginnerNearGuardEdge(s))-edge)*closer;
        return std::min(terrain,edge);
    }
    bool boundaryHasBarrier(double s,int side)const{
        // The authored desert perimeter has panels even in the gaps
        // between the original procedural steel rails.
        return authoredBarrier(s,side).distance>0||(kind==1&&intermediateDesert)||terrainWall(s,side)
            ||(side>0&&pitGuideOuter(s)>0)||tunnel(s)||guardrail(s,side);
    }
    double tunnelWallEdge(double s,int side)const{
        // Measured bore, independent of road widening: APEX authored adapter.
        const auto&rows=authored[kind].tunnelWalls;if(rows.empty())return side<0?10.48:10.20;
        double u=std::fmod(s/size+10.,1.);size_t j=std::lower_bound(rows.begin(),rows.end(),u,[](const auto&r,double f){return r[0]<f;})-rows.begin();
        int col=side<0?1:2;if(!j)return rows.front()[col];if(j==rows.size())return rows.back()[col];
        const auto&a=rows[j-1];const auto&b=rows[j];double f=(u-a[0])/(b[0]-a[0]);return a[col]*(1-f)+b[col]*f;
    }
    double standardBoundaryEdge(double s,int side)const{if(kind==5)return side>0?std::max(widthAt(s)/2+.65,pitEdge(s)+.4):widthAt(s)/2+.65;if(tunnel(s))return tunnelWallEdge(s,side);if((kind==0||kind==5)&&bridge(s))return widthAt(s)/2+6.8;if(kind==4)return widthAt(s)/2+1.5;if(kind==1&&points.size()==768&&side>0){
            double index=std::fmod(s,size)/step;if(index<0)index+=points.size();
            if(index>=378&&index<=427){
                double u=clamp((index-413)/14.,0.,1.);
                return (10.40+6.10*u*u*(3-2*u))*widthAt(s)/14;
            }
        }
        double extra=runoffExtra(s,side);if(extra>.05)return widthAt(s)/2+8+extra;double scale=widthAt(s)/14;if(variableWidth&&kind==2)return bridge(s)?widthAt(s)/2+1.1:widthAt(s)/2+8;return (guardrail(s,side)?10.40:16.5)*scale;}
};
struct Input {double steer=0,gas=0,brake=0;bool wheel=false;};
struct SlideRecovery {
    double remaining=0, duration=0, initialYaw=0;
    int initialLoad=0;
};
struct ImpactMotion {
    double duration=0,left=0,height=0,direction=1;
    void start(double closing,double side,int slot){
        if(left>0||closing<14)return;
        direction=side<0?-1:1;
        double energy=clamp((closing-14)/40,0,1);
        height=std::max(0.,energy-.35)*(2.3+.22*(slot%4));
        duration=left=.73+.52*energy+.033*(slot%5);
    }
};
struct Car {ImpactMotion impactMotion{};SlideRecovery slide{};vr::ContactSpark contactSpark{};vr::State vrState{};double vrClock=0;bool vrReady=false;double driftYaw=0,visualYaw=0,visualPitch=0,visualRoll=0,crashHeight=0,crestLift=0,crestVelocity=0;double computerTargetSpeed=0,computerClock=0,computerGuideD=0,computerGuideVelocity=0;bool computerReady=false;double s=0,d=0,speed=0,heading=0,steer=0,slip=0,yawRate=0,acceleration=0,roll=0,pitch=0,rearGrip=1,previousGas=0,entryLoad=0,tractionLoad=0,roughness=0,rotation=0,wheelAngle=0,tireAngle=0,passLane=0,passUntil=0,reverseHold=0,wallCooldown=0,throttle=0;bool reversing=false,wallContact=false;int lane=0,kind=0,computerProfile=-1;double lapStart=0;double pairYawRate=0;int roughSpinTicks=0,sandSpinTicks=0;int guardrailReboundSide=0;double guardrailReboundYaw=0,guardrailProjectedSpeed=-1;CarDamage damage{};int damageSpinTicks=0;};
// Independent authored-road presentation adapter. The decoded planar driving
// model stays unchanged; this short, bounded heave follows loss of road support.
inline void updateCrestRide(Car&c,const Track&t,double dt){
    if(dt<=0||dt>.05||c.speed<15||c.crashHeight>.01||c.vrState.crashRemaining||!t.paved(c.s,c.d,1.52)){c.crestLift=c.crestVelocity=0;return;}
    constexpr double sample=8,gravity=9.81,limit=.28;
    double h=t.position(c.s,c.d).y;
    double curvature=(t.position(c.s-sample,c.d).y-2*h+t.position(c.s+sample,c.d).y)/(sample*sample);
    double acceleration=clamp(-gravity-c.speed*c.speed*curvature,-35,35);
    if(c.crestLift<=0&&acceleration<=0){c.crestLift=c.crestVelocity=0;return;}
    c.crestVelocity=clamp(c.crestVelocity+acceleration*dt,-3,1.5);
    c.crestLift+=c.crestVelocity*dt;
    if(c.crestLift<=0)c.crestLift=c.crestVelocity=0;
    else if(c.crestLift>=limit){c.crestLift=limit;c.crestVelocity=std::min(0.,c.crestVelocity);}
}
inline double offRoadAmount(double lateral,double width=14){return clamp((std::abs(lateral)+1.05-(width/2+.7))/1.7,0,1);}
// Authored barrier adapter: impact energy depends on the wall-normal closing
// speed, not speed along the rail. Preserve the existing response at >=20m/s.
inline double wallImpactEnergy(double closing){double ratio=clamp(closing/20.,0,1);return ratio*ratio;}
inline double wallEventBlend(double energy){double t=clamp((energy-.16)/.84,0,1);return t*t*(3-2*t);}
inline double roadBump(const Car&c){return c.crestLift+c.roughness*clamp(c.speed/20,0,1)*(.025*std::sin(c.s*3.7)+.013*std::sin(c.s*7.1+c.d));}
// Normal ROM drift is presentation only; keep explicit spin/crash angles separate
// so it does not activate costly full-mesh crash support or change physical yaw.
inline double displayBodyYaw(const Car&c){return c.heading+c.slip+c.driftYaw+c.visualYaw;}
// Reverse stores travel heading opposite the body. Camera follows the body,
// retaining the existing forward-driving response.
inline double chaseCameraHeading(const Car&c){return .6*(c.reversing?angle(c.heading+c.slip):c.heading);}
inline double steeringLock(double speed){return .44/(1+speed*speed/2000);}
inline Car renderCarBetween(const Car&a,const Car&b,double alpha){
    Car out=b;alpha=clamp(alpha,0,1);
    out.s=a.s+(b.s-a.s)*alpha;out.d=a.d+(b.d-a.d)*alpha;out.speed=a.speed+(b.speed-a.speed)*alpha;
    out.visualYaw=angle(a.visualYaw+angle(b.visualYaw-a.visualYaw)*alpha);out.visualPitch=angle(a.visualPitch+angle(b.visualPitch-a.visualPitch)*alpha);out.visualRoll=angle(a.visualRoll+angle(b.visualRoll-a.visualRoll)*alpha);out.crashHeight=a.crashHeight+(b.crashHeight-a.crashHeight)*alpha;
    out.driftYaw=angle(a.driftYaw+angle(b.driftYaw-a.driftYaw)*alpha);
    out.vrState.extraYaw=vr::wrap16(a.vrState.extraYaw+int(std::round(vr::wrap16(b.vrState.extraYaw-a.vrState.extraYaw)*alpha)));
    out.heading=angle(a.heading+angle(b.heading-a.heading)*alpha);out.slip=angle(a.slip+angle(b.slip-a.slip)*alpha);
    if(a.reversing!=b.reversing){
        // Switching representation by pi must not spin the rendered body/camera.
        double body=angle(a.heading+a.slip+angle(b.heading+b.slip-a.heading-a.slip)*alpha);
        out.heading=b.heading;out.slip=angle(body-out.heading);
    }
    out.roll=a.roll+(b.roll-a.roll)*alpha;out.pitch=a.pitch+(b.pitch-a.pitch)*alpha;out.wheelAngle=a.wheelAngle+(b.wheelAngle-a.wheelAngle)*alpha;
    out.tireAngle=angle(a.tireAngle+angle(b.tireAngle-a.tireAngle)*alpha);
    out.crestLift=a.crestLift+(b.crestLift-a.crestLift)*alpha;
    out.roughness=a.roughness+(b.roughness-a.roughness)*alpha;
    return out;
}
inline double understeer(double speed){return 1+speed*speed*.00045;}
struct Impact {Vec position,velocity;double strength=0;int a=0,b=0;bool wall=false;double feedbackGain=1;bool tyreOnly=false;};
enum class Phase {Title,Countdown,Racing,Finished,GameOver};
enum class ResultStage {None,Goal,Podium,GameOver};
inline ResultStage resultStage(Phase phase,int rank,double elapsed){
    if(phase==Phase::GameOver)return ResultStage::GameOver;
    if(phase!=Phase::Finished)return ResultStage::None;
    if(elapsed<8)return ResultStage::Goal;
    if(rank<=3&&elapsed<16)return ResultStage::Podium;
    return ResultStage::GameOver;
}
struct Race {
    bool party=false;
    int partyField=20;
    bool nonContact=false;
    bool humanField=false;
    int fieldSize()const{return humanField?players:party?partyField:16;}
    // Local APEX transmission. Commands are consumed once at the next vehicle tick.
    std::array<bool,4> manual{};
    std::array<int,4> shiftRequest{};
    void shift(int p,int direction){
        if(p>=0&&p<players&&p<4&&manual[p]&&phase==Phase::Racing&&!driverDone(p)&&!cars[p].reversing)
            shiftRequest[p]=std::clamp(direction,-1,1);
    }
    void assistNormal(int i,Input& in){
        if(!courseBalance||phase!=Phase::Racing||driverDone(i)||cars[i].reversing)return;
        if(std::abs(cars[i].slip)>.15)in.gas*=.55;
        const auto guide=ai(i);
        in.steer+=(guide.steer-in.steer)*.16;
        // AI cruise targets are not braking targets on straights.
        if(guide.brake>0){
            double bend=0;
            for(int j=0;j<7;j++)bend=std::max(bend,std::abs(track.at(cars[i].s+15+j*13).curve));
            const double corner=clamp((bend-.0015)/.002,0,1);
            in.brake=std::max(in.brake,guide.brake*.22*corner);
        }
    }

    struct DriverState {double timeLeft=0,bestLap=0,checkpointFlash=0,finishTime=0,finishLapTime=0,runoutTime=0;int lastLap=0,creditedChecks=0,rank=0;bool finished=false,timedOut=false;std::array<int,16> finishOrder{};};
    struct StoppedRecovery {int obstacle=-1,stage=0;double blocked=0,remaining=0,lane=0,backed=0;bool hasLane=false;};
    std::array<StoppedRecovery,20> stoppedRecovery{};
    std::array<OpponentBattle,20> opponentBattle{};
    // APEX authored-course limit, calibrated from the unchanged player handling.
    // The original traffic controller and its ROM tables remain untouched.
    struct CornerCapability {double speed,curvature;};
    inline static std::array<CornerCapability,48> opponentCornerCapabilities{};
    inline static bool opponentCornerCalibrated=false;
    inline static unsigned opponentCornerRevision=0;
    static void configureOpponentCorners(const std::array<CornerCapability,48>&values,bool originalHandling){
        opponentCornerCapabilities=values;opponentCornerCalibrated=originalHandling;++opponentCornerRevision;
    }
    struct CornerEnvelope {const void*points=nullptr;unsigned revision=0;bool carBalanced=false;double length=0,step=0;std::array<std::vector<double>,8> speed;};
    CornerEnvelope opponentCornerEnvelope;
    bool opponentCornering=true;
    bool twoWideTraffic=true;
    bool opponentBattles=true; // Explicit APEX pacing override; raw VR path stays unchanged.
    bool vehicleBalance=true; // User's eight car profiles; courseBalance=false keeps raw comparison unchanged.
    const CarPerformance& performance(const Car&c)const{return performanceForKind(c.kind,vehicleBalance&&courseBalance);}
    bool damageEnabled()const{return courseBalance&&!practice&&!party;}
    CarPerformance drivingPerformance(const Car&c,bool opponent=false)const{
        return damageEnabled()?c.damage.performance(performance(c),c.speed,opponent,c.kind):performance(c);
    }
    void damageContact(Car&c,double along,double lateral,double closing,bool tyreOnly)const{
        if(!damageEnabled()||phase!=Phase::Racing)return;
        const double body=c.heading+c.slip,cs=std::cos(body),sn=std::sin(body);
        c.damage.strike(along*cs+lateral*sn,-along*sn+lateral*cs,closing,tyreOnly,c.kind);
    }
    std::array<DriverState,4> drivers{};std::array<int,4> carChoices{};int players=1;
    std::array<Impact,136> impacts{};size_t impactCount=0;
    std::array<std::array<bool,20>,20> touching{},bodyTouching{};
    std::array<std::array<double,20>,20> nextImpact{},nextBodyImpact{};
    // Keep the 16-car replay and network interfaces unchanged.
    struct GridCars : std::array<Car,16> {
        std::array<Car,4> extra{};
        Car& operator[](size_t i){return i<16?std::array<Car,16>::operator[](i):extra[i-16];}
        const Car& operator[](size_t i)const{return i<16?std::array<Car,16>::operator[](i):extra[i-16];}
    };
    Track track;GridCars cars;Phase phase=Phase::Title;int laps=3;double clock=0,countdown=3.0,timeLeft=0,bestLap=0;int lastLap=0;double checkpointFlash=0;int creditedChecks=0;
    bool practice=false;
    Race(){reset(3);phase=Phase::Title;}
    // Fixed time budget. The separate APEX opponent battle layer never changes it.
    static constexpr double gridRowSpacing=20.0,gridStagger=4.0;
    bool rollingStart()const{return false;} // All race courses use the standing grid start.
    static constexpr double rollingStartSpeed=100.0/3.6; // 100 km/h formation lap approach
    static constexpr double defaultPace=48.0,beginnerPace=42.0,advancedPace=32.0,startGrace=14,advancedStartGrace=16;
    double pace=defaultPace;bool courseBalance=true;
    int gateSegments()const{return track.kind==0?2:4;}
    double gateSeconds(int segment=0)const{
        // Standing-start grace is separate. Each gate funds the upcoming
        // sector, allowing a small margin over clean flying laps across cars.
        if(courseBalance&&!Track::authored[track.kind].points.empty()){
            constexpr double seconds[maxCourseCount][4]={
                {16,16,0,0},{10,10,15,10},{},{},
                {24,22,23,22},{18,31,20,27},{22,31,21,24}
            };
            auto row=seconds[track.kind];
            if(row[0]>0)return row[(segment%gateSegments()+gateSegments())%gateSegments()]*(defaultPace/pace);
        }
        if(track.clockwiseBeginner()){double first=track.checkpointAlong(1,2);return (segment%2?track.size-first:first)/(pace*(beginnerPace/defaultPace));}
        return track.size/gateSegments()/(pace*(track.kind==0?beginnerPace/defaultPace:(track.kind==2||track.kind==4||track.kind==6)?advancedPace/defaultPace:1));
    }
    static double gridS(int slot){return -gridRowSpacing*(slot/2)-8-(slot%2)*gridStagger;}
    static double gridD(int slot){return (slot%2?1:-1)*2.4;}
    std::array<Vec,4> gridMark(int slot,int part)const{
        double s=gridS(slot),d=gridD(slot),a=s-2.8,b=s+2.8,l=d-1.35,h=d+1.35;
        if(part<2){double edge=part?h:l;l=edge-.06;h=edge+.06;}else{a=b-.06;b+=.06;}
        return {track.position(a,l)+Vec{0,.065,0},track.position(b,l)+Vec{0,.065,0},track.position(b,h)+Vec{0,.065,0},track.position(a,h)+Vec{0,.065,0}};
    }
    bool checkpointTimeLimit=true;
    void reset(int lapCount,int playerCount=1,bool timed=true){
        manual={};shiftRequest={};
        humanField=false;party=false;partyField=20;nonContact=false;checkpointTimeLimit=timed;
        stoppedRecovery={};opponentBattle={};opponentCornerEnvelope={};
        impactCount=0;touching={};bodyTouching={};nextImpact={};nextBodyImpact={};
        players=std::clamp(playerCount,1,4);drivers={};
        laps=lapCount==5?5:3;clock=0;countdown=3.0;
        // Monaco's single-file opening costs up to 19s in a full field.
        double grace=courseBalance&&track.kind==5?22.:(track.kind==2||track.kind==4||track.kind==6)?advancedStartGrace:startGrace;
        timeLeft=gateSeconds()+grace;checkpointFlash=0;creditedChecks=0;lastLap=0;bestLap=0;
        for(int i=0;i<16;i++){cars[i]=Car{};cars[i].computerProfile=i==0?0:16-i;int grid=i==0?12:(i<=12?i-1:i);cars[i].s=gridS(grid);cars[i].d=gridD(grid);cars[i].lane=i%3-1;}
        for(int p=1;p<players;p++)std::swap(cars[p],cars[12+p]);
        // Human choices consume their team's seats; fill the remaining grid
        // from the same eight pairs, including when both players choose one car.
        std::array<int,carKindCount> seats{};seats.fill(2);
        for(int i=0;i<players;i++){cars[i].kind=int(clamp(carChoices[i],0,carKindCount-1));seats[cars[i].kind]--;}
        int next=0;
        for(int i=players;i<16;i++){
            while(seats[next]<=0)next=(next+1)%carKindCount;
            cars[i].kind=next;seats[next]--;next=(next+1)%carKindCount;
        }
        if(rollingStart())for(auto&c:cars){
            // Approach the original grid positions at parade speed. The timer,
            // checkpoints and player control begin at GO, without teleporting.
            c.s-=rollingStartSpeed*countdown;c.speed=rollingStartSpeed;c.throttle=.35;
        }
        for(auto&d:drivers)d.timeLeft=timeLeft;
        phase=Phase::Countdown;
        if(practice){players=1;cars[0].s=0;cars[0].d=0;cars[0].speed=0;cars[0].lapStart=0;for(int i=1;i<16;i++){cars[i].d=10000;cars[i].speed=0;}timeLeft=0;countdown=0;phase=Phase::Racing;}
    }
    int position(int player=0)const{int rank=1;for(int i=0;i<fieldSize();i++)if(i!=player&&cars[i].s>cars[player].s)rank++;return rank;}
    int lap(int player=0)const{return practice?std::max(1,int(std::max(0.0,cars[player].s)/track.size)+1):std::min(laps,std::max(1,int(std::max(0.0,cars[player].s)/track.size)+1));}
    bool driverDone(int player)const{return drivers[player].finished||drivers[player].timedOut;}
    double remaining(int player)const{return player==0?timeLeft:drivers[player].timeLeft;}
    std::string gateLabel(int player=0)const{
        if(drivers[player].finished)return "GOAL";
        if(phase==Phase::Title||phase==Phase::Countdown||cars[player].s<0)return "START";
        int current=lap(player);double fraction=std::fmod(std::max(0.,cars[player].s),track.size)/track.size;
        if(current>=laps)return fraction>=.75?"GOAL":"FINAL LAP";
        return std::to_string(current)+" LAP";
    }
    int matchWinner()const{
        const auto&a=drivers[0];const auto&b=drivers[1];
        if(a.finished!=b.finished)return a.finished?0:1;
        if(a.finished)return a.finishTime==b.finishTime?-1:a.finishTime<b.finishTime?0:1;
        return cars[0].s==cars[1].s?-1:cars[0].s>cars[1].s?0:1;
    }
    Input ai(int i){
        Car&c=cars[i];if(vr::traffic.loaded&&vr::tables.loaded&&i>=players)return {};double peak=.001;
        const auto&spec=performance(c);bool balanced=vehicleBalance&&courseBalance;
        for(int j=0;j<7;j++)peak=std::max(peak,std::abs(track.at(c.s+15+j*13).curve));
        double ability=i==1?1.05:(i==2||i==0)?1.025:1.0-std::max(0,i-3)*.009;
        double target=clamp(std::sqrt(14.0*spec.grip/peak),track.kind==2?11:27,68*spec.speed)*ability;
        if(!vr::tables.loaded){
            // Plan braking backwards from a sequence of visible bends.
            double cruise=(89.-1.8*std::clamp(i-1,0,15))*spec.speed;
            if(i>=players)cruise*=opponentBattle[i].worldScale;
            target=std::min(cruise,twoWidePaceCap(c,i));
            // Average the direction change over each section. Reuse its end
            // heading for the next section and wrap crossings of +/- pi.
            double yaw=track.at(c.s).yaw;
            for(int m=0;m<=180;m+=12){
                const double nextYaw=track.at(c.s+m+12).yaw;
                const double bend=std::abs(angle(nextYaw-yaw))/12.;
                yaw=nextYaw;
                if(bend<.0015)continue;
                // Tight hairpins need extra margin as the wheel reaches full lock.
                const double tight=clamp((bend-.04)/.04,0.,1.);
                const double corner2=54.*spec.grip/bend*(1.-tight*(1.-32./54.));
                target=std::min(target,std::sqrt(corner2+38.*std::max(0,m-10)));
            }
        }
        // Keep a completed overtaking lane rather than darting back across traffic
        // on a timer. Replan only for a car ahead, with a cost for crossing lanes.
        double laneBias=((i*37)%17-8)*.065;
        double desiredD=c.passUntil>0?c.passLane:c.lane*3.2+laneBias;
        if(i>=players&&clock>=c.passUntil)desiredD=track.preferredD(c.s+30,c.computerProfile<0?i:c.computerProfile);
        const bool yieldToPlayers=!vr::tables.loaded && i>=players && phase==Phase::Racing && !nonContact;
        auto relativeS=[&](int j){
            double ds=cars[j].s-c.s;
            return yieldToPlayers ? ds-std::round(ds/track.size)*track.size : ds;
        };
        if(clock>=c.passUntil)for(int j=0;j<fieldSize();j++)if(j!=i){
            double gap=relativeS(j);
            bool player=yieldToPlayers&&j<players;
            double horizon=player?clamp(26.+1.5*(c.speed-cars[j].speed),28.,65.):28.;
            if(gap>0&&gap<horizon&&std::abs(cars[j].d-desiredD)<3.1){
                auto cost=[&](double lane){
                    double total=std::abs(lane-c.d)*.8;
                    for(int k=0;k<fieldSize();k++)if(k!=i){
                        double ds=relativeS(k),side=cars[k].d-lane;
                        if(ds>-9&&ds<38&&std::abs(side)<3.1)total+=60/(3+std::abs(ds));
                        if(yieldToPlayers&&k<players&&ds>-9&&ds<horizon){
                            if(std::abs(side)<3.1)total+=20;
                            if(ds<12&&side*(cars[k].d-c.d)<0)total+=40;
                        }
                    }
                    return total;
                };
                double best=desiredD,bestCost=cost(best);
                for(double base:{-6.4,-3.2,0.0,3.2,6.4}){
                    double lane=clamp(base+laneBias,-6.4,6.4),score=cost(lane);
                    if(score<bestCost){best=lane;bestCost=score;}
                }
                c.passLane=best;c.passUntil=clock+2.5;desiredD=c.passLane;break;
            }
        }
        if(phase==Phase::Racing&&clock<4.5){
            // Leave each grid slot progressively instead of all merging onto
            // the same three racing lines on the very first physics step.
            int grid=i==0?12:i<=12?i-1:i;for(int p=1;p<players;p++){if(i==p)grid=12+p;else if(i==12+p)grid=p-1;}
            double merge=clamp((clock-(.65+(i*7%11)*.09))/2.3,0,1);merge=merge*merge*(3-2*merge);
            desiredD=(grid%2?2.4:-2.4)*(1-merge)+desiredD*merge;
        }
        if(track.variableWidth){
            // Leave room for the swept rear wheels when changing lanes.
            const double width=track.widthAt(c.s+20);
            const double margin=!vr::tables.loaded && i>=players ? (width<10 ? 3.3 : 2.6) : 1.5;
            const double limit=std::max(0.,width/2-margin);
            desiredD=clamp(desiredD,-limit,limit);
        }
        // Recheck a committed pass every frame, including across the lap seam.
        if(yieldToPlayers){
            const double width=track.widthAt(c.s+20);
            const double edge=std::max(0.,width/2-(width<10?3.3:2.6));
            double left=-edge,right=edge;
            for(int j=0;j<players;++j){
                const auto&p=cars[j];
                const double gap=relativeS(j);
                // Keep the existing low-speed manoeuvre around parked players.
                if(p.speed<1. && c.speed<10. && gap>0)continue;
                if(gap < -45 || gap>110)continue;
                const double lead=std::max(0.,p.speed*std::cos(p.heading));
                const double closing=c.speed-lead,side=p.d-c.d;
                const double future=gap-closing*.85;
                // Hold the current side until both axles have cleared.
                if(std::min(gap,future)<10 && std::max(gap,future)>-9){
                    if(side>0)right=std::min(right,p.d-3.15);
                    else if(side<0)left=std::max(left,p.d+3.15);
                }
                if(gap<=0)continue;
                const double predicted=side+.35*(p.speed*std::sin(p.heading)-c.speed*std::sin(c.heading));
                if(std::abs(side)>2.85 && std::abs(predicted)>2.85 && side*predicted>0)continue;
                // Reserve closing distance until the passing lane is actually clear.
                const double dv=std::max(0.,closing);
                const double space=6.5+.16*lead+.32*dv+dv*dv/24.;
                target=std::min(target,std::max(0.,lead+(gap-space)/1.1));
            }
            desiredD=left<=right?clamp(desiredD,left,right):clamp(c.d,-edge,edge);
        }
        const double look=track.kind==2 ? 8+c.speed*.25 : (vr::tables.loaded ? 12+c.speed*.32 : 7+c.speed*.29);
        Vec here=track.position(c.s,c.d),there=track.position(c.s+look,desiredD);
        double error=angle(std::atan2(there.x-here.x,there.z-here.z)-(track.at(c.s).yaw+c.heading));
        double wanted=2*std::max(5.0,c.speed)*std::sin(error)/look;
        double grip=(vr::tables.loaded?19+.0008*c.speed*c.speed:drive::lateralGrip(c.speed))*(balanced?spec.grip:c.kind==1?1.10:1),lateral=c.speed*wanted;
        double frontAngle=std::atanh(clamp(lateral*1.6/3.1/(grip*.46),-.9,.9))/(vr::tables.loaded?10.:drive::frontStiffness);
        double rearAngle=std::atanh(clamp(lateral*1.5/3.1/(grip*.48),-.9,.9))/(vr::tables.loaded?14.:drive::rearStiffness);
        double delta=std::atan(wanted*3.1/std::max(8.0,c.speed))+frontAngle-rearAngle;
        double steer=delta/(vr::tables.loaded?steeringLock(c.speed):drive::lock(c.speed))-c.slip*.6-(c.yawRate-wanted)*.18;
        // Progressive pedals, same tire/acceleration model as the player.
        const double lift=!vr::tables.loaded && i>=players ? .25 : .65;
        double throttle=clamp((target-c.speed)*.7,0,1)*clamp(1-std::abs(lateral)/grip*lift,.25,1);
        if(i>=players&&phase==Phase::Racing&&clock<2){
            double reaction=.10+(i*11%17)*.035,ramp=.30+(i%5)*.065;
            double launch=clamp((clock-reaction)/ramp,0,1);throttle*=launch*launch*(3-2*launch);
        }
        return{clamp(steer,-1,1),throttle,clamp((c.speed-target)*.30,0,.65)};
    }
    static constexpr double halfLength=2.45,halfWidth=1.52;
    struct Contact {double ns=0,nd=0,depth=0;bool bodyContact=false;double sOffset=0,dOffset=0;};
    struct Shape {double s=0,d=0,cs=1,sn=0,length=0,width=0;};
    struct TireShape {double s=0,d=0,radius=0,width=0,offset=0;};
    static constexpr float frontWidthScale=1.04f*1.03f;
    inline static std::array<std::array<double,2>,carKindCount> wingWidths{};
    inline static std::array<std::vector<TireShape>,carKindCount> meshTires{};
    inline static std::array<std::vector<std::array<double,2>>,carKindCount> tunnelBodyHulls{};
    // Authored geometry adapter: use exported wheel pivots and the spinning
    // radial envelope. Keep the decoded ROM contact arithmetic unchanged.
    static void configureCollisionMesh(int kind,const CarMesh&mesh){
        auto& tires=meshTires.at(kind);tires.clear();
        // Convex footprint used ONLY against authored tunnel walls. Retains the
        // existing car-to-car/ROM contact model and all handling parameters.
        std::vector<std::array<double,2>>points;
        for(auto&t:mesh.triangles)if(!t.group)for(int i=0;i<3;i++)points.push_back({t.vertices[i*3],t.vertices[i*3+2]});
        auto& wings=wingWidths.at(kind);wings={};
        for(auto p:points)if(std::abs(p[1])>=1.95){
            auto& width=wings[p[1]<0];width=std::max(width,std::abs(p[0]));
        }
        std::sort(points.begin(),points.end());points.erase(std::unique(points.begin(),points.end()),points.end());
        auto cross=[](auto a,auto b,auto c){return(b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]);};
        auto&hull=tunnelBodyHulls.at(kind);hull.clear();
        for(auto p:points){while(hull.size()>1&&cross(hull[hull.size()-2],hull.back(),p)<=0)hull.pop_back();hull.push_back(p);}
        size_t lower=hull.size();for(auto i=points.rbegin()+!points.empty();i!=points.rend();i++){while(hull.size()>lower&&cross(hull[hull.size()-2],hull.back(),*i)<=0)hull.pop_back();hull.push_back(*i);}if(hull.size()>1)hull.pop_back();
        for(size_t group=1;group<=mesh.pivots.size();group++){
            double lo=1e9,hi=-1e9,radius=0;
            for(auto&t:mesh.triangles)if(t.group==group)for(int i=0;i<3;i++){
                const float*p=t.vertices+i*3;lo=std::min(lo,double(p[0]));hi=std::max(hi,double(p[0]));
                radius=std::max(radius,std::hypot(double(p[1]),double(p[2])));
            }
            auto&p=mesh.pivots[group-1];
            if(p[2]>0&&!mesh.liveryFaces.empty()){
                const double inner=p[0]>0?lo:hi;
                if(inner*p[0]<0){
                    lo=inner+(lo-inner)*frontWidthScale;
                    hi=inner+(hi-inner)*frontWidthScale;
                }
            }
            tires.push_back({p[2],p[0]+(lo+hi)/2,radius,(hi-lo)/2,(lo+hi)/2});
        }
    }
    static std::array<Shape,10> collisionShapes(const Car&c){
        std::array<Shape,10> shapes{};int n=0;double body=c.heading+c.slip,cs=std::cos(body),sn=std::sin(body);
        auto add=[&](double s,double d,double length,double width,double steer=0){shapes[n++]={s*cs-d*sn,s*sn+d*cs,std::cos(body+steer),std::sin(body+steer),length,width};};
        // Small body/wing pieces leave the empty space between exposed tires free.
        if(!vr::traffic.loaded){add(-.55,0,1.35,.969);add(1.05,0,1.15,.3304);const auto& w=wingWidths.at(c.kind);
            add(2.18,0,.23,w[0]>0?w[0]:1.2443);add(-2.16,0,.27,w[1]>0?w[1]:1.2333);}
        if(!meshTires.at(c.kind).empty()){
            const auto&tires=meshTires[c.kind];
            for(size_t i=0;i<tires.size();i++){auto&t=tires[i];
                double steer=i<2?c.wheelAngle:(c.kind==1&&tires.size()==6&&i<4?c.wheelAngle*.78:0);
                add(t.s-t.offset*std::sin(steer),t.d+t.offset*(std::cos(steer)-1.),t.radius,t.width,steer);
            }
            return shapes;
        }
        for(int side:{-1,1}){
            if(c.kind==1){add(1.44881,side*.94546,.33384,.2753,c.wheelAngle);add(.68089,side*.94546,.33384,.2753,c.wheelAngle*.78);}
            else add(1.28387,side*1.06215,.41203,.2753,c.wheelAngle);
            add(-1.85323,side*1.15113,.51146,.34135);
        }
        return shapes;
    }
    static Contact carContact(const Car&a,const Car&b,double margin=0,double circuitLength=0){
        double ds=a.s-b.s,dd=a.d-b.d;
        if(circuitLength>0)ds-=std::round(ds/circuitLength)*circuitLength;
        if(std::abs(ds)>6+margin*2||std::abs(dd)>6+margin*2)return {};
        Contact result{};auto aa=collisionShapes(a),bb=collisionShapes(b);
        // Body/wing shapes precede exposed wheels: one decoded box, or four
        // independent fallback body pieces. Wheel-only SAT remains positional.
        const int bodyCount=vr::traffic.loaded?1:4;bool bodyContact=false;
        for(auto&p:aa)if(p.length>0)for(auto&q:bb)if(q.length>0){
            double s=ds+p.s-q.s,d=dd+p.d-q.d,reach=p.length+p.width+q.length+q.width+4*margin;
            if(std::abs(s)>reach||std::abs(d)>reach)continue;
            Contact part{0,0,1e9};
            for(auto axis:std::array<std::array<double,2>,4>{{{p.cs,p.sn},{-p.sn,p.cs},{q.cs,q.sn},{-q.sn,q.cs}}}){
                double ns=axis[0],nd=axis[1],distance=s*ns+d*nd;
                double radius=(p.length+margin)*std::abs(p.cs*ns+p.sn*nd)+(p.width+margin)*std::abs(-p.sn*ns+p.cs*nd)
                    +(q.length+margin)*std::abs(q.cs*ns+q.sn*nd)+(q.width+margin)*std::abs(-q.sn*ns+q.cs*nd);
                double depth=radius-std::abs(distance);if(depth<=0){part={};break;}
                // In deep multi-part overlaps, individual tire centers can lie
                // across the other body. Always separate away from the vehicle
                // center, otherwise alternating part normals can pull cars back in.
                double center=ds*ns+dd*nd,sign=std::abs(center)>1e-8?(center>=0?1:-1):(distance>=0?1:-1);
                double directed=radius-distance*sign;
                if(directed<part.depth)part={ns*sign,nd*sign,directed};
            }
            if(part.depth>0){
                bodyContact|=(&p-aa.data()<bodyCount&& &q-bb.data()<bodyCount);
                part.sOffset=(p.s+q.s-ds)*.5;part.dOffset=(p.d+q.d-dd)*.5;
                if(part.depth>result.depth)result=part;
            }
        }
        result.bodyContact=bodyContact;return result;
    }
    struct BodyImpact {
        double ns=0,nd=0,depth=0,leverA=0,leverB=0;
    };
    // Course-space contact normal and signed moment arms for the loaded body boxes.
    // The original corner-based separation remains the reference-mode path.
    static BodyImpact bodyImpact(const Car&a,const Car&b,double ds){
        const auto p=collisionShapes(a)[0],q=collisionShapes(b)[0];
        const double dd=a.d-b.d;
        auto span=[](const Shape& box,double s,double d){
            return box.length*std::abs(box.cs*s+box.sn*d)+box.width*std::abs(-box.sn*s+box.cs*d);
        };
        BodyImpact hit{0,0,std::numeric_limits<double>::infinity()};
        for(auto axis:std::array<std::array<double,2>,4>{{{p.cs,p.sn},{-p.sn,p.cs},{q.cs,q.sn},{-q.sn,q.cs}}}){
            const double ns=axis[0],nd=axis[1],offset=ds*ns+dd*nd;
            const double overlap=span(p,ns,nd)+span(q,ns,nd)-std::abs(offset);
            if(overlap<=0)return {};
            if(overlap<hit.depth){
                const double sign=offset<0?-1:1;
                hit={ns*sign,nd*sign,overlap};
            }
        }
        // Use the middle of the overlapping support faces, or the actual
        // incident corner projected onto the opposing face for angled hits.
        const double ts=-hit.nd,td=hit.ns,shift=ds*ts+dd*td;
        auto support=[&](const Shape& box,double sign,double along){
            double lo=along,hi=along;
            auto axis=[&](double s,double d,double extent){
                const double n=s*hit.ns+d*hit.nd,t=(s*ts+d*td)*extent;
                if(std::abs(n)<1e-6){lo-=std::abs(t);hi+=std::abs(t);}
                else {const double v=(n*sign>0?1:-1)*t;lo+=v;hi+=v;}
            };
            axis(box.cs,box.sn,box.length);axis(-box.sn,box.cs,box.width);
            return std::array<double,2>{lo,hi};
        };
        auto ap=support(p,-1,shift),bp=support(q,1,0);
        const double point=(std::max(ap[0],bp[0])+std::min(ap[1],bp[1]))*.5;
        hit.leverA=shift-point;
        hit.leverB=point;
        return hit;
    }
    static bool pairStartsSpin(double load,unsigned tick,int first,int second,int driver){
        // Keep the existing replay-stable threshold and use a separate
        // hash bit so at most half of the qualifying contacts start a spin.
        uint32_t h=uint32_t(tick)*0x9e3779b9u+uint32_t(first*257+second*17+driver);
        h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;h^=h>>16;
        const double threshold=1.25+.24*(double(h&65535u)/65535.-.5);
        return load>=threshold&&(h&0x10000u)==0;
    }
    // APEX presentation: stagger simultaneous launches without changing the
    // event duration, pedal lock, or the unmodified comparison path.
    int impactProfile(unsigned tick,int driver)const{
        const int base=int(tick%114);
        if(!courseBalance||driver<=0)return base;
        const int alternate=(base+19*driver)%114;
        return vr::tables.duration[alternate]==vr::tables.duration[base]?alternate:base;
    }
    double displayedCrashHeight(const vr::State& state)const{
        const double h=state.crashHeight;
        if(!courseBalance||h<=.25||!state.crashRemaining)return h;
        // Six bands alternate high and low arcs. Ease out before wheel contact.
        constexpr double lift[]={.12,-.11,.06,-.15,.16,-.06};
        const double airborne=h-.25;
        return h+lift[state.crashProfile/19]*airborne*airborne/(airborne+.5);
    }
    static double consumePairYaw(Car&c){
        constexpr double damping=4.8;
        const double retained=c.pairYawRate*std::exp(-vrTick*damping);
        const double turn=(c.pairYawRate-retained)/damping;
        c.pairYawRate=std::abs(retained)<.003?0:retained;
        return turn;
    }
    void resolveCars(){
        for(int i=0;i<fieldSize();i++)for(int j=i+1;j<fieldSize();j++){
            auto near=carContact(cars[i],cars[j],.10,track.size);
            if(near.depth<=0)touching[i][j]=false;
            if(!near.bodyContact)bodyTouching[i][j]=false;
        }
        // Revisit contacts after neighbours and rails push back. SAT includes the
        // outer tires and follows body yaw rather than the direction of travel.
        for(int pass=0;pass<12;pass++){
            bool overlap=false;
            for(int i=0;i<fieldSize();i++)for(int j=i+1;j<fieldSize();j++){
                auto&a=cars[i];auto&b=cars[j];auto hit=carContact(a,b,0,track.size);if(hit.depth<=.001)continue;
                double wa=i<players&&drivers[i].timedOut?0:1,wb=j<players&&drivers[j].timedOut?0:1,total=wa+wb;if(total==0)continue;
                const bool apexBodyResponse=courseBalance&&hit.bodyContact&&i<players&&vr::traffic.loaded&&vr::tables.crashReady;
                BodyImpact body;
                if(apexBodyResponse){
                    double ds=a.s-b.s;ds-=std::round(ds/track.size)*track.size;
                    body=bodyImpact(a,b,ds);
                    if(body.depth>0){
                        hit.ns=body.ns;hit.nd=body.nd;hit.depth=body.depth;
                        // On a straight, centred shunt, separate the full
                        // footprints along the impact line. Otherwise a later
                        // exposed-tyre pass could push the pair sideways.
                        if(std::abs(body.ns)>.995&&std::abs(ds*body.nd-(a.d-b.d)*body.ns)<.08&&
                           std::abs(angle(a.heading+a.slip-b.heading-b.slip))<.025){
                            auto edge=[&](const Car&c,double sign){
                                double reach=0;
                                for(const auto& box:collisionShapes(c)){
                                    reach=std::max(reach,sign*(box.s*body.ns+box.d*body.nd)+
                                        box.length*std::abs(box.cs*body.ns+box.sn*body.nd)+
                                        box.width*std::abs(-box.sn*body.ns+box.cs*body.nd));
                                }
                                return reach;
                            };
                            hit.depth=std::max(hit.depth,edge(a,-1)+edge(b,1)-ds*body.ns-(a.d-b.d)*body.nd);
                        }
                    }
                }
                overlap=true;
                double avs=a.speed*std::cos(a.heading),avd=a.speed*std::sin(a.heading),bvs=b.speed*std::cos(b.heading),bvd=b.speed*std::sin(b.heading);
                double closing=std::max(0.0,-((avs-bvs)*hit.ns+(avd-bvd)*hit.nd));
                double relativeSpeed=std::hypot(avs-bvs,avd-bvd);
                bool freshBodyImpact=hit.bodyContact&&pass==0&&!bodyTouching[i][j]&&clock>=nextBodyImpact[i][j]&&relativeSpeed>.8;
                bool freshImpact=freshBodyImpact||(!hit.bodyContact&&!touching[i][j]&&clock>=nextImpact[i][j]&&relativeSpeed>.15);
                if(freshBodyImpact)nextBodyImpact[i][j]=clock+.22;
                if(freshImpact){
                    double ds=a.s-b.s;ds-=std::round(ds/track.size)*track.size;
                    double s=a.s-ds*.5,d=(a.d+b.d)*.5,speed=(a.speed+b.speed)*.5;auto road=track.at(s);
                    bool tyreOnly=!hit.bodyContact;
                    if(tyreOnly){s=a.s+hit.sOffset;d=a.d+hit.dOffset;road=track.at(s);}
                    if(i>=players||!driverDone(i))damageContact(a,s-a.s,d-a.d,closing,tyreOnly);
                    if(j>=players||!driverDone(j))damageContact(b,s-a.s+ds,d-b.d,closing,tyreOnly);
                    double strength=tyreOnly?clamp(relativeSpeed/40,.04,.12):clamp(closing/20,.10,1);
                    if(impactCount<impacts.size()){
                        impacts[impactCount++]={track.position(s,d)+Vec{0,.45,0},Vec{std::sin(road.yaw)*speed*.25,0,std::cos(road.yaw)*speed*.25},strength,i,j,false,tyreOnly?.35:1,tyreOnly};
                        nextImpact[i][j]=clock+.22;
                    }
                }
                touching[i][j]=true;if(pass==0&&hit.bodyContact)bodyTouching[i][j]=true;
                double push=hit.depth+.002;a.s+=hit.ns*push*wa/total;a.d+=hit.nd*push*wa/total;b.s-=hit.ns*push*wb/total;b.d-=hit.nd*push*wb/total;
                // Supplemental exposed-wheel contact must not change speed,
                // heading or the original spin/crash state. Retain separation.
                if(!hit.bodyContact)continue;
                // FEB56D starts from the player/clone, not every NPC pair.
                // Keep separation for authored-course geometry, but do not feed
                // an NPC-NPC nudge into the player's spin/impulse state machine.
                if(vr::traffic.loaded&&vr::tables.loaded&&i>=players)continue;
                double impulse=closing*1.05/total;
                auto apply=[&](Car&c,double vs,double vd){double body=angle(c.heading+c.slip);c.speed=std::hypot(vs,vd);if(c.speed>.001)c.heading=std::atan2(vd,vs);c.slip=angle(body-c.heading);};
                if(apexBodyResponse&&body.depth>0){
                    if(freshBodyImpact&&closing>.05){
                        if(wa){
                            apply(a,avs+hit.ns*impulse,avd+hit.nd*impulse);
                        }
                        if(wb){
                            apply(b,bvs-hit.ns*impulse,bvd-hit.nd*impulse);
                        }
                    }
                    continue;
                }
                if(!vr::tables.loaded&&freshBodyImpact){
                    if(wa)a.impactMotion.start(closing,hit.nd,i);
                    if(wb)b.impactMotion.start(closing,-(hit.nd==0?1:hit.nd),j);
                }
                if(closing>0){if(wa)apply(a,avs+hit.ns*impulse*wa,avd+hit.nd*impulse*wa);if(wb)apply(b,bvs-hit.ns*impulse*wb,bvd-hit.nd*impulse*wb);}

            }
            for(int i=0;i<fieldSize();i++)resolveBoundary(cars[i],0,i);
            if(!overlap)break;
        }
    }
    static double boundaryExtent(const Car&c){double extent=0;for(auto&p:collisionShapes(c))if(p.length>0)extent=std::max(extent,std::abs(p.d)+p.length*std::abs(p.sn)+p.width*std::abs(p.cs));return extent;}
    static constexpr double guardrailReboundScale=.5;
    void resolveBoundary(Car&c,double dt,int index=-1){
        c.wallCooldown=std::max(0.0,c.wallCooldown-dt);
        // Authored pit divider is an internal two-sided wall, not the outer verge.
        // Use the preceding side while penetrating, so a fast crossing cannot swap sides.
        double extent=boundaryExtent(c),previousD=c.d-c.speed*std::sin(c.heading)*dt;
        double dividerD=track.pitDividerLateral(c.s);bool divider=track.pitDivider(c.s,2.4)&&std::abs(c.d-dividerD)<extent+.21+.02;
        int barrierSide=divider?(previousD<dividerD?1:-1):(c.d>=0?1:-1);
        double contactStation=c.s;
        bool cushion=!divider&&track.tyreCushion(c.s,barrierSide);
        bool barrier=divider||cushion||track.boundaryHasBarrier(c.s,barrierSide);
        double body=angle(c.heading+c.slip),edge=divider?(barrierSide*dividerD-.21):track.boundaryEdge(c.s,barrierSide);
        double limit=edge-extent-.02;
        if(!divider&&!track.tunnel(c.s)){
            // The nose and rear of a skewed car meet adjacent sections of a
            // curved guard. Constrain the same collision hull to those limits.
            for(const auto&p:collisionShapes(c))if(p.length>0)for(int a:{-1,1})for(int b:{-1,1}){
                double along=p.s+a*p.length*p.cs-b*p.width*p.sn;
                double lateral=p.d+a*p.length*p.sn+b*p.width*p.cs;
                double cornerLimit=track.boundaryEdge(c.s+along,barrierSide)-barrierSide*lateral-.02;
                if(cornerLimit<limit){limit=cornerLimit;contactStation=c.s+along;}
            }
            if(contactStation!=c.s&&(track.boundaryHasBarrier(contactStation,barrierSide)||barrierSide*c.d<=edge-extent-.02)){
                cushion=track.tyreCushion(contactStation,barrierSide);
                barrier=cushion||track.boundaryHasBarrier(contactStation,barrierSide);
                edge=track.boundaryEdge(contactStation,barrierSide);
            }
        }
        if(!divider&&track.tunnel(c.s)){
            // A skewed/spinning car's front and rear meet different sections
            // of the curved bore. Constrain the whole existing collision hull.
            for(const auto&p:collisionShapes(c))if(p.length>0)for(int a:{-1,1})for(int b:{-1,1}){
                double along=p.s+a*p.length*p.cs-b*p.width*p.sn;
                double lateral=p.d+a*p.length*p.sn+b*p.width*p.cs;
                limit=std::min(limit,std::min(track.tunnelWallEdge(c.s+along,barrierSide),track.boundaryEdge(c.s+along,barrierSide))-barrierSide*lateral-.02);
            }
            double cs=std::cos(body),sn=std::sin(body);
            for(auto p:tunnelBodyHulls.at(c.kind)){
                double along=p[1]*cs-p[0]*sn,lateral=p[0]*cs+p[1]*sn;
                limit=std::min(limit,std::min(track.tunnelWallEdge(c.s+along,barrierSide),track.boundaryEdge(c.s+along,barrierSide))-barrierSide*lateral-.02);
            }
        }
        double gap=limit-barrierSide*c.d;
        if(gap>=0){if(gap>.12)c.wallContact=false;return;}
        const auto face=track.authoredBarrier(contactStation,barrierSide);
        const bool steel=courseBalance&&!divider&&!cushion&&!track.tunnel(contactStation)&&
            (face.distance>0?face.steel:track.guardrail(contactStation,barrierSide)&&!track.terrainWall(contactStation,barrierSide));
        const double reboundScale=steel?guardrailReboundScale:1.;
        if(!steel)c.guardrailReboundSide=0;
        double side=barrierSide;
        double along=0,support=-1e9,damageAlong=0,damageLateral=0;
        bool tireAtWall=false;
        const auto shapes=collisionShapes(c);
        for(const auto&p:shapes)if(p.length>0){
            double projected=side*p.d+p.length*std::abs(p.sn)+p.width*std::abs(p.cs);
            if(projected>support){
                support=projected;along=p.s+side*std::copysign(p.length,p.sn)*p.cs-side*std::copysign(p.width,p.cs)*p.sn;
                tireAtWall=(&p-shapes.data())>=(vr::traffic.loaded?1:4);
                damageAlong=tireAtWall?p.s:along;
                damageLateral=tireAtWall?p.d:side*projected;
            }
        }
        double forwardVelocity=c.speed*std::cos(c.heading),sideVelocity=c.speed*std::sin(c.heading);
        // APEX boundary adapter: resolve impact in the local rail tangent frame.
        // Ignore abrupt edge/topology switches when estimating a smooth wall slope.
        double tangent=0;
        if(!divider){double before=track.boundaryEdge(c.s-2,barrierSide),after=track.boundaryEdge(c.s+2,barrierSide);if(std::abs(after-before)<4)tangent=std::atan(side*(after-before)/4);}
        double railForward=forwardVelocity*std::cos(tangent)+sideVelocity*std::sin(tangent);
        double railNormal=-forwardVelocity*std::sin(tangent)+sideVelocity*std::cos(tangent);
        double closing=std::max(0.0,side*(railNormal+c.yawRate*along));
        double incidence=std::atan2(closing,std::max(.1,std::abs(railForward)));
        double blend=clamp((incidence-10*pi/180)/(15*pi/180),0,1);blend=blend*blend*(3-2*blend);
        double impactEnergy=wallImpactEnergy(closing);blend*=wallEventBlend(impactEnergy);
        bool fresh=!c.wallContact;c.wallContact=true;c.d=side*limit;
        if(barrier&&fresh&&c.wallCooldown<=0&&index>=0&&(index>=players||!driverDone(index)))
            damageContact(c,damageAlong,damageLateral,closing*(cushion?.65:1.),tireAtWall);
        if(cushion){
            // Tyres absorb the outward component, with no metal sparks or
            // automatic ROM wall-flip. Keep tangential motion and allow escape.
            sideVelocity-=side*std::max(0.,side*sideVelocity)*(1.02+.06*impactEnergy);
            forwardVelocity*=clamp(1-closing*.018*impactEnergy,.72,1.);
            c.speed=std::hypot(forwardVelocity,sideVelocity);
            if(c.speed>.001)c.heading=std::atan2(sideVelocity,forwardVelocity);
            c.slip=angle(body-c.heading);c.yawRate*=std::exp(-dt*8);return;
        }
        if(!barrier){
            // Keep cars on the flat playable shoulder without an invisible metal
            // rail: remove outward motion gently, never bounce, spark or kick yaw.
            c.wallContact=false;
            if(c.reversing){c.speed=0;c.yawRate=0;return;}
            sideVelocity-=side*std::max(0.0,side*sideVelocity);forwardVelocity*=std::exp(-dt*1.8);
            c.speed=std::hypot(forwardVelocity,sideVelocity);if(c.speed>.001)c.heading=std::atan2(sideVelocity,forwardVelocity);
            c.slip=angle(body-c.heading);c.yawRate*=std::exp(-dt*3);return;
        }
        if(barrier&&fresh&&c.wallCooldown<=0&&closing>.8&&index>=0&&impactCount<impacts.size()){
            const double sparkStation=steel?contactStation:c.s+along;
            const double yaw=track.at(sparkStation).yaw+tangent;
            const double speed=std::copysign(std::max(.001,std::abs(railForward))*.15,railForward);
            // Start the streaks against the track-facing side of the rail mesh.
            Vec at=track.position(sparkStation,side*(edge-(steel?.58:.16)))+Vec{0,.55,0};
            impacts[impactCount++]={at,Vec{std::sin(yaw)*speed,0,std::cos(yaw)*speed},clamp(closing/20,.12,1)*impactEnergy,index,index,true,impactEnergy};
            c.wallCooldown=.24;
        }
        if(c.reversing){c.speed=0;c.yawRate=0;c.heading=angle(body-pi);c.slip=pi;return;}
        if(!vr::tables.loaded&&fresh&&index>=0)c.impactMotion.start(closing,-side,index);
        auto&v=c.vrState;
        bool activeEvent=v.collisionTimer>0||v.crashRemaining>0||v.spinPhase!=0||v.pendingSpin!=0;
        if(blend==0&&!activeEvent){
            // A grazing scrape projects out the wall-normal motion. No fixed
            // ROM yaw bias or speed-only airborne crash is introduced here.
            railNormal-=side*std::max(0.,side*railNormal)*(1.+.02*reboundScale);
            railForward*=std::exp(-dt*.10);
            forwardVelocity=railForward*std::cos(tangent)-railNormal*std::sin(tangent);
            sideVelocity=railForward*std::sin(tangent)+railNormal*std::cos(tangent);
            c.speed=std::hypot(forwardVelocity,sideVelocity);
            if(c.speed>.001)c.heading=std::atan2(sideVelocity,forwardVelocity);
            c.slip=angle(body-c.heading);c.yawRate*=std::exp(-dt*6);
            if(c.vrReady){v.speed=float(c.speed/32.);v.motionHeading=vr::wrap16(int(std::round(-(track.at(c.s).yaw+c.heading)*65536/vr::turn)));}
            return;
        }
        railForward*=clamp(1-closing*.012*blend,.70,1)*std::exp(-dt*(.1+.6*blend));
        forwardVelocity=railForward*std::cos(tangent)-railNormal*std::sin(tangent);
        sideVelocity=railForward*std::sin(tangent)+railNormal*std::cos(tangent);
        c.speed=std::hypot(forwardVelocity,sideVelocity);
        if(c.speed>.01)c.heading=std::atan2(sideVelocity,forwardVelocity);
        c.slip=angle(body-c.heading);
        if(fresh)c.yawRate=clamp(c.yawRate-side*closing*along*.12*blend,-4.5,4.5);
        c.yawRate*=std::exp(-dt*2);
    }
    // Adapter for the translated normal VR path. The source refresh is
    // 16 MHz/(656*424); player dynamics execute on every second display frame.
    // APEX retains its own course projection and contact solver. Its world speed
    // uses index/3.6, i.e. 32 world m/s per internal speed unit; that is an adapter
    // convention, not a claim about the ROM's original SI scale.
    static constexpr double vrTick=2.0*656*424/16000000.0;
    double playerRoadTurn(double s,double advance)const{
        return courseBalance?angle(track.at(s+advance).yaw-track.at(s).yaw):track.at(s).curve*advance;
    }
    double rearSand(const Car& c)const{
        if(!courseBalance||practice||!track.looseSandDeposit(c.s,3.)||c.crashHeight>.12||c.crestLift>.12)return 0;
        const double yaw=c.heading+c.slip;
        const double along=c.s-1.85*std::cos(yaw), lateral=c.d-1.85*std::sin(yaw);
        const double ds=1.1*std::sin(yaw), dd=1.1*std::cos(yaw);
        const double left=track.looseSand(along+ds,lateral-dd);
        const double right=track.looseSand(along-ds,lateral+dd);
        return .36*(left+right)+.28*std::max(left,right);
    }
    // APEX traffic etiquette: a third car waits behind an occupied two-wide row.
    // Never moves a car sideways or changes the player's controls.
    double twoWidePaceCap(const Car&c,int index)const{
        if(!twoWideTraffic||!courseBalance||phase!=Phase::Racing||clock<6||index<players)return 1e20;
        auto onMain=[&](const Car&o){return o.d>=-track.pavedEdge(o.s,-1)-.7&&o.d<=track.pavedEdge(o.s,1)+.7;};
        if(!onMain(c))return 1e20;
        if(c.speed<45./3.6)return 1e20; // Parking recovery takes priority over race etiquette.
        double cap=1e20,horizon=clamp(35+c.speed*.5,35,85);
        auto gapTo=[&](const Car&o){double g=o.s-c.s;return g-std::round(g/track.size)*track.size;};
        for(int j=0;j<fieldSize();j++)if(j!=index&&onMain(cars[j])&&cars[j].speed<15./3.6&&std::abs(gapTo(cars[j]))<horizon+30)return 1e20;
        auto eligible=[&](int j,double g){const auto&o=cars[j];return j!=index&&o.speed>15./3.6&&!o.reversing&&onMain(o)&&g<horizon&&(g>.25||(g>=-.25&&j<index));};
        for(int a=0;a<fieldSize();a++){double ga=gapTo(cars[a]);if(!eligible(a,ga))continue;
            for(int b=a+1;b<fieldSize();b++){double gb=gapTo(cars[b]);if(!eligible(b,gb)||std::abs(ga-gb)>7||std::abs(cars[a].d-cars[b].d)<2.7)continue;
                double lead=std::max(0.,std::min(cars[a].speed*std::cos(cars[a].heading),cars[b].speed*std::cos(cars[b].heading)));
                double closing=std::max(0.,c.speed-lead),space=13+closing*.65;
                cap=std::min(cap,std::max(0.,lead+(std::min(ga,gb)-space)/1.4));
            }
        }
        return cap;
    }
    void planComputerPass(Car&c,int index,double cruise,double limit){
        // Adapter for authored courses, which have no ROM per-car DD route.
        // Reserve a clear lane BEFORE the original close-range brake engages.
        if(!courseBalance||clock<2||clock<c.passUntil||std::abs(track.at(c.s+30).curve)>.012)return;
        if(twoWidePaceCap(c,index)<cruise)return;
        double horizon=clamp(30+std::max(0.,cruise-45)*3,45,115);
        auto gapTo=[&](const Car&o){double gap=o.s-c.s;return gap-std::round(gap/track.size)*track.size;};
        bool blocked=false;
        for(int j=0;j<fieldSize();j++)if(j!=index){const auto&o=cars[j];double gap=gapTo(o);
            if(gap>5&&gap<horizon&&o.speed<cruise-2&&(std::abs(o.d-c.passLane)<3.2||std::abs(o.d-c.d)<3.2)){blocked=true;break;}}
        if(!blocked)return;
        auto cost=[&](double lane){double score=std::abs(lane-c.d)*1.25;
            for(int j=0;j<fieldSize();j++)if(j!=index){const auto&o=cars[j];double gap=gapTo(o);
                if(std::abs(gap)<8&&((o.d-c.d)*(o.d-lane)<=0||std::abs(o.d-lane)<2.9))score+=10000;
                if(gap>0&&gap<horizon&&std::abs(o.d-lane)<3.2&&o.speed<cruise-1)score+=400/(8+gap)+(cruise-o.speed);
                double t=clamp(std::abs(lane-c.d)/2.2+.75,.75,4.5),future=gap+(o.speed-cruise)*t;
                if(gap<0&&gap>-45&&future>-9&&std::abs(o.d-lane)<3.2)score+=1000;
            }return score;};
        double best=clamp(c.passLane,-limit,limit),bestCost=cost(best);
        for(double lane:{-8.,-4.,0.,4.,8.}){lane=clamp(lane,-limit,limit);double candidate=cost(lane);if(candidate+2<bestCost){best=lane;bestCost=candidate;}}
        if(std::abs(best-c.passLane)>1){c.passLane=best;c.passUntil=clock+4;}
    }
    // APEX authored-course adapter: a stationary obstacle has no ROM DD route.
    // Normal traffic pace/steering remain in moveComputerVR. Only a trapped
    // low-speed car uses the bounded, collision-checked parking manoeuvre.
    bool stoppedTraffic(Car&c,double dt,int index){
        const bool queueAvoidance=party||track.kind<5;
        auto&r=stoppedRecovery[index];
        if(!courseBalance||phase!=Phase::Racing||clock<(party?.35:2.))return false;
        auto gapTo=[&](const Car&o){double gap=o.s-c.s;return gap-std::round(gap/track.size)*track.size;};
        Car straight=c;straight.heading=straight.slip=0;
        double width=boundaryExtent(straight),limit=track.widthAt(c.s)/2-width-.4;
        int obstacle=r.obstacle;
        if(obstacle>=0&&(gapTo(cars[obstacle])< -10||gapTo(cars[obstacle])>280||cars[obstacle].speed>2.5))obstacle=-1;
        // A second parked car may now be directly ahead of the chosen detour.
        if(queueAvoidance && obstacle>=0 && !r.stage && gapTo(cars[obstacle])>0 &&
           std::abs(cars[obstacle].d-c.d)>width+boundaryExtent(cars[obstacle])+.7)
            obstacle=-1;
        if((track.kind==5||track.kind==6)&&obstacle>=0){
            const auto& other=cars[obstacle];
            if(!track.paved(other.s,other.d,1.0)||
               (!r.stage&&!r.hasLane&&std::abs(other.d-c.d)>width+boundaryExtent(other)+.7))obstacle=-1;
        }
        if(obstacle<0){
            // A stationary player can obstruct a whole column. Plan around the
            // player first, leaving following distance to the moving queue.
            if(queueAvoidance){
                double ahead=clamp(100+c.speed*2,100,260);
                for(int j=0;j<players;j++){
                    const auto&o=cars[j];double g=gapTo(o);
                    if(o.speed<2&&g>0&&g<ahead&&std::abs(o.d-c.d)<width+boundaryExtent(o)+.9){obstacle=j;ahead=g;}
                }
            }
            double nearest=obstacle>=0?0:clamp(35+c.speed*3,45,260);
            for(int j=0;j<fieldSize();j++)if(j!=index){const auto&o=cars[j];double gap=gapTo(o);
                if(o.speed<2&&gap>0&&gap<nearest&&std::abs(o.d-c.d)<width+boundaryExtent(o)+.7){obstacle=j;nearest=gap;}
            }
        }
        if(obstacle<0){
            if(r.stage){c.heading=angle(c.heading+c.slip);c.slip=0;c.reversing=false;c.speed=0;}
            r={};return false;
        }
        const auto&other=cars[obstacle];double gap=gapTo(other);
        bool newObstacle=r.obstacle!=obstacle;
        if(newObstacle){if(r.stage){c.heading=angle(c.heading+c.slip);c.slip=0;c.reversing=false;c.speed=0;}r={};}
        r.obstacle=obstacle;
        auto laneClear=[&](double lane,bool committed=false){
            for(double s:{c.s,c.s+std::max(0.,gap)*.5,other.s,other.s+12}){
                if(std::abs(lane)+width+.35>track.widthAt(s)/2||!track.paved(s,lane))return false;
                if(track.pitDivider(s)&&(c.d-track.pitDividerLateral(s))*(lane-track.pitDividerLateral(s))<=0)return false;
            }
            for(int j=0;j<fieldSize();j++)if(j!=index&&j!=obstacle){double g=gapTo(cars[j]);
                if(queueAvoidance&&j>=players&&g>7&&obstacle<players)continue;
                if(g>(committed?4:-12)&&g<gap+14&&std::abs(cars[j].d-lane)<width+boundaryExtent(cars[j])+.5)return false;
            }
            return true;
        };
        if(newObstacle||!r.hasLane||!laneClear(r.lane,true)){
            double spacing=width+boundaryExtent(other)+(queueAvoidance?1.45:.75),best=0,cost=1e9;
            for(double candidate:{other.d-spacing,other.d+spacing,other.d-spacing-2,other.d+spacing+2,other.d-spacing-4,other.d+spacing+4}){
                double lane=clamp(candidate,-limit,limit);
                if(std::abs(lane-other.d)<spacing-.01||!laneClear(lane))continue;
                double score=std::abs(lane-c.d)+(c.passLane*lane<0?.3:0);
                if(score<cost){best=lane;cost=score;}
            }
            r.hasLane=cost<1e9;if(r.hasLane)r.lane=best;
        }
        if(!r.hasLane){
            // On SPECIAL the forward corridor can approach a blocked lane
            // under braking and release the queue as soon as it clears.
            if(track.kind!=5&&track.kind!=6)c.computerTargetSpeed=0;
            if(r.stage){c.speed=0;c.throttle=0;c.heading=angle(c.heading+c.slip);c.slip=0;c.reversing=false;r.stage=0;r.blocked=0;return true;}
            return false;
        }
        c.passLane=r.lane;c.passUntil=clock+2;
        if(!r.stage){
            bool trapped=gap<10&&gap> -2&&c.speed<2.5&&std::abs(other.d-c.d)<width+boundaryExtent(other)+.5;
            r.blocked=trapped?r.blocked+dt:0;
            if(r.blocked<.6)return false;
            r.stage=queueAvoidance&&gap>=7?2:1;r.remaining=4.2;r.blocked=0;c.speed=0;
        }
        double side=r.lane-c.d;
        // A low-speed bicycle arc changes direction gradually, not a lateral warp.
        Car beforePose=c;
        double body=angle(c.heading+c.slip),speed=0;
        if(r.stage==1){
            speed=r.backed<6?std::min(2.,(6-r.backed)/dt):0; // Bounded reverse, body direction retained.
            // Unwind steering near the edge so reversing does not wedge the rear wheel.
            if(std::abs(c.d)>limit-1.0)body+=clamp(-body,-speed*dt*.33,speed*dt*.33);
            c.reversing=true;c.heading=angle(body-pi);c.slip=pi;
        }else{
            double wanted=clamp(std::atan2(side,2.),-1.05,1.05);
            speed=3.;body+=clamp(angle(wanted-body),-speed/3.1*std::tan(.8)*dt,speed/3.1*std::tan(.8)*dt);
            c.reversing=false;c.heading=body;c.slip=0;
        }
        c.wheelAngle=r.stage==1?0:clamp(side*.25,-.8,.8);
        Car probe=c;probe.speed=speed;
        probe.s+=speed*std::cos(c.heading)*dt;probe.d+=speed*std::sin(c.heading)*dt;
        bool clear=std::abs(probe.d)+boundaryExtent(probe)+.2<track.widthAt(probe.s)/2&&track.paved(probe.s,probe.d);
        for(int j=0;j<fieldSize()&&clear;j++)if(j!=index){
            auto before=carContact(beforePose,cars[j],.08,track.size),after=carContact(probe,cars[j],.08,track.size);
            if(after.depth>.001){
                double ds=gapTo(cars[j]),next=ds-(probe.s-beforePose.s);
                double d=cars[j].d-beforePose.d,nd=cars[j].d-probe.d;
                auto physicalBefore=carContact(beforePose,cars[j],0,track.size),physicalAfter=carContact(probe,cars[j],0,track.size);
                if(before.depth<=.001||physicalAfter.depth>std::max(.001,physicalBefore.depth+.0001)||next*next+nd*nd<=ds*ds+d*d)clear=false;
            }
        }
        if(clear){c.s=probe.s;c.d=probe.d;c.speed=speed;r.blocked=0;r.remaining-=speed*dt;if(r.stage==1)r.backed+=speed*dt;}
        else{c.speed=0;c.heading=beforePose.heading;c.slip=beforePose.slip;c.reversing=beforePose.reversing;c.wheelAngle=beforePose.wheelAngle;r.blocked+=dt;}
        c.throttle=r.stage==2&&clear?.25:0;c.yawRate=0;
        c.tireAngle=angle(c.tireAngle+(r.stage==1?-1:1)*drive::wheelTravel(c.speed,dt));
        c.computerGuideD=c.d;c.computerGuideVelocity=0;c.computerClock=0;
        c.vrState.speed=float(c.speed/32);c.roll=c.pitch=0;resolveBoundary(c,dt,index);
        if(r.stage==1&&(r.remaining<=0||r.backed>=6-1e-6||r.blocked>.4)){r.stage=2;r.blocked=0;}
        else if(r.stage==2){
            if(std::abs(side)<.35||gap< -7){r.stage=0;r.blocked=0;c.heading=body;c.slip=0;c.reversing=false;}
            else if(r.blocked>.5&&r.backed<6-1e-6){r.stage=1;r.remaining=std::min(4.2,6-r.backed);r.blocked=0;}
        }
        return true;
    }
    double opponentBattleScale(const Car&c,double dt,int index){
        double gap=0,best=1e30;bool active=false;
        if(opponentBattles&&courseBalance&&!practice&&phase==Phase::Racing&&clock>6&&index>=players){
            for(int p=0;p<players;p++){
                const auto&human=cars[p];double distance=std::abs(c.s-human.s);
                if(drivers[p].finished||drivers[p].timedOut||human.speed<45./3.6||human.reversing||human.vrState.spinPhase)continue;
                if(distance<best){best=distance;gap=c.s-human.s;active=true;}
            }
        }
        int count=0,ahead=0;double leader=c.s;
        for(int j=0;j<fieldSize();j++){
            const auto&other=cars[j];
            if(!std::isfinite(other.s)||std::abs(other.d)>track.widthAt(other.s)/2+100)continue;
            if(j<players&&(drivers[j].finished||drivers[j].timedOut||other.speed<45./3.6||other.reversing))continue;
            count++;leader=std::max(leader,other.s);
            if(other.s>c.s+.01||(std::abs(other.s-c.s)<=.01&&j<index))ahead++;
        }
        double engagement=clamp((clock-6)/6.,0,1),rank=count>1?clamp(ahead/double(count-1),0,1):.5;
        double rankOffset=-.04+.09*rank;
        auto ease=[](double t){t=clamp(t,0,1);return t*t*(3-2*t);};
        // Rank controls the field. A close encounter retains its passing intent
        // until clear, rather than settling into a permanent following gap.
        double spread=ease((leader-c.s-300)/900.);
        rankOffset+=(.05-rankOffset)*spread;
        double encounter=1-ease((std::abs(gap)-100)/140.);
        double scale=opponentBattle[index].update(gap,dt,active,engagement,rankOffset,encounter);
        opponentBattle[index].converge(active?std::max(opponentBattle[index].paceBlend,spread*engagement):0,dt);
        if(!opponentBattles||!courseBalance)return 1.;
        double bend=std::max({std::abs(track.at(c.s).curve),std::abs(track.at(c.s+40).curve),std::abs(track.at(c.s+80).curve)});
        double reserve=1-clamp((bend-.006)/.006,0,1);
        // Reduce the lead pack's courtesy slowdown on the fast circuits.
        // Retain the full allowance through Monaco's tight street sections.
        if(scale<1&&track.kind!=5)scale=1+(scale-1)*(track.kind==4?.18:.55);
        return scale>1?1+(scale-1)*reserve:scale;
    }
    void move(Car&c,Input in,double dt,int index=-1){
        struct RideStep{Car&c;const Track&t;double dt;~RideStep(){updateCrestRide(c,t,dt);}} ride{c,track,dt};
        if(damageEnabled()&&phase==Phase::Racing&&!c.reversing&&c.speed>5&&
           !vr::pedalsBlocked(c.vrState)&&c.crashHeight<.08){
            const double slip=std::max(std::abs(c.slip),.55*std::abs(c.driftYaw));
            const double slide=clamp((slip-.045)/.26,0,1);
            // The native handling has no individual wheel-lock signal. Use
            // hard braking under lateral load as an APEX wear input.
            const double lock=clamp((in.brake-.72)/.28,0,1)*
                clamp((c.speed-12)/18,0,1)*std::max(slide,clamp(std::abs(c.steer)*1.5,0,1));
            c.damage.wearTyres(c.speed*dt,slide,lock);
        }
        in.gas=clamp(in.gas,0,1);in.brake=clamp(in.brake,0,1);in.steer=clamp(in.steer,-1,1);
        c.throttle=in.gas;
        c.roughness+=(track.offRoad(c.s,c.d)-c.roughness)*(1-std::exp(-dt*10));
        // Hold brake at rest to select reverse; speed remains a magnitude and
        // heading remains the velocity direction for contacts and race progress.
        if(!c.reversing){
            c.reverseHold=(!vr::tables.loaded||!vr::pedalsBlocked(c.vrState))&&c.speed<.4&&in.brake>.5&&in.gas<.1?c.reverseHold+dt:0;
            if(c.reverseHold>=.35){
                double body=angle(c.heading+c.slip);c.reversing=true;c.speed=0;
                c.heading=angle(body-pi);c.slip=pi;c.yawRate=0;
            }
        }
        if(c.reversing){
            c.driftYaw=0;c.vrReady=false;
            c.steer+=clamp(in.steer-c.steer,-5*dt,5*dt);c.wheelAngle=c.steer*steeringLock(c.speed);
            double acceleration=in.brake*5-in.gas*25-.6;
            c.speed=clamp(c.speed+acceleration*dt,0,8);
            c.tireAngle=angle(c.tireAngle-(drive::wheelTravel(c.speed,dt)));
            double yaw=-c.speed/3.1*std::tan(c.wheelAngle);c.yawRate=yaw;c.rotation+=yaw*dt;
            auto road=track.at(c.s);double advance=c.speed*std::cos(c.heading)*dt;
            c.heading=angle(c.heading+yaw*dt-playerRoadTurn(c.s,advance));c.slip=pi;
            c.s+=advance;c.d+=c.speed*std::sin(c.heading)*dt;
            resolveBoundary(c,dt,index);
            c.acceleration+=(-acceleration-c.acceleration)*(1-std::exp(-dt*7));
            c.roll*=std::exp(-dt*6);c.pitch+=(clamp(-c.acceleration*.0015,-.025,.035)-c.pitch)*(1-std::exp(-dt*6));
            c.rearGrip=1;c.previousGas=0;c.entryLoad=0;c.tractionLoad=0;
            if(c.speed==0&&in.gas>.1){c.heading=angle(c.heading+c.slip);c.slip=0;c.yawRate=0;c.reversing=false;c.reverseHold=0;}
            return;
        }
        auto& impact=c.impactMotion;
        if(impact.left>0){
            impact.left=std::max(0.,impact.left-dt);
            double phase=1-impact.left/impact.duration;
            double arc=4*phase*(1-phase);
            c.crashHeight=impact.height*arc;
            c.visualYaw=angle(impact.direction*2*pi*phase*(2-phase));
            c.visualRoll=impact.direction*arc*impact.height*.53;
            c.visualPitch=std::sin(2*pi*phase)*impact.height*.29;
            c.speed*=std::exp(-dt*1.1);
            c.slip*=std::exp(-dt*6);
            in={};
            if(!impact.left)c.visualPitch=c.visualRoll=c.visualYaw=c.crashHeight=0;
        }
        c.driftYaw=0;c.vrReady=true;
        if(index>=players)opponentBattle[index].worldScale=opponentBattleScale(c,dt,index);
        const auto spec=drivingPerformance(c);bool balanced=vehicleBalance&&courseBalance;
        c.tireAngle=angle(c.tireAngle+drive::wheelTravel(c.speed,dt));
        // Two-axle arcade tire model: body yaw and momentum are independent.
        // Rear saturation changes yaw torque, rather than painting a drift angle.
        bool countering=in.steer*c.slip<-.02;
        double steeringRate=countering?16:std::abs(in.steer)<std::abs(c.steer)?5.0:4.5;
        steeringRate*=spec.response;
        // Ease fine corrections without slowing full-lock or recovery inputs.
        const double stability=index<players&&!countering ? clamp((c.speed-22.)/48.,0.,1.) : 0.;
        const double fine=in.wheel?0.:clamp((.35-std::abs(in.steer))/.23,0.,1.);
        const double targetSteer=in.steer*(1.-.56*stability*fine*fine*(3.-2.*fine));
        c.steer+=clamp(targetSteer-c.steer,-steeringRate*dt,steeringRate*dt);
        double speed=c.speed,counterLock=c.steer*c.slip<0?clamp(std::abs(c.slip)*1.2,0,.65):0;
        // Ease small player inputs while preserving full lock and AI steering inversion.
        double response=index<players ? 1.-.42*(1.-std::abs(c.steer))*clamp((76.-speed)/32.,0.,1.) : 1.;
        double delta=c.steer*(drive::lock(speed)*response+counterLock),grip=drive::lateralGrip(speed)*(balanced?spec.grip:c.kind==1?1.10:1);c.wheelAngle=delta;
        // Build cornering reserve on a lift before turn-in. Bleed off as the wheel stays turned.
        if(index<players){
            const double baseGrip=grip;
            const double entry=clamp((.9-std::abs(c.steer))/.5,0.,1.);
            const double pedal=clamp(in.gas,0.,1.);
            const double rate=12.*entry+10.*pedal+.4;
            c.entryLoad+=((1.-pedal)*entry-c.entryLoad)*(1.-std::exp(-dt*rate));
            grip*=1.+.95*c.entryLoad*clamp((std::abs(c.steer)-.4)/.6,0.,1.)*clamp((speed-38.)/32.,0.,1.);
            // Preserve lateral grip when lifting mid-corner, including light steering.
            // Fade in from 180 to 252 km/h, without stacking a second entry multiplier.
            const double fast=clamp((speed-50.)/20.,0.,1.);
            const double braking=clamp(in.brake,0.,1.);
            const double reserve=(1.-pedal)*(.12+.04*braking);
            grip+=baseGrip*fast*fast*(3.-2.*fast)*reserve;
            // Extra high-speed cornering reserve fades out with slip and braking.
            const double settled=clamp((.06-std::abs(c.slip))/.035,0.,1.);
            const double turning=clamp((std::abs(c.steer)-.20)/.25,0.,1.);
            grip+=baseGrip*.065*fast*fast*(3.-2.*fast)*settled*turning*(1.-braking);
        }
        double demand=std::abs(speed*speed*std::tan(delta)/3.1);
        double stress=clamp((demand/grip-.55)/1.4,0,1)*smoothSpeed(speed);
        // Progressive breakaway: give a short drift a stable rear axle. Sustained
        // excessive demand builds load until that support smoothly fades away.
        // Neutral/counter-steering releases load; ordinary cornering never builds it.
        double overload=clamp((demand/grip-1.9)/2.5,0,1)*smoothSpeed(speed);
        double loading=overload>.05?overload*.34*(!balanced&&c.kind==1?.82:1):-1.4;
        if(countering)loading=-2.8;
        c.tractionLoad=clamp(c.tractionLoad+loading*dt,0,1);
        double breakaway=clamp((c.tractionLoad-.5)/.5,0,1);breakaway=breakaway*breakaway*(3-2*breakaway);
        double lift=clamp((c.previousGas-in.gas)*3,0,1)*(countering?.2:1);c.previousGas+=(in.gas-c.previousGas)*(1-std::exp(-dt*5));
        double rearTarget=1-stress*((.035*in.gas+.18*in.brake+.085*lift)*(!balanced&&c.kind==1?.70:1)*(.8+.2*breakaway));
        c.rearGrip+=(clamp(rearTarget+(countering?.16:0),.32,1)-c.rearGrip)*(1-std::exp(-dt*(countering?12:7)));
        double frontCap=grip*.46*std::sqrt(std::max(.35,1-.14*in.brake*in.brake));
        double rearCap=grip*.54*c.rearGrip*std::sqrt(std::max(.45,1-.08*in.gas*in.gas))*1.04*(!balanced&&c.kind==1?1.06:1);
        rearCap*=1-.10*rearSand(c)*clamp((speed-6)/20,0,1);
        if(damageEnabled()){
            frontCap*=c.damage.frontAuthority(speed,c.kind);
            rearCap*=1-c.damage.rearLoss(speed,c.kind);
        }
        double longitudinal=speed*std::cos(c.slip),lateral=-speed*std::sin(c.slip);
        // A low-speed floor keeps the stiffer rear tyre stable at 120 Hz.
        double denominator=std::max(13.0,std::abs(longitudinal));
        double frontSlip=delta-std::atan2(lateral+1.5*c.yawRate,denominator);
        double rearSlip=-std::atan2(lateral-1.6*c.yawRate,denominator);
        // Trail braking unloads the rear axle. Restore grip as slip builds or the driver unwinds.
        double trail=0;
        if(index<players && in.brake>0 && !countering && !c.reversing && track.offRoad(c.s,c.d)==0){
            const double turn=clamp((std::abs(c.steer)-.1)/.4,0.,1.);
            const double recovery=clamp((.12-std::abs(c.slip))/.065,0.,1.);
            trail=turn*recovery*clamp((speed-14.)/24.,0.,1.)*clamp(in.brake/.65,0.,1.)*(1.-breakaway);
        }
        double frontForce=frontCap*std::tanh(frontSlip*drive::frontStiffness);
        double rearForce=rearCap*std::tanh(rearSlip*drive::rearStiffness*(1.-.51*trail));
        double sideForce=frontForce+rearForce;
        double tow=0;
        if(index>=0&&!nonContact)for(int j=0;j<fieldSize();++j)if(j!=index){
            double gap=cars[j].s-c.s;
            if(gap>0&&gap<30) tow=std::max(tow,clamp((30-gap)/20,0,1)*clamp(1-std::abs(cars[j].d-c.d)/2.,0,1));
        }
        bool mt=index>=0&&index<players&&manual[index];
        auto motor=drive::power(c.vrState,speed,spec.speed,in.gas,in.brake,mt,mt?shiftRequest[index]:0,tow,dt);
        if(mt)shiftRequest[index]=0;
        double thrust=motor.thrust;
        double velocityYaw=(thrust*std::sin(c.slip)+sideForce*std::cos(c.slip))/std::max(5.0,speed);
        double driftSupport=(1-breakaway)*(countering?1.0:3.0);
        double yawAcceleration=(1.5*frontForce-1.6*rearForce)/3.6-c.yawRate*(countering?1.26:.16)-(c.yawRate-velocityYaw)*driftSupport;
        c.yawRate=clamp(c.yawRate+yawAcceleration*dt,-4.5,4.5);
        // Settle small residual yaw near neutral. Never steer toward a track heading.
        if(stability>0 && std::abs(c.steer)<.1 && std::abs(in.steer)<.1){
            const double settle=stability*(1.-std::abs(c.steer)*10.)*
                clamp((.48-std::abs(c.yawRate))/.28,0.,1.)*
                clamp((.035-std::abs(c.slip))/.02,0.,1.)*(1.-breakaway);
            const double decay=std::exp(-12.*settle*dt);
            c.yawRate*=decay;
            c.slip*=decay;
        }
        // Lateral scrub vanishes on straights. Keep the AI on its planned corner pace.
        double scrub=index<players ? std::abs(sideForce)*(.09+.15*clamp((70.-speed)/40.,0.,1.)) : 0.;
        const double offRoad=track.offRoad(c.s,c.d);
        double gentleTurn=0.;
        // Reduce powered corner losses only on clean, high-speed player turns.
        if(index<players && offRoad==0 && in.gas>.5 && in.brake<.1 && !countering){
            auto fade=[](double t){t=clamp(t,0.,1.);return t*t*(3.-2.*t);};
            const double clean=(1.-breakaway)*(1.-fade((std::abs(c.slip)-.025)/.03));
            const double power=fade((in.gas-.5)*2.)*(1.-fade(in.brake*10.));
            const double turn=fade((std::abs(c.steer)-.10)/.50);
            // Blend back to straight-line drive on mild, fully powered turns.
            // Preserve engine drag, gearing, damage and the original top speed.
            if(in.brake==0 && !c.reversing){
                gentleTurn=fade((in.gas-.9)/.09)*(1.-fade((std::abs(c.steer)-.25)/.15))
                    *(1.-fade((std::abs(c.slip)-.035)/.02))*(1.-breakaway);
            }
            scrub*=1.-.95*clean*power*fade((speed-40.)/30.)*(1.-turn);
        }
        double drag=motor.drag+scrub+std::abs(std::sin(c.slip))*5+offRoad*(8+.003*speed*speed);
        double acceleration=thrust*std::cos(c.slip)-sideForce*std::sin(c.slip)-drag;
        if(gentleTurn>0)acceleration+=(thrust-motor.drag-acceleration)*gentleTurn;
        acceleration*=acceleration>0?spec.acceleration:1+(spec.braking-1)*in.brake;
        // Stretch player gear intervals without changing the zero-force speed or braking.
        if(index<players && acceleration>0 && in.gas>0) acceleration/=1.16;
        if(speed<4){c.yawRate+=(speed/3.1*std::tan(delta)-c.yawRate)*(1-std::exp(-dt*10));velocityYaw=c.yawRate;c.heading=angle(c.heading+c.slip);c.slip=0;}
        else c.slip=angle(c.slip+(c.yawRate-velocityYaw)*dt);
        c.rotation+=c.yawRate*dt;
        c.acceleration+=(acceleration-c.acceleration)*(1-std::exp(-dt*7));
        c.speed=std::max(0.,c.speed+acceleration*dt);
        c.vrState.speed=float(c.speed/32);c.vrState.index=int(c.speed*3.6);
        const double pull=damageEnabled()&&track.paved(c.s,c.d)?c.damage.frontPull(c.speed,in.brake,c.kind):0.;
        double advance=c.speed*std::cos(c.heading+pull)*dt;
        c.heading=angle(c.heading+velocityYaw*dt-playerRoadTurn(c.s,advance));c.s+=advance;c.d+=c.speed*std::sin(c.heading+pull)*dt;
        c.roll+=(clamp(c.yawRate*c.speed*.0009,-.035,.035)-c.roll)*(1-std::exp(-dt*6));
        c.pitch+=(clamp(-c.acceleration*.0015,-.025,.035)-c.pitch)*(1-std::exp(-dt*6));
        resolveBoundary(c,dt,index);
    }
    static double smoothSpeed(double v){return clamp((v-18)/22,0,1);}
    void tickAttract(double dt){
        if(phase!=Phase::Title)return;
        clock+=dt;impactCount=0;
        // The index selects the computer controller; -1 would leave NPCs
        // coasting with zero pedals until the entire title grid stops.
        for(int i=0;i<fieldSize();i++)move(cars[i],ai(i),dt,i);
        resolveCars();
    }
    void tick(Input input,double dt,Input second={}){tickPlayers({input,second,Input{},Input{}},dt);}
    void tickPlayers(const std::array<Input,4>&human,double dt){
        Input input=human[0];
        impactCount=0;
        if(practice&&phase==Phase::Racing){
            clock+=dt;move(cars[0],input,dt,0);creditedChecks=int(std::max(0.,cars[0].s)/(track.size/gateSegments()));
            int completed=int(std::max(0.0,cars[0].s)/track.size);
            if(completed>lastLap){double duration=clock-cars[0].lapStart;cars[0].lapStart=clock;if(bestLap==0||duration<bestLap)bestLap=duration;lastLap=completed;}
            return;
        }
        if(phase==Phase::Countdown){
            if(rollingStart()){
                double advance=rollingStartSpeed*std::min(dt,std::max(0.0,countdown));
                for(int slot=0;slot<fieldSize();slot++){auto&c=cars[slot];c.tireAngle=angle(c.tireAngle+(advance/.335));c.s+=advance;c.speed=rollingStartSpeed;c.heading=c.slip=c.yawRate=0;c.wheelAngle=std::atan(track.at(c.s).curve*3.1);c.throttle=.35;}
            }
            countdown-=dt;if(countdown<=1e-9){countdown=0;phase=Phase::Racing;}return;
        }
        if(phase!=Phase::Racing&&phase!=Phase::Finished)return;
        clock+=dt;
        std::array<Input,20> controls;for(int i=0;i<fieldSize();i++)controls[i]=i<players?human[i]:ai(i);
        for(int i=0;i<fieldSize();i++){
            // Finish records are latched, but the cars continue using the same
            // driving physics under automatic control, including after both finish.
            if(i<players&&drivers[i].finished){drivers[i].runoutTime+=dt;controls[i]=ai(i);move(cars[i],controls[i],dt,i);}
            else if(i>=players||!driverDone(i))move(cars[i],controls[i],dt,i);
        }
        if(!nonContact)resolveCars();else impactCount=0;
        for(int player=0;player<players;player++){
            auto&state=drivers[player];if(driverDone(player))continue;
            double&budget=player==0?timeLeft:state.timeLeft;double&flash=player==0?checkpointFlash:state.checkpointFlash;
            double&best=player==0?bestLap:state.bestLap;int&credited=player==0?creditedChecks:state.creditedChecks;int&last=player==0?lastLap:state.lastLap;
            if(checkpointTimeLimit)budget-=dt;
            flash=std::max(0.0,flash-dt);
            int check=int(std::max(0.0,cars[player].s)/(track.size/gateSegments()));
            while(credited<check&&credited<laps*gateSegments()){
                credited++;
                if(checkpointTimeLimit&&credited<laps*gateSegments()){budget+=gateSeconds(credited);flash=1.05;}
            }
            int completed=int(std::max(0.0,cars[player].s)/track.size);
            if(completed>last){double duration=clock-cars[player].lapStart;cars[player].lapStart=clock;if(best==0||duration<best)best=duration;last=completed;if(completed>=laps)state.finishLapTime=duration;}
            if(cars[player].s>=track.size*laps){for(int i=0;i<16;i++)state.finishOrder[i]=i;std::stable_sort(state.finishOrder.begin(),state.finishOrder.end(),[&](int a,int b){return cars[a].s>cars[b].s;});state.finished=true;state.finishTime=clock;state.rank=position(player);}
            else if(checkpointTimeLimit&&budget<=0){budget=0;state.timedOut=true;state.finishLapTime=clock-cars[player].lapStart;state.finishTime=clock;state.rank=position(player);cars[player].speed=0;cars[player].throttle=0;}
        }
        bool allDone=true,anyFinish=false;for(int p=0;p<players;p++){allDone&=driverDone(p);anyFinish|=drivers[p].finished;}if(allDone)phase=anyFinish?Phase::Finished:Phase::GameOver;
    }
};
}
