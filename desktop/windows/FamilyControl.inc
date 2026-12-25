namespace family {
void open(){
    menu=false;setupPage=SetupPage::Family;g.show(g.resume());g.clearSlots();
}
void exitMenu(){
    menu=false;setupPage=SetupPage::Title;titleSettingsFocus=false;titleActive=false;
}
void leave(){
    g.live=false;localPlayers=g.oldPlayers;courseChoice=g.oldCourse;lapChoice=g.oldLaps;carChoices=g.oldCars;
    race.humanField=false;race.nonContact=false;race.players=localPlayers;race.drivers={};race.laps=lapChoice;race.checkpointTimeLimit=localPlayers!=2;
    paused=false;finishAt=-1;race.phase=Phase::Title;setupPage=SetupPage::Family;titleActive=false;
    raceReplay.reset();livePit.reset();clearRaceEffects();cameraReady=secondCameraReady=false;
    g.clearSlots();g.show(g.heats.empty()?G::Results:g.resume());
}
void start(){
    bool duel=!g.heats.empty();
    if(duel){
        auto h=g.heats[g.round];g.slot[0]=h.red;g.slot[1]=h.blue;
        for(int i=0;i<2;i++)easy[i]=g.drivers[g.slot[i]].beginner;
    }
    if(g.slot[0]<0){g.note="SELECT A DRIVER FIRST";return;}
    g.oldPlayers=localPlayers;g.oldCourse=courseChoice;g.oldLaps=lapChoice;g.oldCars=carChoices;
    localPlayers=g.slot[1]<0?1:2;lapChoice=3;courseChoice=duel?g.heats[g.round].course:0;
    carChoices={0,duel?1:0};g.live=true;startSelectedRace();
}
void step(){
    if(!g.live)return;
    for(int i=0;i<race.players;i++){
        int n=i?race.drivers[i].lastLap:race.lastLap;
        if(n>0&&n<=3&&!g.laps[i][n-1]){
            double lap=race.cars[i].lapStart;
            for(int j=0;j<n-1;j++)lap-=g.laps[i][j];
            g.laps[i][n-1]=lap;
            if(n==3&&g.heats.empty()){
                auto* l=g.laps[i];g.record({g.slot[i],easy[i],{l[0],l[1],l[2]}});
                g.save(); // Keep the first finisher's run even if the other seat restarts.
            }
        }
    }
    if(race.phase!=Phase::Finished)return;
    if(!g.heats.empty()){
        auto&h=g.heats[g.round++];
        for(int i=0;i<2;i++){h.finish[i]=race.drivers[i].finishTime;h.fast[i]=i?race.drivers[i].bestLap:race.bestLap;}
        g.save();
    }
    leave();
}
void brake(int i,Input& in){
    if(!easy[i]||race.phase!=Phase::Racing||race.driverDone(i))return;
    auto& guide=playerDrivingAssists[i];auto& c=race.cars[i];
    if(guide.samples.empty()||c.reversing||c.speed<12)return;
    double amount=std::clamp((c.speed-guide.at(c.s+c.speed*.28).speed-1.)*.036,0.,.28);
    if(amount>0){in.brake=std::max(in.brake,amount);in.gas*=1.-amount*3.;}
}
void key(int k){
    using enum G::Page;
    auto p=g.page;auto& f=g.focus;auto& d=g.drivers;auto ids=g.order();
    if(k==VK_ESCAPE){
        if(p==Skill)g.show(Grid,g.chosen);
        else if(p==History)g.show(Results);
        else if(p==Confirm){g.offset=0;g.show(History);}
        else if(p==Reset)g.show(g.back);
        else if(p==Results)g.show(g.resume());
        else exitMenu();
        return;
    }
    if(k==VK_RIGHT||k==VK_LEFT||k==VK_UP||k==VK_DOWN){
        if(boxes.empty())return;
        int j=0,n=boxes.size();while(j<n&&boxes[j].id!=f)++j;
        int move=k==VK_RIGHT||k==VK_DOWN?1:-1;
        if((p==Roster||p==Grid)&&(k==VK_UP||k==VK_DOWN)){
            if(k==VK_DOWN&&f>=7&&f<13)j=13;
            else if(k==VK_UP&&f>=13)j=7;
            else if(f<13)j=(j+7*move+n)%n;
            else j=(j+move+n)%n;
        }else j=(j+move+n)%n;
        f=boxes[j].id;return;
    }
    if(k!=VK_RETURN||g.blocked)return;
    if(g.dirty){g.save();if(g.dirty)return;}
    auto reset=[&]{g.back=p;g.show(Reset);};
    auto results=[&]{g.show(Results);};
    if(p==Roster){
        if(f<13)d[f].state^=1;
        else if(f==14){int state=g.count(1)==13?0:1;for(auto&m:d)m.state=state;}
        else if(f==15){exitMenu();return;}
        else if(!g.count(1)){g.note="SELECT AT LEAST ONE DRIVER";return;}
        else{
            g.entered=true;
            if(g.count(1)==1){g.chosen=ids.front();g.show(Skill);}
            else g.show(Grid);
        }
        g.save();
    }else if(p==Grid){
        if(f==13){start();return;}
        if(f==14){results();return;}
        if(f==15){reset();return;}
        if(f==16){exitMenu();return;}
        if(d[f].state>1){g.note="CHOOSE AN OPEN DRIVER";return;}
        if(f==g.slot[0]){g.slot[0]=g.slot[1];easy[0]=easy[1];g.slot[1]=-1;return;}
        if(f==g.slot[1]){g.slot[1]=-1;return;}
        if(g.slot[1]>=0){g.note="SELECT A SEATED DRIVER TO REMOVE";return;}
        g.chosen=f;g.show(Skill,d[f].beginner);
    }else if(p==Skill){
        if(f==2){g.show(Grid,g.chosen);return;}
        // A late entrant joins only after confirming a driving mode.
        if(!d[g.chosen].state){d[g.chosen].state=1;g.save();}
        int i=g.slot[0]<0?0:1;g.slot[i]=g.chosen;easy[i]=f==1;g.show(Grid,13);
    }else if(p==Results){
        if(f==int(ids.size()))g.show(g.resume());
        else if(f>int(ids.size()))reset();
        else{g.chosen=ids[f];g.offset=0;g.show(History,d[g.chosen].state==1?0:4);}
    }else if(p==History){
        if(f==4){results();return;}
        if(f==3){
            int n=0;for(auto&a:g.runs)n+=a.id==g.chosen;
            g.offset+=9;if(g.offset>=n)g.offset=0;return;
        }
        if(d[g.chosen].state!=1){if(f==0&&d[g.chosen].state==3&&g.heats.empty()){d[g.chosen].state=1;g.save();}results();return;}
        if(f==1){g.clearSlots();g.show(Skill,d[g.chosen].beginner);return;}
        if(f==0&&!d[g.chosen].best){g.note="COMPLETE THREE LAPS FIRST";return;}

        g.offset=f==2;g.show(Confirm);
    }else if(p==Confirm){
        if(!f){g.offset=0;g.show(History);return;}
        d[g.chosen].state=g.offset?3:2;g.clearSlots();g.draw();g.save();
        if(g.heats.empty()){results();if(!g.count(1))g.note="BEST SAVED   /   ADD A DRIVER OR REJOIN FOR TEAM BATTLE";}else g.show(Reveal);
    }else if(p==Reset){
        if(f)g.resetEvent();else g.show(g.back);
    }else if(f==1)results();
    else if(f==2)exitMenu();
    else if(p==Final)reset();
    else if(p==Reveal)g.show(Battle);
    else start();
}
}

