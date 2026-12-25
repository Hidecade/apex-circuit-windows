// Local, offline tournament. Roster IDs match the local FamilyGP portrait files.
struct FamilyGP {
    enum Page {Roster,Grid,Skill,Results,History,Confirm,Reveal,Battle,Final,Reset};
    Page page=Roster,back=Roster;
    static constexpr int N=13;
    struct Member {int state=0;bool beginner=false;double best=0;}; // absent, open, confirmed, withdrawn
    struct Attempt {int id;bool easy;double lap[3];};
    struct Heat {int red,blue,course;double finish[2]{},fast[2]{};};
    std::array<Member,N> drivers{};
    std::array<std::string,N> names{};
    std::vector<Attempt> runs;
    std::vector<Heat> heats;
    std::filesystem::path path,assets;
    bool entered=false,live=false,dirty=false,blocked=false;
    int round=0,focus=0,chosen=0,slot[2]={-1,-1},offset=0;
    int oldPlayers=1,oldCourse=0,oldLaps=3;
    std::array<int,2> oldCars{};
    double laps[2][3]{};
    std::string note;
    void show(Page p,int f=0){page=p;focus=f;note.clear();}
    void clearSlots(){slot[0]=slot[1]=-1;}
    int count(int state)const{int n=0;for(auto& m:drivers)n+=m.state==state;return n;}
    std::vector<int> order()const{
        std::vector<int> v;
        for(int i=0;i<N;i++)if(drivers[i].state)v.push_back(i);
        auto key=[&](int i){auto m=drivers[i];return m.state==3?1e10:m.best?m.best:1e9;};
        std::stable_sort(v.begin(),v.end(),[&](int a,int b){return key(a)<key(b);});
        return v;
    }
    void record(Attempt a){
        auto& m=drivers[a.id];runs.push_back(a);
        for(double v:a.lap)if(v>0&&(!m.best||v<m.best)){m.best=v;m.beginner=a.easy;}
    }
    void draw(){
        auto ids=order();
        std::erase_if(ids,[&](int i){return drivers[i].state!=2;});
        if(ids.size()<2||count(1))return;
        // Keep opponents close. For an odd field the slower member of the
        // last full pair also drives the extra heat for the smaller team.
        int pairs=int(ids.size()/2),bestMask=0;double delta=1e99;
        for(int mask=0;mask<(1<<pairs);++mask){
            double gap=0;
            for(int j=0;j<pairs;j++){
                int b=(mask>>j)&1;
                gap+=drivers[ids[2*j+b]].best-drivers[ids[2*j+1-b]].best;
            }
            if(ids.size()%2)gap+=(mask>>(pairs-1)&1?1:-1)*(drivers[ids[2*pairs-1]].best-drivers[ids.back()].best);
            if(std::abs(gap)<delta){delta=std::abs(gap);bestMask=mask;}
        }
        int tracks[]={0,1,6,4};
        auto add=[&](int a,int b,int bit){
            int idx=heats.size(),total=(ids.size()+1)/2;
            heats.push_back({bit?b:a,bit?a:b,tracks[total==1?0:idx*3/(total-1)]});
        };
        if(ids.size()%2)add(ids[2*pairs-1],ids.back(),1-((bestMask>>(pairs-1))&1));
        for(int j=pairs-1;j>=0;j--)add(ids[2*j],ids[2*j+1],bestMask>>j&1);
    }
    int points(int team)const{
        int sum=0;
        for(int i=0;i<round;++i){
            auto& h=heats[i];
            sum+=h.finish[team]<=h.finish[1-team]?10:5;
            if(h.fast[team]<h.fast[1-team])++sum;
        }
        return sum;
    }
    Page resume()const{return !entered?Roster:heats.empty()?Grid:round==int(heats.size())?Final:round?Battle:Reveal;}
    void save(){
        if(path.empty()||blocked)return;
        dirty=true;
        std::error_code ec;std::filesystem::create_directories(path.parent_path(),ec);
        auto tmp=path;tmp+=".tmp";
        std::ofstream out(tmp);
        out<<"KOSAKI1 "<<entered<<" "<<round<<" "<<runs.size()<<"\n"<<std::setprecision(17);
        for(auto& m:drivers)out<<m.state<<" "<<m.beginner<<"\n";
        for(auto& a:runs)out<<a.id<<" "<<a.easy<<" "<<a.lap[0]<<" "<<a.lap[1]<<" "<<a.lap[2]<<"\n";
        for(int i=0;i<round;i++){auto& h=heats[i];out<<h.finish[0]<<" "<<h.finish[1]<<" "<<h.fast[0]<<" "<<h.fast[1]<<"\n";}
        out.close();
        if(out&&MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))dirty=false;
    }
    void load(){
        if(path.empty())return;
        std::error_code ec;if(!std::filesystem::exists(path,ec)&&!ec)return;
        blocked=true;
        std::ifstream in(path);std::string magic;int n;
        FamilyGP data;data.path=path;data.names=names;data.assets=assets;
        if(!(in>>magic>>data.entered>>data.round>>n)||magic!="KOSAKI1"||n<0||data.round<0)return;
        for(auto&m:data.drivers)if(!(in>>m.state>>m.beginner)||m.state<0||m.state>3)return;
        for(int j=0;j<n;j++){
            Attempt a{};
            if(!(in>>a.id>>a.easy)||a.id<0||a.id>=N)return;
            for(double& v:a.lap)if(!(in>>v)||!(v>0&&std::isfinite(v)))return;
            data.record(a);
        }
        for(auto& m:data.drivers)if(m.state==2&&!m.best)return;
        if(data.entered)data.draw();
        if(data.round>int(data.heats.size()))return;
        for(int j=0;j<data.round;j++){
            auto&h=data.heats[j];if(!(in>>h.finish[0]>>h.finish[1]>>h.fast[0]>>h.fast[1]))return;
        }
        *this=std::move(data);
    }
    void init(std::filesystem::path root,std::filesystem::path file){
        assets=root;path=file;
        std::ifstream in(root/"family.names");
        for(int i=0;i<N;i++){
            std::string label;
            if(!(in>>label))label="DRIVER "+std::to_string(i+1);
            names[i]=label.substr(0,12);
        }
        load();
    }
    void resetEvent(){
        if(!path.empty()){
            save();if(dirty||blocked)return;
            std::error_code ec;
            auto archive=path;archive+="."+std::to_string(std::chrono::system_clock::now().time_since_epoch().count())+".bak";
            if(!std::filesystem::copy_file(path,archive,ec)){note="ARCHIVE FAILED";return;}
        }
        drivers={};heats.clear();runs.clear();round=0;entered=false;clearSlots();show(Roster);save();
    }
} familyGP;
