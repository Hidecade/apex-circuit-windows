#pragma once
// Windows wheel input. The DirectInput instance GUID, not the model name,
// distinguishes identical wheels. No exclusive access or motor commands.
namespace wheelio {
using Axes=std::array<LONG,8>;
struct Range {
    int axis=0;
    LONG rest=32768,full=65535;
    double value(const Axes& a)const{
        return double(a[axis]-rest)/double(full-rest);
    }
    bool valid()const{
        return axis>=0&&axis<8&&rest>=0&&rest<=65535&&full>=0&&full<=65535&&std::abs(full-rest)>=3000;
    }
};
struct Profile {
    Range steer{},gas{1,65535,0},brake{5,65535,0};
    int degrees=900;
    bool manual=false;
    bool valid()const{
        return steer.valid()&&gas.valid()&&brake.valid()&&steer.axis!=gas.axis&&steer.axis!=brake.axis&&
            (gas.axis!=brake.axis||(gas.full-gas.rest)*double(brake.full-brake.rest)<0)&&
            degrees>=90&&degrees<=1080;
    }
    Input decode(const Axes& a)const{
        double s=steer.value(a)*degrees/270.;
        if(s<0&&degrees!=270){
            const double other=steer.full>steer.rest?steer.rest:65535-steer.rest;
            if(other>3000)s*=std::abs(steer.full-steer.rest)/other;
        }
        auto pedal=[&](Range r){return std::clamp((r.value(a)-.015)/.985,0.,1.);};
        return {-std::copysign(std::clamp((std::abs(s)-.02)/.98,0.,1.),s),pedal(gas),pedal(brake),true};
    }
    std::string encode()const{
        std::ostringstream out;
        for(auto r:{steer,gas,brake})out<<r.axis<<" "<<r.rest<<" "<<r.full<<" ";
        out<<degrees<<" "<<manual;return out.str();
    }
    bool parse(const std::string& text){
        std::istringstream in(text);Profile p;
        for(auto r:{&p.steer,&p.gas,&p.brake})if(!(in>>r->axis>>r->rest>>r->full))return false;
        if(!(in>>p.degrees>>p.manual)||!p.valid())return false;
        *this=p;return true;
    }
};
inline Range moved(const Axes& rest,const Axes& now,int skip=-1){
    Range r{0,0,0};
    for(int i=0;i<8;i++)if(i!=skip&&std::abs(now[i]-rest[i])>std::abs(r.full-r.rest))r={i,rest[i],now[i]};
    return r;
}
inline std::string identity(const GUID& g){
    std::ostringstream out;out<<std::hex<<std::setfill('0');
    auto bytes=reinterpret_cast<const unsigned char*>(&g);
    for(size_t i=0;i<sizeof(GUID);i++)out<<std::setw(2)<<int(bytes[i]);
    return out.str();
}
struct Slot {
    IDirectInputDevice8W* dev=nullptr;
    std::string key,label;
    Profile profile;
    Axes raw{};
    Input input{};
    bool online=false,armed=false,seen=false;
    DWORD previous=0,pressed=0;
    void clear(){
        online=armed=false;input={};previous=pressed=0;
    }
    void release(){
        if(dev){dev->Unacquire();dev->Release();dev=nullptr;}
        clear();
    }
    void update(const Axes& axes,DWORD buttons){
        raw=axes;pressed=online?buttons&~previous:0;previous=buttons;online=true;
        Input next=profile.decode(raw);
        // Never apply stale throttle after a USB reconnect or focus change.
        if(next.gas<.04&&next.brake<.04)armed=true;
        input=armed?next:Input{};
    }
    bool poll(){
        if(!dev){clear();return false;}
        DIJOYSTATE2 s{};
        HRESULT hr=dev->Poll();
        if(FAILED(hr)){hr=dev->Acquire();if(SUCCEEDED(hr))hr=dev->Poll();}
        if(SUCCEEDED(hr))hr=dev->GetDeviceState(sizeof(s),&s);
        if(FAILED(hr)){
            if(hr==DIERR_UNPLUGGED||hr==DIERR_DEVICENOTREG)release();
            else clear();
            return false;
        }
        DWORD mask=0;
        for(int j=0;j<16;j++)if(s.rgbButtons[j]&128)mask|=1u<<j;
        if(LOWORD(s.rgdwPOV[0])!=0xffff)mask|=1u<<(16+((s.rgdwPOV[0]+4500)/9000)%4);
        update({s.lX,s.lY,s.lZ,s.lRx,s.lRy,s.lRz,s.rglSlider[0],s.rglSlider[1]},mask);
        return true;
    }
};
struct Manager {
    Slot slots[2];
    IDirectInput8W* api=nullptr;
    HWND hwnd=nullptr;
    std::filesystem::path path;
    bool visible=false,rescan=true;
    int editing=-1,step=0;
    Axes rest{};
    Profile pending;
    std::string notice;
    ~Manager(){shutdown();}
    void shutdown(){
        for(auto& s:slots)s.release();
        if(api){api->Release();api=nullptr;}
    }
    void save(){
        if(path.empty())return;
        std::error_code ec;std::filesystem::create_directories(path.parent_path(),ec);
        std::ofstream out(path);
        for(auto& s:slots)out<<(s.key.empty()?"-":s.key)<<" "<<s.profile.encode()<<"\n";
        if(!out.flush())notice="SAVE FAILED - SESSION ONLY";
    }
    static BOOL CALLBACK enumerate(const DIDEVICEINSTANCEW* d,void* user){
        auto& m=*static_cast<Manager*>(user);
        const int vid=LOWORD(d->guidProduct.Data1),pid=HIWORD(d->guidProduct.Data1);
        std::wstring name=d->tszProductName;
        const bool logi=vid==0x046d&&(pid==0xc266||pid==0xc267||pid==0xc26e||pid==0xc24f||pid==0xc262||pid==0xc29b||pid==0xc294||pid==0xc29a);
        if(GET_DIDEVICE_TYPE(d->dwDevType)!=DI8DEVTYPE_DRIVING&&!logi&&
           name.find(L"Wheel")==std::wstring::npos&&name.find(L"G923")==std::wstring::npos)return DIENUM_CONTINUE;
        auto key=identity(d->guidInstance);
        Slot* slot=nullptr;
        for(auto& s:m.slots)if(s.key==key)slot=&s;
        if(!slot)for(auto& s:m.slots)if(s.key.empty()){slot=&s;break;}
        if(!slot)return DIENUM_CONTINUE;
        slot->seen=true;
        if(slot->dev)return DIENUM_CONTINUE;
        IDirectInputDevice8W* dev=nullptr;
        if(FAILED(m.api->CreateDevice(d->guidInstance,&dev,nullptr)))return DIENUM_CONTINUE;
        if(FAILED(dev->SetDataFormat(&c_dfDIJoystick2))||
           FAILED(dev->SetCooperativeLevel(m.hwnd,DISCL_FOREGROUND|DISCL_NONEXCLUSIVE))){
            dev->Release();return DIENUM_CONTINUE;
        }
        DIPROPRANGE limits{};limits.diph.dwSize=sizeof(limits);limits.diph.dwHeaderSize=sizeof(DIPROPHEADER);
        limits.diph.dwHow=DIPH_BYOFFSET;limits.lMin=0;limits.lMax=65535;
        for(int i=0;i<8;i++){limits.diph.dwObj=i*sizeof(LONG);dev->SetProperty(DIPROP_RANGE,&limits.diph);}
        // Some Logitech HID descriptors expose gas on Z instead of Y.
        // Preserve a saved calibration across every subsequent enumeration.
        if(slot->key.empty()&&logi){
            DIDEVICEOBJECTINSTANCEW obj{};obj.dwSize=sizeof(obj);
            if(FAILED(dev->GetObjectInfo(&obj,DIJOFS_Y,DIPH_BYOFFSET))&&
               SUCCEEDED(dev->GetObjectInfo(&obj,DIJOFS_Z,DIPH_BYOFFSET)))slot->profile.gas.axis=2;
        }
        slot->dev=dev;slot->key=key;slot->label.clear();
        for(wchar_t ch:name)if(ch>=32&&ch<127)slot->label+=char(ch);
        if(slot->label.empty())slot->label="RACING WHEEL";
        printf("Wheel P%d %s\n",int(slot-m.slots)+1,slot->label.c_str());
        return DIENUM_CONTINUE;
    }
    void init(HWND w,bool diagnostic){
        hwnd=w;
        if(!diagnostic)if(auto root=_wgetenv(L"APPDATA")){
            path=std::filesystem::path(root)/L"Hidecade/APEX CIRCUIT/wheels-v1.txt";
            std::ifstream file(path);
            for(auto& s:slots){
                std::string key,line;if(!(file>>key))break;
                std::getline(file,line);
                if(key.size()==32&&s.profile.parse(line))s.key=key;
            }
        }
        HRESULT hr=DirectInput8Create(GetModuleHandleW(nullptr),DIRECTINPUT_VERSION,IID_IDirectInput8W,(void**)&api,nullptr);
        if(FAILED(hr))notice="DIRECTINPUT UNAVAILABLE";
    }
    void scan(){
        rescan=false;if(!api)return;
        // Unrelated USB notifications must not reset another player's throttle.
        for(auto& s:slots)s.seen=false;
        auto old0=slots[0].key,old1=slots[1].key;
        if(FAILED(api->EnumDevices(DI8DEVCLASS_GAMECTRL,enumerate,this,DIEDFL_ATTACHEDONLY))){
            notice="USB SCAN FAILED";return;
        }
        for(auto& s:slots)if(!s.seen)s.release();
        if(slots[0].key!=old0||slots[1].key!=old1)save();
        if(notice=="SCANNING USB")notice=slots[0].dev||slots[1].dev?"SCAN COMPLETE":"NO WHEEL DETECTED";
        printf("DirectInput wheels=%d\n",int(slots[0].dev!=nullptr)+int(slots[1].dev!=nullptr));
    }
    bool poll(bool active,int players){
        bool lost=false;
        const bool connected[]={slots[0].online,slots[1].online};
        if(rescan)scan();
        for(int i=0;i<2;i++){
            auto& s=slots[i];bool was=connected[i];
            if(!active){s.clear();continue;}
            if(!s.poll()&&was){
                rescan=true;
                lost|=i<players;
                if(editing==i)editing=-1;
            }
        }
        return lost;
    }
    void setup(int key,int& players,bool title){
        if(key==VK_ESCAPE||key==VK_F8){
            if(editing>=0){editing=-1;notice="CANCELLED";return;}
            visible=false;save();return;
        }
        if(editing<0){
            if(title&&(key=='1'||key=='2'))players=key-'0';
            if(key==VK_F7){std::swap(slots[0],slots[1]);save();}
            if(key=='R'){
                for(auto& s:slots)if(!s.dev){s.key.clear();s.profile={};}
                rescan=true;notice="SCANNING USB";return;
            }
            if(key=='Q'||key=='W'){
                auto& s=slots[key=='W'];s.profile.manual=!s.profile.manual;save();
            }
            if(key==VK_F5||key==VK_F6){
                int i=key==VK_F6;if(!slots[i].online){notice="CONNECT WHEEL FIRST";return;}
                editing=i;step=0;pending=slots[i].profile;notice.clear();
            }
            return;
        }
        if(key!=VK_RETURN)return;
        auto& s=slots[editing];
        if(!s.online){editing=-1;notice="WHEEL DISCONNECTED";return;}
        notice.clear();
        if(!step){rest=s.raw;step++;return;}
        Range r=moved(rest,s.raw,step==1?-1:pending.steer.axis);
        if(!r.valid()){notice="MOVE CONTROL FURTHER";return;}
        if(step==1){
            if(r.rest<8192||r.rest>57343){notice="CENTER WHEEL AND RESTART SETUP";step=0;return;}
            pending.steer=r;pending.degrees=270;
        }
        if(step==2)pending.gas=r;
        if(step==3){
            pending.brake=r;
            if(!pending.valid()){notice="RELEASE GAS AND PRESS BRAKE";return;}
            s.profile=pending;s.armed=false;editing=-1;notice="SAVED - RELEASE BOTH PEDALS";save();return;
        }
        step++;
    }
};
inline bool test(){
    Manager m;
    auto& a=m.slots[0];auto& b=m.slots[1];
    Axes neutral{32768,65535,0,0,0,65535},left=neutral,right=neutral;
    left[0]=0;left[1]=0;right[0]=65535;right[5]=0;
    a.update(left,0);if(a.armed||a.input.gas)return false;
    a.update(neutral,0);b.update(neutral,0);
    a.update(left,16);b.update(right,32);
    if(a.input.steer!=1||b.input.steer!=-1||a.input.gas!=1||b.input.brake!=1||
       a.input.brake||b.input.gas||a.pressed!=16||b.pressed!=32)return false;
    a.clear();if(a.input.gas||!b.input.wheel)return false;
    if(!m.poll(true,2)||b.online)return false;
    b.update(neutral,0);
    int players=1;m.setup('2',players,true);m.setup(VK_F7,players,true);
    if(players!=2||!a.online||b.online)return false;
    a.raw=neutral;m.setup(VK_F5,players,true);m.setup(VK_RETURN,players,true);
    a.raw=right;a.raw[5]=65535;m.setup(VK_RETURN,players,true);
    a.raw=neutral;a.raw[2]=65535;m.setup(VK_RETURN,players,true);
    a.raw=neutral;a.raw[3]=65535;m.setup(VK_RETURN,players,true);
    Profile copy;
    return m.editing<0&&copy.parse(a.profile.encode())&&copy.decode(a.raw).brake==1&&
        copy.gas.axis==2&&copy.brake.axis==3&&!copy.parse("9 1 0");
}
}
