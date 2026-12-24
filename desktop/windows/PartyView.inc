// Normalized coordinates per split pane, in ten-thousandths. Zero means hidden.
void projectFamily(int player,Vec eye){
    auto&out=cup.labels[player];out={};
    if(cup.results||cup.rear[player])return;
    GLdouble model[16],projection[16];GLint view[4];
    glGetDoublev(GL_MODELVIEW_MATRIX,model);glGetDoublev(GL_PROJECTION_MATRIX,projection);glGetIntegerv(GL_VIEWPORT,view);
    if(view[2]<=0||view[3]<=0)return;
    auto&self=race.cars[player];
    struct Candidate{double distance,x,y;int id;};
    std::vector<Candidate> labels;
    for(int i=0;i<cup.count;i++)if(i!=player){
        const auto&c=race.cars[i];
        double gap=std::remainder(c.s-self.s,race.track.size);
        if(gap<2||gap>150)continue;
        Vec pos=grounded(c).position;
        GLdouble x,y,z;
        if(!gluProject(pos.x,pos.y+c.crashHeight+1.65,pos.z,model,projection,view,&x,&y,&z)||z<=0||z>=1)continue;
        x=(x-view[0])/view[2];y=1-(y-view[1])/view[3]-.056;
        if(x<.10||x>.90||y<.20||y>.80||(x<.32&&y<.46)||(x>.75&&y<.30))continue;
        labels.push_back({length(pos-eye),x,y,i});
    }
    std::sort(labels.begin(),labels.end(),[](auto a,auto b){return a.distance<b.distance;});
    for(auto t:labels){
        bool clear=true;
        for(int j=0;j<cup.count;j++)if(out[j*2]&&std::abs(out[j*2]-t.x*10000)<1860&&std::abs(out[j*2+1]-t.y*10000)<1080)clear=false;
        if(clear){out[t.id*2]=int(t.x*10000);out[t.id*2+1]=int(t.y*10000);}
    }
}
struct CupCamera {bool ready=false; Vec eye{},target{};};
std::array<CupCamera,4> cupCameras;
constexpr RGB cupColors[]={{1,.26f,.20f},{.24f,.75f,1},{1,.84f,.13f},{.28f,1,.52f}};
void cupHUD(int p,bool split){
    const double w=raceHUDWidth(split,viewWidth,viewHeight);
    const RGB white{1,1,1},muted{.76f,.84f,.92f},cyan{.06f,.82f,1};
    const double scale=raceHUDScale(split);
    const double right=w/scale;
    auto&c=race.cars[p];auto&d=cup.driver[p];
    glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);
    glPushMatrix();glScaled(scale,scale,1);
    arcadeText(16,16,"PLAYER "+number(p+1)+(cup.mode==PartyGP::Classic?"   R"+number(cup.round+1):""),12,cyan);
    const double y=cup.timed()?(cup.count==1?76:110):144;
    auto plate=[](double x,double y,double width,double height){
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(.01f,.02f,.035f,.62f);
        glBegin(GL_QUADS);glVertex2d(x,y);glVertex2d(x+width,y);glVertex2d(x+width,y+height);glVertex2d(x,y+height);glEnd();
        glDisable(GL_BLEND);
    };
    plate(12,y,156,48);
    double elapsed=d.finish?race.drivers[p].finishLapTime:race.clock-d.lapTime;
    arcadeText(18,y+8,cup.timed()?"TOTAL":"LAP",11,muted);
    arcadeText(68,y+6,lapClock(cup.timed()?race.clock:elapsed),14,white);
    arcadeText(18,y+29,"BEST",11,muted);
    arcadeText(68,y+28,d.best<1e8?lapClock(d.best):"--",12,muted);
    const char* levels[]={"BEGINNER","BEGINNER","INTERMEDIATE","","ADVANCED","SPECIAL","CLUB ERA CIRCUIT"};
    circuitMap(178,39,std::min(190.,right-418),142,p,levels[race.track.kind],14);
    const double x=right-220;
    if(cup.timed()){
        arcadeText(x,20,cup.mode==PartyGP::Attack?"TIME ATTACK":"QUALIFYING",12,cyan);
        arcadeText(x,45,lapClock(elapsed),16,white);
    }else{
        arcadeText(x,20,"POSITION",12,white);
        auto rank=number(cup.place(p));
        arcadeText(x,42,rank,35,white);
        arcadeText(x+arcadeWidth(rank,35)+5,63,"/ "+number(race.fieldSize()),13,muted);
    }
    arcadeText(right-100,20,"LAP",12,muted);
    arcadeText(right-100,46,number(std::min(race.laps,1+d.lap))+" / "+number(race.laps),20,white);
    glPopMatrix();
    drivingInstruments(p,split,camera==0&&!cup.rear[p]&&!race.driverDone(p));
    if(race.phase==Phase::Countdown||race.clock<.8||d.finish||paused)
        arcadeCenter(w*.5,246,paused?"PAUSE":d.finish?"FINISH":race.phase==Phase::Countdown?number(std::ceil(race.countdown)):"GO!",64,white);
}
void cupBoard(RacePane p){
    viewX=p.x;viewY=p.y;viewWidth=p.width;viewHeight=p.height;
    glViewport(p.x,p.y,p.width,p.height);resizeFonts(1280);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,1280,720,0,-1,1);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();glDisable(GL_DEPTH_TEST);
    panel(0,0,1280,720);arcadeText(48,42,"LIVE   /   ROUND "+number(cup.round+1),37,{.25f,.9f,1});
    circuitMap(32,155,540,480,0);
    // The native overlay draws portraits, names and points beside the map.
}