bool familyTest(){
    using G=FamilyGP;
    for(int n=2;n<=13;n++){
        G t;t.entered=true;
        for(int i=0;i<n;i++){
            t.drivers[i].state=1;t.record({i,false,{105.,106.,108.}});
            t.record({i,true,{99.,65.+i,90.}});t.record({i,false,{101.,100.,99.}});
            if(t.drivers[i].best!=65+i||!t.drivers[i].beginner)return false;
            t.draw();if(!t.heats.empty())return false;
            t.drivers[i].state=2;
        }
        if(n<13)t.drivers[n].state=3;
        t.draw();if(t.heats.size()!=(n+1)/2)return false;
        int sides[13]{};
        for(auto&h:t.heats){
            if(h.red>=n||h.blue>=n||h.red==h.blue||sides[h.red]==2||sides[h.blue]==1)return false;
            sides[h.red]=1;sides[h.blue]=2;
        }
        for(int i=0;i<n;i++)if(!sides[i])return false;
        auto&h=t.heats[0];h.finish[0]=201;h.finish[1]=207;h.fast[0]=64;h.fast[1]=63;t.round=1;
        if(t.points(0)!=10||t.points(1)!=6)return false;
        if(n==13){
            t.path=std::filesystem::temp_directory_path()/("APEXFamilyTest-"+std::to_string(GetCurrentProcessId())+".dat");
            t.save();G copy;copy.path=t.path;copy.load();
            std::error_code ec;std::filesystem::remove(t.path,ec);
            if(t.dirty||copy.blocked||copy.runs.size()!=39||copy.points(1)!=6||copy.heats.size()!=7)return false;
        }
    }
    std::printf("Family GP: 2-13 drivers, retries, withdrawal, pairing, scoring and save/load OK\n");return true;
}

