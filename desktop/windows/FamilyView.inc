namespace family {
using G=FamilyGP;
auto& g=familyGP;
bool easy[2]{},menu=false;
RGB ink{.94f,.97f,1},muted{.58f,.69f,.81f},gold{1,.82f,.18f},aqua{.24f,.89f,.83f},red{1,.29f,.26f},blue{.27f,.65f,1},dark{.035f,.064f,.104f};
std::string stamp(double v){
    if(v<=0)return "--:--.---";
    int ms=int(std::round(v*1000));
    char s[32];std::snprintf(s,sizeof(s),"%d:%02d.%03d",ms/60000,ms/1000%60,ms%1000);return s;
}
void rect(double x,double y,double w,double h,RGB c){
    color(c);glBegin(GL_QUADS);glVertex2d(x,y);glVertex2d(x+w,y);glVertex2d(x+w,y+h);glVertex2d(x,y+h);glEnd();
}
void picture(int id,double x,double y,double size){
    static GLuint tex[G::N]{};
    static bool tried[G::N]{};
    if(!tried[id]){
        tried[id]=true;
        static auto factory=[](){
            CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
            IWICImagingFactory* f=nullptr;
            CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&f));return f;
        }();
        IWICBitmapDecoder* d=nullptr;IWICBitmapFrameDecode* frame=nullptr;
        IWICFormatConverter* conv=nullptr;IWICBitmapScaler* scale=nullptr;
        auto path=g.assets/"FamilyGP"/(std::to_string(id)+".png");
        if(factory&&SUCCEEDED(factory->CreateDecoderFromFilename(path.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,&d))&&
           SUCCEEDED(d->GetFrame(0,&frame))&&SUCCEEDED(factory->CreateBitmapScaler(&scale))&&
           SUCCEEDED(factory->CreateFormatConverter(&conv))){
            UINT w=0,h=0;frame->GetSize(&w,&h);
            const UINT W=256,H=320;
            UINT sw=std::max(W,UINT(H*double(w)/std::max(1u,h))),sh=std::max(H,UINT(W*double(h)/std::max(1u,w)));
            WICRect area{int(sw-W)/2,int(sh-H)/5,W,H};
            std::vector<unsigned char> pixels(W*H*4);
            if(SUCCEEDED(scale->Initialize(frame,sw,sh,WICBitmapInterpolationModeFant))&&
               SUCCEEDED(conv->Initialize(scale,GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom))&&
               SUCCEEDED(conv->CopyPixels(&area,W*4,pixels.size(),pixels.data()))){
                glGenTextures(1,&tex[id]);glBindTexture(GL_TEXTURE_2D,tex[id]);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
                glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,W,H,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
            }
        }
        if(conv)conv->Release();if(scale)scale->Release();if(frame)frame->Release();if(d)d->Release();
    }
    if(!tex[id]){arcadeCenter(x+size/2,y+size*.4,std::to_string(id+1),size*.32,muted);return;}
    glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,tex[id]);glColor4f(1,1,1,1);
    glBegin(GL_QUADS);glTexCoord2f(0,0);glVertex2d(x,y);glTexCoord2f(1,0);glVertex2d(x+size,y);
    glTexCoord2f(1,1);glVertex2d(x+size,y+size*1.25);glTexCoord2f(0,1);glVertex2d(x,y+size*1.25);glEnd();glDisable(GL_TEXTURE_2D);
}
void pict(double x,double y,bool beginner){
    glPushMatrix();glTranslated(x,y,0);
    if(beginner){
        rect(-6,-43,12,35,aqua);rect(-36,-15,72,52,aqua);rect(-31,-10,62,42,dark);
        for(int j=0;j<4;j++)rect(-23+14*j,-5,5,32,aqua);
        for(int j:{-1,1})for(int k=0;k<3;k++)rect(j*(44+k*4)-2,4-k*10,5,6,aqua);
    }else{
        color(gold);glBegin(GL_TRIANGLE_FAN);glVertex2d(0,0);
        for(int i=0;i<=32;i++){double a=i*apex::pi/32;glVertex2d(39*cos(a),-39*sin(a));}glEnd();
        rect(-39,-1,78,30,gold);rect(-25,27,70,8,gold);rect(-6,-12,48,22,dark);rect(-2,-8,41,4,ink);
        for(int j=0;j<3;j++)rect(17+8*j,17,4,6,dark);
    }
    glPopMatrix();
}
struct Box {int id;double x,y,w,h;};
std::vector<Box> boxes;
void tile(int id,double x,double y,double w,double h,RGB stripe){
    boxes.push_back({id,x,y,w,h});
    bool hot=id==g.focus;
    rect(x,y,w,h,hot?gold:stripe);rect(x+(hot?3:0),y+3,w-(hot?6:0),h-(hot?6:3),hot?RGB{.15f,.21f,.29f}:dark);
}
void ui(){
    auto& d=g.drivers;auto ids=g.order();auto p=g.page;
    boxes.clear();glDisable(GL_TEXTURE_2D);rect(0,0,1280,720,{.013f,.023f,.043f});
    rect(48,36,8,50,red);arcadeText(74,36,"KOSAKI CIRCUIT",27,ink);
    arcadeText(75,74,"APEX CIRCUIT GP    /    FAMILY GRAND PRIX",11,muted);
    const char* pages[]={"01   DRIVER ENTRY","02   QUALIFYING","DRIVING MODE","QUALIFYING RESULTS","LAP HISTORY","CONFIRM ENTRY","03   TEAM REVEAL","04   TEAM BATTLE","FINAL RESULTS","NEW EVENT"};
    arcadeCenter(996,44,pages[p],23,aqua);
    auto action=[&](int id,int col,int total,std::string label,RGB accent){
        static const std::map<std::string,const wchar_t*> names={
            {"BEGIN QUALIFYING",L"予選に進む"},{"SELECT ALL",L"全員を選択"},{"TITLE",L"タイトルへ"},
            {"START   /   1P",L"１人で予選開始"},{"START   /   2P",L"２人で予選開始"},{"RESULTS / LOCK IN",L"結果一覧・記録確定"},
            {"NEW EVENT",L"新しい大会"},{"BACK",L"戻る"},{"DRIVER SELECT / ADD",L"選手を選ぶ・追加する"},{"TEAMS",L"チームを見る"},
            {"LOCK BEST",L"最速記録を確定"},{"RETRY",L"再挑戦"},{"WITHDRAW",L"棄権"},{"LOCKED",L"確定済み"},
            {"REJOIN",L"再参加"},{"WITHDRAWN",L"棄権済み"},{"MORE",L"次のページ"},{"CANCEL",L"キャンセル"},
            {"CONFIRM",L"決定"},{"TEAM BATTLE",L"チーム戦へ"},{"QUALIFYING RESULTS",L"予選結果"}};
        double w=1184./total,cx=48+w*(col+.5)-4;
        tile(id,48+w*col,592,w-8,57,accent);
        arcadeCenter(cx,601,label,14,id==g.focus?gold:ink);
        auto it=names.find(label);
        jp(cx,632,it==names.end()?L"対戦開始":it->second,16,w-20,id==g.focus?gold:ink);
    };
    auto caption=[&](std::string s){arcadeText(50,109,s,15,muted);};
    if(p==G::Roster||p==G::Grid){
        bool roster=p==G::Roster;
        jp(640,116,roster?L"顔を選んで参加者を登録します（１～13人）。現在 "+std::to_wstring(g.count(1))+L" 人が参加予定です。":L"予選は初級コースを３周。車同士は接触しません。１人か２人を選んでスタートします。");
        for(int i=0;i<13;i++){
            int x=48+170*(i%7),y=144+216*(i/7);auto m=d[i];
            int seat=i==g.slot[0]?0:i==g.slot[1]?1:-1;
            RGB c=seat==0?red:seat==1?blue:m.state==1?aqua:m.state==2?gold:muted;
            tile(i,x,y,158,205,c);picture(i,x+23,y+8,112);
            arcadeCenter(x+79,y+154,g.names[i],14,m.state?ink:muted);
            std::string status=!m.state?(roster?"--":"+ ADD"):m.state==3?"WITHDRAWN":m.state==2?"LOCKED":roster?"ENTERED":m.best?stamp(m.best):"READY";
            if(seat>=0)status=std::string(seat?"2P   ":"1P   ")+(easy[seat]?"BEGINNER":"PRO");
            arcadeCenter(x+79,y+180,status,12,c);
        }
        if(roster){action(13,0,3,"BEGIN QUALIFYING",aqua);action(14,1,3,"SELECT ALL",muted);action(15,2,3,"TITLE",muted);}
        else{action(13,0,4,g.slot[1]>=0?"START   /   2P":"START   /   1P",aqua);action(14,1,4,"RESULTS / LOCK IN",gold);action(15,2,4,"NEW EVENT",muted);action(16,3,4,"TITLE",muted);}
    }else if(p==G::Skill){
        jp(640,116,L"運転の補助を選んでください。予選は初級コースを３周します。");
        picture(g.chosen,510,146,120);arcadeText(650,210,g.names[g.chosen],23,ink);
        for(int i=0;i<2;i++){int x=138+516*i;tile(i,x,334,484,206,i?aqua:gold);pict(x+242,391,i);
            arcadeCenter(x+242,450,i?"BEGINNER":"PRO",25,i?aqua:gold);
            jp(x+242,508,i?L"初心者向け　軽いブレーキ補助あり":L"上級者向け　ブレーキ補助なし",19,449,ink);}
        action(2,0,1,"BACK",muted);
    }else if(p==G::Results){
        for(auto [x,label]:{std::pair{67,"RANK"},{155,"DRIVER"},{460,"BEST LAP"},{665,"MODE"},{870,"RUNS"},{1020,"STATUS"}})arcadeText(x,109,label,14,muted);
        int j=0;
        for(int id:ids){
            auto m=d[id];double y=140+33*j;tile(j,48,y,1180,32,muted);
            arcadeText(67,y+9,m.best&&m.state!=3?std::to_string(j+1):"-",14,muted);
            picture(id,153,y+3,21);arcadeText(191,y+9,g.names[id],14,ink);arcadeText(460,y+9,stamp(m.best),14,gold);
            arcadeText(665,y+9,m.best?(m.beginner?"BEGINNER":"PRO"):"--",14,ink);
            arcadeText(870,y+9,std::to_string(std::count_if(g.runs.begin(),g.runs.end(),[&](auto&a){return a.id==id;})),14,ink);
            arcadeText(1020,y+9,m.state==3?"WITHDRAWN":m.state==2?"LOCKED":"OPEN",14,m.state==2?aqua:muted);j++;
        }
        action(j,0,2,g.heats.empty()?"DRIVER SELECT / ADD":"TEAMS",aqua);action(j+1,1,2,"NEW EVENT",muted);
    }else if(p==G::History){
        auto m=d[g.chosen];
        caption(g.names[g.chosen]+"     /     BEST   "+stamp(m.best)+"     /     RUNS FROM NEWEST");
        arcadeText(65,156,"RUN",15,aqua);arcadeText(207,156,"MODE",15,aqua);
        for(int i=0;i<3;i++)arcadeText(460+245*i,156,"LAP "+std::to_string(i+1),15,aqua);
        int row=0,total=0;for(auto&a:g.runs)total+=a.id==g.chosen;
        for(auto it=g.runs.rbegin();it!=g.runs.rend();++it)if(it->id==g.chosen){
            int j=row++-g.offset;if(j<0||j>=9)continue;int y=193+j*40;
            arcadeText(65,y,std::to_string(total-row+1),17,muted);arcadeText(207,y,it->easy?"BEGINNER":"PRO",16,ink);
            for(int l=0;l<3;l++)arcadeText(460+245*l,y,stamp(it->lap[l]),17,it->lap[l]==m.best?gold:ink);
        }
        if(!total)arcadeCenter(640,330,"NO COMPLETED RUNS",22,muted);
        if(m.state==1){action(0,0,5,"LOCK BEST",aqua);action(1,1,5,"RETRY",gold);action(2,2,5,"WITHDRAW",red);}
        else action(0,0,2,m.state==2?"LOCKED":g.heats.empty()?"REJOIN":"WITHDRAWN",muted);
        action(3,3,5,"MORE",muted);action(4,4,5,"BACK",muted);
    }else if(p==G::Confirm||p==G::Reset){
        bool reset=p==G::Reset;
        arcadeCenter(640,244,reset?"ARCHIVE CURRENT EVENT?":g.names[g.chosen],33,ink);
        arcadeCenter(640,332,reset?"START WITH AN EMPTY GRID":g.offset?"WITHDRAW FROM THIS EVENT?":"LOCK BEST LAP   "+stamp(d[g.chosen].best)+" ?",24,gold);
        action(0,0,2,"CANCEL",muted);action(1,1,2,"CONFIRM",aqua);
    }else{
        int r=g.points(0),b=g.points(1);
        caption(p==G::Final?(r==b?"DRAW":r>b?"RED TEAM WINS":"BLUE TEAM WINS"):p==G::Reveal?"BALANCED BY BEST LAP    /    CLOSEST QUALIFIERS RACE EACH OTHER":"3 LAPS    /    WIN 10 PT    /    SECOND 5 PT    /    FASTEST LAP +1 PT");
        arcadeCenter(300,147,"RED TEAM    "+std::to_string(r),24,red);arcadeCenter(980,147,"BLUE TEAM    "+std::to_string(b),24,blue);
        for(int j=0;j<int(g.heats.size());++j){
            auto h=g.heats[j];int y=186+j*55;
            rect(48,y,1180,52,j==g.round?RGB{.14f,.19f,.25f}:dark);
            picture(h.red,66,y+2,38);picture(h.blue,1168,y+2,38);
            arcadeText(128,y+8,g.names[h.red],16,ink);arcadeText(938,y+8,g.names[h.blue],16,ink);
            for(int k=0;k<2;k++){
                int id=k?h.blue:h.red;
                std::string mode=d[id].beginner?"BEGINNER":"PRO";
                if(j<g.round)mode=std::string(h.finish[k]<=h.finish[1-k]?"10 PT":"5 PT")+(h.fast[k]<h.fast[1-k]?"    +1 FASTEST":"");
                arcadeText(k?938:128,y+32,mode,11,muted);
            }
            arcadeText(343,y+16,stamp(j<g.round?h.finish[0]:d[h.red].best),15,red);
            arcadeText(781,y+16,stamp(j<g.round?h.finish[1]:d[h.blue].best),15,blue);
            arcadeCenter(640,y+16,std::to_string(j+1)+"   /   "+(h.course==0?"BEGINNER":h.course==1?"DESERT":h.course==6?"CLUB ERA":"KAZE"),15,j==g.round?gold:muted);
        }
        action(0,0,3,p==G::Reveal?"TEAM BATTLE":p==G::Final?"NEW EVENT":"RACE   "+std::to_string(g.round+1),gold);
        action(1,1,3,"QUALIFYING RESULTS",muted);action(2,2,3,"TITLE",muted);
    }
    const wchar_t* help=L"方向キーで選択　　Enter で決定　　Esc で戻る";
    if(p==G::Grid)help=L"もう一度選ぶと解除できます。＋ ADD で参加者を追加、結果一覧から最速記録を確定できます。";
    if(p==G::Results)help=L"選手を選ぶと各周のタイムを確認できます。記録の確定、再挑戦、棄権もここから行えます。";
    if(p==G::History)help=L"新しい記録から順に表示しています。予選の最速タイムは黄色で表示されます。";
    if(p==G::Reveal)help=L"最速タイムをもとに２チームに分けました。予選タイムが近い選手同士で対戦します。";
    if(p==G::Battle)help=L"３周で対戦します。１位は10点、２位は５点、最速ラップには１点が加算されます。";
    if(p==G::Final)help=L"大会終了　赤チームと青チームの合計得点で勝敗が決まります。";
    if(p==G::Confirm||p==G::Reset)
        jp(640,413,p==G::Reset?L"現在の大会を保存して、参加者を選び直しますか？":g.offset?L"この選手は今回の大会を棄権しますか？":L"この最速タイムで予選を終了しますか？　確定すると再挑戦できません。",21);
    if(g.note=="SELECT A DRIVER FIRST")help=L"先に走る選手を選んでください。";
    if(g.note=="SELECT AT LEAST ONE DRIVER")help=L"参加者を１人以上選んでください。";
    if(g.note=="CHOOSE AN OPEN DRIVER")help=L"予選を確定していない選手を選んでください。";
    if(g.note=="SELECT A SEATED DRIVER TO REMOVE")help=L"選手を入れ替えるには、選択済みの顔を選んで解除してください。";
    if(g.note=="COMPLETE THREE LAPS FIRST")help=L"記録を確定するには、まず予選を３周走り切ってください。";
    if(g.note=="BEST SAVED   /   ADD A DRIVER OR REJOIN FOR TEAM BATTLE")help=L"記録を保存しました。チーム戦には選手の追加か再参加が必要です。";
    jp(640,683,g.blocked?L"保存ファイルに問題があるため、読み取り専用です。":g.dirty?L"保存に失敗しました。":help,17,1170,g.dirty||g.blocked?red:ink);
}
}
