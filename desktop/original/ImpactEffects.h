#pragma once
#include "ApexCircuit.h"
#include "GroundSurface.h"
#include "TireSmoke.h"
#include <cstdint>
namespace apex {
enum class FumeKind {Tire,Exhaust,Dust,Grass,ContactSpark,ChassisSpark};
struct Fume {Vec position,velocity;double age=0,life=0,size=0,shade=1,ground=0;FumeKind kind=FumeKind::Tire;Vec carry{};};
struct ContactSmoke {
    static constexpr size_t capacity=96;
    std::array<TireSmoke::Puff,capacity> puffs{};
    size_t cursor=0;
    void clear(){*this=ContactSmoke{};}
    void tick(double dt){
        for(auto&p:puffs)if(p.age<p.life){
            float oldAge=p.age;
            p.age+=float(dt);
            double active=std::max(0.f,p.age)-std::max(0.f,oldAge);
            p.position=p.position+p.velocity*active;
            p.velocity=p.velocity*std::exp(-active*.7);
        }
    }
};
struct VehicleParticles {
    static constexpr size_t capacity=4096;
    static constexpr double contactSparkScale=2.;
    static constexpr double contactSparkLifeScale=1.30;
    std::array<Fume,capacity> particles{};size_t cursor=0;
    ContactSmoke contactSmoke;
    uint32_t contactSeed=0x41505843,chassisSeed=0x43484153;
    std::array<double,16> chassisCooldown{};
    std::array<double,16> tireCredit{};
    std::array<std::array<double,2>,16> offroadCredit{};
    double randomContact(){
        contactSeed=contactSeed*1664525u+1013904223u;
        return double(contactSeed>>8)/16777216.;
    }
    void clear(){particles={};cursor=0;tireCredit={};offroadCredit={};contactSmoke.clear();contactSeed=0x41505843;chassisSeed=0x43484153;chassisCooldown={};}
    void emit(Vec position,Vec velocity,FumeKind kind,double size,double life,double shade){
        particles[cursor++%particles.size()]={position,velocity,0,life,size,shade,position.y-.58,kind};
    }
    void contactSparks(const Impact&impact,Vec forward,double severity,int count){
        const bool wall=impact.wall;
        const Vec across{forward.z,0,-forward.x};
        // Wall and car impact events carry 15% and 25% of travel speed.
        const Vec carry=impact.velocity*(wall?3.7:3.25-.55*severity);
        const double road=impact.position.y-(wall?.55:.45);
        const Vec origin=impact.position+Vec{0,wall?-.035:-.13,0};
        const double spread=wall?1.+4*severity:2.+10*severity;
        for(int i=0;i<count;i++){
            Vec position=origin+across*((randomContact()-.5)*(wall?.12:.24))+forward*((randomContact()-.5)*.28);
            position.y+=randomContact()*.13;
            const Vec velocity=carry+forward*(-(3.5+randomContact()*(4+5*severity)))+
                across*((randomContact()-.5)*spread)+Vec{0,.7+randomContact()*(1.4+4*severity),0};
            const double delay=i==0?0.:randomContact()*(.105-.035*severity);
            const double life=contactSparkLifeScale*(.15+randomContact()*(.14+.17*severity));
            const double size=contactSparkScale*(.015+randomContact()*(.010+.014*severity));
            particles[cursor++%capacity]={position,velocity,-delay,life,size,
                i%4==0?1.:.45,road,FumeKind::ContactSpark,carry};
        }
    }
    static Vec travelDirection(const Impact&impact){
        const double motion=std::hypot(impact.velocity.x,impact.velocity.z);
        return motion>1e-5?Vec{impact.velocity.x,0,impact.velocity.z}*(1/motion):Vec{0,0,1};
    }
    void carContactEffects(const Impact&impact){
        if(impact.wall||impact.a==impact.b||impact.strength<=0)return;
        const double severity=impact.tyreOnly?0.:clamp((impact.strength-.10)/.90,0,1);
        const Vec forward=travelDirection(impact);
        const Vec across{forward.z,0,-forward.x};
        contactSparks(impact,forward,severity,(impact.tyreOnly?6:11)+int(25*severity));
        const Vec smokeCarry=impact.velocity*3.7;
        const Vec origin=impact.position+Vec{0,-.13,0};
        const int puffs=(impact.tyreOnly?2:4)+int(6*severity);
        for(int i=0;i<puffs;i++){
            auto&p=contactSmoke.puffs[contactSmoke.cursor++%ContactSmoke::capacity];
            p={};
            p.age=-float(.012+i*.014);
            p.life=float(.39+.54*severity+.18*randomContact());
            p.position=origin+across*((randomContact()-.5)*.4)-forward*(randomContact()*.45);
            p.velocity=smokeCarry+forward*(-(.7+1.6*randomContact()))
                +across*((randomContact()-.5)*(1.4+4.2*severity))+Vec{0,.35+.55*randomContact()+.8*severity,0};
            p.radius=float(.19+.10*randomContact()+.18*severity);
            p.growth=float(.85+.5*severity);
            p.rotation=float(randomContact()*2*pi);
            p.stretch=float(1.12+.32*randomContact());
            p.shade=float(.88-.30*severity+(randomContact()-.5)*.15);
            p.opacity=float(.37+.29*severity);
            p.fadeIn=.085f;
            p.cameraFadeStart=.9f;
            p.cameraFadeSpan=1.8f;
        }
    }
    void wallSparks(const Impact&impact){
        if(!impact.wall||impact.strength<=0)return;
        const double severity=std::sqrt(clamp(impact.strength,0,1));
        contactSparks(impact,travelDirection(impact),severity,5+int(24*severity));
    }
    void damagedChassis(const Track& track,const std::array<Car,16>& cars,double dt,bool active,bool playerInPit){
        // This stream is independent of impact particles, so scraping does
        // not change the severity-dependent pattern of a subsequent impact.
        const auto random=[&](){
            chassisSeed=chassisSeed*1664525u+1013904223u;
            return double(chassisSeed>>8)/16777216.;
        };
        for(size_t i=0;i<cars.size();i++){
            const auto& car=cars[i];
            auto& cooldown=chassisCooldown[i];
            const double wear=car.damage.wear(DamagePart::Body);
            if(!active||wear<=0||car.speed<8||car.reversing||(i==0&&playerInPit)||
               car.crashHeight>.09||car.crestLift>.045||car.vrState.crashRemaining>0||!track.paved(car.s,car.d,0)){
                cooldown=0;
                continue;
            }
            cooldown-=dt;
            if(cooldown>0)continue;
            const double speed=clamp((car.speed-8)/56.,0,1);
            const double intensity=clamp(.10+.65*wear+.25*speed,0,1);
            cooldown=.27/(.60+intensity)*(.80+.40*random());

            // Pick the worn side of the belly and project that point onto
            // the running surface, including the road's grade and banking.
            const auto& sides=car.damage.panelSides[CarDamage::panelIndex(DamagePart::Body)];
            const double left=sides[0]+sides[1]?double(sides[0])/(sides[0]+sides[1]):.5;
            const double localX=(random()<left?1.:-1.)*(.44+.24*random());
            const double localZ=-.48-.55*random();
            const double bodyYaw=displayBodyYaw(car);
            const double station=car.s+localZ*std::cos(bodyYaw)-localX*std::sin(bodyYaw);
            const double lateral=car.d+localX*std::cos(bodyYaw)+localZ*std::sin(bodyYaw);
            if(!track.paved(station,lateral,0))continue;
            const Vec origin=track.position(station,lateral)+Vec{0,.075,0};
            const double yaw=track.at(car.s).yaw+car.heading;
            const Vec forward{std::sin(yaw),0,std::cos(yaw)};
            const Vec across{forward.z,0,-forward.x};
            const Vec carry=forward*(car.speed*.29);
            const int count=3+int(6*intensity);
            for(int spark=0;spark<count;spark++){
                const Vec p=origin+across*((random()-.5)*.18)-forward*(random()*.16);
                const double out=(localX<0?-1.:1.)*(.9+2.2*random());
                const Vec velocity=carry-forward*(4.+random()*(5.+4.*intensity))
                    +across*out+Vec{0,.65+1.45*random(),0};
                const double delay=spark==0?0:random()*.025;
                const double life=.17+.13*random()+.06*intensity;
                const double size=.021+.016*random();
                particles[cursor++%capacity]={p,velocity,-delay,life,size,
                    spark%3==0?1.:.45,origin.y-.065,FumeKind::ChassisSpark,carry};
            }
        }
    }
    void tick(const Track&track,const std::array<Car,16>&cars,double dt,bool racing,const GroundSurfaceMap*surfaceMap=nullptr){
        contactSmoke.tick(dt);
        for(auto&p:particles)if(p.age<p.life){
            if(p.kind==FumeKind::ContactSpark||p.kind==FumeKind::ChassisSpark){
                double oldAge=p.age;
                p.age+=dt;
                double active=std::max(0.,p.age)-std::max(0.,oldAge);
                p.position=p.position+p.velocity*active;
                p.velocity.y-=9.81*active;
                if(p.position.y<p.ground)p.age=p.life;
                continue;
            }
            p.age+=dt;p.position=p.position+p.velocity*dt;
            if(p.kind==FumeKind::Grass){p.velocity.y-=10*dt;if(p.position.y<p.ground)p.age=p.life;}
            else{p.velocity=p.velocity*std::exp(-dt*1.5);p.velocity.y+=.7*dt;}
        }
        // Debris/skid visuals stay in VRGroundEffects; soft tyre smoke has
        // its own bounded APEX presentation layer in TireSmoke.h.
    }
    size_t alive(FumeKind kind)const{size_t n=0;for(const auto&p:particles)if(p.age<p.life&&p.kind==kind)n++;return n;}
};
// Small fixed voice pool: short bass thump + metallic chirp + filtered noise.
// No samples, allocations or motor/vibration commands.
struct ImpactSynth {
    struct Voice {double age=1,strength=0,phase=0;uint32_t noise=1;double filtered=0;};
    std::array<Voice,8> voices{};size_t cursor=0;
    void clear(){voices={};}
    void trigger(double strength){if(strength<=0)return;auto&v=voices[cursor++%voices.size()];v={0,clamp(strength,0,1),0,uint32_t(cursor*3719+1),0};}
    double sample(double rate=22050){double out=0;
        for(auto&v:voices)if(v.age<.32){
            v.noise=v.noise*1664525u+1013904223u;double white=double(v.noise>>8)/8388607.5-1;
            v.filtered+=.25*(white-v.filtered);v.phase+=(1550-2700*v.age)/rate;
            out+=v.strength*(.65*std::sin(2*pi*(105*v.age-70*v.age*v.age))*std::exp(-v.age*22)+.20*std::sin(2*pi*v.phase)*std::exp(-v.age*65)+.65*v.filtered*std::exp(-v.age*30));
            v.age+=1/rate;
        }
        return clamp(out,-1,1);
    }
};
}