bool familyFlowCheck(const std::wstring& base){
    using G=FamilyGP;auto& g=familyGP;
    if(!g.path.empty()||base.empty())return false;
    auto select=[&](int id){g.focus=id;family::key(VK_RETURN);};
    auto snap=[&](const wchar_t* suffix){render();return capture(base+suffix+L".bmp");};
    auto finish=[&](int elapsed){
        race.phase=Phase::Racing;
        for(int n=1;n<=3;n++){
            race.clock=n*elapsed;
            for(int i=0;i<race.players;i++){
                race.cars[i].s=n*race.track.size+.1;race.cars[i].speed=20;
            }
            race.tick({},1./120,{});family::step();
        }
        return !g.live;
    };
    if(!snap(L".entry"))return false;
    select(13);if(g.entered)return false;
    select(5);select(13);
    if(g.page!=G::Skill||g.chosen!=5)return false;
    select(1);if(!snap(L".solo"))return false;
    select(13);
    if(!g.live||race.fieldSize()!=1||race.laps!=3||race.track.kind!=0||!finish(72))return false;
    select(0);select(0);select(1);
    if(g.page!=G::Results||g.count(2)!=1||!g.heats.empty())return false;
    select(1);select(4);select(2);
    if(g.drivers[4].state)return false;
    select(4);select(0);select(13);
    if(!finish(78)||g.runs.size()!=2||g.drivers[5].best>73)return false;
    select(1);select(0);select(1);
    if(g.page!=G::Reveal||g.heats.size()!=1)return false;
    std::printf("SOLO ENTRY AND LATE JOIN OK\n");
    g.resetEvent();
    select(0);select(1);select(2);select(13);select(0);
    if(g.page!=G::Skill||!snap(L".skill"))return false;
    select(0);select(1);select(1);if(!snap(L".seats"))return false;
    select(13);if(!g.live||race.fieldSize()!=2||!race.nonContact||!snap(L".pair"))return false;
    race.phase=Phase::Racing;
    for(int i=0;i<2;i++){
        race.cars[i].speed=130;Input controls{0,1,0};family::brake(i,controls);
        if((i==0&&controls.brake!=0)||(i==1&&(controls.brake<=0||controls.brake>.28)))return false;
    }
    if(!finish(80)||g.runs.size()!=2||!snap(L".board"))return false;
    select(0);select(1);select(0);select(13);
    if(race.fieldSize()!=1||!finish(90)||g.runs.size()!=3||g.drivers[0].best>81)return false;
    select(0);if(!snap(L".history"))return false;
    select(0);select(1);select(1);select(0);select(1);
    select(2);select(2);select(1);
    if(g.page!=G::Reveal||!snap(L".teams"))return false;
    select(0);select(0);if(!g.live||race.nonContact||!finish(85)||g.page!=G::Final||!snap(L".final"))return false;
    std::printf("FAMILY FLOW OK\n");return true;
}
