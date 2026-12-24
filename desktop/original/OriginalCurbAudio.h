#pragma once
#include "OriginalGravelAudio.h"
namespace apex {
// Read-only lookup of visible kerb tops; never changes the physics surface map.
struct CurbContactMap {
    std::vector<SceneTriangle> faces;
    std::unordered_map<int64_t,std::vector<size_t>> cells;
    bool procedural=true;
    void prepare(const CourseScene&scene){
        faces.clear();cells.clear();
        bool beginnerStyle=false;
        for(const auto&name:scene.names)if(name=="APEX_FIA_WHITE_TRACK_EDGE"||name=="APEX183_WHITE_CENTRE_DIVIDER")beginnerStyle=true;
        procedural=!scene.present||(!scene.includesRoad()&&!(scene.kind==0&&beginnerStyle));
        for(const auto&t:scene.triangles){
            const auto&name=scene.names[t.object];
            bool named=name.find("KERB")!=std::string::npos||name.find("CURB")!=std::string::npos;
            bool integrated=name.rfind("SUZUKA_ROAD_",0)==0;
            if(!named&&!integrated)continue;
            const auto&a=t.vertices[0];const auto&b=t.vertices[1];const auto&c=t.vertices[2];
            double den=(b.x-a.x)*(c.z-a.z)-(b.z-a.z)*(c.x-a.x);
            if(std::abs(den)<1e-6)continue;
            if(!named){
                double r=(a.r+b.r+c.r)/3.,g=(a.g+b.g+c.g)/3.,bl=(a.b+b.b+c.b)/3.;
                bool red=r>.6&&g<.4&&bl<.4,white=std::min({r,g,bl})>.65;
                double longest=0;for(int i=0;i<3;i++){const auto&u=t.vertices[i];const auto&v=t.vertices[(i+1)%3];longest=std::max(longest,std::hypot(double(u.x-v.x),double(u.z-v.z)));}
                // Reject the thin white edge/grid/lane paint in the combined mesh.
                if(!(red||white)||std::abs(den)/std::max(.001,longest)<.3)continue;
            }
            size_t index=faces.size();faces.push_back(t);
            int x0=int(std::floor(std::min({a.x,b.x,c.x})/8)),x1=int(std::floor(std::max({a.x,b.x,c.x})/8));
            int z0=int(std::floor(std::min({a.z,b.z,c.z})/8)),z1=int(std::floor(std::max({a.z,b.z,c.z})/8));
            for(int x=x0;x<=x1;x++)for(int z=z0;z<=z1;z++)cells[GroundSurfaceMap::key(x,z)].push_back(index);
        }
    }
    bool contains(Vec p)const{
        auto found=cells.find(GroundSurfaceMap::key(int(std::floor(p.x/8)),int(std::floor(p.z/8))));
        if(found==cells.end())return false;
        for(size_t index:found->second){
            const auto&v=faces[index].vertices;
            double ax=v[1].x-v[0].x,az=v[1].z-v[0].z,bx=v[2].x-v[0].x,bz=v[2].z-v[0].z;
            double px=p.x-v[0].x,pz=p.z-v[0].z,den=ax*bz-az*bx;
            double u=(px*bz-pz*bx)/den,w=(ax*pz-az*px)/den;
            if(u>=-1e-5&&w>=-1e-5&&u+w<=1.00001&&std::abs(v[0].y+u*(v[1].y-v[0].y)+w*(v[2].y-v[0].y)-p.y)<1.)return true;
        }
        return false;
    }
    struct Contacts {double curb=0,soil=0,grass=0;};
    template<class Skip> Contacts contacts(const Track&t,const Car&c,Skip pitOpening,bool forceProcedural=false,const GroundSurfaceMap*ground=nullptr)const{
        Contacts hit;double body=c.heading+c.slip;
        for(double axle:{1.28,-1.85})for(int side:{-1,1}){
            double s=c.s+axle*std::cos(body)-side*1.1*std::sin(body);
            double d=c.d+axle*std::sin(body)+side*1.1*std::cos(body);
            bool contact=procedural||forceProcedural?(std::abs(d)>=7&&std::abs(d)<=7.7&&!pitOpening(s,d)):contains(t.position(s,d));
            if(contact)hit.curb+=.25;
            else if(ground){auto kind=ground->sample(t,s,d).kind;hit.soil+=(kind==GroundKind::Soil)*.25;hit.grass+=(kind==GroundKind::Grass)*.25;}
        }
        return hit;
    }
    template<class Skip> double fraction(const Track&t,const Car&c,Skip pitOpening,bool forceProcedural=false)const{
        return contacts(t,c,pitOpening,forceProcedural).curb;
    }

};
struct OriginalCurbAudio {
    static constexpr double mixGain=1.8;
    OriginalGravelAudio bank;bool loaded=false;
    struct Voice {double phase=0,gain=0,target=0,step=1,targetStep=1;};
    std::array<Voice,2> voices{};
    bool load(const std::filesystem::path&path,std::string&error){
        if(!bank.load(path,error)){error="Invalid original curb sample: "+path.string();return false;}
        loaded=true;clearVoices();return true;
    }
    void clearVoices(){voices={};}
    void configure(int player,double contact,double speed){
        auto&v=voices[player&1];
        if(!std::isfinite(contact)||!std::isfinite(speed)){v.target=0;return;}
        speed=std::abs(speed);
        v.target=std::sqrt(std::clamp(contact,0.,1.))*std::sqrt(std::clamp(speed/12.,0.,1.));
        v.targetStep=std::clamp(.65+speed/100.,.65,1.65);
    }
    double sample(int player,bool audible=true){
        auto&v=voices[player&1];if(!audible){v={};return 0;}if(!loaded)return 0;
        v.gain+=(v.target-v.gain)*(v.target>v.gain?.006:.0015);
        v.step+=(v.targetStep-v.step)*.002;
        if(v.target==0&&v.gain<.00001){v.phase=0;return 0;}
        double out=bank.at(v.phase)*v.gain;
        v.phase=std::fmod(v.phase+v.step,double(bank.pcm.size()));return out;
    }
};
}
