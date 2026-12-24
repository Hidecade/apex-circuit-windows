// Shared desktop/Metal compatibility renderer. Kept outside the Toon pass.
void tickDesertDust(double dt,bool active){
    if(race.track.kind!=1)return;
    const auto& quality=desertQuality(desertQualityIndex);
    desertDust.age(dt,quality.dustBudget);
    if(!active){desertDust.credits={};desertDust.sampleTime=0;return;}
    desertDust.sampleTime+=dt;
    if(desertDust.sampleTime+1e-8<1./30)return;
    const double interval=desertDust.sampleTime;
    desertDust.sampleTime=0;
    const auto& track=race.track;
    const auto& ground=groundSurfaces[1];
    for(size_t i=0;i<race.cars.size();i++){
        const auto& car=race.cars[i];
        // Clean pavement needs no tire/terrain query.
        if((i==0&&livePit.active)||(i<size_t(localPlayers)&&race.driverDone(int(i)))||
           (!track.looseSandDeposit(car.s,4)&&
            track.paved(car.s,car.d-3.2,-.1)&&track.paved(car.s,car.d+3.2,-.1))){
            desertDust.credits[i]={};
            continue;
        }
        const auto placement=GroundEffectPlacement::from(car,grounded(car),wheelGroundContacts[car.kind]);
        const Vec groundNormal=GroundContact::rotate({0,1,0},placement.yaw,placement.pitch,placement.bank);
        for(int side=0;side<2;side++){
            Vec contact=placement.rearWorld(side);
            double s=car.s;
            for(int step=0;step<2;step++){
                const auto road=track.at(s);
                s+=(contact.x-road.p.x)*std::sin(road.yaw)+(contact.z-road.p.z)*std::cos(road.yaw);
            }
            const auto road=track.at(s);
            const double d=(contact.x-road.p.x)*std::cos(road.yaw)-(contact.z-road.p.z)*std::sin(road.yaw);
            auto hit=ground.sample(track,s,d);
            const bool supported=!track.tunnel(s)&&!track.bridge(s)&&std::abs(contact.y-hit.height)<=1.3;
            if(!supported)hit.kind=GroundKind::Paved;
            contact.y=hit.height;
            desertDust.emit(int(i),side,contact,groundNormal,hit.kind,car,quality,interval,
                            supported&&hit.kind==GroundKind::Paved?track.looseSand(s,d):0.,placement.yaw);
        }
    }
}
void tickTireSmoke(double dt,bool active){
    tickDesertDust(dt,active);
    tireSmoke.age(dt);slipSkidMarks.age(dt);exhaustSmoke.age(dt);
    for(int i=0;i<localPlayers;i++){
        const auto&c=race.cars[i];
        double gas=race.phase==Phase::Countdown?(i==0?engineThrottle:i==1?secondEngineThrottle:c.throttle):c.throttle;
        bool revving=(race.phase==Phase::Countdown||race.phase==Phase::Racing)&&!(i==0&&livePit.active)&&!race.driverDone(i);
        const auto&e=exhaustSmoke.emitters[i];bool needsPose=revving&&(e.burst>0||gas-e.lastGas>.001||e.rise>.1);
        auto outletPose=needsPose?GroundEffectPlacement::from(c,grounded(c),wheelGroundContacts.at(c.kind)):GroundEffectPlacement{};
        exhaustSmoke.tick(i,c,outletPose,exhaustPorts[c.kind],gas,revving,dt);
        double amount=TireSmoke::strength(c,active&&!(i==0&&livePit.active),false);
        // Updating the inexpensive disabled emitter prevents a long connector
        // when smoke starts again. Resolve support only while actually emitting.
        if(amount<=0){tireSmoke.emitters[i].ready=false;slipSkidMarks.anchors[i].ready=false;continue;}
        auto placement=GroundEffectPlacement::from(c,grounded(c),wheelGroundContacts.at(c.kind));
        tireSmoke.emit(i,placement,amount,dt);slipSkidMarks.emit(i,placement,amount);
    }
    for(int i=localPlayers;i<int(race.cars.size());i++){
        const auto& car=race.cars[i];
        const double amount=active&&!race.practice&&(i>=race.players||!race.driverDone(i))
            ?TireSmoke::opponentStrength(car):0;
        if(amount<=0||!race.track.paved(car.s,car.d,0)){tireSmoke.emitters[i].ready=false;continue;}
        const auto placement=GroundEffectPlacement::from(car,grounded(car),wheelGroundContacts[car.kind]);
        tireSmoke.emit(i,placement,amount,dt,.48);
    }
}
void drawSlipSkidMarks(Vec eye){
    glPushAttrib(GL_ALL_ATTRIB_BITS);glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);glDisable(GL_CULL_FACE);glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_FALSE);
    glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(-1,-1);glBegin(GL_QUADS);
    for(const auto&s:slipSkidMarks.segments)if(s.age<12&&length(s.corners[0]-eye)<160){
        double fade=clamp((12-s.age)/3.,0,1);glColor4d(.055,.06,.065,s.opacity*fade);for(auto p:s.corners)v(p);
    }glEnd();glPopAttrib();
}
// Cut the card into ground-parallel, smoothly shaded bands before depth
// testing. Alpha reaches zero above the pavement even on a banked corner.
struct SmokeCardVertex {
    Vec position;
    double u,v,height;
};

using SmokeCardPolygon=std::array<SmokeCardVertex,6>;

