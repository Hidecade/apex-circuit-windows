#pragma once
#include "RaceReplay.h"
#include <deque>
namespace apex {
struct PartyGP {
    enum Mode { Classic, Duel, Qualifying, Final, Attack };
    Mode mode=Classic;
    bool timed()const{return mode==Qualifying||mode==Attack;}
    int field=20;
    struct Sample { float s,d,heading; };
    std::vector<Sample> trace,bestTrace;
    double personalBest=1e9;
    bool tracing=false;
    double gapSeconds=0;
    std::array<std::deque<std::pair<double,double>>,2> crossings;
    void updateGap(const Race&r){
        if(count!=2||mode==Classic)return;
        for(int i=0;i<2;i++){
            auto&q=crossings[i];
            if(q.empty()||r.cars[i].s>q.back().first)q.emplace_back(r.cars[i].s,r.clock);
            while(q.size()>2&&q[1].first<=r.cars[1-i].s)q.pop_front();
        }
        int lead=r.cars[0].s>=r.cars[1].s?0:1;
        const auto&q=crossings[lead];
        double at=r.cars[1-lead].s;
        if(q.size()>1&&q.front().first<=at){
            auto [x,t]=q[0];auto [y,u]=q[1];
            gapSeconds=(lead?-1:1)*(r.clock-t-(u-t)*clamp((at-x)/(y-x),0.,1.));
        }
    }
    static constexpr int points[20]={25,22,20,18,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1};
    static constexpr double dt=1./120;
    struct Driver {
        int lap=0,passed=0,contacts=0;
        double impact=0,peak=0;int exits=0;bool outside=false;
        double retry=0,stuck=0;
        double lapTime=0,best=1e9,launch=0,finish=0;
        bool reset=false;
    };
    std::array<Driver,20> driver{};
    std::array<std::array<int,8>,4> labels{};
    std::array<Input,4> controls{};
    std::array<int,4> assist{},car{},camera{1,1,1,1};
    std::array<bool,4> rear{};
    std::array<int,20> order{},table{},score{},grid{};
    int rank[4][20]{},awards[5]{};
    int bestMS[4][4]{},bonus[4][4]{};
    std::array<int,13> members{0,1,2,3,4,5,6,7,8,9,10,11,12};
    int round=0,count=1;
    int ticks=0;
    bool results=false,finalStandings=false;
    // Keep only the last eight seconds, 30 poses per second, no video textures.
    std::deque<std::array<ReplayPose,20>> highlights;
    int captureTick=0;
    bool replaying()const{return results&&(round<3||finalStandings);}
    void capture(const Race&r){
        if(captureTick++%4)return;
        if(highlights.size()==241)highlights.pop_front();
        auto& frame=highlights.emplace_back();
        for(int i=0;i<20;i++)frame[i]=ReplayPose::from(r.cars[i]);
    }
    int replay(Race::GridCars&cars)const{
        if(highlights.size()<2)return 0;
        double frame=std::fmod(elapsed*22.5,double(highlights.size()-1));
        size_t k=size_t(frame);
        int focus=0;
        for(int i=0;i<20;i++){
            cars[i]=renderCarBetween(highlights[k][i].car(),highlights[k+1][i].car(),frame-k);
            if(i<count&&driver[i].finish>driver[focus].finish)focus=i;
        }
        return focus;
    }
    double elapsed=0;
    void start(Race&r,const int* startCameras=nullptr){
        r.practice=false;r.carChoices=car;r.reset(3,count,false);if(timed())r.laps=2;r.party=true;
        field=r.partyField=timed()?count:mode==Classic?20:16;
        r.nonContact=timed();crossings={};gapSeconds=0;trace.clear();tracing=false;
        if(startCameras){for(int i=0;i<count;i++)camera[i]=std::clamp(startCameras[i],0,3);}
        else if(mode!=Classic)camera.fill(0);
        ticks=0;
        highlights.clear();captureTick=0;finalStandings=false;
        driver={};labels={};controls={};rear={};elapsed=0;results=false;
        for(int i=0;i<20;i++){
            if(!round)grid[i]=i;
            order[i]=i;
            auto&c=r.cars[i];c.s=r.gridS(grid[i]);c.d=r.gridD(grid[i]);
            if(i>=16){c=Car{};c.kind=(i+round)%8;c.lane=i%3-1;c.s=r.gridS(grid[i]);c.d=r.gridD(grid[i]);}
            // Timed runs have no CPU entries and can have a single starter.
            if(i>=count&&i<field)c.computerProfile=15-grid[i]*15/(field-1);
            if(timed()&&i<count){c.s=-8;c.d=count==1?0:c.d;}
            if(i>=field)c.s=-1e6;
        }

        sort(r);
    }
    void sort(const Race&r){
        std::stable_sort(order.begin(),order.begin()+field,[&](int a,int b){
            double x=driver[a].finish,y=driver[b].finish;
            if(x||y)return x&&(!y||x<y);
            return r.cars[a].s>r.cars[b].s;
        });
    }
    int place(int i)const{return int(std::find(order.begin(),order.end(),i)-order.begin())+1;}
    void record(){
        if(results)return;
        results=true;
        for(int i=0;i<20;i++){
            int id=order[i];table[i]=id;rank[round][id]=i+1;
            if(id<count){
                bestMS[round][id]=driver[id].best<1e8?int(std::lround(driver[id].best*1000)):0;
                score[id]+=points[i];
            }
        }
        constexpr int lapPoints[]={5,3,2,1};
        for(int i=0;i<count;i++){
            int faster=0;
            for(int j=0;j<count;j++)if(bestMS[round][j]&&bestMS[round][j]<bestMS[round][i])faster++;
            if(bestMS[round][i])score[i]+=(bonus[round][i]=lapPoints[faster]);
        }
        std::stable_partition(table.begin(),table.end(),[&](int i){return i<count;});
        std::stable_sort(table.begin(),table.begin()+count,[&](int a,int b){
            if(mode!=Classic)return timed()?driver[a].best<driver[b].best:place(a)<place(b);
            if(score[a]!=score[b])return score[a]>score[b];
            for(int p=1;p<=20;p++){
                int diff=0;
                for(int j=0;j<=round;j++)diff+=(rank[j][a]==p)-(rank[j][b]==p);
                if(diff)return diff>0;
            }
            return rank[round][a]<rank[round][b];
        });
        for(int k=0;k<5;k++){
            auto value=[&](int i){
                const auto&d=driver[i];
                return k==0?-d.best:k==1?double(d.passed):k==2?double(grid[i]+1-place(i)):k==3?-double(d.contacts):d.launch;
            };
            awards[k]=0;
            for(int i=1;i<count;i++)if(value(i)>value(awards[k]))awards[k]=i;
        }
        for(int i=0;i<20;i++)grid[order[i]]=19-i;
    }
    bool recover(Race&r,int i){
        auto&c=r.cars[i];auto&d=driver[i];
        if(d.retry>0)return false;
        Car fresh;
        fresh.kind=c.kind;fresh.s=c.s;fresh.lapStart=c.lapStart;fresh.computerProfile=c.computerProfile;
        // Keep lap progress. Require free space both at rest and just ahead.
        const double limit=r.track.widthAt(c.s)*.5-Race::boundaryExtent(fresh)-.25;
        for(int n=0;n<=int(2*limit)*2;n++){
            fresh.d=((n+1)/2)*(n%2?-.5:.5);
            if(!r.track.paved(c.s,fresh.d))continue;
            bool clear=true;
            for(int j=0;j<r.fieldSize()&&clear;j++)if(j!=i){
                const auto&other=r.cars[j];
                double gap=std::remainder(other.s-c.s,r.track.size);
                if(std::abs(gap)>10)continue;
                Car probe=fresh;
                for(int step=0;step<=3;step++){
                    probe.s=c.s+step;
                    if(Race::carContact(probe,other,.2,r.track.size).depth>0){clear=false;break;}
                }
            }
            if(clear){c=fresh;d.stuck=0;return true;}
        }
        d.retry=.2;
        return false;
    }
    void tick(Race&r){
        if(results){elapsed+=dt;return;}
        if(r.phase==Phase::Racing)capture(r);
        auto inputs=controls;
        if(r.phase==Phase::Countdown){r.tickPlayers(inputs,dt);return;}
        std::array<double,20> old{};
        int before[20];
        for(int i=0;i<20;i++){
            auto&d=driver[i];auto&c=r.cars[i];old[i]=c.s;before[i]=place(i);
            if(i>=field)continue;
            d.impact=std::max(0.,d.impact-dt*4);
            if(d.finish)continue;
            d.retry=std::max(0.,d.retry-dt);
            if(i<count){
                auto&in=inputs[i];
                bool trying=in.gas>.4&&in.brake<.05;
                bool stalled=c.speed<1&&(trying||r.track.offRoad(c.s,c.d)>0);
                d.stuck=(c.reversing||std::abs(c.heading)>1.65||stalled)?d.stuck+dt:0;
                if(d.reset||d.stuck>1.5){if(recover(r,i))d.reset=false;}
                if(assist[i])r.assistNormal(i,in);
            }
        }
        ticks++;
        r.tickPlayers(inputs,dt);
        updateGap(r);
        for(int k=0;k<r.impactCount;k++){
            for(int i:{r.impacts[k].a,r.impacts[k].b})if(i>=0&&i<field){driver[i].contacts++;driver[i].impact=std::max(driver[i].impact,double(r.impacts[k].strength));}
        }
        sort(r);
        for(int i=0;i<field;i++){
            auto&c=r.cars[i];auto&d=driver[i];
            if(d.finish)continue;
            if(r.clock<2)d.launch=c.speed;
            d.peak=std::max(d.peak,c.speed*3.6);
            bool outside=!r.track.paved(c.s,c.d);
            if(outside&&!d.outside)d.exits++;
            d.outside=outside;
            if(timed()&&old[i]<0&&c.s>=0&&!d.lapTime){d.lapTime=r.clock;tracing=true;}
            if(mode==Attack&&tracing&&ticks%4==0&&trace.size()<18000)
                trace.push_back({float(c.s-d.lap*r.track.size),float(c.d),float(c.heading)});

            if(r.clock>2)d.passed+=std::max(0,before[i]-place(i));
            int lap=int(std::max(0.,c.s)/r.track.size);
            if(lap>d.lap){
                if(mode==Attack){
                    if(r.clock-d.lapTime<personalBest&&!trace.empty()&&trace.size()<18000){
                        personalBest=r.clock-d.lapTime;bestTrace=trace;
                    }
                    trace.clear();
                }
                d.best=std::min(d.best,r.clock-d.lapTime);d.lapTime=r.clock;d.lap=lap;}
            if(lap>=r.laps){d.finish=r.clock-dt*clamp((c.s-r.laps*r.track.size)/std::max(.001,c.s-old[i]),0,1);continue;}
        }
        sort(r);
        if(r.phase==Phase::Finished)record();
    }
};
}