int clipSmokeCard(const SmokeCardPolygon& input,int count,double height,bool above,SmokeCardPolygon& output){
    int written=0;
    for(int i=0;i<count;i++){
        const auto& a=input[i];
        const auto& b=input[(i+1)%count];
        const bool keepA=above?a.height>height:a.height<=height;
        const bool keepB=above?b.height>height:b.height<=height;
        if(keepA)output[written++]=a;
        if(keepA==keepB||(!above&&(a.height==height||b.height==height)))continue;
        double t=(height-a.height)/(b.height-a.height);
        output[written++]={a.position+(b.position-a.position)*t,
                           a.u+(b.u-a.u)*t,a.v+(b.v-a.v)*t,height};
    }
    return written;
}

void drawSmokeLayers(Vec eye,Vec target,const TireSmoke* tire,const ExhaustSmoke* exhaust,const ContactSmoke* contact=nullptr,const DesertDust* dust=nullptr){
    Vec forward=(target-eye)*(1/std::max(.001,length(target-eye))),right=cross(forward,{0,1,0});right=right*(1/std::max(.001,length(right)));
    Vec up=cross(right,forward);
    std::array<std::pair<double,const TireSmoke::Puff*>,TireSmoke::capacity+ExhaustSmoke::capacity+ContactSmoke::capacity+DesertDust::capacity+8*SurfaceTrail::dustCount> order{};
    size_t count=0;
    auto gather=[&](const auto&puffs){for(const auto&p:puffs){if(p.age<0||p.age>=p.life)continue;Vec delta=p.position-eye;
        double z=delta.x*forward.x+delta.y*forward.y+delta.z*forward.z;
        if(z>.5&&z<150)order[count++]={z,&p};
    }};
    if(tire)gather(tire->puffs);if(exhaust)gather(exhaust->puffs);
    if(contact)gather(contact->puffs);
    if(dust)gather(dust->puffs);
    if(contact&&!vr::tables.loaded)
        for(int i=0;i<std::min(4,localPlayers);++i)
            for(const auto& trail:vrGroundFX.trails[i])gather(trail.dust);
    if(!count)return;
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_LIGHTING);glDisable(GL_FOG);glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);glEnable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_FALSE);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glEnable(GL_TEXTURE_2D);
    if(!tireSmokeTexture){
        auto pixels=TireSmoke::texture();glGenTextures(1,&tireSmokeTexture);glBindTexture(GL_TEXTURE_2D,tireSmokeTexture);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,0x812F);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,0x812F);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,128,128,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    }else glBindTexture(GL_TEXTURE_2D,tireSmokeTexture);
    glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
    std::sort(order.begin(),order.begin()+count,[](auto&a,auto&b){return a.first>b.first;});
    // Keep the full trail represented while bounding translucent particle count.
    size_t visibleCount=std::min(count,size_t(96));
    glShadeModel(GL_SMOOTH);
    glBegin(GL_TRIANGLES);
    for(size_t sample=0;sample<visibleCount;sample++){
        size_t i=sample*count/visibleCount;
        const auto&p=*order[i].second;double radius=TireSmoke::size(p),cs=std::cos(p.rotation),sn=std::sin(p.rotation);
        Vec wide=(right*cs+up*sn)*(radius*p.stretch),high=(up*cs-right*sn)*radius;
        // A puff crossing the camera must dissolve rather than fill the view.
        double nearFade=clamp((order[i].first-p.cameraFadeStart)/p.cameraFadeSpan,0,1);
        double alpha=TireSmoke::opacity(p)*nearFade;
        if(alpha<.003)continue;
        SmokeCardPolygon quad{{{p.position-wide-high,0,0,0},{p.position+wide-high,1,0,0},
                               {p.position+wide+high,1,1,0},{p.position-wide+high,0,1,0}}};
        const double fade=p.groundFade;
        const auto draw=[&](const SmokeCardPolygon& poly,int vertices){
            const auto vertex=[&](const SmokeCardVertex& corner){
                const double floorAlpha=fade>0?softStep(clamp((corner.height-.07)/fade,0,1)):1;
                glColor4d(p.shade*p.tint[0],p.shade*p.tint[1],p.shade*p.tint[2],alpha*floorAlpha);
                glTexCoord2d(corner.u,corner.v);v(corner.position);
            };
            for(int vertexIndex=1;vertexIndex+1<vertices;vertexIndex++){
                vertex(poly[0]);vertex(poly[vertexIndex]);vertex(poly[vertexIndex+1]);
            }
        };
        if(fade<=0){draw(quad,4);continue;}
        for(int corner=0;corner<4;corner++)quad[corner].height=p.heightAboveGround(quad[corner].position);
        SmokeCardPolygon above{},band{};
        int aboveCount=clipSmokeCard(quad,4,.07,true,above);
        for(double limit:{.07+fade/3,.07+2*fade/3,.07+fade}){
            if(aboveCount<3)break;
            draw(band,clipSmokeCard(above,aboveCount,limit,false,band));
            aboveCount=clipSmokeCard(quad,4,limit,true,above);
        }
        draw(above,aboveCount);
    }
    glEnd();glPopAttrib();
}
void drawTireSmoke(Vec eye,Vec target){
    drawSmokeLayers(eye,target,tireSmokeVisible?&tireSmoke:nullptr,exhaustSmokeVisible?&exhaustSmoke:nullptr,&vehicleParticles.contactSmoke,
                    race.track.kind==1?&desertDust:nullptr);
}
