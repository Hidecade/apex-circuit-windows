#include "../original/PlayerEngineMix.h"
#include <functional>
#include <memory>
#include <optional>
#include <string_view>
// APEX CIRCUIT: original procedural low-poly racing game for Polygon Classics.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <wincodec.h>
#include <chrono>
#include <shellapi.h>
#include <mmsystem.h>
#include <xinput.h>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <GL/glu.h>
#undef near
#undef far
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
constexpr unsigned course3PitPavement=0x58000040u, course3PhotoAsphalt=0x55000040u;
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cstring>
#include <map>
#include <tuple>
#include <filesystem>
#include "../original/ApexCircuit.h"
#include "../original/PartyGP.h"
#include "../original/CarMesh.h"
#include "../original/CarDamageMesh.h"
#include "../original/DamageDiagram.h"
#include "../original/CarBodyName.h"
#include "../original/CarSideFontAtlas.h"
#include "../original/FarCarDetail.h"
#include "../original/KeyboardSteering.h"
#include "../original/TitleLogoShadow.h"
#include "../original/GroundContact.h"
#include "../original/CourseBoundarySafety.h"
#include "../original/Course3Roadside.h"
#include "../original/CrashGroundContact.h"
#include "../original/RaceReplay.h"
#include "../original/ImpactEffects.h"
#include "../original/ChassisScrapeAudio.h"
#include "../original/VRGroundEffects.h"
#include "../original/SurfaceSprayTexture.h"
#include "../original/TireSmoke.h"
#include "../original/DesertDust.h"
#include "../original/ExhaustSmoke.h"
#include "../original/WheelSpinPresentation.h"
#include "../original/VRPeople.h"
#include "../original/Terrain.h"
#include "../original/SceneAppearance.h"
#include "../original/PodiumPresentation.h"
#include "../original/PersonPose.h"
#include "../original/PodiumMotion.h"
#include "../original/PodiumReactions.h"
#include "../original/SideHostess.h"
#include "../original/PeopleDesign.h"
#include "../original/CharacterDesign.h"
#include "../original/PitMotion.h"
#include "../original/NativePitCrew.h"
#include "../original/NativePodium.h"
#include "../original/DriverSuit.h"
#include "../original/PitSuit.h"
#include "../original/CarOccupants.h"
#include "../original/PersonLighting.h"
#include "../original/SunLighting.h"
#include "../original/ToonRenderer.h"
#include "../original/DisplayAudioSettings.h"
#include "../original/PlayerNames.h"
#include "../original/EngineAudio.h"
#include "../original/TrafficAudio.h"
#include "../original/StartGridAudio.h"
#include "../original/VRCockpit.h"
#include "../original/OriginalCockpit.h"
#include "../original/CockpitCamera.h"
#include "WheelViewTrim.h"
#include "../original/HeadingMap.h"
#include "../original/RaceTiming.h"
#include "../original/CollisionFeedback.h"
#include "../original/CourseSceneCapture.h"
#include "../original/SkyTexture.h"
#include "../original/NightScenery.h"
#include "../original/KazeBridgeScenery.h"
#include "../original/TitlePresentation.h"
#include "../original/CheckpointFlags.h"
#include "../original/LivePitStop.h"
#include "../original/PitStop.h"
#include "../original/BackgroundMusic.h"
#include "../original/OriginalEngineAudio.h"
#include "../original/OriginalTireAudio.h"
#include "../original/OriginalSpinAudio.h"
#include "../original/OriginalImpactAudio.h"
#include "../original/OriginalGearAudio.h"
#include "../original/OriginalGravelAudio.h"
#include "../original/OriginalGrassAudio.h"
#include "../original/OriginalCurbAudio.h"
#include "../original/RaceVoiceAudio.h"
#include "../original/PitServiceAudio.h"
#include "../original/PodiumAudio.h"
#include "../original/OriginalScrapeAudio.h"
#include "../original/OriginalPassbyAudio.h"
#include "../original/ParkRides.h"
#include "../original/CoasterRide.h"
#include "../original/CoasterCrowdAudio.h"
#include "../original/CountdownAudio.h"
#include "../original/PrestartEngineAudio.h"
#include "../original/ReverseWarning.h"
#include "../original/DrivingAssist.h"
using namespace apex;
#include "WindowsWheels.h"
namespace {
wheelio::Manager wheels;
std::array<HeadingMapRotation,4> mapRotations;
CountdownAudio countdownAudio;StartGridAudio startGridAudio;PrestartEngineAudio prestartEngineAudio;
std::array<ReverseWarning,16> reverseWarnings;
OriginalCockpit originalCockpit;BackgroundMusic backgroundMusic;OriginalEngineAudio originalEngineAudio;OriginalTireAudio originalTireAudio;OriginalSpinAudio originalSpinAudio;OriginalImpactAudio originalImpactAudio;OriginalGearAudio originalGearAudio;OriginalGravelAudio originalGravelAudio;OriginalGrassAudio originalGrassAudio;OriginalCurbAudio originalCurbAudio;RaceVoiceAudio raceVoiceAudio;PitServiceAudio pitServiceAudio;PodiumAudio podiumAudio;std::array<CurbContactMap,maxCourseCount> curbContacts;OriginalScrapeAudio originalScrapeAudio;OriginalPassbyAudio originalPassbyAudio;int musicCreditedChecks=0,musicLap=1;
double titleElapsed=0;bool titleActive=false,titlePitPreview=false;int titleFirstCourse=0,titleStage=-1,titleCameraSerial=-1;Vec titleRoadside;
CheckpointFlags checkpointFlags;LivePitStop livePit;
std::array<DrivingAssist,4> playerDrivingAssists;bool drivingAssistVisible=true;
bool normalDriving=false;
std::array<bool,4> normalManual{};
DrivingAssist&drivingAssist=playerDrivingAssists[0];
double touchHudLeftFraction=12./1280;
PlayerNames playerNames;
ParkRides parkRides;CoasterRide coasterRide;CoasterCrowdAudio coasterCrowdAudio;std::array<GroundSurfaceMap,maxCourseCount> groundSurfaces;double parkRideTime=0;
NightScenery nightScenery;bool nightWorldLighting=false;
KazeBridgeScenery kazeBridge;
bool nightCourse(int kind){return kind==4&&nightScenery.enabled;}
const float* sceneDiffuse(){return nightWorldLighting?NightScenery::diffuse.data():daylightDiffuse.data();}
unsigned coursePreviewRevision=0;ToonRenderer toonRenderer;double renderModeToastUntil=0;
RaceReplay raceReplay;
PartyGP cup;
Race race;std::array<CourseScene,maxCourseCount> courseScenes;bool forceProceduralScene=false;
std::array<CourseBoundarySafety,maxCourseCount> courseBoundarySafety;
std::array<unsigned,maxCourseCount> boundarySafetyRevision{};
bool boundarySafetyVisible=true; // Isolated capture comparison; never a saved option.
// Edit the loaded mesh in place, after verifying the atlas sidecar. A shared
// position gets the same displacement across UV seams and portal skirts.
static void sculptCanyon(CourseScene& scene){
    for(auto& t:scene.triangles){
        const auto& name=scene.names[t.object];
        bool ridge=name.ends_with("MOUNTAIN_SKYLINE");
        bool cliff=name.find("POST_OASIS_CANYON")!=std::string::npos||
            name.ends_with("TUNNEL_ROCK_MOUNTAIN")||name.starts_with("SEAM79_DESERT_TUNNEL_PORTAL");
        bool dune=name=="RICH_DESERT_DUNES";
        if(!ridge&&!cliff&&!dune)continue;
        for(auto& v:t.vertices){
            double x=v.x,z=v.z;
            double r=sin(.048*x+.021*z)+.62*sin(.113*z-.077*x)+.36*cos(.28*x+.12*z);
            if(dune)v.y+=float(clamp((v.y-8.)/22.,0.,1.)*(2.6*r+1.5*sin(.042*z)));
            else{
                double weight=clamp((v.y-(ridge?10.:24.))/(ridge?70.:28.),0.,1.);
                double bench=sin(.32*v.y+.018*x-.03*z);
                v.y+=float(weight*((ridge?12.:4.2)*r+2.1*bench));
            }
        }
    }
}
bool loadCourseScenes(const std::filesystem::path&root,std::string&error){
    CoasterRide::Motion newCoasterMotion;
    auto coasterPath=root/"course-0.coaster";
    if(std::filesystem::exists(coasterPath)&&!newCoasterMotion.load(coasterPath)){
        error="Invalid coaster motion: "+coasterPath.string();return false;
    }
    ParkRides::Mounts newFerrisMounts;
    const auto ferrisPath=root/"course-0.ferris";
    const bool authoredFerris=std::filesystem::exists(ferrisPath);
    if(authoredFerris){
        std::ifstream in(ferrisPath);
        if(!newFerrisMounts.read(in)){
            error="Invalid Ferris wheel mounts: "+ferrisPath.string();return false;
        }
    }
    std::array<PitLayout,maxCourseCount> layouts;
    for(int k=0;k<maxCourseCount;k++){if(k==3)continue;auto path=root/("course-"+std::to_string(k)+".pit");if(std::filesystem::exists(path)){std::ifstream in(path);if(!layouts[k].read(in)){error="Invalid pit layout: "+path.string();return false;}}}
    std::array<CourseScene,maxCourseCount> next;for(int kind=0;kind<maxCourseCount;kind++){if(kind==3)continue;auto path=root/("course-"+std::to_string(kind)+".scene");std::error_code ec;bool exists=std::filesystem::exists(path,ec);if(ec){error="Cannot inspect background: "+path.string();return false;}if(!exists)continue;std::ifstream in(path,std::ios::binary);if(!next[kind].read(in,kind,error)){error=path.string()+": "+error;return false;}auto look=root/("course-"+std::to_string(kind)+".look");if(std::filesystem::exists(look)&&!next[kind].look.load(look,path,next[kind].triangles.size())){error="Invalid polished course material: "+look.string();return false;}}if(Track::authored[6].points.empty()!=!next[6].present){error="Incomplete Suzuka Renewal course";return false;}if(Track::authored[4].points.empty()!=!next[4].present){error="Kaze requires both course-4.track and course-4.scene";return false;}sculptCanyon(next[1]);pitLayouts=layouts;parkRides.mounts=newFerrisMounts;parkRides.authoredMounts=authoredFerris;coasterRide.motion=std::move(newCoasterMotion);courseScenes=std::move(next);++coursePreviewRevision;nightScenery.prepare(courseScenes[4]);Track::kazePitLane=layouts[4].authored;Track::kazePitDivider=Track::kazePitLane&&std::find(courseScenes[4].names.begin(),courseScenes[4].names.end(),"KAZE_PIT_DIVIDER")!=courseScenes[4].names.end();Track::intermediatePitLane=layouts[1].authored&&std::find(courseScenes[1].names.begin(),courseScenes[1].names.end(),"APEX196_PIT_ROAD")!=courseScenes[1].names.end();Track::suzukaPitLane=layouts[2].authored&&std::find(courseScenes[2].names.begin(),courseScenes[2].names.end(),"APEX199_PIT_ROAD")!=courseScenes[2].names.end();for(int k=0;k<maxCourseCount;k++){groundSurfaces[k].prepare(courseScenes[k]);pitSurfaces[k].prepare(courseScenes[k]);curbContacts[k].prepare(courseScenes[k]);}if(courseScenes[2].present)groundSurfaces[2].configureTerrainLimits(Track(2));Track::beginnerPitLane=std::any_of(courseScenes[0].names.begin(),courseScenes[0].names.end(),[](const std::string&n){return n.rfind("RICH_PARK_PIT_LANE",0)==0;});Track::beginnerPitEntryGuide=std::any_of(courseScenes[0].names.begin(),courseScenes[0].names.end(),[](const std::string&n){return n=="APEX170_PIT_ENTRY_SEPARATOR";});Track::beginnerPitDivider=std::any_of(courseScenes[0].names.begin(),courseScenes[0].names.end(),[](const std::string&n){return n=="APEX59_PIT_WALL";});Track::beginnerInfield=std::find(courseScenes[0].names.begin(),courseScenes[0].names.end(),"APEX_PARK_INFIELD_EDGE_PAINT")!=courseScenes[0].names.end()||std::find(courseScenes[0].names.begin(),courseScenes[0].names.end(),"APEX_FIA_WHITE_TRACK_EDGE")!=courseScenes[0].names.end();Track::beginnerGrandPrix=std::any_of(courseScenes[0].names.begin(),courseScenes[0].names.end(),[](const std::string&n){return n.rfind("APEX223_",0)==0;});Track::intermediateDesert=std::any_of(courseScenes[1].names.begin(),courseScenes[1].names.end(),[](const std::string&n){return n.rfind("RICH_DESERT_PYRAMID_",0)==0;});
    kazeBridge.prepare(courseScenes[4]);
    CourseBoundarySafety::configureAuthoredBarriers(Track(4),courseScenes[4],groundSurfaces[4],Track::kazeFaces);
    CourseBoundarySafety::configureAuthoredBarriers(Track(6),courseScenes[6],groundSurfaces[6],Track::clubFaces);
    CourseBoundarySafety::configureBeginnerBarriers(Track(0),courseScenes[0],groundSurfaces[0]);
    CourseBoundarySafety::configureDesertDamBarriers(Track(1),courseScenes[1],groundSurfaces[1]);
    return true;
}

HWND window=nullptr;HDC dc=nullptr;HGLRC context=nullptr;
CarOccupants carOccupants;GLuint ceremonyCarLists[carKindCount][16]={},ceremonyShadowLists[carKindCount]={};
std::array<CarMesh,carKindCount> carMeshes;GLuint carLists[carKindCount][16][7]={};
std::array<CarDamageMesh,carKindCount> carDamageMeshes;
struct CarDamageLists {
    // Fixed shell, left/right front wing, left/right body, engine,
    // left/right rear wing, and fixed shell without cockpit occupants.
    static constexpr std::array<int,9> sections{0,1,1,2,2,3,4,4,0};
    static constexpr std::array<int,9> halves{-1,0,1,0,1,-1,0,1,-1};
    std::array<std::array<GLuint,sections.size()>,16> intact{};
    std::array<std::array<std::array<GLuint,3>,2>,size_t(DamagePart::Count)> damaged{};
};
std::array<CarDamageLists,carKindCount> carDamageLists;
GLuint farCarLists[carKindCount][16][7]={};GLuint farShadowLists[carKindCount]={};
double sceneLoad=0;
// Count missed presentation deadlines once per pair, with slow recovery.
struct DualBudget {
    int debt=0,level=0;
    void tick(bool active,double dt){
        if(!active){debt=level=0;return;}
        if(dt>=.1)return;
        debt=std::clamp(debt+(dt>.020?18:-1),0,240);
        if(debt>=144)level=2;
        else if(debt>=54&&level==0)level=1;
        else if(debt<=48&&level==2)level=1;
        else if(!debt)level=0;
    }
} dualBudget;
bool farVehicleLOD=true;Vec vehicleRenderEye;int vehicleRenderPlayer=0;
std::array<Vec,carKindCount> carFootprint{};
GLuint shadowLists[carKindCount][7]={};bool shadowStencil=false;
std::array<std::vector<Vec>,carKindCount> wheelGroundContacts;
std::array<CrashSupportMesh,carKindCount> crashSupportMeshes;
std::array<double,carKindCount> carEnvelopeRadius{};
bool earlyVehicleCulling=true;
struct VehiclePrepareStats {unsigned considered=0,culled=0,labelConsidered=0,labelSkipped=0;} vehiclePrepareStats;
// Ground support is immutable within one render, including repeated car/toon passes.
std::array<GroundContact,16> renderGroundContacts;std::array<bool,16> renderGroundReady{};bool renderGroundActive=false;
GroundContact grounded(const Car&c){
 int cache=-1;if(renderGroundActive&&!GroundSurfaceMap::referenceSupportQueries)for(int i=0;i<16;i++)if(&c==&race.cars[i]){cache=i;break;}
 if(cache>=0&&renderGroundReady[cache])return renderGroundContacts[cache];
 auto map=forceProceduralScene?nullptr:&groundSurfaces[race.track.kind];
 auto out=GroundContact::resolve(race.track,c,wheelGroundContacts.at(c.kind),map);
 out.crashLift=crashSupportMeshes.at(c.kind).lift(race.track,c,out,map);out.position.y+=out.crashLift;if(cache>=0){renderGroundContacts[cache]=out;renderGroundReady[cache]=true;}return out;
}
CarMesh& modelMesh(int kind){return carMeshes.at(kind);}
GLuint gateLists[4]={};
ImpactSynth impactSynth;
ChassisScrapeSynth chassisScrapeSynth;std::array<ChassisScrapeContact,2> chassisScrapeContacts{};
VRPeopleBank vrPeople;double pitPeopleTime=0;Vec pitSceneSun=daylightDirection;inline constexpr Vec podiumLightDirection{-.65,1.,.65};
VRGroundSystem vrGroundFX;
std::array<std::string,2> controllerHints{};
VehicleParticles vehicleParticles;RaceTiming raceTiming;
TireSmoke tireSmoke;
DesertDust desertDust;
int desertQualityIndex=1;
GLuint tireSmokeTexture=0,sprayTexture=0;bool tireSmokeVisible=true;
ExhaustSmoke exhaustSmoke;bool exhaustSmokeVisible=true;
std::array<std::vector<Vec>,carKindCount> exhaustPorts;
SlipSkidMarks slipSkidMarks;
WheelSpinPresentation wheelSpinPresentation;
std::array<ChaseYawFilter,4> chaseYawFilters{};
std::array<CockpitYawFilter,4> cockpitYawFilters{};std::array<double,4> cameraJolt{};std::array<CollisionFeedback,2> collisionFeedback{};
Race::GridCars previousCars{};bool interpolationReady=false;double renderAlpha=1;
GLuint cloudTexture=0;SkyTexture skyPhoto;
bool loadSkyPhoto(const std::filesystem::path&path,std::string&error){
    std::ifstream file(path,std::ios::binary);if(!file){skyPhoto={};return true;}
    return skyPhoto.read(file,error);
}
// User course-card artwork: decoded at load, uploaded once when selected.
struct CourseArtwork {GLuint texture=0;unsigned width=0,height=0;std::vector<unsigned char> pixels;};
std::array<CourseArtwork,maxCourseCount> courseArtwork{};
void loadCourseArtwork(const std::filesystem::path&root,bool retainMissing=false){
    for(int kind:{0,1,2,4,5,6}){
        std::ifstream f(root/("apex-course-"+std::to_string(kind)+".rgba"),std::ios::binary);
        if(!f){if(!retainMissing)courseArtwork[kind]={};continue;}
        CourseArtwork next;unsigned char header[16];
        if(!f.read(reinterpret_cast<char*>(header),16)||std::string(reinterpret_cast<char*>(header),8)!="APEXRGBA"){courseArtwork[kind]={};continue;}
        auto word=[&](int n){return unsigned(header[n])|(unsigned(header[n+1])<<8)|(unsigned(header[n+2])<<16)|(unsigned(header[n+3])<<24);};
        next.width=word(8);next.height=word(12);
        if(!next.width||!next.height||next.width>2048||next.height>2048){courseArtwork[kind]={};continue;}
        next.pixels.resize(size_t(next.width)*next.height*4);
        if(!f.read(reinterpret_cast<char*>(next.pixels.data()),next.pixels.size())||f.peek()!=std::char_traits<char>::eof()){courseArtwork[kind]={};continue;}
        courseArtwork[kind]=std::move(next);
    }
}
bool drawCourseArtwork(int kind,double x,double y,double w,double h){
    if(kind<0||kind>=maxCourseCount)return false;auto&art=courseArtwork[kind];if(art.pixels.empty())return false;
    glPushAttrib(GL_ALL_ATTRIB_BITS);glDisable(GL_DEPTH_TEST);glDisable(GL_LIGHTING);glDisable(GL_FOG);glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D);
    if(!art.texture){glGenTextures(1,&art.texture);glBindTexture(GL_TEXTURE_2D,art.texture);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,art.width,art.height,0,GL_RGBA,GL_UNSIGNED_BYTE,art.pixels.data());}
    else glBindTexture(GL_TEXTURE_2D,art.texture);
    double scale=std::min(w/art.width,h/art.height),iw=art.width*scale,ih=art.height*scale;x+=(w-iw)/2;y+=(h-ih)/2;
    glColor3f(1,1,1);glBegin(GL_QUADS);glTexCoord2d(0,0);glVertex2d(x,y);glTexCoord2d(1,0);glVertex2d(x+iw,y);glTexCoord2d(1,1);glVertex2d(x+iw,y+ih);glTexCoord2d(0,1);glVertex2d(x,y+ih);glEnd();glPopAttrib();return true;
}
// User-supplied title logo; decoded once, uploaded after the GL context exists.
GLuint titleLogoTexture=0,titleLogoShadowTexture=0;unsigned titleLogoWidth=0,titleLogoHeight=0;std::vector<unsigned char> titleLogoPixels;
bool loadTitleLogo(const std::filesystem::path&path){
    std::ifstream f(path,std::ios::binary);if(!f)return false;
    unsigned char header[16];if(!f.read(reinterpret_cast<char*>(header),16)||std::string(reinterpret_cast<char*>(header),8)!="APEXRGBA")return false;
    auto word=[&](int n){return unsigned(header[n])|(unsigned(header[n+1])<<8)|(unsigned(header[n+2])<<16)|(unsigned(header[n+3])<<24);};
    unsigned w=word(8),h=word(12);if(!w||!h||w>4096||h>4096)return false;
    std::vector<unsigned char> pixels(size_t(w)*h*4);if(!f.read(reinterpret_cast<char*>(pixels.data()),pixels.size()))return false;
    titleLogoWidth=w;titleLogoHeight=h;titleLogoPixels=std::move(pixels);return true;
}
void drawTitleLogo(bool compact=false){
    if(!titleLogoTexture){glGenTextures(1,&titleLogoTexture);glBindTexture(GL_TEXTURE_2D,titleLogoTexture);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,titleLogoWidth,titleLogoHeight,0,GL_RGBA,GL_UNSIGNED_BYTE,titleLogoPixels.data());}
    // Keep the supplied image unchanged; crop only its transparent margins in UVs.
    double x=compact?28:130,y=compact?24:125,w=compact?360:1020,h=w*221.0/2052.0;
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,titleLogoTexture);glColor4f(1,1,1,1);
    auto logoQuad=[&](double dx,double dy,double spread=0.){
        double pad=spread*2052.0/w;
        double u0=(60-pad)/2172.0,u1=(2112+pad)/2172.0,v0=(246-pad)/724.0,v1=(467+pad)/724.0;
        glBegin(GL_QUADS);glTexCoord2d(u0,v0);glVertex2d(x+dx-spread,y+dy-spread);
        glTexCoord2d(u1,v0);glVertex2d(x+w+dx+spread,y+dy-spread);
        glTexCoord2d(u1,v1);glVertex2d(x+w+dx+spread,y+h+dy+spread);
        glTexCoord2d(u0,v1);glVertex2d(x+dx-spread,y+h+dy+spread);glEnd();
    };
    logoQuad(0,0);glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);
}
GLuint fonts[3]={};
GLuint sideFontTexture=0,regularFontTexture=0,largeHudFontTexture=0;
int defaultRaceLaps(int course){return course==0||course==1?5:3;}
bool running=true,focused=true,paused=false,demo=false,windowed=false;int width=1280,height=720,camera=1,lapChoice=defaultRaceLaps(0);
double secondsLimit=0,runTime=0,volume=.35,bgmVolume=.75,displayAspect=16.0/9;std::wstring capturePath;GLuint courseList=0,titlePitCourseList=0,tunnelFixtureList=0;bool buildingTitlePit=false;
bool environmentMapEnabled=true,fixedCourseShadowsEnabled=true;
std::filesystem::path userSettingsPath;
bool dualRequested=true,displayChanged=true,dualDisplayActive=false,dualRendering=false;
void chooseDual(bool enabled){
    dualRequested=enabled;displayChanged=true;
    if(userSettingsPath.empty())return;
    auto file=userSettingsPath;file+=".display";
    std::error_code ec;std::filesystem::create_directories(file.parent_path(),ec);
    if(!ec)std::ofstream(file)<<(enabled?"dual-fhd":"split");
}
void saveUserSettings(){if(!userSettingsPath.empty())DisplayAudioSettings{toonRenderer.mode(),bgmVolume,backgroundMusic.raceMode,backgroundMusic.raceSong,drivingAssistVisible,environmentMapEnabled,fixedCourseShadowsEnabled,desertQualityIndex}.save(userSettingsPath);}
void loadUserSettings(const std::filesystem::path&path){userSettingsPath=path;
    auto file=path;file+=".display";std::string layout;
    if(std::ifstream(file)>>layout)dualRequested=layout!="split";
    playerNames=PlayerNames{};auto names=path;names+=".players";playerNames.load(names);std::ifstream in(path);DisplayAudioSettings settings;fixedCourseShadowsEnabled=true;desertQualityIndex=1;if(settings.read(in)){toonRenderer.setMode(settings.renderMode);drivingAssistVisible=settings.guideVisible;environmentMapEnabled=settings.environmentMap;fixedCourseShadowsEnabled=settings.sceneryShadows;desertQualityIndex=settings.desertQuality;bgmVolume=settings.bgmVolume;backgroundMusic.configureCourse(race.track.kind);}}
void changeBgmVolume(double value){bgmVolume=clamp(value,0,1);}
double bgmMixGain(){return volume*.55*1.5*bgmVolume/.75;}
std::wstring tourOutput;double nextTourCapture=0;int tourFrame=0;
std::array<EngineVoice,16> audioVoices{};std::array<std::array<double,2>,16> trafficAudioState{};double audioFilteredNoise=0,audioSkidPhase=0;uint32_t audioNoise=1;
PodiumMotion podiumMotion;PodiumReactions podiumReactions;PitMotion pitMotion;
CharacterDesign characterDesign;std::map<uint64_t,GLuint>characterDesignTextures;
NativePitCrew nativePitCrew;PitSuit pitSuit;std::array<GLuint,8> nativePitTextures{};
NativePodium nativePodium;std::array<GLuint,10>nativePodiumTextures{};
DriverSuit driverSuit;std::array<int,3>driverSuitKinds{{-1,-1,-1}};int podiumDemoCar=0;
std::map<const void*,PersonLighting>personLightingCache;bool personSmoothingEnabled=true;
PeopleDesign peopleDesign;std::map<uint64_t,GLuint>peopleDesignTextures;
SideHostess sideHostess;std::array<GLuint,2> sideHostessTextures{};
int pitPreviewKind=0;Race pitPreviewSavedRace;double pitPreviewSavedElapsed=0;
double podiumCeremonyTime();
PodiumCeremonyPose gamePodiumCeremony(double time,int rank){return podiumCeremony(podiumMotion.loaded()?podiumLegacyTime(time):time,rank);}
double podiumDuration(){return nativePodium.loaded()?nativePodium.duration():podiumMotion.duration();}
double podiumResultElapsed(double elapsed){return podiumMotion.loaded()&&elapsed>=8?8+(elapsed-8)*8/podiumDuration():elapsed;}
double finishAt=-1,engineThrottle=0;int podiumPreview=0;bool podiumDemo=false;bool podiumPeopleRendering=false;bool podiumLightingEnabled=true,podiumShadowsEnabled=true,podiumFlashesEnabled=true;double podiumFlashAmount=0;double podiumShoePenetration=0;double podiumDemoStarted=0;Race podiumSavedRace;
double secondEngineThrottle=0;
bool impactPreview=false,contactSparkPreview=false;
bool oversteerPreview=false,brakeSmokePreview=false;
bool exhaustPreview=false,wallPreview=false;
bool tiresPreview=false,scuffPreview=false;
bool raisedVergePreview=false;
bool offroadPreview=false,surfaceDrivePreview=false;int surfacePreview=-1;double surfacePreviewS=0,surfacePreviewD=0;
bool setupRacePreview=false;
int landmarkPreview=-1;
int carPreview=-1;
int localPlayers=1,secondCamera=1;bool secondCameraReady=false;double secondCameraFlash=0;Vec secondEye,secondTarget;
std::array<int,2> carChoices{};
std::function<const char*(int)> linkedDriverLabel;
std::function<int(int)> linkedCarNumber;
#include "FamilyGP.h"
const char* driverLabel(int car){
 if(familyGP.live&&car>=0&&car<race.players)return familyGP.names[familyGP.slot[car]].c_str();
 if(car<0||car>=race.fieldSize())return "";
 if(race.party&&car>=cup.count)return "CPU";
 if(race.party&&car<cup.count){static const char* ids[]={"1P","2P","3P","4P"};return ids[car];}
 std::array<int,16> kinds{};for(int i=0;i<16;i++)kinds[i]=race.cars[i].kind;
 auto humans=playerNames.local;int count=linkedDriverLabel?race.players:localPlayers;
 for(int i=0;i<count;i++)if(linkedDriverLabel)if(auto name=linkedDriverLabel(i))humans[i]=name;
 static std::array<int,16> previousKinds{};static std::array<std::string,4> previousHumans{};
 static int previousCount=-1;static std::array<std::string,16> labels{};
 if(count!=previousCount||kinds!=previousKinds||humans!=previousHumans){labels=PlayerNames::raceLabels(kinds,humans,count);previousKinds=kinds;previousHumans=humans;previousCount=count;}
 return labels[car].c_str();
}
enum class SetupPage {Title,Car,Course,Options,Settings,Soundtrack,Family};
SetupPage setupPage=SetupPage::Title;int choosingPlayer=0,courseChoice=0;double selectionScrollProgress=0;
int pauseFocus=0,pauseDriver=0;
bool mouseDriving=false;
struct MouseControls {
    bool gas=false,brake=false;
    double steer=0;
} mouseInput;
bool pauseSettings=false,pauseTest=false;
void openPause(){
    mouseInput={};paused=true;pauseFocus=pauseDriver=0;pauseSettings=false;
}
bool titleSettingsFocus=false,settingsBgmDragging=false;int settingsFocus=1;
bool practiceSelected=false,titlePracticeFocus=false;int savedRaceCourse=0,savedRacePlayers=1;
std::vector<int> selectionCourses(){return practiceSelected?Track::practiceCourseIds():Track::raceCourseIds();}
// Viewer state is isolated from race controls, car choices and physics.
struct ModelViewer {
    int kind=0,mode=0,profile=0;double yaw=42,pitch=18,distance=8.8,clock=0;
    bool playing=false,dragging=false;int pointerX=0,pointerY=0;vr::State event{};
    void resetView(){yaw=42;pitch=18;distance=8.8;}
    void zoom(double steps){distance=clamp(distance*std::exp(-steps*.12),4.,18.);}
    void orbit(double x,double y){yaw=std::remainder(yaw+x*.45,360.);pitch=clamp(pitch+y*.35,-12.,75.);}
    void replay(){event={};clock=0;playing=false;}
    void tick(double){}
} modelViewer;

WheelViewTrims wheelViewTrims{};
constexpr int clearCockpitCamera=3;
bool usesCockpitView(int view){return view==0||view==clearCockpitCamera;}
std::optional<TitleCamera> courseInspectionCamera; // Diagnostic only; never set in normal play.
bool courseInspectionHideHUD=false;
double cameraFlash=0,frameDelta=1.0/60;bool cameraReady=false;Vec cameraEye,cameraTarget;
struct DrivingViewBlend {
    ChaseOffsets chase;
    int view=-1;
    double elapsed=0,zoom=0,fromZoom=0,shift=0,fromShift=0;
    double fov=64,fromFov=64;
    Vec eye{},target{},fromEye{},fromTarget{};
};
std::array<DrivingViewBlend,4> drivingViewBlends;

void selectCamera(int index,int player=0){
    index=(index+4)%4;
    if(player==1){secondCamera=index;secondCameraFlash=2.5;secondCameraReady=false;}
    else{camera=index;cameraFlash=2.5;cameraReady=false;}
}
void cycleCamera(int player=0){
    int next=((player==0?camera:secondCamera)+1)%4;
    selectCamera(next,player);
}
int viewX=0,viewY=0,viewWidth=1280,viewHeight=720,fontWidth=0,fontHeight=0;
bool keys[256]={};
double retryPad[2]{};
using GetPad=DWORD(WINAPI*)(DWORD,XINPUT_STATE*);GetPad getPad=nullptr;using SetPad=DWORD(WINAPI*)(DWORD,XINPUT_VIBRATION*);SetPad setPad=nullptr;HMODULE xinput=nullptr;WORD padPrevious=0;
WORD secondPadPrevious=0;
struct RGB{float r,g,b;};
std::array<RGB,carKindCount> pitTeamColors{};
RGB pitBodyColor(const CarMesh&mesh){
    std::map<std::array<int,3>,double> areas;
    for(const auto&t:mesh.triangles){
        if(t.group||t.tint>=2||std::abs(t.normal[0])<.8)continue;
        double y=0,z=0;for(int i=0;i<3;i++){y+=t.vertices[i*3+1]/3;z+=t.vertices[i*3+2]/3;}
        if(y<.28||y>.75||std::abs(z)>.65)continue;
        Vec a{t.vertices[3]-t.vertices[0],t.vertices[4]-t.vertices[1],t.vertices[5]-t.vertices[2]},b{t.vertices[6]-t.vertices[0],t.vertices[7]-t.vertices[1],t.vertices[8]-t.vertices[2]};
        double area=length({a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x});
        areas[{{int(t.rgb[0]*255+.5),int(t.rgb[1]*255+.5),int(t.rgb[2]*255+.5)}}]+=area;
    }
    if(areas.empty())return {.5f,.5f,.5f};
    auto best=std::max_element(areas.begin(),areas.end(),[](const auto&a,const auto&b){return a.second<b.second;});
    return {best->first[0]/255.f,best->first[1]/255.f,best->first[2]/255.f};
}

const RGB paint[16]={{1,.07f,.035f},{.10f,.82f,1},{1,.95f,.12f},{1,1,1},{.20f,1,.60f},{.85f,.40f,1},{1,.60f,.16f},{.30f,.50f,1},{.78f,.95f,1},{1,.26f,.57f},{.83f,1,.18f},{.18f,1,1},{1,.81f,.46f},{.76f,.83f,.94f},{.48f,1,.22f},{1,.47f,.86f}};
bool buildingScene=false;
RGB bodyPaint(int kind,int car){return kind==1?RGB{.10f,.55f,1.f}:kind==2?(car==0?RGB{1,.32f,.035f}:paint[car]):paint[car];}
void color(RGB c){if(buildingScene){auto a=vividScene({c.r,c.g,c.b});c={float(a[0]),float(a[1]),float(a[2])};}glColor3f(c.r,c.g,c.b);}void v(Vec p){glVertex3d(p.x,p.y,p.z);}
void quad(Vec a,Vec b,Vec c,Vec d,RGB col){color(col);glBegin(GL_QUADS);v(a);v(b);v(c);v(d);glEnd();}
void box(double x,double y,double z,double sx,double sy,double sz,RGB c){
    Vec a{x-sx/2,y,z-sz/2},b{x+sx/2,y,z-sz/2},d{x-sx/2,y,z+sz/2},e{x+sx/2,y,z+sz/2};Vec up{0,sy,0};
    quad(a,d,e,b,{c.r*.65f,c.g*.65f,c.b*.65f});quad(a,b,b+up,a+up,{c.r*.7f,c.g*.7f,c.b*.7f});
    quad(b,e,e+up,b+up,{c.r*.85f,c.g*.85f,c.b*.85f});quad(e,d,d+up,e+up,c);quad(d,a,a+up,d+up,{c.r*.8f,c.g*.8f,c.b*.8f});quad(a+up,b+up,e+up,d+up,c);
}
void cone(double radius,double top,double h,RGB c,int sides=7){
    glBegin(GL_TRIANGLES);for(int i=0;i<sides;i++){double a=i*2*apex::pi/sides,b=(i+1)*2*apex::pi/sides;float shade=.7f+.3f*float(i%3)/2;color({c.r*shade,c.g*shade,c.b*shade});v({radius*std::cos(a),0,radius*std::sin(a)});v({radius*std::cos(b),0,radius*std::sin(b)});v({top*std::cos((a+b)/2),h,top*std::sin((a+b)/2)});}glEnd();
}
void tree(Vec p,double scale,int seed){apex_scene_capture::group("Tree",true);glPushMatrix();glTranslated(p.x,p.y,p.z);box(0,0,0,.6,scale*.45,.6,{.32f,.19f,.09f});glTranslated(0,scale*.28,0);cone(scale*.3,0,scale*.68,{.08f+float(seed%3)*.025f,.30f+float(seed%5)*.025f,.14f});glTranslated(0,scale*.25,0);cone(scale*.23,0,scale*.55,{.12f,.43f,.19f});glPopMatrix();}
void beam(Vec a,Vec b,double width,RGB c){
    Vec axis=b-a;double len=length(axis);if(len<.001)return;axis=axis*(1/len);
    Vec right=std::abs(axis.y)>.95?Vec{1,0,0}:Vec{axis.z,0,-axis.x};right=right*(1/length(right));
    Vec z{right.y*axis.z-right.z*axis.y,right.z*axis.x-right.x*axis.z,right.x*axis.y-right.y*axis.x};
    double m[]={right.x,right.y,right.z,0,axis.x,axis.y,axis.z,0,z.x,z.y,z.z,0,a.x,a.y,a.z,1};
    glPushMatrix();glMultMatrixd(m);box(0,0,0,width,len,width,c);glPopMatrix();
}
void stoneEllipsoid(Vec p,double rx,double ry,double rz,RGB col){
    for(int row=0;row<6;row++)for(int k=0;k<10;k++){
        auto at=[&](int r,int i){double a=-apex::pi/2+r*apex::pi/6,b=i*2*apex::pi/10;return p+Vec{rx*std::cos(a)*std::cos(b),ry*std::sin(a),rz*std::cos(a)*std::sin(b)};};
        float shade=.78f+.035f*row;quad(at(row,k),at(row+1,k),at(row+1,k+1),at(row,k+1),{col.r*shade,col.g*shade,col.b*shade});
    }
}
void buildLandmarks(const Terrain&terrain){
    const auto&t=race.track;
    auto place=[&](double fraction,double side){auto road=t.at(t.size*fraction);Vec p=t.position(t.size*fraction,side);p.y=terrain.sample(p.x,p.z).p.y-.2;glTranslated(p.x,p.y,p.z);glRotated(road.yaw*180/apex::pi,0,1,0);};
    apex_scene_capture::group("FerrisWheel");glPushMatrix();place(.18,66);
    for(int side:{-1,1}){beam({-14,0,side*6.0},{0,36,side*1.5},1.2,{.75f,.79f,.81f});beam({14,0,side*6.0},{0,36,side*1.5},1.2,{.75f,.79f,.81f});}
    for(int side:{-1,1})for(int k=0;k<32;k++){
        double a=k*2*apex::pi/32,b=(k+1)*2*apex::pi/32;
        beam({28*std::cos(a),36+28*std::sin(a),side*1.5},{28*std::cos(b),36+28*std::sin(b),side*1.5},.65,{.68f,.87f,.87f});
    }
    for(int k=0;k<12;k++){
        double a=k*2*apex::pi/12;Vec edge{28*std::cos(a),36+28*std::sin(a),0};
        beam({0,36,0},edge,.30,{.76f,.80f,.82f});
        box(edge.x,edge.y-3.5,edge.z,4.4,3.1,3.6,paint[k]);box(edge.x,edge.y-2.7,edge.z-.03,3.9,1.6,3.8,{.12f,.30f,.38f});
        box(edge.x,edge.y-.5,0,4.7,.35,3.9,paint[k]);
    }
    glPopMatrix();
    for(int monument=0;monument<3;monument++){apex_scene_capture::group("Pyramid",true);
        double along=t.size*.46+monument*49,side=78+monument*16,radius=monument==0?30:monument==1?21:14,height=radius*1.45;
        auto road=t.at(along);Vec center=t.position(along,side);center.y=terrain.sample(center.x,center.z).p.y;
        Vec corners[4];for(int k=0;k<4;k++){double a=road.yaw+apex::pi/4+k*apex::pi/2;corners[k]=center+Vec{radius*std::cos(a),0,radius*std::sin(a)};corners[k].y=terrain.sample(corners[k].x,corners[k].z).p.y-.3;}
        for(int k=0;k<4;k++){float shade=.72f+.08f*k;color({.86f*shade,.72f*shade,.45f*shade});glBegin(GL_TRIANGLES);v(corners[k]);v(corners[(k+1)%4]);v(center+Vec{0,height,0});glEnd();}
    }
    apex_scene_capture::group("Sphinx");glPushMatrix();place(.55,50);glRotated(160,0,1,0);
    RGB stone{.80f,.65f,.40f};box(0,-.8,2,17,1.2,36,stone);
    stoneEllipsoid({0,5,-3},6.5,5.5,13,stone);stoneEllipsoid({0,9.5,7},4.2,6,5,stone);
    for(int side:{-1,1}){box(side*4,0,13,4,2.7,19,stone);box(side*4,0,22,4.3,1.5,3.5,{.86f,.71f,.46f});
        beam({side*3.0,16,8},{side*5.1,8.5,8},3.0,{.70f,.54f,.31f});}
    stoneEllipsoid({0,16.3,9},3.8,4.3,3.4,{.87f,.73f,.48f});
    box(0,14.7,12.3,1.0,2.5,1.7,stone);box(0,12.0,11.8,1.1,2.5,1.4,{.65f,.49f,.28f});
    for(int side:{-1,1})box(side*1.45,17.0,12.1,1.2,.35,.2,{.25f,.22f,.16f});
    glPopMatrix();
}
void neonBillboard(){apex_scene_capture::group("Billboard",true);
    box(0,13,0,22,6,.7,{.025f,.04f,.085f});
    for(int side:{-1,1}){box(side*10.6,13.1,-.42,.18,5.8,.18,{.13f,.94f,1});box(side*8,0,0,.55,13,.55,{.34f,.40f,.46f});}
    box(0,13.1,-.42,21.2,.16,.18,{.95f,.20f,.85f});box(0,18.8,-.42,21.2,.16,.18,{.13f,.94f,1});
    const std::string letters="NEO-GRAVITY";
    const unsigned rows[][7]={{17,25,25,21,19,19,17},{31,16,16,30,16,16,31},{14,17,17,17,17,17,14},{0,0,0,31,0,0,0},{14,17,16,23,17,17,14},{30,17,17,30,20,18,17},{14,17,17,31,17,17,17},{17,17,17,17,17,10,4},{31,4,4,4,4,4,31},{31,4,4,4,4,4,4},{17,17,10,4,4,4,4}};
    std::string text="NEON-GRAVITY";double scale=.28,start=-double(text.size()*6-1)*scale*.5;
    for(size_t i=0;i<text.size();i++){size_t glyph=letters.find(text[i]);if(glyph==std::string::npos)continue;
        for(int y=0;y<7;y++)for(int x=0;x<5;x++)if(rows[glyph][y]&(1u<<(4-x))){double a=start+(i*6+x)*scale,b=17.2-y*scale;quad({a,b,-.41},{a+scale*.88,b,-.41},{a+scale*.88,b+scale*.88,-.41},{a,b+scale*.88,-.41},i<4?RGB{.15f,.95f,1}:RGB{1,.30f,.82f});}
    }
}
void litCourseVertex(const Track&track,double s,double d,double height,RGB base){
    auto c=tunnelSurface({base.r,base.g,base.b},track.kind!=1?TunnelLight{}:tunnelLighting(track.size,s,d,height));
    color({float(c[0]),float(c[1]),float(c[2])});v(track.position(s,d*track.widthAt(s)/14)+Vec{0,height,0});
}
std::array<float,769> intermediateRoadUV;

namespace courseTex {
enum { Plain, Asphalt, Grass, Sand, Kerb, Rock, Gravel, Concrete, Sea, Bay, Sky, Crowd, Canopy, Animated, Relief, Clouds, Castle=16, Islands=23, Mesa, Stripe, Verge, TyreStack, TowerGlass, TowerWall, Workshop, PitStructure, Desert=32, Pond=Desert+64, Pier, Zinc, Brass, Tent, Garage, Upland, Kaze, Renewal=Kaze+22, Foliage=Renewal+10, Wood=Foliage+13, PalmLeaf, PalmTrunk, RidgeForest, RidgeStone, Total };
GLuint id[Total]{};
#include "ParkTrees.h"
std::array<CourseScene,maxCourseCount> foliage;
int bridgePreview=-1;
bool bridgeReady=false;
std::array<Vec,12> bridgeFeet{};
GLuint visitorLists=0;
int visitorGroup(const std::string& name){
    if(name=="PARK_FOOTBRIDGE_VISITORS")return 0;
    if(name=="CASTLE_BRIDGE_PARK_FOOTBRIDGE_VISITORS")return 1;
    return -1;
}
struct Spectator {float x,y,z,w,h,u,v,r,b;};
std::array<std::vector<Spectator>,maxCourseCount> audience;
// The park export uses four boxes per visitor. Replace both groups only
// when all twelve standing positions can be recovered from intact geometry.
bool loadBridgeCrowd(const CourseScene& scene){
    if(!scene.present)return false;
    int faces[2]{};
    Vec low[2]{},high[2]{};
    for(const auto& t:scene.triangles){
        int k=visitorGroup(scene.names[t.object]);
        if(k<0)continue;
        int n=faces[k]++;
        if(n>=288)return false;
        Vec& a=low[k];Vec& b=high[k];
        if(n%48==0){
            const auto& v=t.vertices[0];a=b=Vec{v.x,v.y,v.z};
        }
        for(auto& v:t.vertices){
            a.x=std::min(a.x,double(v.x));b.x=std::max(b.x,double(v.x));
            a.y=std::min(a.y,double(v.y));b.y=std::max(b.y,double(v.y));
            a.z=std::min(a.z,double(v.z));b.z=std::max(b.z,double(v.z));
        }
        if(n%48!=47)continue;
        double h=b.y-a.y;
        if(h<=1.3||h>=2.1||b.x-a.x>=1.1||b.z-a.z>=1.1)return false;
        int person=n/48;
        bridgeFeet[k*6+person]={(a.x+b.x)*.5,a.y,(a.z+b.z)*.5+(person==3?.46:person==1&&k==1?.42:0.)};
    }
    if(faces[0]!=288||faces[1]!=288)return false;
    return true;
}
void load(const std::filesystem::path& root){
    if(_wgetenv(L"APEX_FLAT"))return;
    const auto* ext=reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS));
    GLfloat filtering=1;
    if(ext&&std::strstr(ext,"texture_filter_anisotropic"))glGetFloatv(0x84FF,&filtering);
    using Generate=void(APIENTRY*)(GLenum);
    auto mip=reinterpret_cast<Generate>(wglGetProcAddress("glGenerateMipmap"));
    glPushAttrib(GL_TEXTURE_BIT);
    auto send=[&](int slot,int w,int h,const unsigned char* data){
        glGenTextures(1,&id[slot]);glBindTexture(GL_TEXTURE_2D,id[slot]);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,mip?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR);
        if(slot==PalmLeaf||(slot>=Foliage&&size_t(slot-Foliage)<foliage[0].names.size()&&foliage[0].names[slot-Foliage]=="palm-leaves")||slot==Foliage+1||slot==Foliage+2){
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        }
        if(slot==Sky||slot==Bay||slot==Sea)glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D,0,slot==Grass||slot==Verge||slot==Sand||slot==Gravel||slot==Rock||slot==Clouds||slot==Islands||slot==Crowd||slot==Animated||slot>=Foliage||slot==Desert+8||slot==Desert+63?GL_RGBA:GL_RGB,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,data);
        if(slot==Rock||slot==RidgeForest||slot==RidgeStone||slot==Workshop||slot==Concrete||slot==TowerGlass||slot==Kerb||slot==Stripe||slot==Asphalt||slot==Relief||slot==Grass||slot==Castle+6){
            GLint wrap=(slot==Castle+6||slot==Workshop)?GL_CLAMP_TO_EDGE:GL_MIRRORED_REPEAT;
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,wrap);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,wrap);
        }
        if(filtering>1&&mip&&(slot==Rock||slot==RidgeForest||slot==RidgeStone||slot==Asphalt||slot==Kerb||slot==Grass||slot==Relief||slot==Desert+10))
            glTexParameterf(GL_TEXTURE_2D,0x84FE,std::min(filtering,4.f));
        if(mip)mip(GL_TEXTURE_2D);
    };
    auto read=[&](int slot,const char* file){
        std::ifstream in(root/file,std::ios::binary);char magic[8];uint32_t w,h;
        if(!in.read(magic,8)||memcmp(magic,"APEXRGBA",8)||!in.read((char*)&w,4)||!in.read((char*)&h,4)||!w||!h||w>4096||h>4096)return;
        std::vector<unsigned char> pixels(w*h*4);
        if(!in.read((char*)pixels.data(),pixels.size()))return;
        // Grade only leaf cutouts before mip generation. Leave trunk, shadow
        // and opacity data intact. Shared foliage needs no extra draw pass.
        std::string_view asset(file);
        if(slot>=Foliage&&(asset.find("broadleaf")!=asset.npos||asset.find("conifer")!=asset.npos||
            asset.find("leaves")!=asset.npos||asset.find("distant-")!=asset.npos)){
            for(size_t i=0;i<pixels.size();i+=4){
                // A common gain preserves the original leaf hue.
                float light=std::clamp((pixels[i+1]-28.f)/85.f,0.f,1.f);
                float gain=.61f+.39f*light*light*(3-2*light);
                for(int j=0;j<3;++j)pixels[i+j]=static_cast<unsigned char>(pixels[i+j]*gain+.5f);
            }
        }
        // Park palms use a dedicated copy so desert plants keep their palette.
        if(slot==PalmLeaf){
            for(size_t i=0;i<pixels.size();i+=4){
                auto* c=pixels.data()+i;
                float green=c[1];
                c[0]=static_cast<unsigned char>(.53f*c[0]+.19f*green);
                c[1]=static_cast<unsigned char>(.91f*green);
                c[2]=static_cast<unsigned char>(.62f*c[2]+.22f*green);
            }
        }
        if(slot==Grass||slot==Verge||slot==Sand||slot==Gravel||slot==Rock){
            int gap=slot==Gravel?3:1;
            auto luminance=[&](int x,int y){
                auto p=pixels.data()+4*((y+int(h))%h*w+(x+int(w))%w);
                return (p[0]+2*p[1]+p[2])*.25f;
            };
            for(int y=0;y<int(h);++y)for(int x=0;x<int(w);++x){
                float a=luminance(x-gap,y)+luminance(x,y-gap),b=luminance(x+gap,y)+luminance(x,y+gap);
                float pit=std::max(0.f,(a+b)*.25f-luminance(x,y));
                pixels[4*(y*w+x)+3]=static_cast<unsigned char>(std::clamp(128.f+1.1f*(b-a)-1.276f*pit,0.f,255.f));
            }
        }
        if(slot==Castle){
            if(w!=1548||h!=1548)return;
            for(int n=0;n<7;n++){
                const int width=n==6?1024:512;
                std::vector<unsigned char> tile(width*512*4);
                for(int y=0;y<512;y++)std::memcpy(tile.data()+4*width*y,pixels.data()+4*((516*(n/3)+2+y)*w+516*(n%3)+2),4*width);
                send(slot+n,width,512,tile.data());
            }
            // The park atlas packs a workshop next to the island strip.
            // Isolate the bay before mip generation to keep its edges clean.
            std::vector<unsigned char> bay(512*172*4);
            for(int y=0;y<172;y++)std::memcpy(bay.data()+y*2048,pixels.data()+4*((1034+y)*w+1034),2048);
            send(Workshop,512,172,bay.data());
        }else send(slot,w,h,pixels.data());
    };
    read(Relief,"course-2-asphalt-relief.rgba");read(Clouds,"course-0-park-clouds.rgba");read(Islands,"course-0-park-islands.rgba");
    read(Asphalt,"course-2-asphalt.rgba");read(Grass,"course-0-grass.rgba");
    read(Stripe,"course-0-kerb-paint.rgba");read(Verge,"course-0-grass.rgba");
    read(Kerb,"course-0-kerb-paint.rgba");read(Sand,"course-0-sand.rgba");
    read(Gravel,"course-0-gravel.rgba");read(Rock,"course-0-rock.rgba");
    read(TowerGlass,"course-2-tower-interior.rgba");
    read(Concrete,"course-0-tower-concrete.rgba");read(Castle,"course-0-castle-atlas.rgba");
    read(Sea,"course-0-park-sea.rgba");read(Bay,"course-4-bay.rgba");
    read(Sky,"course-0-coast-sky.rgba");read(Crowd,"course-0-spectators.rgba");
    read(RidgeForest,"course-2-canopy.rgba");read(RidgeStone,"course-2-roadcut.rgba");
    read(Canopy,"course-0-canopy.rgba");
    read(Garage,"course-2-garage.rgba");read(Upland,"course-2-roadside-grass.rgba");
    read(Animated,"course-0-spectators-animated.rgba");
    if(parkTrees.load(root,send)){
        read(PalmLeaf,"course-0-palm-leaves.rgba");
        read(PalmTrunk,"course-0-palm-bark.rgba");
        std::printf("Park woodland: %zu trees, %zu palms\n",parkTrees.items.size(),parkTrees.palmCount);
    }
    for(int k:{0,6}){
        std::ifstream file(root/("course-"+std::to_string(k)+".foliage"),std::ios::binary);
        std::string error;
        if(!foliage[k].read(file,k,error))continue;
        const auto& names=foliage[k].names;
        for(size_t i=0;i<names.size()&&i<13;i++){
            if(names[i].find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-")!=std::string::npos)continue;
            if(!id[Foliage+i])read(Foliage+i,("course-0-"+names[i]+".rgba").c_str());
        }
    }
    for(int k:{0,1,6}){
        std::ifstream f(root/("course-"+std::to_string(k)+".spectators"));std::string tag;int n;
        if(!(f>>tag>>n)||tag!="APXSPECT1"||n<0||n>20000)continue;
        Spectator p;
        while(n--&&f>>p.x>>p.y>>p.z>>p.w>>p.h>>p.u>>p.v>>p.r>>p.b){
            if(k!=0){p.u=(n%8)/8.f;p.r=p.u+1/8.f;p.v=((n/8)%12)/12.f;p.b=p.v+1/12.f;}
            audience[k].push_back(p);
        }
    }
    // Kaze has six stepped seat slabs per stand, but no spectator sidecar.
    // Use the same atlas and animation clock as the other courses.
    if(courseScenes[4].present&&audience[4].empty()&&(id[Animated]||id[Crowd])){
        const auto& scene=courseScenes[4];
        std::map<std::pair<unsigned,float>,std::array<float,4>> rows;
        for(const auto& tri:scene.triangles){
            if(!scene.names[tri.object].starts_with("KAZE_SEATS_"))continue;
            const auto& v=tri.vertices;
            if(v[0].y!=v[1].y||v[0].y!=v[2].y)continue;
            auto& r=rows.try_emplace({tri.object,v[0].y},std::array<float,4>{1e4f,-1e4f,1e4f,-1e4f}).first->second;
            for(const auto& pt:v){
                r[0]=std::min(r[0],pt.x);r[1]=std::max(r[1],pt.x);
                r[2]=std::min(r[2],pt.z);r[3]=std::max(r[3],pt.z);
            }
        }
        for(auto& [key,r]:rows){
            const auto [object,y]=key;
            if(rows.contains({object,y+.35f})||std::abs(y-std::round(y*2)*.5f)<.01f)continue;
            for(int j=0;j<34;++j){
                if(j==11||j==22)continue; // two aisles
                unsigned seed=(unsigned(audience[4].size())+1)*2654435761u;
                float h=1.20f+.23f*float((seed>>12)&255)/255.f;
                float x=(r[0]+r[1])*.5f+.035f*(int(seed%7)-3);
                float z=r[2]+(j+.5f)*(r[3]-r[2])/34.f;
                float u=(seed%8)/8.f,b=((seed>>8)%12)/12.f;
                audience[4].push_back({x,y+.02f,z,h,h,u,b+1/12.f,u+.125f,b});
            }
        }
        if(secondsLimit>0)printf("Kaze indoor audience=%zu\n",audience[4].size());
    }
    bridgeReady=loadBridgeCrowd(courseScenes[0]);
    if(secondsLimit>0)printf("Park bridge visitors=%d\n",bridgeReady?12:0);
    std::ifstream in(root/"course-1-materials.rgba",std::ios::binary);
    char magic[8];std::vector<unsigned char> tile(512*512*4);
    if(in.read(magic,8)&&!memcmp(magic,"APXDSRT2",8)){
        std::vector<unsigned char> panorama(4*1984*512);
        int layer=0;
        for(;layer<64&&in.read((char*)tile.data(),tile.size());++layer){
            send(Desert+layer,512,512,tile.data());
            if(layer>=58&&layer<=61)for(int y=0;y<512;y++)
                std::memcpy(panorama.data()+4*(1984*y+496*(layer-58)),tile.data()+4*(512*y+8),496*4);
        }
        if(layer==64&&in.read((char*)intermediateRoadUV.data(),sizeof(intermediateRoadUV))&&
            std::is_sorted(intermediateRoadUV.begin(),intermediateRoadUV.end())&&
            std::all_of(intermediateRoadUV.begin(),intermediateRoadUV.end(),[](float v){return v>=0&&v<=1;})){
            send(Mesa,1984,512,panorama.data());
        }else{
            glDeleteTextures(64,id+Desert);std::fill(id+Desert,id+Foliage,0);
        }
    }
    glPopAttrib();
    printf("Course textures: %d GPU images, GL error %x\n",int(std::count_if(id,id+Total,[](GLuint t){return t!=0;})),glGetError());
}
bool mountainTexturesReady(){return id[Rock]&&id[RidgeForest]&&id[RidgeStone]&&id[Clouds];}
// Kaze rows run from x=-28 to -43. Light from the track falls off
// under the roof, with slightly less spill at the two end walls.
float hallLight(float x,float z){
    float depth=float(clamp((-x-28.)/15.,0.,1.));
    float edge=float(std::abs(std::remainder(z+45.f,46.f)));
    return (.81f-.23f*depth)*(1.f-.13f*float(softStep((edge-15.f)/5.f)));
}
void spectators(int kind,Vec eye,Vec target){
    GLuint texture=id[Animated]?id[Animated]:id[Crowd];
    if(!texture||audience[kind].empty())return;
    Vec d=target-eye;double len=std::hypot(d.x,d.z);if(len<.01)return;
    Vec side{-d.z/len,0,d.x/len};
    glPushAttrib(GL_ALL_ATTRIB_BITS);glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,texture);
    glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.48f);glDisable(GL_CULL_FACE);glColor3f(1,1,1);
    glBegin(GL_QUADS);
    for(size_t i=0;i<audience[kind].size();i++){
        auto p=audience[kind][i];
        Vec q{p.x,p.y,p.z},e=q-eye;
        double d2=e.x*e.x+e.z*e.z;
        if(e.x*d.x+e.z*d.z<0||d2>(kind==6?460*460:265*265)||(d2>245*245&&i%2))continue;
        uint32_t seed=uint32_t(i+1)*0x9e3779b9u;
        if(id[Animated]){
            int row=int((seed>>16)%12);
            int frame=int(parkRideTime*(6.4+.052*((seed>>10)&63))+((seed>>2)&255)/32.)%8;
            p.u=frame/8.f;p.r=p.u+.125f;p.b=(11-row)/12.f;p.v=p.b+1/12.f;
            if(kind==0)p.h*=.67f;
            p.w=p.h;
        }
        float shade=kind==6?.94f-.22f*float(clamp(p.y/17.,0.,1.))+.041f*float(sin(i*2.39)):
                    kind==0?.96f-.26f*float(clamp((p.y+1)/12.,0.,1.)):1.f;
        int group=(uint32_t(i)*2654435761u)>>29;
        glColor3f(kind==6&&group<3?.68f*shade:shade,kind==6&&group==5?.82f*shade:shade,shade*(kind==6&&group<3?1.25f:1.02f));
        if(kind==4){
            float lit=hallLight(p.x,p.z)*(.83f+.095f*float(std::sin(i*2.39)));
            glColor3f(lit,lit*(group==5?.78f:.93f),lit*(group<3?1.09f:.87f));
        }
        Vec offset=Vec{-e.z,0,e.x}*(p.w*.5/std::sqrt(std::max(.001,d2)));
        Vec a=q-offset,b=q+offset,up{0,p.h,0};
        glTexCoord2f(p.u,p.b);v(a);glTexCoord2f(p.r,p.b);v(b);
        glTexCoord2f(p.r,p.v);v(b+up);glTexCoord2f(p.u,p.v);v(a+up);
    }
    glEnd();glPopAttrib();
}
}
#include "CourseEffects.h"
// Five glazed viewing halls beneath the existing 44 m roofs. Draw the frame
// and rear wall into depth, then composite glass over the seated spectators.
static void drawKazeHalls(Vec eye){
    if(race.track.kind!=4||courseTex::audience[4].empty()||forceProceduralScene)return;
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_CULL_FACE);glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);
    glDisable(GL_ALPHA_TEST);glDisable(GL_BLEND);glDepthMask(GL_TRUE);
    auto panel=[](double x,double z,double X,double Z,double y,double Y){
        glVertex3d(x,y,z);glVertex3d(X,y,Z);glVertex3d(X,Y,Z);glVertex3d(x,Y,z);
    };
    constexpr double front=-25.85,back=-47.5;
    glBegin(GL_QUADS);
    for(int i=0;i<5;++i){
        double mid=-45.+46*i,lo=mid-20.5,hi=mid+20.5;
        glColor3f(.094f,.118f,.15f);panel(back,lo,back,hi,5.,18.);
        glColor3f(.18f,.215f,.26f);
        panel(front,lo,front,hi,2.,6.25);
        for(double end:{lo,hi})panel(front,end,back,end,2.,6.25);
        glColor3f(.075f,.102f,.14f);
        for(int k=0;k<=10;++k){
            double z=lo+k*4.1;
            panel(front+.025,z-.068,front+.025,z+.068,6.25,18.);
        }
        for(double end:{lo,hi})for(int k=0;k<=5;++k){
            double x=front+(back-front)*k/5.;
            panel(x-.08,end,x+.08,end,6.25,18.);
        }
        for(double y:{6.25,9.55,12.55,15.55,17.8}){
            panel(front+.03,lo,front+.03,hi,y-.06,y+.06);
            for(double end:{lo,hi})panel(front,end,back,end,y-.06,y+.06);
        }
        glColor3f(.98f,.85f,.64f);
        panel(front,lo,front,hi,17.53,17.62);
        for(double end:{lo,hi})panel(front,end,back,end,17.53,17.62);
    }
    glEnd();
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);
    bool shaded=courseFX::program&&courseTex::id[courseTex::Bay];
    if(shaded)courseFX::begin(62,courseTex::Bay,0,0,eye);
    glColor4f(.22f,.39f,.55f,.25f);
    glBegin(GL_QUADS);
    for(int i=0;i<5;++i){
        double mid=-45.+46*i,lo=mid-20.5,hi=mid+20.5;
        if(eye.z<lo)panel(back,lo,front,lo,6.25,18.);
        if(eye.z>hi)panel(front,hi,back,hi,6.25,18.);
        if(eye.x>front)panel(front,lo,front,hi,6.25,18.);
    }
    glEnd();
    if(shaded)courseFX::end();
    glPopAttrib();
}
void litRoadQuad(const Track&track,double a,double b,double left,double right,double height,RGB base,
                 bool flip=false,bool curbRamp=false,bool canyonRoadUV=false){
    auto emit=[&](double along,double lateral){
        if(canyonRoadUV){
            const auto row=size_t(std::lround(clamp(along/track.step,0.,768.)));
            glTexCoord2f(float(.5+lateral*(63./896)),intermediateRoadUV[row]);
        }
        if(!canyonRoadUV)glTexCoord2f(float(along/6.),float(lateral/6.));
        if(curbRamp)glTexCoord2f(float(along/track.step),float((std::abs(lateral)-7.)/.7));
        // The outside bevel returns to the verge without changing the contact map.
        double lift=curbRamp?height*clamp(std::min((std::abs(lateral)-7.)/.59,(7.7-std::abs(lateral))/.11),0,1):height;
        litCourseVertex(track,along,lateral,lift,base);
    };
    Vec p=track.position(a,left*track.widthAt(a)/14),q=track.position(b,left*track.widthAt(b)/14),r=track.position(b,right*track.widthAt(b)/14);
    Vec u=q-p,w=r-p,n{u.y*w.z-u.z*w.y,u.z*w.x-u.x*w.z,u.x*w.y-u.y*w.x};double m=length(n);if(m>1e-8){if(n.y<0)n=n*-1;GLfloat normal[]={GLfloat(n.x/m),GLfloat(n.y/m),GLfloat(n.z/m)};glNormal3fv(normal);}
    glShadeModel(GL_SMOOTH);glBegin(GL_TRIANGLES);
    emit(a,left);emit(b,left);
    emit(flip?a:b,right);
    emit(flip?b:a,left);emit(b,right);emit(a,right);
    glEnd();glShadeModel(GL_FLAT);
}
bool trackGuardrailVisible(double s,int side,bool pitView){
    if(!forceProceduralScene&&courseBoundarySafety[race.track.kind].authoredGuardrails)return false;
    return race.track.guardrail(s,side)&&!(race.track.kind==1&&race.track.authoredBarrier(s,side).distance>0)
        &&!((pitView||titlePitAuthored(race.track))&&side*titlePitOffset(race.track)>0&&titlePitRoadOpening(race.track,s));
}
void buildGuardrail(double s,double step,int side,int segment){
    const auto&track=race.track;
    auto point=[&](double along,RailPoint p){Vec q=track.position(along,side*p.lateral*track.widthAt(along)/14);if(groundSurfaces[track.kind].authoredRoadsideSupport())q.y=groundSurfaces[track.kind].roadsideHeight(q,q.y);return q+Vec{0,p.height,0};};
    const RGB steel[]={{.45f,.52f,.58f},{.66f,.72f,.77f},{.38f,.45f,.51f},{.63f,.70f,.75f},{.43f,.50f,.56f},{.83f,.87f,.89f},{.31f,.38f,.44f},{.26f,.32f,.37f}};
    for(size_t k=0;k<railProfile.size();k++){
        auto a=railProfile[k],b=railProfile[(k+1)%railProfile.size()];
        quad(point(s,a),point(s+step,a),point(s+step,b),point(s,b),steel[k]);
    }
    for(int cap=0;cap<2;cap++)if(!track.guardrail(s+(cap?step:-step),side)){double end=cap?s+step:s;
        color({.40f,.47f,.53f});Vec center=point(end,{10.61,.73});glBegin(GL_TRIANGLES);
        for(size_t k=0;k<railProfile.size();k++){v(center);v(point(end,railProfile[k]));v(point(end,railProfile[(k+1)%railProfile.size()]));}glEnd();
    }
    if(segment%2==0){
        auto p=track.at(s);Vec pos=point(s,{10.88,0});
        glPushMatrix();glTranslated(pos.x,pos.y-.12,pos.z);glRotated(p.yaw*180/apex::pi,0,1,0);
        box(0,0,0,.20,1.28,.18,{.29f,.35f,.39f});box(0,0,0,.46,.12,.42,{.39f,.43f,.42f});
        box(-side*.12,.58,0,.26,.30,.18,{.34f,.41f,.46f});
        if(segment%8==0)box(-side*.45,.96,0,.09,.14,.22,side>0?RGB{1,.62f,.10f}:RGB{.95f,.96f,.89f});
        glPopMatrix();
    }
}
void buildTunnelFixtures(){
 const auto&t=race.track;if(t.kind!=1)return;
 glPushAttrib(GL_ENABLE_BIT);glDisable(GL_LIGHTING);glDisable(GL_CULL_FACE);
 for(int row=0;row<tunnelLampCount(t.size);row++)for(int side:{-1,1}){
  double s=tunnelLampAlong(t.size,row);auto road=t.at(s);Vec pos=Track::positionAt(road,side*3.8)+Vec{0,8.68,0};
  glPushMatrix();glTranslated(pos.x,pos.y,pos.z);glRotated(road.yaw*180/apex::pi,0,1,0);
  box(0,0,0,1.4,.19,1.3,{.16f,.18f,.19f});
  box(0,-.12,0,1.15,.09,2.25,{1,.94f,.72f});
  quad({-.57,-.125,-.54},{.57,-.125,-.54},{.57,-.125,.54},{-.57,-.125,.54},{1,.94f,.72f});
  glPopMatrix();
 }
 glPopAttrib();
}
void buildMountainTunnel(const Terrain&terrain){
    const auto&track=race.track;
    const double start=track.size*.70,end=track.size*.88;
    const double outerX[]={-110,-70,-30,0,30,70,110};
    const double outerY[]={0,17,35,47,35,17,0};
    const double innerX[]={-10.5,-10.5,-7,0,7,10.5,10.5};
    const double innerY[]={0,5.5,9,9,9,5.5,0};
    auto rock=[&](double s,int k){
        Vec p=track.position(s,outerX[k]);
        if(k==0||k==6)p.y=terrain.sample(p.x,p.z).p.y-.05;
        else p.y+=outerY[k]*(1+.12*std::sin((s-start)*.017)+.06*std::sin(s*.057+k));
        return p;
    };
    auto opening=[&](double s,int k,double rim){
        double side=innerX[k]<0?-1:innerX[k]>0?1:0;
        return track.position(s,innerX[k]+side*rim)+Vec{0,innerY[k]+(k==0||k==6?0:rim),0};
    };
    int sections=tunnelSections(track.size);
    // Closed rock shell over a hollow bore, joined to the surrounding hills.
    for(int j=0;j<sections;j++){
        double a=start+(end-start)*j/sections,b=start+(end-start)*(j+1)/sections;
        for(int k=0;k<6;k++){
            RGB c=k==2||k==3?RGB{.29f,.43f,.24f}:RGB{.43f,.43f,.34f};
            float shade=.86f+.035f*((j*7+k*3)%5);c={c.r*shade,c.g*shade,c.b*shade};
            Vec p=rock(a,k),q=rock(b,k),r=rock(b,k+1),t=rock(a,k+1);
            color(c);glBegin(GL_TRIANGLES);v(p);v(q);v(r);v(p);v(r);v(t);glEnd();
        }
        glShadeModel(GL_SMOOTH);
        for(int k=0;k<6;k++){
            RGB base=j%5?RGB{.32f,.35f,.36f}:RGB{.40f,.43f,.43f};
            glBegin(GL_QUADS);litCourseVertex(track,a,innerX[k],innerY[k],base);litCourseVertex(track,b,innerX[k],innerY[k],base);
            litCourseVertex(track,b,innerX[k+1],innerY[k+1],base);litCourseVertex(track,a,innerX[k+1],innerY[k+1],base);glEnd();
        }
        glShadeModel(GL_FLAT);
        if(j%4==0)for(int side:{-1,1}){
            auto p=track.at(a+.4);Vec pos=track.position(a+.4,side*3.8)+Vec{0,8.78,0};
            glPushMatrix();glTranslated(pos.x,pos.y,pos.z);glRotated(p.yaw*180/apex::pi,0,1,0);
            box(0,0,0,1.4,.20,1.3,{.19f,.21f,.20f});
            quad({-.56,-.015,-.53},{.56,-.015,-.53},{.56,-.015,.53},{-.56,-.015,.53},{1,.80f,.40f});glPopMatrix();
        }
    }
    for(double s:{start,end})for(int k=0;k<6;k++){
        // Rock face has an actual opening; concrete surrounds it with a 4 m throat.
        quad(rock(s,k),rock(s,k+1),opening(s,k+1,1.4),opening(s,k,1.4),k%2?RGB{.48f,.46f,.37f}:RGB{.40f,.41f,.34f});
        double lip=s==start?s-.35:s+.35;
        quad(opening(lip,k,1.4),opening(lip,k+1,1.4),opening(lip,k+1,0),opening(lip,k,0),{.64f,.66f,.60f});
        double inside=s==start?s+4:s-4;
        quad(opening(lip,k,0),opening(lip,k+1,0),opening(inside,k+1,0),opening(inside,k,0),{.38f,.42f,.41f});
        quad(opening(lip,k,1.4),opening(lip,k+1,1.4),opening(s,k+1,1.4),opening(s,k,1.4),{.50f,.54f,.49f});
    }
}
// Compile subtle ten-metre asphalt bands into the existing road mesh.
// Interpolate only on each original triangle: no raised overlay or road reshaping.

// Store authored geometry once, preserving the original three draw passes.
struct BackgroundBuffer {
    courseFX::SunMap shadows;
    struct Vertex { float uv[2],rgba[4],normal[3],xyz[3]; };
    Vertex current{};
    struct Batch {int slot,first,count;};
    std::vector<Batch> batches[3];
    int pass=-1,slot=0,desertTyreVertices=0;
    courseTex::TreeDraw treeDraw;
    int roadFirst=0,roadCount=0,roadMode=0;
    void road(const Track& tr,int index,RGB paint){
        if(!roadCount){roadFirst=int(data.size());roadMode=tr.kind==1?2:1;}
        auto corner=[&](int row,int side){
            double s=row*tr.step;
            auto p=tr.position(s,side*tr.widthAt(s)*.5);
            auto lit=tunnelSurface({paint.r,paint.g,paint.b},tr.kind==1?tunnelLighting(tr.size,s,side*7,0):TunnelLight{});
            Vertex t{};
            t.xyz[0]=p.x;t.xyz[1]=p.y;t.xyz[2]=p.z;
            t.normal[1]=1;
            for(int j=0;j<3;j++)t.rgba[j]=float(lit[j]);
            t.rgba[3]=1;
            if(tr.kind==1){
                auto light=tunnelLighting(tr.size,s,side*7,0);
                for(int j=0;j<3;j++)t.rgba[j]+=float(.17*light.interior+.27*light.lamp);
            }
            t.uv[0]=tr.kind==1?.5f+side*(63.f/128):float(s);
            t.uv[1]=tr.kind==1?intermediateRoadUV[row]:float(side*7);
            return t;
        };
        for(int side=-1;side<1;side++){
            auto a=corner(index,side),b=corner(index+1,side),c=corner(index+1,side+1),d=corner(index,side+1);
            data.insert(data.end(),{a,b,index%2?d:c,index%2?b:a,c,d});
            roadCount+=6;
        }
    }
    float gain=1,scale=0;
    void material(int index,float brightness=1,float repeat=0){
        slot=courseTex::id[index]?index:0;
        gain=slot?brightness:1;scale=slot?repeat:0;
    }
    void emit(){
        if(pass<0){data.push_back(current);return;}
        auto& list=batches[pass];
        if(list.empty()||list.back().slot!=slot)list.push_back({slot,int(data.size()),0});
        ++list.back().count;
        Vertex t=current;
        if(scale>0){
            t.uv[0]=(std::abs(t.normal[0])>.75?t.xyz[2]:t.xyz[0])/scale;
            t.uv[1]=(std::abs(t.normal[1])>.6?t.xyz[2]:t.xyz[1])/scale;
        }
        for(int i=0;i<3;i++)t.rgba[i]*=gain;
        data.push_back(t);
    }
    std::vector<Vertex> data;
    GLint start[5]{};
    GLsizei count[5]{};
    GLuint id=0;
    static constexpr GLenum target=0x8892;
    using Buffers=void(APIENTRY*)(GLsizei,GLuint*);
    using Bind=void(APIENTRY*)(GLenum,GLuint);
    using Upload=void(APIENTRY*)(GLenum,ptrdiff_t,const void*,GLenum);
    Buffers gen=nullptr,remove=nullptr;
    Bind bind=nullptr;
    Upload upload=nullptr;
    void clear(){
        shadows.clear();
        if(id)remove(1,&id);
        *this=BackgroundBuffer{};
    }
    bool init(){
        gen=reinterpret_cast<Buffers>(wglGetProcAddress("glGenBuffers"));
        remove=reinterpret_cast<Buffers>(wglGetProcAddress("glDeleteBuffers"));
        bind=reinterpret_cast<Bind>(wglGetProcAddress("glBindBuffer"));
        upload=reinterpret_cast<Upload>(wglGetProcAddress("glBufferData"));
        return gen&&remove&&bind&&upload;
    }
    void groupOpaque(){
        auto& groups=batches[0];
        if(groups.size()<48)return;
        std::stable_sort(groups.begin(),groups.end(),[](Batch a,Batch b){return a.slot<b.slot;});
        std::vector<Vertex> sorted;
        sorted.reserve(count[0]);
        std::vector<Batch> compact;
        for(auto b:groups){
            if(compact.empty()||compact.back().slot!=b.slot)compact.push_back({b.slot,int(sorted.size())+start[0],0});
            compact.back().count+=b.count;
            sorted.insert(sorted.end(),data.begin()+b.first,data.begin()+b.first+b.count);
        }
        std::copy(sorted.begin(),sorted.end(),data.begin()+start[0]);
        groups.swap(compact);
    }
    void draw(){
        if(!id&&data.empty())return;
        glPushClientAttrib(GL_CLIENT_VERTEX_ARRAY_BIT);
        glPushAttrib(GL_TEXTURE_BIT|GL_CURRENT_BIT|GL_LIGHTING_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_ENABLE_BIT|GL_POLYGON_BIT);
        if(!id){
            gen(1,&id);
            bind(target,id);
            upload(target,data.size()*sizeof(Vertex),data.data(),0x88E4);
            std::vector<Vertex>().swap(data);
        }else bind(target,id);
        glShadeModel(GL_SMOOTH);
        glInterleavedArrays(GL_T2F_C4F_N3F_V3F,sizeof(Vertex),nullptr);
        int opaque=count[0];
        for(auto& b:batches[0])if(b.slot>=courseTex::Foliage){opaque=b.first-start[0];break;}
        // Village foliage shares atlas 63 with opaque masonry. Cut out its shadow too.
        const bool canyon=race.track.kind==1;
        courseFX::bake(shadows,start[0],opaque,daylightDirection,[&]{
            if(race.track.kind==6){
                // The fence is a cutout. Its carrier triangles must not cast a solid shadow.
                int first=start[0],end=first+opaque;
                for(auto b:batches[0]){
                    if(b.first>=end)break;
                    if(b.slot!=courseTex::Renewal+2)continue;
                    if(b.first>first)glDrawArrays(GL_TRIANGLES,first,b.first-first);
                    first=b.first+b.count;
                }
                if(end>first)glDrawArrays(GL_TRIANGLES,first,end-first);
            }else if(canyon){
                for(auto b:batches[0]){
                    if(b.first>=start[0]+opaque)break;
                    if(b.slot==courseTex::Stripe)continue; // wire cutouts must not cast solid walls
                    if(b.slot==courseTex::Desert+63||b.slot==courseTex::Desert+8){
                        glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,courseTex::id[b.slot]);
                        glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GEQUAL,b.slot==courseTex::Desert+63?.44f:.36f);
                    }else{glDisable(GL_ALPHA_TEST);glDisable(GL_TEXTURE_2D);}
                    glDrawArrays(GL_TRIANGLES,b.first,b.count);
                }
                glDisable(GL_ALPHA_TEST);glDisable(GL_TEXTURE_2D);
            }
            treeDraw.castShadows();
            for(auto b:batches[0])if(b.slot>=courseTex::Foliage){
                glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,courseTex::id[b.slot]);
                glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.25f);
                glDrawArrays(GL_TRIANGLES,b.first,b.count);
            }
        });
        courseFX::sun=&shadows;
        for(int pass=0;pass<3;pass++)if(count[pass]){
            if(pass==1){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);}
            glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
            for(auto b:batches[pass]){
                if(b.slot){glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,courseTex::id[b.slot]);}
                else glDisable(GL_TEXTURE_2D);
                const bool cutout=b.slot==courseTex::Desert+8||b.slot>=courseTex::Foliage||
                                  (b.slot==courseTex::Desert+63&&!courseFX::program);
                if(cutout){glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GEQUAL,b.slot==courseTex::Desert+63?.44f:b.slot==courseTex::Desert+8?.36f:.25f);}
                using namespace courseTex;
                int effect=b.slot==TyreStack?23:0;
                if(courseFX::program){
                    if(canyon&&b.slot==Concrete)effect=84;
                    if(canyon&&b.slot==Stripe)effect=85;
                    if(canyon&&b.slot==Desert+63)effect=38;
                    // Keep the authored light and albedo atlas under the detail layers.
                    if(canyon&&(b.slot==Desert+26||b.slot==Desert+27||b.slot==Desert+50))effect=82;
                    if(canyon&&(b.slot==Desert+29||b.slot==Desert+30||b.slot==Desert+39||b.slot==Desert+43||
                        (b.slot>=Desert+44&&b.slot<=Desert+49)))effect=83;
                    if(race.track.kind==4){
                        if(b.slot==Asphalt)effect=21;
                        if(b.slot==Bay)effect=22;
                    }
                    if(race.track.kind==6){
                        if(b.slot==Asphalt)effect=6;
                        if(b.slot==Stripe)effect=8;
                        if(b.slot==Gravel)effect=9;
                        if(b.slot==Pond)effect=33;
                        if(b.slot==Grass)effect=3;
                        if(b.slot==Verge)effect=80;
                        if(b.slot==Canopy)effect=81;
                    }
                    if(race.track.kind==0){
                        if(b.slot==Grass)effect=4;
                        if(b.slot==Asphalt)effect=30;
                        if(b.slot==Sand)effect=31;
                        if(b.slot==Sea)effect=32;
                        if(b.slot==Pond)effect=33;
                        if(b.slot==Pier)effect=34;
                        if(b.slot==Zinc)effect=35;
                        if(b.slot==Brass)effect=36;
                        if(b.slot==Tent)effect=37;
                        if(b.slot==Verge)effect=5;
                        if(b.slot==Stripe)effect=8;
                        if(b.slot==Gravel)effect=86;
                    }
                    if((race.track.kind==0||race.track.kind==6)&&b.slot==Kerb)effect=7;
                }
                if(b.slot>=Kaze&&b.slot<Foliage){
                    const int part=b.slot-Kaze;
                    effect=b.slot>=Renewal?70+b.slot-Renewal:40+part;
                    const int image=effect==74?Asphalt:effect==79?TowerGlass:part==7?Garage:part==8||part==17?TowerGlass:part==12||part==21?RidgeForest:part==20?Upland:Concrete;
                    courseFX::begin(effect,image,Grass,Clouds,vehicleRenderEye);
                }else if(effect==32||effect==33||effect==36){
                    courseFX::begin(effect,Clouds,Islands,Sea,vehicleRenderEye);
                }else if(effect==34||effect==35||effect==37){
                    courseFX::begin(effect,Concrete,0,0,vehicleRenderEye);
                }else if(effect==82||effect==83){
                    courseFX::begin(effect,b.slot,Sand,Gravel,vehicleRenderEye);
                }else if(effect==81){
                    courseFX::begin(effect,Concrete,0,0,vehicleRenderEye);
                }else if(effect==80){
                    courseFX::begin(effect,Asphalt,Relief,0,vehicleRenderEye);
                }else if(effect==5||effect==9||effect==86||effect==3){
                    courseFX::begin(effect,b.slot,Grass,Gravel,vehicleRenderEye);
                }else if(b.slot==Rock&&race.track.kind==0&&courseFX::program&&mountainTexturesReady()){
                    effect=29;
                    courseFX::begin(effect,RidgeForest,RidgeStone,Rock,vehicleRenderEye);
                }else if(b.slot==Workshop||b.slot==PitStructure){
                    effect=b.slot==Workshop?27:28;
                    courseFX::begin(effect,effect==27?Workshop:Concrete,0,0,vehicleRenderEye);
                }else if(b.slot==TowerWall){
                    effect=25;
                    courseFX::begin(effect,Concrete,0,0,vehicleRenderEye);
                }else if(b.slot==TowerGlass){
                    effect=24;
                    courseFX::begin(effect,Clouds,Islands,TowerGlass,vehicleRenderEye);
                }else if(effect)courseFX::begin(effect,b.slot,(effect==6||effect==21||effect==30)?Relief:Asphalt,0,vehicleRenderEye);
                glDrawArrays(GL_TRIANGLES,b.first,b.count);
                if(effect)courseFX::end();
                if(cutout)glDisable(GL_ALPHA_TEST);
            }
            if(pass==0)treeDraw.render(vehicleRenderEye,[](bool bind){
                if(!courseFX::program)return;
                if(bind)courseFX::begin(26,courseTex::Wood,0,0,vehicleRenderEye);
                else courseFX::end();
            });
            glDisable(GL_TEXTURE_2D);
            if(pass==1){glDisable(GL_BLEND);glDepthMask(GL_TRUE);}
        }
        glDisable(GL_LIGHTING);glDisable(GL_CULL_FACE);
        if(count[3]){
            glShadeModel(GL_FLAT);
            glDrawArrays(GL_TRIANGLES,start[3],count[3]-desertTyreVertices);
            if(desertTyreVertices){
                glShadeModel(GL_SMOOTH);
                courseFX::begin(23,0,0,0,vehicleRenderEye);
                glDrawArrays(GL_TRIANGLES,start[3]+count[3]-desertTyreVertices,desertTyreVertices);
                courseFX::end();
            }
        }
        if(roadCount){
            using namespace courseTex;
            courseFX::begin(roadMode,roadMode==2?Desert+10:Asphalt,roadMode==2?Asphalt:Relief);
            glDrawArrays(GL_TRIANGLES,roadFirst,roadCount);
            courseFX::end();
        }
        if(count[4]){
            glShadeModel(GL_SMOOTH);glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);
            glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(-2,-2);
            glDrawArrays(GL_TRIANGLES,start[4],count[4]);
        }
        bind(target,0);
        glPopAttrib();glPopClientAttrib();
    }
} backgrounds[2],*recording=nullptr;
void bgColor4f(float r,float g,float b,float a){
    if(!recording)return glColor4f(r,g,b,a);
    auto&c=recording->current.rgba;c[0]=r;c[1]=g;c[2]=b;c[3]=a;
}
void bgNormal3fv(const float*n){
    if(!recording)return glNormal3fv(n);
    std::copy_n(n,3,recording->current.normal);
}
void bgTexCoord2f(float u,float v){
    if(!recording)return glTexCoord2f(u,v);
    auto&t=recording->current.uv;t[0]=u;t[1]=v;
}
void bgVertex3d(double x,double y,double z){
    if(!recording)return glVertex3d(x,y,z);
    auto&p=recording->current.xyz;p[0]=x;p[1]=y;p[2]=z;
    recording->emit();
}
void bgVertex3f(float x,float y,float z){bgVertex3d(x,y,z);}
void bgPoint(Vec p){bgVertex3d(p.x,p.y,p.z);}
// One turn around the tread, or a disc centred at (3,0) for the top.
static double shadowPreview=-1;
static int ridgePreview=-1;
static bool garagePreview=false,servicePreview=false;
static int edgePreview=-1;
static Vec edgeEye,edgeTarget;
static int treePreview=-1;
static Vec shrubEye,shrubTarget;
static bool towerPreview=false;
static int tyrePreview=-1,stackIndex=0;
static Vec previewCentre;
static void tyreTriangle(int face,Vec a,Vec b,Vec c,float bottomUV=0){
    int j=face/3;
    auto edge=[&](Vec p,int k,float height){
        if(face%3==2)bgTexCoord2f(3+cos(k*apex::pi/8),-sin(k*apex::pi/8));
        else bgTexCoord2f(k/16.f,height==0?bottomUV:height);
        bgPoint(p);
    };
    switch(face%3){
        case 0:edge(a,j,0);edge(b,j+1,0);edge(c,j+1,1);break;
        case 1:edge(a,j,0);edge(b,j+1,1);edge(c,j,1);break;
        default:
            if(j==0&&stackIndex++==tyrePreview)previewCentre=a;
            bgTexCoord2f(3,0);bgPoint(a);edge(b,j,1);edge(c,j+1,1);
    }
}
static size_t parkStack(const CourseScene& scene,size_t i){
    const auto& t=scene.triangles[i];
    const auto& name=scene.names[t.object];
    size_t n=scene.kind==6?(name=="CHICANE_PARK_TYRES"?24:0):
        name=="APEX_BOUNDARY_SAFETY_TYRE_BARRIER"?96:name=="COURSE_CONTINUOUS_OUTER_TYRE_ROW"?432:0;
    if(!n||i+n>scene.triangles.size())return 0;
    auto lo=t.vertices[0],hi=lo;
    for(size_t k=i;k<i+n;k++){
        const auto& face=scene.triangles[k];
        if(face.object!=t.object)return 0;
        for(auto& v:face.vertices){
            if(v.a!=1||v.r!=lo.r||v.g!=lo.g||v.b!=lo.b)return 0;
            lo.x=std::min(lo.x,v.x);lo.y=std::min(lo.y,v.y);lo.z=std::min(lo.z,v.z);
            hi.x=std::max(hi.x,v.x);hi.y=std::max(hi.y,v.y);hi.z=std::max(hi.z,v.z);
        }
    }
    if(fabs(hi.x-lo.x-2)>.002||fabs(hi.z-lo.z-2)>.002||fabs(hi.y-lo.y-(n==432?.82:.85))>.002)return 0;
    recording->slot=courseTex::TyreStack;recording->scale=0;recording->gain=1;
    bgColor4f(lo.r,lo.g,lo.b,1);
    Vec top{(lo.x+hi.x)*.5,hi.y,(lo.z+hi.z)*.5},drop{0,lo.y-.045-hi.y,0};
    // Extend the bottom of the shell into the bank, retaining the tyre pitch.
    const double pitch=-drop.y/3.;
    if(scene.kind==0){
        // The two authored rows meet on a metre-high bank. Step up the low
        // end by whole tyres without changing the collision footprint.
        int extra=0;
        if(std::hypot(top.x+358.,top.z-480.56)<.25)extra=2;
        if(std::hypot(top.x+358.59,top.z-478.69)<.25)extra=1;
        top.y+=extra*pitch;drop.y-=extra*pitch;
        for(int k=0;k<8;++k){
            Vec foot=top+Vec{cos(k*apex::pi/4),lo.y-top.y,sin(k*apex::pi/4)};
            double h=groundSurfaces[0].roadsideHeight(foot,lo.y);
            drop.y=std::min(drop.y,std::max(double(lo.y)-1.,h)-.045-top.y);
        }
    }
    const float bottomUV=float(1.+drop.y/(3.*pitch));
    Vec a=top+Vec{1,0,0};
    for(int j=0;j<16;j++){
        double angle=(j+1)*apex::pi/8;
        Vec b=top+Vec{cos(angle),0,-sin(angle)};
        tyreTriangle(j*3,a+drop,b+drop,b,bottomUV);
        tyreTriangle(j*3+1,a+drop,b,a,bottomUV);
        tyreTriangle(j*3+2,top,a,b);
        a=b;
    }
    return n;
}
void drawCourseList(GLuint list){
    backgrounds[list==titlePitCourseList].draw();
    glCallList(list);
}
bool drawAuthoredRoadBands(const CourseScene&scene,const SceneTriangle&t){
    const auto&name=scene.names[t.object];
    if((scene.kind!=2&&scene.kind!=4)||(name.rfind("SUZUKA_ROAD_",0)!=0&&name!="APEX_ROAD_KAZE_MAIN"))return false;
    for(const auto&v:t.vertices)if(v.a<.999f||v.r<.15f||v.r>.65f||std::max({v.r,v.g,v.b})-std::min({v.r,v.g,v.b})>.10f)return false;
    struct Point{SceneVertex v;double s;};
    const auto&track=race.track;
    auto along=[&](const SceneVertex&v){
        double best=1e30,result=0;Vec q{v.x,v.y,v.z};
        for(size_t i=0;i<track.points.size();++i){
            Vec a=track.points[i].p,d=track.points[(i+1)%track.points.size()].p-a;
            double len=d.x*d.x+d.y*d.y+d.z*d.z;
            double f=clamp(((q.x-a.x)*d.x+(q.y-a.y)*d.y+(q.z-a.z)*d.z)/std::max(1e-12,len),0.,1.);
            Vec e=q-(a+d*f);double distance=e.x*e.x+e.y*e.y+e.z*e.z;
            if(distance<best){best=distance;result=(i+f)*track.step;}
        }return result;
    };
    std::vector<Point> triangle;for(const auto&v:t.vertices)triangle.push_back({v,along(v)});
    for(size_t i=1;i<3;i++){while(triangle[i].s-triangle[0].s>track.size*.5)triangle[i].s-=track.size;while(triangle[i].s-triangle[0].s<-track.size*.5)triangle[i].s+=track.size;}
    auto clip=[](const std::vector<Point>&poly,double edge,bool greater){
        std::vector<Point> out;if(poly.empty())return out;
        Point a=poly.back();bool ain=greater?a.s>=edge:a.s<=edge;
        for(const auto&b:poly){bool bin=greater?b.s>=edge:b.s<=edge;
            if(ain!=bin){double f=(edge-a.s)/(b.s-a.s);Point c{};c.s=edge;
                c.v={float(a.v.x+(b.v.x-a.v.x)*f),float(a.v.y+(b.v.y-a.v.y)*f),float(a.v.z+(b.v.z-a.v.z)*f),float(a.v.r+(b.v.r-a.v.r)*f),float(a.v.g+(b.v.g-a.v.g)*f),float(a.v.b+(b.v.b-a.v.b)*f),float(a.v.a+(b.v.a-a.v.a)*f)};out.push_back(c);}
            if(bin)out.push_back(b);a=b;ain=bin;
        }return out;
    };
    double low=triangle[0].s,high=low;for(const auto&p:triangle){low=std::min(low,p.s);high=std::max(high,p.s);}
    for(int band=int(std::floor(low/10.));band<=int(std::floor(high/10.));++band){
        auto poly=clip(clip(triangle,band*10.,true),(band+1)*10.,false);
        float tone=band%2?1.04f:1.f;
        for(size_t i=1;i+1<poly.size();++i)for(size_t j:{size_t(0),i,i+1}){const auto&v=poly[j].v;bgColor4f(v.r*tone,v.g*tone,v.b*tone,v.a);bgVertex3d(v.x,v.y,v.z);}
    }return true;
}
bool polishedCourseMaterials=true;
constexpr uint32_t stratifiedMountainMaterial = 0x1000000c;
constexpr uint32_t forestMountainMaterial = 0x1100000c;
constexpr uint32_t deepForestMountainMaterial = 0x1200000c;
constexpr uint32_t weatheredBeginnerAsphalt = 0x02e10064;
void sceneSurface(uint32_t flags,float scale=1){
}
void drawDesertRoadSand(const Track& track){
    if(track.kind!=1||!Track::intermediateDesert)return;
    glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_LIGHTING_BIT);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glShadeModel(GL_SMOOTH);
    sceneSurface(0x4e000000u);
    glBegin(GL_TRIANGLES);
    struct Corner {double station,lateral;Vec point;};
    auto corner=[&](double s,double t){
        const double d=t*track.widthAt(s)*.5;
        return Corner{s,d,track.position(s,d)+Vec{0,.011,0}};
    };
    constexpr int subdivisions=5;
    for(size_t i=0;i<track.points.size();i++){
        const double s=i*track.step;
        if(!track.looseSandDeposit(s+track.step*.5,track.step*.5))continue;
        auto draw=[&](Corner p,Corner q,Corner r){
            // Use the asphalt's actual triangle plane on banked sections.
            struct Vertex {Vec p;float alpha;};
            std::array<std::array<Vertex,subdivisions+1>,subdivisions+1> grid{};
            for(int j=0;j<=subdivisions;j++)for(int k=0;k<=subdivisions-j;k++){
                const double v=double(j)/subdivisions,w=double(k)/subdivisions,u=1-v-w;
                const double station=u*p.station+v*q.station+w*r.station;
                const double lateral=u*p.lateral+v*q.lateral+w*r.lateral;
                grid[j][k]={p.point*u+q.point*v+r.point*w,float(.66*track.looseSand(station,lateral))};
            }
            auto tri=[&](Vertex a,Vertex b,Vertex c){
                if(std::max({a.alpha,b.alpha,c.alpha})<.005f)return;
                for(auto sample:{a,b,c}){bgColor4f(.72f,.57f,.39f,sample.alpha);v(sample.p);}
            };
            for(int j=0;j<subdivisions;j++)for(int k=0;k<subdivisions-j;k++){
                tri(grid[j][k],grid[j+1][k],grid[j][k+1]);
                if(k+1<subdivisions-j)tri(grid[j+1][k],grid[j+1][k+1],grid[j][k+1]);
            }
        };
        for(double left:{-1.,0.}){
            const double right=left+1.;
            const Corner a=corner(s,left),b=corner(s+track.step,left),
                         c=corner(s+track.step,right),d=corner(s,right);
            if(i%2){draw(a,b,d);draw(d,b,c);}
            else {draw(a,b,c);draw(a,c,d);}
        }
    }
    glEnd();
    sceneSurface(0);
    glPopAttrib();
}

Vec courseSunDirection(const CourseScene& scene){
    if(const auto* environment=courseEnvironment(scene.kind))return environment->sun;
    // The coast opens to the positive-Z side of Course 3.
    if(scene.kind==2)return {-.32,.342,.884};
    // Same elevation as the park, aligned with the Renewal shadow cards.
    if(scene.kind==6)return {-.752,.34,-.564};
    const auto& look=scene.look;
    const Vec sun=look.ready()?Vec{look.sun[0],look.sun[1],look.sun[2]}:Vec{-.65,1.,-.50};
    if(&scene!=&courseScenes[0])return sun;
    const double horizontal=std::hypot(sun.x,sun.z);
    if(horizontal<.001)return {-.94,.34,0};
    return {sun.x*.94/horizontal,.34,sun.z*.94/horizontal};
}

// Textured castle triangles carry normalized UVs in the scene color channels.
constexpr std::array<const char*,3> castleTextureObjects{
    "APEX_CASTLE_PAVING","APEX_CASTLE_IVORY","APEX_CASTLE_SLATE"
};
constexpr std::array<std::array<float,3>,7> parkTextureFallback{{
    {{.48f,.49f,.46f}},{{.81f,.79f,.73f}},{{.31f,.48f,.62f}},
    {{.22f,.48f,.64f}},{{.78f,.30f,.26f}},{{.58f,.40f,.25f}},{{.37f,.43f,.29f}}
}};

int parkTextureSlot(int course,const std::string& name){
    if(course!=0)return -1;
    if(name.starts_with("PARK_SEA_ISLAND_")&&name.ends_with("_PARK_ATLAS_6"))return 6;
    // Tile 0 packs arched windows, doors, banners, paving, lamps and cabin glass.
    if(name=="APEX_CASTLE_DARK_RECESS"||name=="APEX_CASTLE_FLAG"||
       name=="APEX_PARK_FERRIS_FIXED_WINDOW_SHADOW"||name=="APEX_PARK_FERRIS_ROTOR_GOLD"||
       name=="APEX_PARK_FERRIS_CABIN_00_ROYAL_BLUE")return 0;
    if(name.starts_with("APEX_CASTLE_")){
        auto slot=std::find(castleTextureObjects.begin(),castleTextureObjects.end(),name);
        return slot==castleTextureObjects.end()?-1:int(slot-castleTextureObjects.begin());
    }
    if(name.starts_with("PARK_CAROUSEL_")){
        if(name.ends_with("_PARK_ATLAS_3"))return 3;
        if(name.ends_with("_PARK_ATLAS_4"))return 4;
        if(name.ends_with("_PARK_ATLAS_5"))return 5;
    }
    if(!name.starts_with("APEX_PARK_FERRIS_"))return -1;
    if(name.ends_with("_PAVING"))return 0;
    if(name.ends_with("_IVORY"))return 1;
    if(name.ends_with("_SLATE"))return 2;
    return -1;
}

bool useParkTexture(int slot){
    return recording&&slot>=0&&slot<7&&courseTex::id[courseTex::Castle+slot];
}

void parkTextureColor(const SceneVertex&v,int slot,double light,bool textured){
    if(textured){
        const float origin=slot==6?0.f:slot>=3?-64.f:-4.f;
        const float span=slot==6?1.f:slot>=3?128.f:12.f;
        bgTexCoord2f(v.r*span+origin,v.g*span+origin);
        bgColor4f(float(light),float(light),float(light),v.a);
    }else{
        const auto&rgb=parkTextureFallback[size_t(slot)];
        bgColor4f(float(rgb[0]*light),float(rgb[1]*light),float(rgb[2]*light),v.a);
    }
}

void drawKazeBridgeFittings(bool night){
    if(kazeBridge.seats.empty())return;
    const Vec width{-kazeBridge.across.z*.36,0,kazeBridge.across.x*.36};
    const Vec height{0,.26,0};
    glPushAttrib(GL_ENABLE_BIT|GL_POLYGON_BIT);
    glDisable(GL_CULL_FACE);
    glBegin(GL_QUADS);
    for(const auto& seat:kazeBridge.seats){
        const Vec outer=seat.foot+(seat.foot-seat.deck)*.14;
        const std::array<Vec,4> section{width+height,width-height,Vec{}-width-height,Vec{}-width+height};
        for(size_t i=0;i<section.size();i++){
            const auto a=section[i],b=section[(i+1)%section.size()];
            color(night?(i==1?RGB{.29f,.59f,.17f}:RGB{.18f,.35f,.14f}):RGB{.34f,.40f,.43f});
            v(seat.deck+a);v(outer+a);v(outer+b);v(seat.deck+b);
        }
        for(auto offset:section)v(outer+offset);
    }
    glEnd();
    if(night){
        glBegin(GL_TRIANGLES);
        color({.67f,.94f,1.f});
        constexpr std::array<Vec,4> sides{{{.42,0,0},{0,0,.42},{-.42,0,0},{0,0,-.42}}};
        for(const auto& seat:kazeBridge.seats)for(size_t i=0;i<sides.size();i++){
            v(seat.light+Vec{0,.30,0});v(seat.light+sides[i]);v(seat.light+sides[(i+1)%sides.size()]);
            v(seat.light+Vec{0,-.27,0});v(seat.light+sides[(i+1)%sides.size()]);v(seat.light+sides[i]);
        }
        glEnd();
    }
    glPopAttrib();
}

std::function<void()> audioPump;
// Static fittings share the opaque untextured batch with the rest of the park.
static void towerFittings(){
    recording->material(0);
    auto box=[](double x,double z,double dx,double dz,double bottom,double top,float gray){
        Vec corners[8];
        for(int k=0;k<8;k++){
            double u=x+((k&1)?dx:-dx),v=z+((k&2)?dz:-dz);
            corners[k]={30.424+.96494*u-.2624*v,(k&4)?top:bottom,491.342+.2624*u+.96494*v};
        }
        auto quad=[&](int a,int b,int c,int d,float shade){
            float g=gray*shade;
            bgColor4f(.96f*g,.98f*g,g,1);
            for(int k:{a,b,c,a,c,d})bgPoint(corners[k]);
        };
        quad(0,2,6,4,1);quad(3,1,5,7,.70f);
        quad(1,0,4,5,.75f);quad(2,3,7,6,.92f);
        quad(4,6,7,5,1);quad(0,1,3,2,.52f);
    };
    for(int side:{-1,1}){
        for(int j=0;j<5;j++){
            double y=8.04+4.1*j;
            box(side*7.54,0,.04,10.08,y-.10,y+.04,.24f);
            box(0,side*10.04,7.58,.04,y-.10,y+.04,.24f);
            box(side*7.54,0,.04,10.08,y+.04,y+.29,.82f);
            box(0,side*10.04,7.58,.04,y+.04,y+.29,.82f);
        }
        for(int j=1;j<=4;j++){
            double y=30.29+.32*j,h=j==4?.09:.044;
            box(side*12.55,0,.03,14.5,y,y+h,.79f);
            box(0,side*14.5,12.55,.03,y,y+h,.79f);
        }
        for(int j=-6;j<=6;j++)box(side*12.55,j*14.5/6,.04,.046,30.29,31.62,.68f);
        for(int j=-4;j<=4;j++)box(j*2.51,side*14.5,.046,.04,30.29,31.62,.68f);
        double z=side*5.,top=side<0?43.4:41.9;
        box(-3,z,1.1,1.7,36.4,37.48,.63f);
        box(-3,z,.095,.095,37.48,top,.47f);
        for(double y:{top-3.1,top-2.})box(-3,z,.09,.89,y,y+.105,.48f);
        for(double v:{z-.86,z+.86})box(-3,v,.16,.12,top-3.46,top-1.58,.81f);
    }
    for(double z:{8.1,8.54}){
        box(-11.13,z,.12,.11,.25,7.64,.63f);
        for(double y:{1.5,4.3,7.2})box(-11.16,z,.17,.16,y,y+.12,.38f);
    }
    box(-11.38,2.15,.4,1.21,4.74,4.88,.77f);
}
// Subdivide only long crest edges at course load. Both neighbouring faces
// evaluate the same midpoint and displacement to keep the ridge closed.
static void parkRidge(SceneVertex a,SceneVertex b,SceneVertex c){
    SceneVertex tri[]{a,b,c};
    double longest=13.5*13.5;
    int edge=-1;
    for(int i=0;i<3;i++){
        auto u=tri[i],w=tri[(i+1)%3];
        if(std::max(u.y,w.y)<=30)continue;
        double x=u.x-w.x,y=u.y-w.y,z=u.z-w.z,len=x*x+y*y+z*z;
        if(len>longest){longest=len;edge=i;}
    }
    if(edge>=0){
        auto u=tri[edge],w=tri[(edge+1)%3],v=tri[(edge+2)%3];
        SceneVertex mid{(u.x+w.x)*.5f,(u.y+w.y)*.5f,(u.z+w.z)*.5f,(u.r+w.r)*.5f,
                        (u.g+w.g)*.5f,(u.b+w.b)*.5f,(u.a+w.a)*.5f};
        parkRidge(u,mid,v);parkRidge(mid,w,v);return;
    }
    for(auto v:tri){
        double x=v.x,z=v.z;
        double folds=2.85*sin(.052*x-.029*z+.72*cos(.078*z))+1.2*sin(.103*z+.094*x);
        double peak=2.6*sin(.083*x+.054*z)+1.65*sin(.126*z-.047*x)+.94*cos(.243*x-.162*z)+.63*sin(.33*z+.19*x);
        double y=v.y+softStep(clamp((v.y-6.)/25.,0.,1.))*folds+softStep(clamp((v.y-30.)/24.,0.,1.))*peak;
        bgColor4f(v.b,v.b,v.b,v.a);bgTexCoord2f(v.r,v.g*192-64);bgVertex3d(x,y,z);
    }
}
// Replace the closed Kaze facade with seven open bays. The road edge
// is x=44, the original facade x=46. All supports stay behind the apron.
// Rebuild the ten stand bays around the original seat and head positions.
static void desertFurniture(const Track& track){
    auto& b=*recording;
    b.material(0);bgTexCoord2f(0,0);
    const float up[]={0,1,0};bgNormal3fv(up);
    auto face=[](Vec a,Vec c,Vec d,Vec e,RGB col){
        bgColor4f(col.r,col.g,col.b,1);
        for(Vec p:{a,c,d,a,d,e})bgPoint(p);
    };
    const RGB iron{.21f,.24f,.25f},stone{.52f,.49f,.43f},shade{.24f,.22f,.19f};
    auto strut=[&](Vec a,Vec c,double w){
        for(Vec v:{Vec{w,0,w},Vec{-w,w,w},Vec{0,w,-w}})
            face(a-v,c-v,c+v,a+v,iron);
    };
    const Vec bays[]={{-27.118,1.234,26.634},{-25.958,2.301,44.749},{-24.712,3.334,62.788},
        {-23.421,4.318,80.759},{-22.124,5.241,98.68},{-20.849,6.092,116.561},
        {-19.625,6.860,134.408},{-18.478,7.540,152.216},{-17.433,8.123,170.0},{-16.518,8.606,187.741}};
    for(auto center:bays){
        auto q=[&](double x,double y,double z){return center+Vec{.998*x+.066*z,y,.998*z-.066*x};};
        for(int j=0;j<10;j++){
            double x=5.5-j,y=.35+j*.69;
            face(q(x,y,-9),q(x,y,9),q(x-1,y,9),q(x-1,y,-9),stone);
            face(q(x,y,-9),q(x,y,9),q(x,y-.72,9),q(x,y-.72,-9),shade);
        }
        face(q(-4.5,-1,-9),q(-4.5,7,-9),q(-4.5,7,9),q(-4.5,-1,9),shade);
        for(double z:{-9.,9.}){
            face(q(5.5,-1,z),q(-4.5,-1,z),q(-4.5,6.6,z),q(5.5,0,z),stone);
            strut(q(-5,-1,z),q(-5,10,z),.13);
            strut(q(-5,7,z),q(1,9.1,z),.1);
        }
        for(int j=0;j<6;j++){
            double z=-9+3*j;
            auto roof=[&](double x,double t){return q(x,9.3-.077*x+.08*abs(t-z-1.5),t);};
            face(roof(-6,z),roof(7,z),roof(7,z+3),roof(-6,z+3),RGB{.43f,.42f,.38f});
            strut(roof(-6,z),roof(7,z),.105);
            strut(roof(-5,z)-Vec{0,.65,0},roof(7,z),.06);
            strut(q(5.5,0,z),q(5.5,1.5,z),.04);
        }
        strut(q(5.5,1.5,-9),q(5.5,1.5,9),.05);
        face(q(7,8.55,-9),q(7,9.1,-9),q(7,9.1,9),q(7,8.55,9),RGB{.79f,.73f,.6f});
    }
    auto foot=[&](double s,double d){
        Vec p=track.position(s,d);
        p.y=groundSurfaces[1].roadsideHeight(p,p.y);return p;
    };
    // Posts, inward returns and anti-aliased diamond steel mesh.
    for(int mesh=0;mesh<2;mesh++)for(int side:{-1,1})for(int i=0;i<Track::fencePanels;i++){
        double s=Track::fenceStart+4*i;
        if(!track.fencePanel(i))continue;
        Vec a=foot(s,side*Track::fenceOffset),c=foot(s+4,side*Track::fenceOffset),h{0,3.4,0};
        Vec u=foot(s,side*11.15),v=foot(s+4,side*11.15);
        u.y=a.y+4.1;v.y=c.y+4.1;
        if(!mesh){
            strut(a-Vec{0,.3,0},a+h,.055);strut(a+h,u,.05);strut(u,v,.035);strut(a+h,c+h,.04);
            if(i==37){strut(c-Vec{0,.3,0},c+h,.055);strut(c+h,v,.05);}
            continue;
        }
        if(courseFX::program&&courseTex::id[courseTex::Stripe]){
            b.material(courseTex::Stripe);
            auto panel=[&](Vec p,Vec q,Vec r,Vec t,float height){
                Vec pts[]={p,q,r,t};bgColor4f(.23f,.25f,.26f,1);
                for(int k:{0,1,2,0,2,3}){bgTexCoord2f(k==1||k==2?4:0,k>=2?height:0);bgPoint(pts[k]);}
            };
            panel(a,c,c+h,a+h,3.4f);panel(a+h,c+h,v,u,.9f);b.material(0);
        }
    }
    // Build a conservative exclusion corridor once, including the opposite
    // leg of hairpins, pit pavement, kerbs, and the outside of the barriers.
    auto edge=[&](double s,int side){
        return std::max({track.boundaryEdge(s,side),track.driveEdge(s,side),
                         track.widthAt(s)*7.7/14.,11.7});
    };
    std::vector<double> limits(track.points.size());
    for(size_t k=0;k<limits.size();++k)
        limits[k]=std::max(edge(k*track.step,-1),edge(k*track.step,1));
    // Reuse the woodland cutout textures and their mip chains. Look up
    // by name because the authored foliage slots can change between exports.
    int leaves[2]={},grassLeaf=courseTex::PalmLeaf;
    const auto& names=courseTex::foliage[0].names;
    for(size_t k=0;k<names.size()&&k<13;k++){
        if(names[k]=="palm-leaves"&&courseTex::id[courseTex::Foliage+k])grassLeaf=courseTex::Foliage+int(k);
        if(names[k]=="broadleaf-a")leaves[0]=courseTex::Foliage+int(k);
        if(names[k]=="broadleaf-b")leaves[1]=courseTex::Foliage+int(k);
    }
    if(secondsLimit>0)printf("Shrub textures %u %u %u\n",courseTex::id[leaves[0]],courseTex::id[leaves[1]],courseTex::id[grassLeaf]);
    int shrubs=0;
    double leastGap=1e6;
    for(int start:{650,1290,1650})for(int i=0;i<94;i++){
        double s=start+i*2.13+sin(i*8.2)*1.8;
        if(track.bridge(s)||track.tunnel(s))continue;
        int side=i%2?1:-1;
        double size=.46+.24*sin(i*7.18)+(i%7==0?.88:0.);
        // The entire blade fan fits inside a horizontal disk of radius size.
        double offset=edge(s,side)+size+1.75+1.35*(1+cos(i*2.47));
        Vec root=track.position(s,side*offset);
        double gap=1e6;
        for(size_t k=0;k<limits.size();++k){
            size_t next=(k+1)%limits.size();
            Vec a=track.points[k].p,d=track.points[next].p-a,q=root-a;
            double t=clamp((q.x*d.x+q.z*d.z)/std::max(1e-9,d.x*d.x+d.z*d.z),0.,1.);
            double x=q.x-t*d.x,z=q.z-t*d.z;
            gap=std::min(gap,std::sqrt(x*x+z*z)-std::max(limits[k],limits[next])-size);
            if(gap<1.25)break;
        }
        if(gap<1.25)continue;
        root.y=groundSurfaces[1].roadsideHeight(root,root.y)-.09;
        if(treePreview==shrubs){
            shrubTarget=root+Vec{0,.5*size,0};
            shrubEye=shrubTarget+(track.position(s)-root)*(2.45*size/offset)+Vec{0,.33*size,0};
        }
        ++shrubs;leastGap=std::min(leastGap,gap);
        for(int j=0;j<13;j++){
            double angle=j*2.4+i,reach=size*(.26+.048*j);
            Vec delta{cos(angle)*reach,size*(1.13-.058*j),sin(angle)*reach};
            bool grass=size<.53||j%5==0;
            int slot=grass?grassLeaf:leaves[(i+j)%2];
            b.material(slot);
            double width=size*(grass?.145:.32);
            Vec w{-width*sin(angle),0,width*cos(angle)};
            auto tip=root+delta;
            if(!b.slot){
                face(root-w,root+w,tip+w*.42,tip-w*.42,{.29f,.33f,.13f});
                continue;
            }
            // Both end widths stay within the original clearance disk.
            Vec pts[]={root-w*.54,root+w*.54,tip+w,tip-w};
            for(int k:{0,1,2,0,2,3}){
                float u=(k==1||k==2)?.996f:.004f,v=k>=2?.996f:.004f;
                if(j%2)u=1-u;
                if(grass)bgTexCoord2f(v,u);else bgTexCoord2f(u,1-v);
                float tone=(k>=2?1.f:.49f)*(1.f-.055f*(j%4));
                bgColor4f(tone*.99f,tone*.93f,tone*.91f,1);
                bgPoint(pts[k]);
            }
        }
    }
    b.material(0);
    if(secondsLimit>0)printf("DESERT shrubs=%d minimum clearance=%.3fm\n",shrubs,shrubs?leastGap:0.);
    bgTexCoord2f(0,0);
}
static void kazePitHouse(){
    using namespace courseTex;
    auto& b=*recording;
    auto face=[](Vec a,Vec c,Vec d,Vec e,RGB ink){
        bgColor4f(ink.r,ink.g,ink.b,1);
        for(Vec p:{a,c,d,a,d,e})bgPoint(p);
    };
    auto block=[&](double x,double y,double z,double X,double Y,double Z,RGB ink){
        auto tint=[&](float k){return RGB{ink.r*k,ink.g*k,ink.b*k};};
        face({x,y,z},{x,y,Z},{x,Y,Z},{x,Y,z},ink);
        face({X,y,Z},{X,y,z},{X,Y,z},{X,Y,Z},tint(.64f));
        face({x,y,z},{x,Y,z},{X,Y,z},{X,y,z},tint(.73f));
        face({x,y,Z},{X,y,Z},{X,Y,Z},{x,Y,Z},tint(.84f));
        face({x,Y,z},{x,Y,Z},{X,Y,Z},{X,Y,z},tint(1.14f));
        face({x,y,z},{X,y,z},{X,y,Z},{x,y,Z},tint(.57f));
    };
    const RGB concrete{.32f,.34f,.39f},steel{.13f,.17f,.22f},lamp{.91f,.96f,1.f};
    for(int i=0;i<7;i++){
        double k=31*i-30;
        b.material(0);
        bgTexCoord2f(0,0);
        for(double side:{-1.,1.}){
            double edge=k+side*12.;
            b.slot=Kaze; // dedicated concrete surface
            block(46,2,edge-2,53,16,edge+2,concrete);
            b.material(0);
            double jamb=k+side*10.22;
            block(45.58,8.05,jamb-.25,46.15,16,jamb+.25,steel);
            block(45.54,8.12,jamb-.27,46.16,9.02,jamb+.27,{.88f,.56f,.08f});
            // Waist-height cabinets and equipment rails inside each garage.
            double cabinet=k+side*9.25;
            block(48.5,8.09,cabinet-.61,52.97,9.32,cabinet+.61,{.13f,.19f,.26f});
            block(48.4,9.32,cabinet-.66,53,9.42,cabinet+.66,{.54f,.57f,.61f});
            // Recessed drawer pulls, facing the open apron.
            for(int row=0;row<4;row++){
                double y=8.25+.26*row;
                block(48.46,y,cabinet-.49,48.51,y+.038,cabinet+.49,{.55f,.62f,.69f});
            }
            for(double xx:{47.,50.,52.5})
                block(xx,9.45,jamb-.36,xx+.16,15.8,jamb+.36,{.44f,.49f,.55f});
        }
        // Numbered blade on the near jamb, legible from the pit lane.
        const double sign=k+11.96;
        block(45.48,11.35,sign-1.21,46.01,13.35,sign+1.21,{.04f,.06f,.092f});
        block(45.46,13.25,sign-1.21,45.50,13.36,sign+1.21,{.22f,.81f,1.f});
        auto digit=[&](int value,double center){
            constexpr int masks[]={63,6,91,79,102,109,125,7};
            auto stroke=[&](int bit,double x,double y,double w,double h){
                if(!(masks[value]&bit))return;
                double z=center+x;
                face({45.45,y,z},{45.45,y,z+w},{45.45,y+h,z+w},{45.45,y+h,z},lamp);
            };
            stroke(1,-.32,12.94,.64,.12);stroke(2,.25,12.36,.12,.6);
            stroke(4,.25,11.69,.12,.59);stroke(8,-.32,11.58,.64,.12);
            stroke(16,-.37,11.69,.12,.59);stroke(32,-.37,12.36,.12,.6);
            stroke(64,-.32,12.26,.64,.12);
        };
        digit(0,sign-.46);digit(i+1,sign+.46);
        block(45.9,16,k-14,53.1,17,k+14,concrete);
        block(42.9,15.72,k-13.75,46.1,16.08,k+13.75,steel);
        block(42.86,15.97,k-13.75,42.94,16.18,k+13.75,i%2?RGB{.88f,.22f,.095f}:RGB{.05f,.56f,.75f});
        block(45.27,16.98,k-14,58,17.23,k+14,{.23f,.26f,.32f});
        for(double xx:{43.48,46.5,49.55,52.35}){
            block(xx,15.47,k-10,xx+.27,15.73,k+10,steel);
            for(double dz:{-5.,5.})
                face({xx,15.46,k+dz-4.3},{xx+.26,15.46,k+dz-4.3},{xx+.26,15.46,k+dz+4.3},{xx,15.46,k+dz+4.3},lamp);
        }
        for(int j=0;j<4;++j){
            double z=k-9.+j*6.;
            block(45.31,16.29,z-2.88,46,16.82,z+2.88,{.055f,.086f,.126f});
            block(45.28,16.46,z-2.68,45.34,16.56,z+2.68,{.8f,.855f,.93f});
        }
        b.slot=Kaze+7;
        face({53,8.08,k-10},{53,8.08,k+10},{53,16,k+10},{53,16,k-10},{1,1,1});
        b.slot=Kaze+15;
        face({44,8.075,k-14},{53,8.075,k-14},{53,8.075,k+14},{44,8.075,k+14},{1,1,1});
    }
    b.material(0);
}
// Course 0 uses separate clockwise ramp meshes. Fit the lettering to their
// centre lines and sample the asphalt before uploading the static geometry.
static void parkPitPaint(SceneVertex& v,bool entry){
    const float dz=(v.z-(entry?288.614f:457.614f))*(entry?3.45f:3.2f);
    v.x=entry ? -19.94f-.22f*dz+(v.x+18.996f)*1.48f
              : -20.95f-.063f*dz+(v.x+22.048f)*.82f;
    v.z=(entry?288.6f:457.6f)+dz;
    double floor;
    if(pitSurfaces[0].height({v.x,v.y,v.z},floor))v.y=float(floor+.082);
    else v.y+=(entry?-.023f:.015f)*dz;
}

// Fit the last few spans of the clockwise park rails into the tyre caps.
// Use the same displacement for every face at a joint, including the posts.
static void parkRailEnd(SceneVertex& v,const std::string& name){
    auto ease=[](double x){double t=clamp(x,0.,1.);return t*t*(3.-2.*t);};
    if(name.ends_with("R_908M")){
        if(v.z<61&&v.x<-169){
            double w=ease((-v.x-169)/7.29);
            v.x-=1.32*w;v.z+=.89*w;v.y+=.36*w;
        }else if(v.z>224&&v.x<-157){
            double w=ease((-v.x-157)/9.29);
            v.x-=3.32*w;v.z-=1.06*w;v.y+=.14*w;
        }
    }else if(name.ends_with("L_1230M")&&v.z>25&&v.z<30&&v.x>-198&&v.x<-187){
        // Remove the sharp ramp at the last three cross sections.
        double w=ease((v.x+198)/10.07);
        double ramp=std::max(0.,v.x+191.36);
        double rise=std::min(1.30,.275*ramp+.149*std::max(0.,ramp-1.1));
        v.y+=.85*w-rise;
        v.x+=3.55*w;v.z-=3.76*w;
    }else if(name.ends_with("L_143M")&&v.z>243&&v.z<251&&v.x>-286&&v.x<-276){
        double w=ease((v.x+286)/9.63);
        v.x+=3.88*w;v.z+=2.94*w;v.y+=.35*w;
    }
}

void drawAuthoredBackground(const CourseScene&scene,const Track& track){
    const bool tower=recording&&scene.kind==0&&courseFX::program&&courseTex::id[courseTex::Clouds]&&
        courseTex::id[courseTex::TowerGlass]&&courseTex::id[courseTex::Concrete]&&
        std::find(scene.names.begin(),scene.names.end(),"START78_HOME_TOWER_CORE")!=scene.names.end();
    const bool polished=polishedCourseMaterials&&scene.look.ready();
    const bool night=nightCourse(scene.kind);
    const bool openBays=night&&recording&&courseFX::program&&courseTex::id[courseTex::Garage]&&
        std::find(scene.names.begin(),scene.names.end(),"KAZE_GARAGE_DOOR_06")!=scene.names.end();
    std::map<std::array<float,3>,int> railEnds;
    std::map<std::pair<float,float>,float> wallFeet;
    if(night&&recording&&courseFX::program)for(const auto& tri:scene.triangles){
        const auto& object=scene.names[tri.object];
        if(object!="KAZE_SAFETY_WALL"&&object!="KAZE_BRIDGE_RAIL")continue;
        const auto& v=tri.vertices;
        if(v[1].x==v[2].x&&v[1].z==v[2].z){
            for(int i=0;i<2;++i)++railEnds[{v[i].x,v[i].y,v[i].z}];
        }
        for(const auto& v:tri.vertices){
            auto& y=wallFeet.try_emplace(std::make_pair(v.x,v.z),v.y).first->second;
            y=std::min(y,v.y);
        }
    }
    // Weld only isolated pairs closer than one rail thickness plus tolerance.
    // Keep service openings and unpaired ends capped.
    using RailKey=std::array<float,3>;
    std::map<RailKey,SceneVertex> joints;
    std::vector<RailKey> tips;
    for(auto& [key,count]:railEnds)if(count==1)tips.push_back(key);
    for(auto& a:tips){
        if(joints.contains(a))continue;
        for(auto& b:tips){
            if(b<=a||joints.contains(b))continue;
            Vec delta{a[0]-b[0],a[1]-b[1],a[2]-b[2]};
            if(length(delta)>.21)continue;
            SceneVertex mid{(a[0]+b[0])*.5f,(a[1]+b[1])*.5f,(a[2]+b[2])*.5f};
            joints[a]=joints[b]=mid;
            railEnds[a]=railEnds[b]=2;
            break;
        }
    }
    auto joint=[&](const SceneVertex& v){
        auto it=joints.find({v.x,v.y,v.z});
        return it==joints.end()?v:it->second;
    };
    // Preserve all shared lower corners of each post when seating it in soil.
    std::map<RailKey,bool> postFeet,gravelEnds;
    if(scene.kind==0||scene.kind==6)for(const auto& tri:scene.triangles){
        const auto& n=scene.names[tri.object];
        if(scene.kind==0&&n.starts_with("APEX_AUTHORED_GUARDRAIL_RAIL_")){
            for(int i=0;i<3;++i){
                auto& a=tri.vertices[i];auto& b=tri.vertices[(i+1)%3];
                if(a.x==b.x&&a.z==b.z&&std::abs(a.y-b.y)>.75f)
                    postFeet[{a.x,std::min(a.y,b.y),a.z}]=true;
            }
        }
        if(scene.kind==6&&n=="SOIL_GRAVEL")
            for(auto& v:tri.vertices)gravelEnds[{v.x,v.y,v.z}]=false;
    }
    if(scene.kind==6)for(const auto& tri:scene.triangles){
        if(scene.names[tri.object]!="GRASS_VERGE")continue;
        for(auto& v:tri.vertices){
            auto it=gravelEnds.find({v.x,v.y,v.z});
            if(it!=gravelEnds.end())it->second=true;
        }
    }
    std::vector<unsigned> windowTriangles(night?scene.names.size():0);
    const Vec courseSun=courseSunDirection(scene);
    glPushAttrib(GL_LIGHTING_BIT);if(polished){GLfloat sun[]={float(courseSun.x),float(courseSun.y),float(courseSun.z),0};glLightfv(GL_LIGHT0,GL_POSITION,sun);GLfloat diffuse[]={scene.look.diffuse[0],scene.look.diffuse[1],scene.look.diffuse[2],1};glLightfv(GL_LIGHT0,GL_DIFFUSE,diffuse);}
    std::map<std::array<float,3>,TunnelLight> tunnelCache;
    glShadeModel(GL_SMOOTH);
    std::vector<size_t> nearDetailTriangles;
    unsigned garageWallFaces=0;
    int nearest=-1;
    auto projectRoad=[&](const SceneVertex& v,bool lateral){
        const int n=int(track.points.size());
        auto distance2=[&](int i){
            Vec e=track.points[i].p-Vec{v.x,v.y,v.z};
            return e.x*e.x+e.z*e.z+(scene.kind==6?4.*e.y*e.y:0.);
        };
        if(nearest<0||distance2(nearest)>225||(scene.kind==6&&std::abs(track.points[nearest].p.y-v.y)>2)){
            nearest=0;
            for(int k=1;k<n;k+=4)if(distance2(k)<distance2(nearest))nearest=k;
        }
        int anchor=nearest;
        double best=1e30,station=0;
        for(int j=-6;j<=6;j++){
            int k=(anchor+n+j)%n;
            auto p=track.points[k].p,d=track.points[(k+1)%n].p-p;
            double x=v.x-p.x,z=v.z-p.z;
            double t=clamp((x*d.x+z*d.z)/std::max(1e-9,d.x*d.x+d.z*d.z),0.,1.);
            x-=t*d.x;z-=t*d.z;
            if(x*x+z*z<best){nearest=k;best=x*x+z*z;station=(k+t)*track.step;}
        }
        auto center=track.at(station);
        double across=lateral?(v.x-center.p.x)*cos(center.yaw)-(v.z-center.p.z)*sin(center.yaw):sqrt(best)-track.widthAt(station)*.5;
        return std::pair{station,across};
    };
    // Index the inner shoulder and outer bank of each gravel trap. Build once,
    // then interpolate the same two distances on both overlapping surfaces.
    using Point3=std::array<float,3>;
    using Segment=std::pair<Point3,Point3>;
    std::map<std::pair<int,int>,std::vector<Segment>> rim;
    auto cell=[](float x){return int(std::floor(x*.25f));};
    if(scene.kind==0&&recording&&courseFX::program&&track.points.size()>12){
        size_t sand=std::find(scene.names.begin(),scene.names.end(),"COURSE_SAND_RUNOFF_SURFACE")-scene.names.begin();
        std::map<Segment,int> edges;
        for(auto& t:scene.triangles)if(t.object==sand){
            for(int j=0;j<3;j++){
                auto& v=t.vertices[j];auto& w=t.vertices[(j+1)%3];
                Point3 a{v.x,v.y,v.z},b{w.x,w.y,w.z};
                if(b<a)std::swap(a,b);
                ++edges[{a,b}];
            }
        }
        int index=0;
        for(auto& [line,uses]:edges){
            if(uses!=1)continue;
            const auto& [a,b]=line;
            if(std::hypot(a[0]-b[0],a[2]-b[2])>=12)continue;
            SceneVertex v{};v.x=(a[0]+b[0])*.5f;v.z=(a[2]+b[2])*.5f;v.y=(a[1]+b[1])*.5f;
            auto [station,gap]=projectRoad(v,false);
            if(gap<=1.1)continue;
            if(gap<2.1&&index++==edgePreview){
                edgeTarget={v.x,v.y,v.z};
                edgeEye=edgeTarget+Vec{0,2.1,0}+(track.at(station-4).p-track.at(station).p);
            }
            for(int x=cell(std::min(a[0],b[0]))-1;x<=cell(std::max(a[0],b[0]))+1;x++)
                for(int z=cell(std::min(a[2],b[2]))-1;z<=cell(std::max(a[2],b[2]))+1;z++)
                    rim[{x,z}].push_back(line);
        }
        if(secondsLimit>0)printf("Park runoff edges=%d\n",index);
        nearest=-1;
    }
    auto edgeDistance=[&](const SceneVertex& v){
        auto found=rim.find({cell(v.x),cell(v.z)});
        float squared=16;
        if(found!=rim.end())for(auto& [a,b]:found->second){
            float x=v.x-a[0],z=v.z-a[2],dx=b[0]-a[0],dz=b[2]-a[2];
            float t=std::clamp((x*dx+z*dz)/std::max(1.e-6f,dx*dx+dz*dz),0.f,1.f);
            if(std::abs(v.y-a[1]-t*(b[1]-a[1]))>.8f)continue;
            x-=t*dx;z-=t*dz;
            squared=std::min(squared,x*x+z*z);
        }
        return std::sqrt(squared);
    };
    auto roadUV=[&](const SceneVertex& v,bool lateral){
        auto [station,across]=projectRoad(v,lateral);
        auto size=recording->data.size();
        if(size%3){double base=recording->data[size-size%3].uv[0];station=base+std::remainder(station-base,track.size);}
        bgTexCoord2f(station,across);
    };
    for(int pass=0;pass<3;++pass){
        const bool nearDetails=pass==2;
        const bool transparent=pass==1;
        const size_t count=nearDetails?nearDetailTriangles.size():scene.triangles.size();
        if(nearDetails&&count==0)break;
        if(transparent){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);}
        if(recording)recording->pass=pass,recording->start[pass]=recording->data.size();else glBegin(GL_TRIANGLES);
        if(openBays&&pass==0)kazePitHouse();
        if(recording&&scene.kind==1&&pass==0)desertFurniture(track);
        for(size_t i=0;i<count;++i){
            if(!(i%16384)&&audioPump)audioPump();
            const size_t triangleIndex=nearDetails?nearDetailTriangles[i]:i;
            const auto& t=scene.triangles[triangleIndex];
            auto&hidden=courseBoundarySafety[scene.kind].hiddenTriangles;if(boundarySafetyVisible&&hidden.size()==scene.triangles.size()&&hidden[triangleIndex])continue;
            bool alpha=false;for(const auto&v:t.vertices)alpha|=v.a<.999f;if(alpha!=bool(transparent))continue;
            if(!pass&&recording&&courseFX::program&&polished&&(scene.kind==0||scene.kind==6)){
                if(auto n=parkStack(scene,i)){i+=n-1;continue;}
            }
            const auto authored=scene.look.at(triangleIndex);
            const bool stratifiedMountain=scene.kind==0&&
                (authored.flags==stratifiedMountainMaterial||authored.flags==forestMountainMaterial||
                 authored.flags==deepForestMountainMaterial);
            auto surface=polished?authored:SceneLook::Material{};
            const bool canyonMaterial=scene.kind==1&&SceneLook::canyonMaterial(authored.flags);
            const unsigned canyonLayer=SceneLook::canyonLayer(authored.flags);
            const bool canyonBake=canyonMaterial&&canyonLayer>=10;
            const bool canyonUV=canyonMaterial&&(authored.flags&0x80u);
            bool monacoFacade=scene.kind==5&&SceneLook::monacoFacade(authored.flags);
            const auto&name=scene.names[t.object];
            if(recording&&scene.kind==1&&name.starts_with("C2_Paddock_Canopy_Grandstand_"))continue;
            if(night&&!courseTex::audience[4].empty()&&(name=="KAZE_SPECTATORS"||name=="KAZE_SPECTATOR_HEADS"))continue;
            if(scene.kind==0&&courseTex::bridgeReady&&courseTex::visitorGroup(name)>=0)continue;
            const bool parkWord=scene.kind==0&&(name=="PIT IN"||name=="PIT OUT");
            const bool parkLine=scene.kind==0&&name=="PIT_IN_OUT_WHITE_MARKINGS";
            const bool pitInk=parkLine||parkWord||name=="APEX_PIT_ENTRY_SOLID_LINE"||
                name=="APEX_PIT_EXIT_SOLID_LINE"||(name.starts_with("APEX_PIT_DESIGN_")&&
                (name.ends_with("_TEXT")||name.ends_with("_TRANSVERSE")||name.ends_with("_EDGE")||
                 name.ends_with("_OUTLINE")||name.find("_DIRECTION_")!=std::string::npos));
            const bool beginnerOuterVerge=scene.kind==0&&name=="COURSE_OUTER_DARK_GREEN_VERGE";
            const bool beginnerCompactVerge=scene.kind==0&&name=="APEX_COMPACT_GRASS_VERGE";
            const bool beginnerGrassSlope=scene.kind==0&&name=="COURSE_GRASS_TRANSITION_SLOPES";
            const int parkSlot=parkTextureSlot(scene.kind,name);
            const bool parkAtlas=useParkTexture(parkSlot);
            if(parkAtlas)surface.flags=0xc020u+0x10u*uint32_t(parkSlot);
            const auto&pa=t.vertices[0];const auto&pb=t.vertices[1];const auto&pc=t.vertices[2];
            Vec fn{(pb.y-pa.y)*(pc.z-pa.z)-(pb.z-pa.z)*(pc.y-pa.y),(pb.z-pa.z)*(pc.x-pa.x)-(pb.x-pa.x)*(pc.z-pa.z),(pb.x-pa.x)*(pc.y-pa.y)-(pb.y-pa.y)*(pc.x-pa.x)};
            double fnLength=length(fn);if(fnLength<1e-12)fn={0,1,0};else fn=fn*(1./fnLength);
            if(openBays){
                if(name.starts_with("KAZE_GARAGE_DOOR_"))continue;
                if(name.starts_with("KAZE_PIT_GARAGE_")&&std::abs(pa.x-46)<.01&&std::abs(fn.x)>.99)continue;
                // The tower's lower box otherwise intersects the second opening.
                if(name=="KAZE_CONTROL_TOWER"&&std::max({pa.y,pb.y,pc.y})<17)continue;
            }
            const bool nightRoad=night&&(name=="APEX_ROAD_KAZE_MAIN"||name=="APEX_KAZE_PIT_ROAD"||
                                         name.starts_with("APEX_PIT_DESIGN_")||name=="KAZE_ART_CITY_STREETS");
            const bool nightPaint=nightRoad&&std::any_of(std::begin(t.vertices),std::end(t.vertices),[](const SceneVertex& p){
                return std::min({p.r,p.g,p.b})>.66f||(p.r>.48f&&p.r>p.g*1.40f);
            });
            const bool nightAsphalt=nightRoad&&!nightPaint;
            uint32_t material=nightAsphalt?0x00cd0054u:night?0:surface.flags;
            if(scene.kind==5&&name.starts_with("Riviera grove ")){
                continue;
            }
            if(recording){
                using namespace courseTex;
                auto& b=*recording;
                b.material(0);
                // Extrude each Kaze wall quad once into the static buffer. Keep the
                // forward ridges on the collision plane and all depth outside it.
                if(night&&courseFX::program&&(name=="KAZE_SAFETY_WALL"||name=="KAZE_BRIDGE_RAIL")){
                    if(pb.x!=pc.x||pb.z!=pc.z)continue;
                    b.slot=Kaze+1;
                    auto endpoint=[&](const SceneVertex& v){
                        auto [s,d]=projectRoad(v,true);
                        const auto center=track.at(s);
                        const double sign=d<0?-1.:1.;
                        const Vec out{sign*cos(center.yaw),0,-sign*sin(center.yaw)};
                        return std::pair{out,s};
                    };
                    const auto first=joint(pa),last=joint(pb);
                    auto [left,u]=endpoint(first);
                    auto [right,w]=endpoint(last);
                    w=u+std::remainder(w-u,track.size);
                    const Vec a{first.x,first.y,first.z},z{last.x,last.y,last.z};
                    const double height=pc.y-pb.y;
                    const auto point=[&](bool end,double depth,double y){
                        return (end?z:a)+(end?right:left)*depth+Vec{0,y,0};
                    };
                    auto quad=[&](Vec A,Vec B,Vec C,Vec D,float lo,float hi,float shade){
                        bgColor4f(pa.r,pa.g,shade,1);
                        auto emit=[](Vec v,double s,float y){bgTexCoord2f(s,y);bgPoint(v);};
                        emit(A,u,lo);emit(B,w,lo);emit(C,w,hi);
                        emit(A,u,lo);emit(C,w,hi);emit(D,u,hi);
                    };
                    const double bottom=.14,back=.185;
                    const bool capA=railEnds.at({pa.x,pa.y,pa.z})==1;
                    const bool capB=railEnds.at({pb.x,pb.y,pb.z})==1;
                    for(int j=0;j<6;++j){
                        const double y=bottom+(height-bottom)*j/6.,top=y+(height-bottom)/6.;
                        const double d=j%2?0.:.078,e=.078-d;
                        auto A=point(false,d,y),B=point(true,d,y),C=point(true,e,top),D=point(false,e,top);
                        quad(A,B,C,D,y,top,j%2?1.1f:.73f);
                        if(capA)quad(point(false,back,y),A,D,point(false,back,top),y,top,.64f);
                        if(capB)quad(B,point(true,back,y),point(true,back,top),C,y,top,.64f);
                    }
                    quad(point(false,.078,height),point(true,.078,height),point(true,back,height),point(false,back,height),height,height,1.24f);
                    quad(point(false,back,height),point(true,back,height),point(true,back,bottom),point(false,back,bottom),height,bottom,.65f);
                    quad(point(false,back,bottom),point(true,back,bottom),point(true,.078,bottom),point(false,.078,bottom),bottom,bottom,.44f);
                    // Box posts follow the slope, including the longer bridge spans.
                    b.material(0);
                    int posts=std::max(1,int(std::ceil(length(z-a)/4.6)));
                    for(int j=0;j<posts;++j){
                        double t=(j+.5)/posts;
                        Vec out=left*(1-t)+right*t,along{out.z,0,-out.x};
                        Vec base=a+(z-a)*t+out*.19,up{0,height-.045,0};
                        Vec corners[]={base-along*.09-out*.08,base+along*.09-out*.08,base+along*.09+out*.08,base-along*.09+out*.08};
                        for(int k=0;k<4;k++){
                            Vec q=corners[k],r=corners[(k+1)%4];
                            float l=k%2?.155f:.245f;
                            bgColor4f(l,l*1.06f,l*1.15f,1);
                            bgPoint(q);bgPoint(r);bgPoint(r+up);bgPoint(q);bgPoint(r+up);bgPoint(q+up);
                        }
                    }
                    continue;
                }
                // Close the exported gap below the inland beach edge in the static mesh only.
                if(scene.kind==0&&courseFX::program&&id[Sand]&&name=="APEX193_WHITE_SAND_BEACH"){
                    for(int j=0;j<3;++j){
                        const auto& p=t.vertices[j];
                        const auto& q=t.vertices[(j+1)%3];
                        if(std::abs(p.x-70.f)>.01f||std::abs(q.x-70.f)>.01f)continue;
                        b.material(Sand,1.9f,2);
                        bgColor4f(1,1,1,1);bgTexCoord2f(0,0);
                        auto edge=[](const auto& v,bool inner){
                            bgVertex3f(inner?66.f:v.x,inner?-2.55f:v.y,v.z);
                        };
                        edge(q,false);edge(p,false);edge(p,true);
                        edge(q,false);edge(p,true);edge(q,true);
                        b.material(0);
                    }
                }
                if(stratifiedMountain&&courseFX::program&&mountainTexturesReady()){
                    b.material(Rock);parkRidge(pa,pb,pc);continue;
                }
                const bool parkFX=scene.kind==0&&courseFX::program&&!transparent;
                if(parkFX&&id[Clouds]&&id[Sea]&&name=="PARK_POND_WATER")b.slot=Pond;
                else if(parkFX&&(name=="PIT_CLOCKWISE_ASPHALT"||name=="APEX_BEGINNER1_OUTER_ROAD"))b.material(Asphalt);
                else if(parkFX&&name=="APEX190_OPEN_SEA_WATER")b.material(Sea);
                else if(parkFX&&(name=="RICH_PARK_CIRCUS_TENT"||name=="PARK_CIRCUS_LEVEL_FLOOR"))b.slot=Tent;
                else if(parkFX&&!parkAtlas&&(name=="APEX_CASTLE_GOLD"||name=="APEX_PARK_FERRIS_FIXED_GOLD"))b.slot=Brass;
                else if(parkFX&&(name.starts_with("APEX_AUTHORED_GUARDRAIL_RAIL_")||name=="APEX_AUTHORED_GUARDRAIL_SAFETY_STEEL"))b.slot=Zinc;
                else if(parkFX&&name.starts_with("APEX_LAKESIDE_")){
                    if(name.ends_with("_STEEL"))b.slot=Zinc;
                    else if(name.ends_with("_PIER")||name.ends_with("_FRAME")||name.ends_with("_SIGN"))b.slot=Pier;
                    else b.slot=PitStructure;
                }
                else if(parkFX&&(name=="APEX59_STAND_TERRACES"||name=="APEX59_STAND_ROOF"||name=="APEX_AUTHORED_GUARDRAIL_SAFETY_CONCRETE"))b.slot=PitStructure;
                else if(scene.kind==0&&courseFX::program&&id[Workshop]&&name=="APEX59_PIT_GARAGE_REAR"&&
                   std::abs(fn.x)>.95&&pa.x>-61.5)b.material(Workshop);
                else if(scene.kind==0&&courseFX::program&&id[Concrete]&&
                    (name=="APEX59_PIT_GARAGE_COLUMNS"||name=="APEX59_PIT_WALL"||name=="APEX59_PIT_GARAGE_SLAB"||name=="APEX59_PIT_GARAGE_ROOF")){
                    b.slot=PitStructure;
                }else if(tower&&name.starts_with("START78_HOME_TOWER_")){
                    auto part=std::string_view(name).substr(sizeof("START78_HOME_TOWER_")-1);
                    if(part=="WINDOWS"||part=="MULLIONS"||part=="BANDS"||part=="RAIL"||part=="ANTENNA")continue;
                    if(part=="CORE"||part=="CONTROL_ROOM"){
                        if(std::abs(fn.y)<.1)b.material(TowerGlass);
                        else b.slot=TowerWall;
                    }else if(part=="BASE"||part=="CANOPY"||part=="BALCONY")b.slot=TowerWall;
                }
                else if(parkAtlas)b.material(Castle+parkSlot);
                else if(scene.kind==1&&name=="RICH_DESERT_TUNNEL_BORE"&&courseFX::program)b.material(Concrete);
                else if(canyonUV)b.material(Desert+canyonLayer);
                else if(courseFX::program&&scene.kind==0&&!transparent&&
                    (beginnerOuterVerge||beginnerCompactVerge||beginnerGrassSlope||name=="PIT_RAMP_GRASS_SLOPES"||name=="PIT_WALL_MEDIAN_SLOPE"))b.material(Verge);
                else if(courseFX::program&&scene.kind==0&&name=="COURSE_SAND_RUNOFF_SURFACE")b.material(Gravel);
                else if(courseFX::program&&scene.kind==0&&(name=="APEX193_WHITE_SAND_BEACH"||(name=="Terrain"&&pa.r>pa.g*1.1)))b.material(Sand,1.9f,2);
                else if(courseFX::program&&scene.kind==0&&name=="Terrain")b.material(Grass);
                else if(courseFX::program&&scene.kind==0&&!transparent&&(authored.flags==0x2000003cu||authored.flags==0x2000001cu))b.material(name.find("KERB")!=std::string::npos?Kerb:Stripe);
                else if(courseFX::program&&scene.kind==6&&name=="RENEWAL_KERB")b.material(Kerb);
                else if(scene.kind==6&&courseFX::program&&name=="APEX_ROAD_RENEWAL")b.material(Asphalt);
                else if(scene.kind==6&&courseFX::program&&name.starts_with("GRASS_"))b.material(Grass);
                else if(scene.kind==6&&courseFX::program){
                    if(name=="ARMCO")b.slot=Renewal+3;
                    else if(name=="WIRE_MESH")b.slot=Renewal+2;
                    else if(name=="CONCRETE_WALL"||name=="TERRACE"||name=="PIT_DIVIDER"||name=="STAND_PLINTH"||name=="STAND_BACK")b.slot=Renewal+5;
                    else if(name=="SEATING")b.slot=Renewal+6;
                    else if(name=="GARAGE_SHUTTER")b.slot=Renewal+7;
                    else if(name=="IMPACT_COVER")b.slot=Renewal+8;
                    else if(name=="SOIL_GRAVEL")b.material(Gravel);
                    else if(name=="APRON_GREEN")b.material(Verge);
                    else if(name=="PIT_EDGE"||name=="WHITE_EDGE")b.material(Stripe);
                    else if(name=="APEX199_PIT_ROAD")b.slot=Renewal+4;
                    else if(name=="RETENTION_POND")b.slot=Pond;
                    else if(name=="CONTROL_GLASS"||name=="SKY_LOUNGE"||name=="PADDOCK_RIBBON"||name=="CONCOURSE_GLASS"||name=="CONTROL_LINK")b.slot=Renewal+9;
                    else if(name.find("MOUNTAIN")!=std::string::npos)b.material(Rock,2.1f,18);
                    // The park canopy image is foliage. Keep structural steel in its authored finish.
                    else if(name=="CANOPY_LINER"||name=="PEARL_CANOPY")b.slot=Canopy;
                }
                else if(nightAsphalt&&courseFX::program)b.material(Asphalt);
                else if(night&&courseFX::program&&(name=="KAZE_SEA"||name=="KAZE_ART_COASTAL_WATER_SHELF"||name=="KAZE_NATURAL_LAKE"))b.material(Bay);
                else if(night&&courseFX::program){
                    // Match the night harbour material numbers in the Metal renderer.
                    int part=0;
                    if(name=="KAZE_SAFETY_WALL"||name=="KAZE_PIT_DIVIDER")part=2;
                    else if(name=="KAZE_KERBS"||name=="KAZE_WHITE_EDGE"||name=="KAZE_LANE_DASH")part=3;
                    else if(name.starts_with("KAZE_SUSPENSION_TOWER_")||name.starts_with("KAZE_SUSPENSION_CROSSBEAM_"))part=5;
                    else if(name.starts_with("KAZE_SUSPENSION_MAIN_CABLE_"))part=6;
                    else if(name.starts_with("KAZE_GARAGE_DOOR_")&&std::abs(fn.x)>.9&&id[Garage])part=7;
                    else if(name=="KAZE_CONTROL_GLASS")part=8;
                    else if(name=="KAZE_CONTROL_TOWER"||name.starts_with("KAZE_PIT_GARAGE_"))part=9;
                    else if(name.starts_with("KAZE_STAND_ROOF_"))part=10;
                    else if(name.starts_with("KAZE_GRANDSTAND_"))part=11;
                    else if(name.starts_with("KAZE_MOUNTAIN_"))part=12;
                    else if(name.starts_with("KAZE_CITY_BUILDING_"))part=13;
                    else if(name=="KAZE_SEA_BRIDGE_DECK")part=14;
                    else if(name.starts_with("KAZE_ART_ROCK"))part=16;
                    else if(name.starts_with("KAZE_ART_WINDOWS_"))part=17;
                    else if(name=="KAZE_START_GANTRY_POST")part=18;
                    else if(name=="KAZE_START_GANTRY_BEAM")part=19;
                    else if(name=="KAZE_GRASS_TERRAIN"||name=="KAZE_ART_MAINLAND_GRASS_SLOPES"||name=="KAZE_MAINLAND_GROUND")part=20;
                    else if(name.starts_with("KAZE_LANDSCAPE_TREE"))part=21;
                    if(part)b.slot=Kaze+part;
                }
                else if(nightAsphalt||name=="APEX_ROAD_RENEWAL"||name=="PIT_CLOCKWISE_ASPHALT")b.material(Asphalt,2.65f,6);
                else if(name.find("GRASS")!=std::string::npos||name=="Terrain")b.material(Grass,1.95f,4);
                else if(name.find("KERB")!=std::string::npos)b.material(Kerb,1.13f,2);
                else if(name=="COURSE_SAND_RUNOFF_SURFACE")b.material(Sand,2.f,4);
                else if(name=="SOIL_GRAVEL")b.material(Gravel,1.55f,3);
                else if(name=="APEX190_OPEN_SEA_WATER")b.material(Sea,1.5f,110);
                else if(name.find("MOUNTAIN")!=std::string::npos)b.material(Rock,2.1f,18);
                else if(name.find("CONCRETE")!=std::string::npos||name=="TERRACE")b.material(Concrete,1.26f,6);
                else if(name.find("CANOPY")!=std::string::npos)b.material(Canopy,2,10);
            }
            if(pitInk){
                if(recording)recording->material(0);
                sceneSurface(0);
                const float up[]={0,1,0};bgNormal3fv(up);
                // Join the straight wall-side stripe to both curved ramp edges.
                if(parkLine&&std::abs(t.vertices[0].x+14.09f)<.001f&&t.vertices[0].z==440){
                    if(t.vertices[1].z==440){
                        bgColor4f(.94f,.945f,.915f,1);
                        auto strip=[&](double x,double z,double u,double w){
                            const double y=t.vertices[0].y;
                            Vec a{x-.11,y,z},b{x+.11,y,z},c{u+.11,y,w},d{u-.11,y,w};
                            for(Vec p:{a,b,c,a,c,d})bgPoint(p);
                        };
                        strip(-16.727,440.23,-14,423);
                        strip(-14,423,-14,333);
                        strip(-14,333,-14.241,329.49);
                    }
                    continue;
                }
                for(auto v:t.vertices){
                    if(parkWord)parkPitPaint(v,name=="PIT IN");
                    if(parkLine){
                        // Stop transverse bars at the inside of the painted borders.
                        if(std::abs(v.z-315)<.18f&&(v.x==-26||v.x==-14))
                            v.x=v.x==-26?-27.56f:-16.06f;
                        if(std::abs(v.z-445)<.18f&&v.x==-16.5f)v.x=-17.04f;
                    }
                    if(std::min({v.r,v.g,v.b})>.70f)bgColor4f(.94f,.945f,.915f,v.a);
                    else bgColor4f(v.r,v.g,v.b,v.a);
                    bgVertex3f(v.x,v.y,v.z);
                }
                continue;
            }
            sceneSurface(material,nightAsphalt?8.f:surface.scale);
            float normal[]={float(fn.x),float(fn.y),float(fn.z)};bgNormal3fv(normal);
            double shade=1,grassShade=1;
            if(buildingTitlePit){
                auto anchor=titlePitWorld(race.track,{});auto road=race.track.at(titlePitAlong(race.track));Vec mid{};
                for(const auto&v:t.vertices)mid=mid+Vec{v.x,v.y,v.z}*(1./3);Vec d=mid-anchor;
                double x=d.x*std::cos(road.yaw)-d.z*std::sin(road.yaw),z=d.x*std::sin(road.yaw)+d.z*std::cos(road.yaw);
                bool surface=name.find("Ground")!=std::string::npos||name.find("GROUND")!=std::string::npos||name.find("TERRAIN")!=std::string::npos||name.find("ROAD")!=std::string::npos||name.find("SOIL")!=std::string::npos||name.find("RUNOFF")!=std::string::npos||name.find("LANE")!=std::string::npos;
                if(!titlePitAuthored(race.track)&&!surface&&x>-14&&x<-titlePitOffset(race.track)+4&&z>-32&&z<245&&mid.y<anchor.y+16)continue;
            }
            if(CheckpointFlags::animatedName(name)||name.starts_with("APEX_CHECK_FLAG_FRAME_"))continue;
            if(scene.kind==6&&(name=="GANTRY"||name=="GANTRY_STRIPE"))continue;
            if(scene.kind==0&&(ParkRides::animatedName(name)||(coasterRide.ready()&&CoasterRide::animatedName(name))))continue;
            if(scene.kind==2&&(name.rfind("VR_WHITE_GRID_",0)==0||name.rfind("APEX_START_GRID_",0)==0))continue;
            if(night){
                const bool indoorSeat=name.starts_with("KAZE_SEATS_")||name.starts_with("KAZE_GRANDSTAND_");
                const bool window=name.starts_with("KAZE_ART_WINDOWS_");
                const bool emitter=NightScenery::streetlight(name);
                const bool gantryLettering=name=="KAZE_GANTRY_NAME";
                const bool roof=name.starts_with("KAZE_ART_CITY_ROOF_");
                const bool waterfront=name.find("WATER")!=std::string::npos;
                const bool bridgeTower=name.starts_with("KAZE_SUSPENSION_TOWER_")||name.starts_with("KAZE_SUSPENSION_CAP_")||
                                       name.starts_with("KAZE_SUSPENSION_CROSSBEAM_")||name.starts_with("KAZE_SUSPENSION_FOUNDATION_");
                const bool bridgeDeck=name=="KAZE_SEA_BRIDGE_DECK"||name=="KAZE_BRIDGE_ABUTMENT"||
                                      name.starts_with("KAZE_SUSPENSION_ANCHOR_");
                const bool cable=name.starts_with("KAZE_SUSPENSION_MAIN_CABLE_");
                const bool hanger=name.starts_with("KAZE_SUSPENSION_HANGERS_");
                if(window){
                    // The source has one rectangular strip per floor and
                    // facade. Give it individual panes using its original axes.
                    const unsigned face=windowTriangles[t.object]++;
                    if(face%2)continue;
                    const auto& a=t.vertices[0];const auto& b=t.vertices[1];const auto& c=t.vertices[2];
                    const Vec origin{a.x,a.y,a.z},across{b.x-a.x,b.y-a.y,b.z-a.z},up{c.x-b.x,c.y-b.y,c.z-b.z};
                    // Cluster neighbouring offices and vary the palette by building.
                    const unsigned building=t.object*2654435761u;
                    const int panes=std::clamp(int(std::lround(length(across)/(1.58+.18*(building%4)))),2,17);
                    const unsigned floor=unsigned(std::round(origin.y/3.));
                    const unsigned occupancy=32+(building>>27);
                    for(int pane=0;pane<panes;pane++){
                        unsigned zone=building+floor*0x85ebca6bu+unsigned(pane/3)*0x9e3779b9u;
                        zone=(zone^(zone>>16))*0x7feb352du;
                        unsigned seed=zone+unsigned(pane)*0x85ebca6bu;
                        seed=(seed^(seed>>16))*0x846ca68bu;
                        bool lit=((zone>>26)+(seed>>26))/2<occupancy*3/4;
                        bool warm=(seed%11)<(building%3==0?4:9);
                        RGB tint=lit?(warm?RGB{1.f,.72f,.395f}:RGB{.69f,.82f,.96f}):RGB{.063f,.097f,.156f};
                        float strength=.56f+.44f*float((seed>>10)&255)/255;
                        const double margin=.055+.022*(building%4);
                        const double sill=.04+.18*((seed>>7)%3);
                        auto point=[&](float x,float y){
                            float k=strength*(.68f+.42f*y);
                            bgColor4f(tint.r*k,tint.g*k,tint.b*k,a.a);
                            bgTexCoord2f(x,y);
                            bgPoint(origin+across*((pane+margin+x*(1.-2*margin))/panes)+up*(sill+y*(.96-sill)));
                        };
                        point(0,0);point(1,0);point(1,1);
                        point(0,0);point(1,1);point(0,1);
                    }
                    continue;
                }
                for(const auto& p:t.vertices){
                    if(gantryLettering){
                        bgColor4f(.94f,.98f,1.f,p.a);
                    }else if(emitter){
                        bgColor4f(1.f,.85f,.59f,p.a);
                    }else if(bridgeTower){
                        const float height=float(softStep((p.y-9.)/67.));
                        const float face=float(.74+.26*clamp(.55+.45*fn.x-.37*fn.z,0,1));
                        bgColor4f(face*(.83f+.15f*height),face*(.54f+.25f*height),
                                  face*(.23f+.38f*height),p.a);
                    }else if(bridgeDeck){
                        const float wash=float(.65+.35*std::pow(std::cos((p.x-p.z)*.048),2));
                        const float top=fn.y>.65?.54f:1.f;
                        bgColor4f(.09f*wash*top,.25f*wash*top,.21f*wash*top,p.a);
                    }else if(cable||hanger){
                        if(cable)bgColor4f(.15f,.25f,.37f,p.a);
                        else bgColor4f(.27f,.32f,.39f,p.a);
                    }else{
                        const float light=nightScenery.illumination(p.x,p.y,p.z,nightRoad?NightScenery::roadReach:NightScenery::reach);
                        const float base=nightPaint?.47f:nightAsphalt?.26f:roof?.29f:waterfront?.21f:.22f;
                        const float warm=base+light*(nightPaint?.61f:nightAsphalt?1.12f:.62f);
                        const float blue=base+(nightRoad?.045f:.10f)+light*(nightPaint?.55f:nightAsphalt?.91f:.52f);
                        const float shade=indoorSeat?courseTex::hallLight(p.x,p.z):1.f;
                        bgColor4f(shade*std::min(1.f,p.r*warm),shade*std::min(1.f,p.g*(warm*.96f+.025f)),
                                  shade*std::min(1.f,p.b*blue),p.a);
                    }
                    if(nightAsphalt&&recording&&courseFX::program){
                        if(name=="APEX_ROAD_KAZE_MAIN")roadUV(p,true);
                        else bgTexCoord2f(0,0);
                    }
                    if(recording&&recording->slot==courseTex::Kaze+2){
                        roadUV(p,true);
                        recording->current.uv[1]=name=="KAZE_SAFETY_WALL"?p.y-wallFeet.at({p.x,p.z}):0.f;
                    }
                    float height=hanger?kazeBridge.hangerHeight(triangleIndex,p.y):p.y;
                    if(openBays&&name=="KAZE_CONTROL_TOWER")height=std::max(17.f,height);
                    bgVertex3f(p.x,height,p.z);
                }
                continue;
            }
            if(drawAuthoredRoadBands(scene,t))continue;
            bool pitRoad=name=="APEX199_PIT_ROAD"||name=="APEX199_PIT_WORK_APRON"||name=="RICH_PARK_PIT_LANE"||name=="PIT_CLOCKWISE_ASPHALT"||name=="APEX59_PIT_WORK_APRON"||name=="APEX196_PIT_ROAD"||name=="APEX196_PIT_WORK_APRON";
            bool pitArrow=name=="APEX199_PIT_WHITE_ARROWS"||name=="APEX59_PIT_ARROWS"||name=="RICH_PARK_PIT_LANE_ARROWS"||name=="APEX196_PIT_WHITE_ARROWS";
            // Same prelit section palette as buildGuardrail(); do not shade it twice.
            bool nativeSteelPalette=name=="APEX_VISIBLE_INNER_COURSE_WALL";
            // WHITE in a building name describes its material, not a road marking.
            bool whiteArchitecture=name.find("HOUSE")!=std::string::npos||name.find("BUILDING")!=std::string::npos||name.find("CASTLE")!=std::string::npos;
            if(!pitArrow&&!pitRoad&&!nativeSteelPalette&&!transparent&&name.find("ROAD")==std::string::npos&&name.find("GRID")==std::string::npos&&(name.find("WHITE")==std::string::npos||whiteArchitecture)&&name.find("WATER")==std::string::npos){
                // Shared sun direction; compile face lighting once, retaining base colours.
                const auto&a=t.vertices[0];const auto&b=t.vertices[1];const auto&c=t.vertices[2];
                double ux=b.x-a.x,uy=b.y-a.y,uz=b.z-a.z,vx=c.x-a.x,vy=c.y-a.y,vz=c.z-a.z;
                double nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx,norm=std::sqrt(nx*nx+ny*ny+nz*nz);
                bool facetedRock=name.find("MOUNTAIN")!=std::string::npos||name.find("MASSIF")!=std::string::npos||name.find("ROCK")!=std::string::npos||name.find("CANYON")!=std::string::npos||name.find("CLIFF")!=std::string::npos||name.find("HEADLAND")!=std::string::npos;
                if(norm>1e-10){shade=scenerySunShade({nx,ny,nz},facetedRock);
                    grassShade=beginnerGrassShade({nx,ny,nz});
                }
            }
            bool earthSurface=name.find("GROUND")!=std::string::npos||name=="Ground"||name=="Terrain"||name.find("TERRAIN")!=std::string::npos||name.find("LANDSCAPE")!=std::string::npos||name.find("SOIL")!=std::string::npos||name.find("RUNOFF")!=std::string::npos;
            bool rockSurface=name.find("MOUNTAIN")!=std::string::npos||name.find("MASSIF")!=std::string::npos||name.find("ROCK")!=std::string::npos||name.find("CANYON")!=std::string::npos||name.find("CLIFF")!=std::string::npos||name.find("HEADLAND")!=std::string::npos;
            bool broadTone=(earthSurface||rockSurface)&&!transparent&&name.find("ROAD")==std::string::npos&&name.find("WATER")==std::string::npos&&name.find("BARRIER")==std::string::npos&&name.find("GRID")==std::string::npos;
            Vec patchCenter{};if(broadTone)for(const auto&v:t.vertices)patchCenter=patchCenter+Vec{v.x,v.y,v.z}*(1./3);
            double patch=broadTone?sceneryEarthTone(patchCenter,rockSurface):1.;
            int cornerIndex=-1;
            for(auto v:t.vertices){
                ++cornerIndex;
                if(scene.kind==0&&name.starts_with("APEX_AUTHORED_GUARDRAIL_RAIL_")){
                    bool foot=postFeet.contains({v.x,v.y,v.z});
                    parkRailEnd(v,name);
                    if(foot)v.y=std::min(double(v.y),groundSurfaces[0].roadsideHeight({v.x,v.y,v.z},v.y)-.16);
                }
                // The Kaze rail extrusion supplies the posts above deck level.
                // Keep the original bridge supports below the deck.
                if(night&&recording&&courseFX::program&&name=="KAZE_ART_GUARDRAIL_SUPPORTS"&&
                   v.y==std::max({pa.y,pb.y,pc.y}))v.y-=1.04f;
                if(scene.kind==2&&name=="SUZUKA_RACE_RED_WHITE_KERBS"&&v.r>v.g*1.4f){
                    v.r=.13f;v.g=.29f;v.b=.64f;
                }
                if(stratifiedMountain){
                    const float rock=v.r;
                    {
                        v.r=.32f+.17f*rock;
                        v.g=.43f+.08f*rock;
                        v.b=.22f+.27f*rock;
                        if(authored.flags==deepForestMountainMaterial){
                            v.r=.19f+.34f*rock;
                            v.g=.31f+.22f*rock;
                            v.b=.17f+.34f*rock;
                        }
                    }
                }
                if(canyonUV){
                    if(canyonBake)bgTexCoord2f(v.r,v.g);
                    else bgTexCoord2f((v.r-.5f)*512,(v.g-.5f)*512);
                    constexpr std::array<RGB,9> palette={{{},{},{},{.89f,.73f,.45f},
                        {.91f,.88f,.81f},{.78f,.41f,.24f},{},{.48f,.35f,.24f},{.37f,.46f,.19f}}};
                    const auto base=palette[std::min<size_t>(canyonLayer,palette.size()-1)];
                    if(recording&&recording->slot)v.r=v.g=v.b=1.f;
                    else if(canyonBake)v.r=v.g=v.b=v.b;
                    else {v.r=base.r;v.g=base.g;v.b=base.b;}
                }
                if(monacoFacade){
                    v.r=v.g=v.b=v.b;
                }
                // Retain the verge mesh that closes the gap beside the road.
                // Replace its dark stripe with the same palette as the grass slope.
                if(beginnerOuterVerge||(beginnerCompactVerge&&v.g>v.r&&v.b<v.g*.20f)){
                    v.r=.316f;v.g=.499f;v.b=.148f;
                }
                bool earthColour=v.r>=v.g*.93f&&v.r>v.b*1.08f&&v.g>=v.b*.95f;
                bool stoneColour=rockSurface&&std::max({v.r,v.g,v.b})-std::min({v.r,v.g,v.b})<.18f;
                bool beginnerHillGrass=scene.kind==0&&(beginnerOuterVerge||beginnerCompactVerge||beginnerGrassSlope||name=="Terrain"||name=="APEX_RUNOFF_FOOTHILL_CONNECTION"||name=="VR_STYLE_MOUNTAINS_BEGINNER"||name=="VR_STYLE_MOUNTAIN_BASE_BEGINNER"||name=="APEX_MOUNTAIN_CONTINUOUS_FOOTHILLS"||name=="APEX_PIT_ENTRY_GRASS_TRANSITION"||name=="APEX_START_INNER_GRASS_SEAM_BASE")&&v.g>v.r*1.16f&&v.g>v.b*1.12f;
                double grassPatch=beginnerHillGrass&&broadTone?1.+(patch-1.)*.625:1.;
                double tone=(beginnerHillGrass?grassShade*grassPatch:shade)*((earthColour||stoneColour)?patch:1.);
                bool whiteWall=whiteArchitecture&&std::min({v.r,v.g,v.b})>.7f&&std::max({v.r,v.g,v.b})-std::min({v.r,v.g,v.b})<.15f;
                bool tunnelSurfaceObject=scene.kind==1&&(name=="RICH_DESERT_TUNNEL_BORE"||name=="Ground");
                if(parkSlot>=0){
                    const double facing=fn.x*courseSun.x+fn.y*courseSun.y+fn.z*courseSun.z;
                    parkTextureColor(v,parkSlot,.80+.20*std::max(0.,facing),parkAtlas);
                }
                else if(name.rfind("APEX_START_HEADER_TEXT_",0)==0)bgColor4f(.025f,.055f,.085f,v.a);
                else if(polished){
                    double facing=fn.x*courseSun.x+fn.y*courseSun.y+fn.z*courseSun.z;
                    int type=(surface.flags>>1)&7;double illumination=type==6?1.:type==2?.92:.48+.48*std::max(0.,facing)+.05*std::min(0.,facing);
                    if(surface.flags==0x53000040u||surface.flags==course3PhotoAsphalt||surface.flags==course3PitPavement)illumination=1.;
                    if(beginnerHillGrass&&type!=6&&type!=2)
                        illumination=beginnerGrassShade(fn,{courseSun.x,courseSun.y,courseSun.z})*grassPatch;
                    illumination*=std::exp2(scene.look.exposure*.30);
                    auto channel=[&](float c,int i){return float(whiteWallLitChannel(c,illumination*(.85+.15*scene.look.diffuse[i])));};
                    bgColor4f(channel(v.r,0),channel(v.g,1),channel(v.b,2),v.a);
                }
                else if(tunnelSurfaceObject){
                    std::array<float,3> key{{v.x,v.y,v.z}};auto it=tunnelCache.find(key);
                    if(it==tunnelCache.end())it=tunnelCache.emplace(key,tunnelWorldLighting(race.track,{v.x,v.y,v.z})).first;
                    auto lit=tunnelSurface({std::min(1.,v.r*tone),std::min(1.,v.g*tone),std::min(1.,v.b*tone)},it->second);
                    bgColor4f(float(lit[0]),float(lit[1]),float(lit[2]),v.a);
                }
                else if(whiteWall)bgColor4f(float(whiteWallLitChannel(v.r,tone)),float(whiteWallLitChannel(v.g,tone)),float(whiteWallLitChannel(v.b,tone)),v.a);
                else bgColor4f(float(std::min(1.,v.r*tone)),float(std::min(1.,v.g*tone)),float(std::min(1.,v.b*tone)),v.a);
                if(recording&&courseFX::program&&(scene.kind==0||scene.kind==6)){
                    int slot=recording->slot;
                    if(slot==courseTex::PitStructure)bgTexCoord2f(name=="APEX59_STAND_ROOF"||name=="APEX59_PIT_GARAGE_ROOF"?1.f:name=="APEX59_PIT_GARAGE_SLAB"?2.f:0.f,name=="APEX59_PIT_WALL"?1.f:0.f);
                    if(slot==courseTex::Pier)bgTexCoord2f(name.ends_with("_SIGN")?2:name.ends_with("_FRAME")?1:0,0);
                    if(slot==courseTex::Tent)bgTexCoord2f(name=="PARK_CIRCUS_LEVEL_FLOOR"?1:0,0);
                    if(slot==courseTex::Pond&&scene.kind==6)bgTexCoord2f(.5,.5);
                    else if(slot==courseTex::Pond)bgTexCoord2f((v.x+243.55)/102.14,(v.z-88.22)/84.66);
                    if(scene.kind==0&&slot==courseTex::Asphalt)bgTexCoord2f(0,0);
                    if(scene.kind==0&&(slot==courseTex::Verge||slot==courseTex::Gravel)){
                        auto gap=projectRoad(v,false).second;
                        float distance=slot==courseTex::Gravel||beginnerOuterVerge||beginnerCompactVerge||beginnerGrassSlope
                            ?edgeDistance(v):4.f;
                        // Shared distance also covers the outer grass bank and runoff ends.
                        bgTexCoord2f(distance,gap);
                    }else if(slot==courseTex::Kerb)roadUV(v,false);
                    if(slot==courseTex::Asphalt&&scene.kind==6)roadUV(v,true);
                    if(scene.kind==6&&(slot==courseTex::Gravel||slot==courseTex::Grass)){
                        auto it=gravelEnds.find({v.x,v.y,v.z});
                        bgTexCoord2f(it!=gravelEnds.end()&&it->second?0.f:5.f,5.f);
                    }
                    if(scene.kind==6&&slot==courseTex::Canopy){
                        // Each bay is two triangles with a shared diagonal.
                        bool second=triangleIndex>0&&scene.triangles[triangleIndex-1].object==t.object;
                        if(second){
                            const auto& prev=scene.triangles[triangleIndex-1].vertices;
                            second=prev[0].x==pa.x&&prev[0].z==pa.z&&prev[2].x==pb.x&&prev[2].z==pb.z;
                        }
                        float u=second?float(cornerIndex==1):float(cornerIndex!=0);
                        float depth=second?float(cornerIndex!=0):float(cornerIndex==2);
                        bgTexCoord2f(u,depth+(name=="PEARL_CANOPY"?2.f:0.f));
                    }
                    if(slot==courseTex::Renewal+2||slot==courseTex::Renewal+3){
                        roadUV(v,true);
                        auto& uv=recording->current.uv;
                        if(slot==courseTex::Renewal+2)uv[1]=v.y-track.at(uv[0]).p.y;
                        else{
                            auto lower=[&](auto& q){return q.x==pc.x&&q.z==pc.z&&q.y<pc.y;};
                            uv[1]=lower(pb)?float(cornerIndex==2):lower(pa)?float(cornerIndex!=0):2.f;
                        }
                    }
                }
                if(recording&&scene.kind==1&&name=="RICH_DESERT_TUNNEL_BORE"){
                    Vec uvw;tunnelWorldLighting(track,{v.x,v.y,v.z},&uvw);
                    bgTexCoord2f(uvw.x,uvw.y);
                }
                bgVertex3d(v.x,scene.kind==4?kazeBridge.hangerHeight(triangleIndex,v.y):v.y,v.z);
            }
        }
        if(recording&&pass==0&&!(scene.kind==0&&courseTex::parkTrees.ready())){
            const auto& trees=courseTex::foliage[scene.kind];
            for(size_t slot=0;slot<trees.names.size()&&slot<13;slot++){
                if(!courseTex::id[courseTex::Foliage+slot])continue;
                recording->material(courseTex::Foliage+slot);
                for(const auto&t:trees.triangles)if(t.object==slot){
                    for(const auto&p:t.vertices){
                        bgColor4f(1,1,1,1);bgTexCoord2f(p.r,p.g);bgVertex3f(p.x,p.y,p.z);
                    }
                }
            }
        }
        if(recording){
            if(tower&&pass==0)towerFittings();
            recording->pass=-1;
            recording->count[pass]=recording->data.size()-recording->start[pass];
            if(pass==0){
                recording->groupOpaque();
                if(scene.kind==0&&courseTex::parkTrees.ready())recording->treeDraw.build(recording->data);
            }
        }else glEnd();
        if(transparent){glDisable(GL_BLEND);glDepthMask(GL_TRUE);}
    }
    sceneSurface(0);glPopAttrib();glShadeModel(GL_FLAT);
    if(scene.kind==4)drawKazeBridgeFittings(night);
}
void drawCheckpointFlags(Vec eye,Vec target){
    const Vec view=target-eye;
    auto depth=[&](Vec d){return d.x*view.x+d.y*view.y+d.z*view.z;};
    const double backLimit=-26.*std::sqrt(depth(view));
    glPushAttrib(GL_ENABLE_BIT|GL_LIGHTING_BIT|GL_POLYGON_BIT);glDisable(GL_LIGHTING);glFrontFace(GL_CCW);glCullFace(GL_BACK);
    for(const auto&part:checkpointFlags.parts){
        if(part.canvas&&depth(part.center-eye)<backLimit)continue;
        if(part.lettering)glEnable(GL_CULL_FACE);else glDisable(GL_CULL_FACE);
        glBegin(GL_TRIANGLES);
        for(const auto&t:part.support)for(auto v:t.vertices){glColor3f(v.r,v.g,v.b);glVertex3f(v.x,v.y,v.z);}
        for(const auto&t:part.triangles)for(const auto&v:t.vertices){auto p=checkpointFlags.transformed(part,v,parkRideTime);glColor3f(p.r,p.g,p.b);glVertex3f(p.x,p.y,p.z);}glEnd();
    }
    glPopAttrib();
}
// One world-space pose per render, shared by all views and the moving
// shadow map. Near and distant views can request different wheel meshes.
struct RideFrame {
    struct Face {
        std::array<SceneVertex,3> vertices;
        std::array<float,3> normal;
        double shade;
        int slot;
        uint32_t surface;
        bool textured,hasNormal;
    };
    struct Wheel {std::vector<Face> faces[2];bool ready=false;};
    Wheel wheels[2];
    std::vector<SceneVertex> coaster;
    bool coasterReady=false;
    void invalidate(){for(auto&w:wheels)w.ready=false;coasterReady=false;}
    void prepareWheel(bool distant){
        auto&wheel=wheels[distant];
        for(auto&faces:wheel.faces)faces.clear();
        const auto&scene=courseScenes[0];
        const auto sun=courseSunDirection(scene);
        const auto rotation=parkRides.rotation(parkRideTime);
        for(const auto&part:parkRides.parts)for(const auto&t:parkRides.geometry(part,distant)){
            bool alpha=false;for(const auto&v:t.vertices)alpha|=v.a<.999f;
            auto&face=wheel.faces[alpha].emplace_back();
            auto&vertices=face.vertices;
            for(int i=0;i<3;i++)vertices[i]=parkRides.transformed(part,t.vertices[i],rotation);
            const auto&a=vertices[0];const auto&b=vertices[1];const auto&c=vertices[2];
            Vec u{b.x-a.x,b.y-a.y,b.z-a.z},v{c.x-a.x,c.y-a.y,c.z-a.z};
            const Vec normal{u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};
            const int slot=parkTextureSlot(0,scene.names[t.object]);
            const bool textured=slot>=0&&slot<7&&courseTex::id[courseTex::Castle+slot];
            const bool brass=polishedCourseMaterials&&scene.names[t.object].ends_with("_GOLD");
            const bool enamel=polishedCourseMaterials&&(scene.names[t.object].ends_with("_IVORY_PAINT")||
                                                       scene.names[t.object].ends_with("_ROYAL_BLUE"));
            face.slot=slot;face.textured=textured;
            face.surface=textured?0xc020u+0x10u*uint32_t(slot):brass?0x41030000u:enamel?0x410f0000u:0;
            const double normalLength=length(normal);
            face.hasNormal=(brass||textured||enamel)&&normalLength>1.e-8;
            if(face.hasNormal){
                const auto n=normal*(1./normalLength);
                face.normal={float(n.x),float(n.y),float(n.z)};
            }
            const double facing=normalLength>1e-12?(normal.x*sun.x+normal.y*sun.y+normal.z*sun.z)/normalLength:0;
            face.shade=slot>=0?.80+.20*std::max(0.,facing):scenerySunShade(normal);
        }
        wheel.ready=true;
    }
    void prepareCoaster(){
        coaster.clear();
        for(const auto&car:coasterRide.cars){
            const auto frame=coasterRide.pose(parkRideTime,car.car);
            for(const auto&t:car.local){
                std::array<SceneVertex,3> p;
                for(int i=0;i<3;i++)p[i]=CoasterRide::transform(t.vertices[i],frame);
                Vec a{p[1].x-p[0].x,p[1].y-p[0].y,p[1].z-p[0].z},b{p[2].x-p[0].x,p[2].y-p[0].y,p[2].z-p[0].z};
                const double shade=scenerySunShade(CoasterRide::cross(a,b));
                for(const auto&v:p)coaster.push_back({v.x,v.y,v.z,float(v.r*shade),float(v.g*shade),float(v.b*shade),v.a});
            }
        }
        coasterReady=true;
    }
};
RideFrame rideFrame;
void drawParkRides(Vec eye){
    if(forceProceduralScene||race.track.kind!=0||parkRides.parts.empty())return;
    glShadeModel(GL_FLAT);
    const auto& hub=parkRides.hub;
    const bool distant=length(eye-Vec{hub[0],hub[1],hub[2]})>170.;
    const auto&wheel=rideFrame.wheels[distant];
    if(!wheel.ready)rideFrame.prepareWheel(distant);
    for(int transparent=0;transparent<2;transparent++){
        if(transparent){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);}
        glBegin(GL_TRIANGLES);
        int active=-1;
        for(const auto&face:wheel.faces[transparent]){
            int next=face.textured?face.slot:-1;
            if(active!=next){
                glEnd();active=next;
                if(next<0)glDisable(GL_TEXTURE_2D);
                else{glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,courseTex::id[courseTex::Castle+next]);}
                glBegin(GL_TRIANGLES);
            }
            sceneSurface(face.surface);
            if(face.hasNormal)glNormal3fv(face.normal.data());
            for(const auto&p:face.vertices){
                if(face.slot>=0)parkTextureColor(p,face.slot,face.shade,face.textured);
                else glColor4f(float(p.r*face.shade),float(p.g*face.shade),float(p.b*face.shade),p.a);
                glVertex3d(p.x,p.y,p.z);
            }
        }
        glEnd();glDisable(GL_TEXTURE_2D);if(transparent){glDisable(GL_BLEND);glDepthMask(GL_TRUE);}
    }
    sceneSurface(0);
}
void drawCoasterCars(){
    if(forceProceduralScene||race.track.kind!=0||!coasterRide.ready())return;
    if(!rideFrame.coasterReady)rideFrame.prepareCoaster();
    glPushAttrib(GL_ENABLE_BIT);glDisable(GL_LIGHTING);glBegin(GL_TRIANGLES);
    for(const auto&v:rideFrame.coaster){glColor4f(v.r,v.g,v.b,v.a);glVertex3d(v.x,v.y,v.z);}
    glEnd();glPopAttrib();
}
void buildRunoffFallback(){
    const auto&t=race.track;
    for(size_t i=0;i<t.points.size();i++)for(int side:{-1,1}){
        double s=i*t.step,extra=t.runoffExtra(s,side),next=t.runoffExtra(s+t.step,side);if(std::max(extra,next)<=.05)continue;
        double a=t.widthAt(s)/2,b=t.widthAt(s+t.step)/2;
        quad(t.position(s,side*(a+1.6))+Vec{0,.055,0},t.position(s+t.step,side*(b+1.6))+Vec{0,.055,0},t.position(s+t.step,side*(b+7.8+next))+Vec{0,.055,0},t.position(s,side*(a+7.8+extra))+Vec{0,.055,0},t.kind==0&&!t.tyreCushion(s,side)?RGB{.20f,.36f,.11f}:RGB{.67f,.49f,.30f});
        int count=int(std::ceil(t.step/1.15));
        for(int j=0;j<count;j++){
            double at=s+(j+.5)*t.step/count;if(!t.tyreCushion(at,side))continue;
            Vec center=t.position(at,side*(t.boundaryEdge(at,side)+.5))+Vec{0,.055,0};
            RGB paint=int(at/7)%3==0?RGB{.09f,.10f,.11f}:int(at/7)%2?RGB{.68f,.09f,.055f}:RGB{.86f,.85f,.78f};
            auto vertex=[&](int radial,int tube,int layer){double p=radial*2*apex::pi/8,q=tube*2*apex::pi/4,r=.35+.15*std::cos(q);return center+Vec{r*std::cos(p),.16+layer*.28+.13*std::sin(q),r*std::sin(p)};};
            for(int layer=0;layer<3;layer++)for(int r=0;r<8;r++)for(int q=0;q<4;q++)quad(vertex(r,q,layer),vertex(r+1,q,layer),vertex(r+1,q+1,layer),vertex(r,q+1,layer),paint);
        }
    }
}
// Same rubber overlay on generated roads and Blender roads, including Suzuka.
// Compiled with the course; no additional per-frame geometry generation.
void buildRoadWear(){
    const auto&t=race.track;
    glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_POLYGON_BIT|GL_LIGHTING_BIT);
    glDisable(GL_LIGHTING);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);
    glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(-2,-2);glShadeModel(GL_SMOOTH);if(recording)recording->start[4]=recording->data.size();else glBegin(GL_TRIANGLES);
    for(size_t i=0;i<t.points.size();i++)for(int trace=0;trace<6;trace++){
        double s=i*t.step;auto a=roadWear(t,s,trace),b=roadWear(t,s+t.step,trace);
        auto vertex=[&](double along,RoadWear mark,double edge){bgColor4f(.025,.028,.030,mark.opacity*(std::abs(edge)<.5?1:0));bgPoint(t.position(along,mark.lateral+edge*mark.halfWidth)+Vec{0,.025,0});};
        for(int half=0;half<2;half++){
            double lo=half-1,hi=half;
            vertex(s,a,lo);vertex(s+t.step,b,lo);vertex(s+t.step,b,hi);
            vertex(s,a,lo);vertex(s+t.step,b,hi);vertex(s,a,hi);
        }
    }
    if(recording)recording->count[4]=recording->data.size()-recording->start[4];else glEnd();glPopAttrib();
}
void buildStartGrid(){
    apex_scene_capture::group("APEX_START_GRID_NATIVE");
    glPushAttrib(GL_ENABLE_BIT|GL_POLYGON_BIT);glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(-2,-2);
    for(int slot=0;slot<16;slot++)for(int part=0;part<3;part++){auto p=race.gridMark(slot,part);quad(p[0],p[1],p[2],p[3],{.96f,.96f,.94f});}
    glPopAttrib();
}
void buildDrivingAssists(){
    AssistVehicleModel::get(0); // Fixed baseline for authored AI corner envelopes, independent of selected player car.
    for(int player=0;player<race.players;player++)playerDrivingAssists[player].build(race.track,race.cars[player].kind);
}
void buildBoundarySafety(bool distanceDetail){
    if(forceProceduralScene||!boundarySafetyVisible)return;
    auto&mesh=courseBoundarySafety[race.track.kind];
    glPushAttrib(GL_ENABLE_BIT|GL_LIGHTING_BIT|GL_POLYGON_BIT);glDisable(GL_LIGHTING);glDisable(GL_CULL_FACE);glShadeModel(GL_FLAT);
    apex_scene_capture::group("APEX_BOUNDARY_SAFETY_GUARDS");
    auto emit=[](const SceneTriangle& t){
        const auto& a=t.vertices[0];const auto& b=t.vertices[1];const auto& c=t.vertices[2];
        Vec normal=CourseBoundarySafety::cross({b.x-a.x,b.y-a.y,b.z-a.z},{c.x-a.x,c.y-a.y,c.z-a.z});
        double shade=scenerySunShade(normal);
        for(const auto& p:t.vertices){bgColor4f(p.r*shade,p.g*shade,p.b*shade,1);bgVertex3f(p.x,p.y,p.z);}
    };
    const bool separateNear=false;
    (void)distanceDetail;
    if(recording)recording->start[3]=recording->data.size();
    for(int style=0;style<4;style++){
        sceneSurface(style>=CourseBoundarySafety::Concrete?((1u<<1)|(235u<<16)):((5u<<1)|(195u<<16)|(150u<<24)));
        if(style==CourseBoundarySafety::Tyres&&race.track.kind==1)sceneSurface(0x42100000u);
        if(!recording)glBegin(GL_TRIANGLES);
        auto near=mesh.nearTriangles.begin();
        for(size_t i=0;i<mesh.triangles.size();++i){
            if(!(i%32768)&&audioPump)audioPump();
            const auto& t=mesh.triangles[i];
            if(separateNear&&near!=mesh.nearTriangles.end()&&i==*near){++near;continue;}
            if(t.object!=uint32_t(style))continue;
            if(recording&&courseFX::program&&style==CourseBoundarySafety::Tyres&&race.track.kind==1){
                const auto& v=t.vertices;
                auto point=[&](int k){return Vec{v[k].x,v[k].y,v[k].z};};
                bgColor4f(v[0].r,v[0].g,v[0].b,1);
                tyreTriangle(recording->desertTyreVertices/3%48,point(0),point(1),point(2));
                recording->desertTyreVertices+=3;
            }else emit(t);
        }
        if(!recording)glEnd();
    }
    if(recording)recording->count[3]=recording->data.size()-recording->start[3];
    sceneSurface(0);glPopAttrib();
}
// Authoring already leaves the pit approach clear on these courses.
bool titlePitNeedsAlternateCourse(){
    return !titlePitAuthored(race.track);
}
void prepareCoursePresentation(){
    rideFrame.invalidate();
    const auto&look=courseScenes[race.track.kind].look;
    daylightDirection=courseSunDirection(courseScenes[race.track.kind]);
    daylightDiffuse=look.ready()?std::array<float,4>{{look.diffuse[0]*.86f,look.diffuse[1]*.86f,look.diffuse[2]*.86f,1}}:std::array<float,4>{{.86f,.82f,.74f,1}};
    if(const auto* environment=courseEnvironment(race.track.kind))daylightDiffuse=environment->diffuse;
    parkRides.prepare(courseScenes[race.track.kind]);coasterRide.prepare(courseScenes[race.track.kind]);checkpointFlags.prepare(courseScenes[race.track.kind],race.track);
}

void buildCourse(bool pitView=false,bool titleOnly=false){
    if(audioPump)audioPump();
    prepareCoursePresentation();
    if(audioPump)audioPump();
    buildingTitlePit=pitView;
    if(!titleOnly)buildDrivingAssists();
    if(boundarySafetyRevision[race.track.kind]!=coursePreviewRevision){courseBoundarySafety[race.track.kind].prepare(race.track,courseScenes[race.track.kind],groundSurfaces[race.track.kind]);boundarySafetyRevision[race.track.kind]=coursePreviewRevision;}
    if(!pitView&&titlePitCourseList){glDeleteLists(titlePitCourseList,1);titlePitCourseList=0;}
    if(!pitView){
        if(tunnelFixtureList)glDeleteLists(tunnelFixtureList,1);
        tunnelFixtureList=0;
        if(race.track.kind==1&&courseScenes[1].present&&!forceProceduralScene){
            tunnelFixtureList=glGenLists(1);
            if(tunnelFixtureList){glNewList(tunnelFixtureList,GL_COMPILE);buildTunnelFixtures();glEndList();}
        }
    }
    GLuint&targetList=pitView?titlePitCourseList:courseList;
    bool custom=courseScenes[race.track.kind].present&&!forceProceduralScene;
    bool authoredBeginnerRoadStyle=custom&&race.track.kind==0&&(std::find(courseScenes[0].names.begin(),courseScenes[0].names.end(),"APEX183_WHITE_CENTRE_DIVIDER")!=courseScenes[0].names.end()||std::find(courseScenes[0].names.begin(),courseScenes[0].names.end(),"APEX_FIA_WHITE_TRACK_EDGE")!=courseScenes[0].names.end());
    const auto& courseLook=courseScenes[race.track.kind].look;
    const bool weatheredRoad=authoredBeginnerRoadStyle&&polishedCourseMaterials&&
        std::any_of(courseLook.materials.begin(),courseLook.materials.end(),
                    [](const auto& material){return material.flags==weatheredBeginnerAsphalt;});
    bool connectedIntermediatePitExit=custom&&race.track.kind==1&&std::find(courseScenes[1].names.begin(),courseScenes[1].names.end(),"APEX_PIT_DESIGN_EXIT_OUTER_EDGE")!=courseScenes[1].names.end();
    auto& bg=backgrounds[pitView];bg.clear();
    if(targetList)glDeleteLists(targetList,1);
    buildingScene=true;targetList=glGenLists(1);
    glNewList(targetList,GL_COMPILE);
    apex_scene_capture::group("Ground");if(!custom)quad({-2500,-18,-2500},{-2500,-18,2500},{2500,-18,2500},{2500,-18,-2500},{.64f,.52f,.30f});
    if(custom&&courseScenes[race.track.kind].includesRoad()){
        if(bg.init())recording=&bg;
        drawAuthoredBackground(courseScenes[race.track.kind],race.track);buildBoundarySafety(true);recording=nullptr;if(race.track.kind!=4){buildStartGrid();if(bg.gen&&bg.bind&&bg.remove&&bg.upload)recording=&bg;buildRoadWear();recording=nullptr;}glEndList();buildingScene=false;buildingTitlePit=false;return;
    }
    Terrain terrain(race.track);
    double minX=0,maxX=0,minZ=0,maxZ=0;
    for(auto&p:race.track.points){minX=std::min(minX,p.p.x);maxX=std::max(maxX,p.p.x);minZ=std::min(minZ,p.p.z);maxZ=std::max(maxZ,p.p.z);}
    minX-=340;maxX+=340;minZ-=340;maxZ+=340;
    const double cell=12;int nx=int(std::ceil((maxX-minX)/cell))+1,nz=int(std::ceil((maxZ-minZ)/cell))+1;
    std::vector<TerrainSample> land(size_t(nx)*nz);
    if(!custom)for(int z=0;z<nz;z++)for(int x=0;x<nx;x++)land[z*nx+x]=terrain.meshSample(minX+x*cell,minZ+z*cell,cell);
    auto landVertex=[&](const TerrainSample&p,double shade){auto c=terrain.color(p);color({float(c[0]*shade),float(c[1]*shade),float(c[2]*shade)});v(p.p);};
    auto landTriangle=[&](const TerrainSample&a,const TerrainSample&b,const TerrainSample&c){
        Vec u=b.p-a.p,w=c.p-a.p,normal{u.y*w.z-u.z*w.y,u.z*w.x-u.x*w.z,u.x*w.y-u.y*w.x};
        double shade=clamp(.78+.22*std::abs(normal.y)/std::max(.001,length(normal))+.08*normal.x/std::max(.001,length(normal)),.65,1.06);
        landVertex(a,shade);landVertex(b,shade);landVertex(c,shade);
    };
    if(custom){if(bg.init())recording=&bg;drawAuthoredBackground(courseScenes[race.track.kind],race.track);buildBoundarySafety(true);recording=nullptr;}
    if(!custom){apex_scene_capture::group("Terrain");glShadeModel(GL_SMOOTH);glBegin(GL_TRIANGLES);
    for(int z=0;z<nz-1;z++)for(int x=0;x<nx-1;x++){
        auto&a=land[z*nx+x];auto&b=land[z*nx+x+1];auto&c=land[(z+1)*nx+x+1];auto&d=land[(z+1)*nx+x];
        landTriangle(a,b,c);landTriangle(a,c,d);
    }
    glEnd();glShadeModel(GL_FLAT);
    // A modest scenery increase: faceted mountain skyline, layered woods and rocks.
    // These meshes are compiled once with the course, not rebuilt per frame.
    for(int i=0;i<(race.track.kind==0?0:28);i++){
        apex_scene_capture::group("Mountain",true);Vec mountain=terrain.skyline(i);
        glPushMatrix();glTranslated(mountain.x,mountain.y,mountain.z);
        cone(130+(i*23)%85,0,135+(i*37)%125,i%3==0?RGB{.39f,.47f,.51f}:RGB{.33f,.43f,.37f},7);glPopMatrix();
    }
    } // procedural background terrain / mountains
    int n=int(race.track.points.size());double step=race.track.step;
    auto plantedTree=[&](Vec p,double scale,int seed){
        if(race.track.kind==2)for(int j=0;j<n;j++){
            Vec a=race.track.points[j].p,b=race.track.points[(j+1)%n].p;double dx=b.x-a.x,dz=b.z-a.z;
            double t=clamp(((p.x-a.x)*dx+(p.z-a.z)*dz)/(dx*dx+dz*dz),0,1);
            if(std::hypot(p.x-a.x-dx*t,p.z-a.z-dz*t)<17+scale*.3)return;
        }
        tree(p,scale,seed);
    };
    const auto& scenery=courseScenes[race.track.kind];
    const bool authoredDesertVerge=custom&&race.track.kind==1&&
        std::find(scenery.names.begin(),scenery.names.end(),"APEX_COURSE2_BANKED_PREVIEW_EDGES")!=scenery.names.end();
    const bool canyonRoadBake=race.track.kind==1&&courseTex::id[courseTex::Desert+10];
    for(int i=0;i<n;i++){
        if(!(i%128)&&audioPump)audioPump();
        apex_scene_capture::group("ROAD");double s=i*step,desert=terrain.desertAt(s);
        auto point=[&](double along,double lateral,double lift=0){Vec p=race.track.position(along,lateral*race.track.widthAt(along)/14);p.y+=lift;return p;};
        // Flat verge over the continuous heightfield; colors blend over ~350 m.
        if(!race.track.bridge(s)){
        // Do not place a wide, differently triangulated grass quad beneath
        // the asphalt: on a twisted slope it can poke through the road bands.
        // Authored roadside support uses the saved terrain/verge mesh. The old
        // extended-bank sheet otherwise floats above it on banked corners.
        if(!authoredDesertVerge&&(!custom||!groundSurfaces[race.track.kind].authoredRoadsideSupport())){
        if(custom&&race.track.kind==1){
            if(courseScenes[1].look.ready())sceneSurface((7u<<1)|(4u<<4)|(250u<<16),12);
            glShadeModel(GL_SMOOTH);glBegin(GL_TRIANGLES);
            for(int side:{-1,1}){
                const auto&ground=groundSurfaces[1];
                auto shade=[&](double along){
                    auto p=point(along,side*8.8);
                    return terrain.color(terrain.sample(p.x,p.z));
                };
                auto first=shade(s),last=shade(s+step);
                constexpr int alongCells=2,acrossCells=4;
                std::array<std::array<Vec,acrossCells+1>,alongCells+1> positions;
                for(int a=0;a<=alongCells;a++)for(int b=0;b<=acrossCells;b++)
                    positions[a][b]=ground.desertVergePoint(race.track,s+step*a/alongCells,side,double(b)/acrossCells);
                auto emit=[&](int a,int b){
                    double f=double(a)/alongCells,along=s+step*f;
                    Vec p=positions[a][b];
                    auto c=tunnelSurface({first[0]+(last[0]-first[0])*f,first[1]+(last[1]-first[1])*f,first[2]+(last[2]-first[2])*f},
                                          tunnelLighting(race.track.size,along,side*8.8,-.18));
                    color({float(c[0]),float(c[1]),float(c[2])});v(p);
                };
                for(int a=0;a<alongCells;a++)for(int b=0;b<acrossCells;b++){
                    emit(a,b);emit(a+1,b);emit(a+1,b+1);
                    emit(a,b);emit(a+1,b+1);emit(a,b+1);
                }
            }
            glEnd();glShadeModel(GL_FLAT);sceneSurface(0);
        }else{
        glShadeModel(race.track.kind<=1?GL_FLAT:GL_SMOOTH);glBegin(GL_TRIANGLES);
        auto vergePoint=[&](double along,double lateral){return point(along,lateral,-.18);};
        for(int side:{-1,1}){
            std::array<std::array<double,2>,6> coordinates{{{{s,side*7.7}},{{s+step,side*7.7}},{{s+step,side*17.0}},{{s,side*7.7}},{{s+step,side*17.0}},{{s,side*17.0}}}};
            for(int triangle=0;triangle<2;triangle++){
                Vec mid{};for(int k=0;k<3;k++){auto q=coordinates[triangle*3+k];mid=mid+vergePoint(q[0],q[1])*(1./3);}
                auto flat=terrain.grassFacetColor(mid);
                // Beginner1 uses broad continuous ground tones; fine random
                // per-triangle bands compete with the authored 30m relief.
                if(race.track.kind==0){flat=terrain.color(terrain.sample(mid.x,mid.z));flat[2]*=.85;}
                for(int k=0;k<3;k++){auto q=coordinates[triangle*3+k];Vec p=vergePoint(q[0],q[1]);
                    auto c=race.track.kind<=1?flat:terrain.color(terrain.sample(p.x,p.z));c=tunnelSurface(c,race.track.kind!=1?TunnelLight{}:tunnelLighting(race.track.size,q[0],q[1],-.18));color({float(c[0]),float(c[1]),float(c[2])});v(p);
                }
            }
        }
        glEnd();glShadeModel(GL_FLAT);sceneSurface(0);
        }
        }
        }else{
            for(int side:{-1,1})litRoadQuad(race.track,s,s+step,side*7.7,side*11,-.12,{.42f,.45f,.47f});
            litRoadQuad(race.track,s,s+step,-11,11,-1.2,{.23f,.27f,.29f});
            for(int side:{-1,1})quad(point(s,side*11,-.12),point(s+step,side*11,-.12),point(s+step,side*11,-1.2),point(s,side*11,-1.2),{.48f,.51f,.52f});
            if(i%5==0)for(int side:{-1,1}){
                Vec top=point(s,side*13,-1.2);auto base=terrain.sample(top.x,top.z);
                if(base.roadDistance>12&&top.y-base.p.y>2)box(top.x,base.p.y,top.z,1.4,top.y-base.p.y,1.4,{.49f,.51f,.52f});
            }
        }
        if(courseScenes[race.track.kind].look.ready()){
            const uint32_t roughness=race.track.kind==0?145u:230u;
            sceneSurface(weatheredRoad?0x41060000u:(2u<<1)|(6u<<4)|(roughness<<16),9);
        }
        GLuint pavement=canyonRoadBake?courseTex::id[courseTex::Desert+10]:courseTex::id[courseTex::Asphalt];
        if(pavement&&race.track.kind<=1){glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,pavement);}
        if(canyonRoadBake)sceneSurface(0x6a000084u);
        RGB asphalt=i%2?RGB{.39f,.40f,.41f}:RGB{.405f,.415f,.425f};
        if(race.track.kind<=1){
            asphalt=(i/3)%2?RGB{.395f,.405f,.415f}:RGB{.405f,.415f,.425f};
            if(race.track.kind==0&&courseScenes[0].look.ready())
                asphalt=(i/3)%2?RGB{.381f,.367f,.348f}:RGB{.391f,.377f,.358f};
            if(race.track.kind==1)
                asphalt=(i/3)%2?RGB{.385f,.358f,.325f}:RGB{.395f,.368f,.335f};
            if(weatheredRoad)asphalt=(i/3)%2?RGB{.375f,.373f,.363f}:RGB{.381f,.379f,.369f};
            if(courseFX::program&&bg.upload&&bg.gen&&bg.bind&&bg.remove&&
               (race.track.kind==0||(canyonRoadBake&&n==768))){
                bg.road(race.track,i,canyonRoadBake?RGB{1,1,1}:asphalt);
            }else{
            if(pavement)asphalt={1,1,1};
            for(int band=0;band<2;band++)litRoadQuad(race.track,s,s+step,-7+band*7,-7+(band+1)*7,
                                                    0,asphalt,i%2!=0,false,canyonRoadBake);
            }
        }else for(int band=0;band<4;band++)litRoadQuad(race.track,s,s+step,-7+band*3.5,-7+(band+1)*3.5,0,asphalt);
        glDisable(GL_TEXTURE_2D);sceneSurface(0);
        for(int side:{-1,1}){
            RGB curb=(i/2)%2?RGB{.96f,.94f,.86f}:RGB{.85f,.18f,.12f};
            if(!authoredBeginnerRoadStyle&&!((pitView||titlePitAuthored(race.track))&&side*titlePitOffset(race.track)>0&&titlePitRoadOpening(race.track,s))){
                if(custom&&race.track.kind==1){
                    if(courseTex::id[courseTex::Kerb]){
                        glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,courseTex::id[courseTex::Kerb]);
                    }
                    float dirt=.86f+.085f*std::sin(i*4.72f);
                    curb={curb.r*dirt+.052f,curb.g*dirt+.043f,curb.b*dirt+.028f};
                    litRoadQuad(race.track,s,s+step,side*7,side*7.59,.06,curb,false,true);
                    litRoadQuad(race.track,s,s+step,side*7.59,side*7.7,.06,curb,false,true);glDisable(GL_TEXTURE_2D);
                    sceneSurface(0);
                }else litRoadQuad(race.track,s,s+step,side*7,side*7.7,.02,curb);
            }
            // Pit openings remove physical curbs, not the course boundary paint.
            // The connected exit supplies its own outside boundary. Avoid a
            // second main-track edge crossing the pit merge corridor.
            double pitAlong=race.track.pitEntryAlong(s);
            bool pitMergeEdge=connectedIntermediatePitExit&&side>0&&pitAlong>=110&&pitAlong<=205;
            if(!authoredBeginnerRoadStyle&&!pitMergeEdge)litRoadQuad(race.track,s,s+step,side*6.72,side*6.85,.03,{.87f,.89f,.85f});
            if(trackGuardrailVisible(s,side,pitView)){
                buildGuardrail(s,step,side,i);
            }
        }
        if(!authoredBeginnerRoadStyle&&i%5<2)for(double lane:{-3.5,0.,3.5})litRoadQuad(race.track,s,s+step,lane-.06,lane+.06,.025,{.75f,.78f,.75f});
        auto planted=[&](double along,double lateral){Vec p=point(along,lateral);return terrain.sample(p.x,p.z).p;};
        if(!custom&&race.track.kind!=0&&i%4==0&&!race.track.tunnel(s)&&!race.track.bridge(s))for(int side:{-1,1}){
            double threshold=((i*73+(side+1)*19)%101)/100.0;
            if(threshold<(1-desert)*(1-desert)){
                plantedTree(planted(s,side*(19+(i*17)%32)),(9+(i%7))*(1-.25*desert),i);
                plantedTree(planted(s+2,side*(53+(i*7)%12)),12+(i%6),i+1);
            }
        }
        if(!custom&&i%24==0&&((i*31)%101)/100.0<desert){apex_scene_capture::group("DesertRock",true);Vec p=planted(s,38+(i%5)*4);glPushMatrix();glTranslated(p.x,p.y-.2,p.z);cone(12+i%14,0,8+i%12,{.64f,.43f,.23f});glPopMatrix();}
        if(!custom&&i%12==0&&((i*47)%101)/100.0<desert)for(int side:{-1,1}){
            apex_scene_capture::group("Rock",true);Vec p=planted(s,side*(18+(i*13)%16));glPushMatrix();glTranslated(p.x,p.y-.2,p.z);glRotated(i*17,0,1,0);
            cone(1.6+(i%4),0,1.8+(i%3),{.54f,.39f,.25f},5);glPopMatrix();
        }
    }
    if(custom)drawDesertRoadSand(race.track);
    if(!custom&&race.track.kind==1){
    buildLandmarks(terrain);
    if(!custom){apex_scene_capture::group("Runoff");buildRunoffFallback();}
    apex_scene_capture::group("MountainTunnel");buildMountainTunnel(terrain);
    // Original geometric geoglyph: a stylized bird and concentric spiral, not a copied image.
    apex_scene_capture::group("Geoglyph");auto anchor=race.track.at(race.track.size*.51);
    auto glyphVertex=[&](double x,double z){
        x-=70;double wx=anchor.p.x+std::cos(anchor.yaw)*x+std::sin(anchor.yaw)*z,wz=anchor.p.z-std::sin(anchor.yaw)*x+std::cos(anchor.yaw)*z;
        // Match the SAME triangle plane as the terrain mesh, not an elevated slab.
        double fx=(wx-minX)/cell,fz=(wz-minZ)/cell;int ix=int(std::floor(fx)),iz=int(std::floor(fz));double tx=fx-ix,tz=fz-iz;
        const auto&a=land[iz*nx+ix].p;const auto&b=land[iz*nx+ix+1].p;const auto&c=land[(iz+1)*nx+ix+1].p;const auto&d=land[(iz+1)*nx+ix].p;
        double h=tx>=tz?a.y*(1-tx)+b.y*(tx-tz)+c.y*tz:a.y*(1-tz)+c.y*tx+d.y*(tz-tx);
        v({wx,h+.07,wz});
    };
    color({.95f,.84f,.57f});glLineWidth(3);glBegin(GL_LINE_STRIP);
    for(int i=0;i<180;i++){double a=i*.12,r=2+i*.11;glyphVertex(19+r*std::cos(a),r*std::sin(a));}glEnd();
    std::vector<Vec> bird={{-28,0,24},{-10,0,9},{-17,0,34},{0,0,12},{17,0,34},{10,0,9},{28,0,24},{7,0,0},{4,0,-18},{12,0,-24},{0,0,-21},{-4,0,-18},{-7,0,0},{-28,0,24}};
    glBegin(GL_LINE_STRIP);for(size_t j=1;j<bird.size();j++)for(int k=0;k<=16;k++){Vec p=bird[j-1]*(1-k/16.0)+bird[j]*(k/16.0);glyphVertex(p.x*.65-20,p.z*.8);}glEnd();glLineWidth(1);
    } // Intermediate course scenery only.
    if(!custom&&race.track.kind==0){
        // Original stadium oval: wraparound stands, crowd blocks and roof.
        for(double s=0;s<race.track.size;s+=24){apex_scene_capture::group("StadiumStand",true);auto p=race.track.at(s);
            glPushMatrix();glTranslated(p.p.x,p.p.y,p.p.z);glRotated(p.yaw*180/apex::pi,0,1,0);
            glScaled(-1,1,1); // Outside is now negative lateral after reversing.
            for(int tier=0;tier<5;tier++){
                box(20+tier*2.8,0,0,3.1,1.3+tier*1.8,23,{.43f,.51f,.59f});
                for(int k=0;k<6;k++)box(20+tier*2.8,1.5+tier*1.8,-9+k*3.5,1.1,.85,1.25,paint[(int(s/24)+tier*3+k)%16]);
            }
            box(29,11,0,20,.7,24,{.78f,.83f,.81f});
            box(39,0,0,.7,11,.7,{.32f,.40f,.44f});
            if(int(s/24)%5==0){box(18,0,0,.5,17,.5,{.58f,.63f,.64f});box(18,16.5,0,3.6,.8,1.5,{1,.94f,.72f});}
            glPopMatrix();
        }
        for(int i=0;i<6;i++){
            double s=100+i*300;auto p=race.track.at(s);Vec at=race.track.position(s,-28);
            glPushMatrix();glTranslated(at.x,p.p.y,at.z);glRotated(p.yaw*180/apex::pi,0,1,0);glScaled(-1,1,1);neonBillboard();glPopMatrix();
        }
    }
    // Grandstands and pits, all generated meshes.
    if(!custom)for(int i=0;i<10;i++){
        apex_scene_capture::group("Grandstand",true);auto p=race.track.at(25+i*18);glPushMatrix();glTranslated(p.p.x,p.p.y,p.p.z);glRotated(p.yaw*180/apex::pi,0,1,0);
        if(race.track.kind==1){
            for(int tier=0;tier<4;tier++)box(-19-tier*2,0,0,3,1+tier*1.4,16,{.46f,.55f,.64f});
            for(int k=0;k<18;k++)box(-19-(k%4)*2,1.1+(k%4)*1.4,-6+(k/4)*2.7,.55,.8,.55,paint[(k+i)%16]);
        }
        apex_scene_capture::group("PitBuilding",true);box(22,0,0,13,5,17,{.80f,.84f,.81f});box(22,4.5,0,14,.7,18,{.05f,.35f,.42f});glPopMatrix();
    }
    apex_scene_capture::group("ROAD");
    // Authored white start paint replaces the fallback checker grid.
    bool authoredStartPaint=custom&&std::find(courseScenes[race.track.kind].names.begin(),courseScenes[race.track.kind].names.end(),"APEX_START_FINISH_WHITE_LINE")!=courseScenes[race.track.kind].names.end();
    if(!authoredStartPaint)for(int x=0;x<14;x++)for(int z=0;z<2;z++){double s=z*.9;quad(race.track.position(s,(x-7)*race.track.widthAt(s)/14)+Vec{0,.045,0},race.track.position(s+.9,(x-7)*race.track.widthAt(s+.9)/14)+Vec{0,.045,0},race.track.position(s+.9,(x-6)*race.track.widthAt(s+.9)/14)+Vec{0,.045,0},race.track.position(s,(x-6)*race.track.widthAt(s)/14)+Vec{0,.045,0},(x+z)%2?RGB{.95f,.95f,.9f}:RGB{.06f,.08f,.09f});}
    buildStartGrid();if(bg.gen&&bg.bind&&bg.remove&&bg.upload)recording=&bg;buildRoadWear();recording=nullptr;glEndList();
    apex_scene_capture::group("GATE_TEMPLATE");
    for(int gate=0;gate<4;gate++){
        if(gateLists[gate])glDeleteLists(gateLists[gate],1);
        gateLists[gate]=glGenLists(1);glNewList(gateLists[gate],GL_COMPILE);
        box(-10,0,0,.65,8,.65,{.12f,.18f,.23f});box(10,0,0,.65,8,.65,{.12f,.18f,.23f});box(0,7,0,21,1.2,.6,gate==0?RGB{.08f,.83f,.88f}:RGB{1,.62f,.12f});glEndList();
    }
    buildingScene=false;buildingTitlePit=false;
}
bool parkGateScene(){const auto&names=courseScenes[race.track.kind].names;return std::any_of(names.begin(),names.end(),[](const std::string&n){return n.rfind("C1_START_Wordmark",0)==0||n.rfind("RICH_PARK_START_GATE",0)==0||n.rfind("RICH_FOREST_START_GATE",0)==0;});}
void drawGates(){
    if(parkGateScene())return;
    if(courseScenes[race.track.kind].present&&courseScenes[race.track.kind].includesRoad()&&!forceProceduralScene)return;
    for(int gate=0;gate<race.gateSegments();gate++){
        double s=race.track.checkpointAlong(gate,race.gateSegments());
        auto p=race.track.at(s);glPushMatrix();glTranslated(p.p.x,p.p.y,p.p.z);glRotated(p.yaw*180/apex::pi,0,1,0);glCallList(gateLists[gate]);glPopMatrix();
    }
}
bool loadCarDamageMeshes(const std::filesystem::path& root,std::string& error){
    carDamageMeshes={};
    for(int kind=0;kind<carKindCount;kind++){
        auto file=root/("apex-damage-0"+std::to_string(kind+1)+".mesh");
        if(!std::filesystem::exists(file))continue;
        std::ifstream input(file,std::ios::binary);
        if(!carDamageMeshes[kind].read(input,modelMesh(kind))){
            error="Invalid damage model for "+file.filename().string();
            return false;
        }
    }
    return true;
}
// The authored black paint swatch is low-chroma, so the usual color
// test would treat it like the unpainted carbon and other dark parts.
static bool darkBodyPaint(int kind,const float* rgb){
    // Rosso wing lacquer, exported from linear (.006, .007, .009).
    if(kind==0)return std::abs(rgb[0]-.070165f)<.0001f&&
           std::abs(rgb[1]-.078468f)<.0001f&&std::abs(rgb[2]-.093202f)<.0001f;
    return kind==3&&std::abs(rgb[0]-.050709f)<.002f&&
           std::abs(rgb[1]-.061009f)<.002f&&std::abs(rgb[2]-.070165f)<.002f;
}
// Shared hub, drum and rim. The metal stays concentric even when rubber deforms.
static void drawTyreFace(const float* a,const float* b,float side,float r,float x){
    struct Ring { float size,depth,slope,tone; };
    constexpr Ring rings[]={
        {1,0,0,.12f}, {.81f,.008f,.05f,.15f}, {.61f,.034f,.26f,.085f},
        {.59f,.016f,.68f,.44f}, {.555f,.02f,-.65f,.31f},
        {.53f,.135f,-.86f,.065f}, {.46f,.112f,.42f,.24f},
        {.24f,.112f,0,.17f}, {.19f,.024f,.72f,.32f}, {0,.024f,0,.145f}
    };
    float faceFinish=11.f;
    auto emit=[&](const float* p,const Ring& ring){
        const float radius=std::hypot(p[1],p[2]);
        const float y=p[1]/radius,z=p[2]/radius;
        float n[]={side*std::sqrt(1-ring.slope*ring.slope),y*ring.slope,z*ring.slope};
        glNormal3fv(n);
        glTexCoord3f(y*ring.size,z*ring.size,faceFinish);
        glColor3f(ring.tone,ring.tone,ring.tone);
        if(ring.size==1)glVertex3fv(p); // Keep the deformed outer boundary.
        else glVertex3f(x-side*r*ring.depth,y*r*ring.size,z*r*ring.size);
    };
    for(int j=0;j+1<int(sizeof(rings)/sizeof(rings[0]));++j){
        faceFinish=j<2?11.f:12.f;
        sceneSurface(j<2?0xff000050u:0xff000060u);
        const auto& outer=rings[j];
        const auto& next=rings[j+1];
        emit(a,outer);emit(b,outer);emit(a,next);
        if(next.size>0){emit(b,outer);emit(b,next);emit(a,next);}
    }
}

struct ScuffedWheel {
    float side=0,radius=0,width=0,treadEdge=0;
    bool drawInboard(const float* p)const{
        if(!side||!radius||width<=treadEdge)return false;
        float r[3];
        for(int k=0;k<3;++k){
            if(side*p[3*k]<=0)return false;
            r[k]=std::hypot(p[3*k+1],p[3*k+2]);
        }
        // The damage export subdivides each original cap sector. Replace
        // the fan only once per outer edge, keeping all shoulder triangles.
        const int lo=int(std::min_element(r,r+3)-r);
        if(r[lo]<radius*.60f){
            const int a=(lo+1)%3,b=(lo+2)%3;
            if(std::min(r[a],r[b])>radius*.65f)
                drawTyreFace(p+3*a,p+3*b,side,radius*.88f,side*width);
            return true;
        }
        sceneSurface(0xff000040u);
        for(int k=0;k<3;++k,p+=3){
            const float f=std::clamp((side*p[0]-treadEdge)/(width-treadEdge),0.f,1.f);
            const float angle=.2f+1.37f*f;
            const float radial=std::cos(angle)/r[k];
            float n[]={side*std::sin(angle),p[1]*radial,p[2]*radial};
            glNormal3fv(n);glTexCoord3f(0,f,10.f);glVertex3fv(p);
        }
        return true;
    }
};

void buildDamageParts(int kind,const std::vector<GLuint>& textures){
    const auto& source=carDamageMeshes[kind];
    for(size_t part=0;part<source.replacements.size();part++)
      for(size_t side=0;side<2;side++)
        for(size_t level=0;level<3;level++){
            const auto& triangles=source.replacements[part][side][level];
            if(triangles.empty())continue;
            std::vector<std::vector<const DamageTriangle*>> batches(textures.size()+1);
            const auto& mesh=modelMesh(kind);
            ScuffedWheel wheel;
            for(size_t w=0;w<mesh.pivots.size();++w)
                if(size_t(CarDamageMesh::wheelPart(w,mesh.pivots.size()))==part)
                    wheel.side=mesh.pivots[w][0]<0?1.f:-1.f;
            for(const auto& t:triangles){
                batches[size_t(int(t.image)+1)].push_back(&t);
                if(!wheel.side)continue;
                for(int k=0;k<3;++k){
                    const float* p=t.position.data()+3*k;
                    wheel.radius=std::max(wheel.radius,std::hypot(p[1],p[2]));
                    auto& edge=t.image<0?wheel.width:wheel.treadEdge;
                    edge=std::max(edge,wheel.side*p[0]);
                }
            }
            GLuint list=glGenLists(1);
            carDamageLists[kind].damaged[part][side][level]=list;
            glNewList(list,GL_COMPILE);glShadeModel(GL_SMOOTH);
            for(size_t batch=0;batch<batches.size();batch++){
                if(batches[batch].empty())continue;
                if(batch){glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,textures[batch-1]);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);}
                glBegin(GL_TRIANGLES);
                uint32_t rubber=0;
                if(wheel.side&&batch){
                    const auto& image=mesh.liveryImages[batch-1];
                    rubber=image.width>image.height?0xff000020u:0xff000030u;
                }
                for(const auto* t:batches[batch]){
                    const auto& rgb=t->rgb;
                    const float hi=std::max({rgb[0],rgb[1],rgb[2]}),lo=std::min({rgb[0],rgb[1],rgb[2]});
                    const bool painted=part<4&&(batch||hi-lo>.08f||lo>.65f||darkBodyPaint(kind,rgb.data()));
                    sceneSurface(painted?0xff00000eu:rubber);
                    // Use the same tread and sidewall materials as the intact wheels.
                    const float finish=rubber?(rubber==0xff000020u?8.f:9.f):(batch?4.f:0.f)+(painted?1.f:0.f);
                    glTexCoord3f(0,0,0);
                    color(batch?RGB{1,1,1}:RGB{rgb[0],rgb[1],rgb[2]});
                    if(!batch&&wheel.drawInboard(t->position.data()))continue;
                    std::array<DamagePanelVertex,3> triangle{};
                    for(int vtx=0;vtx<3;vtx++){
                        std::copy_n(t->position.data()+3*vtx,3,triangle[vtx].position.begin());
                        triangle[vtx].normal=t->normal;
                        // The damage export has only face normals. Keep a continuous
                        // highlight across the tread, following the deformed outline.
                        if(rubber==0xff000020u){
                            const auto& p=triangle[vtx].position;
                            const float r=std::hypot(p[1],p[2]);
                            if(r>.001f)triangle[vtx].normal={0.f,p[1]/r,p[2]/r};
                        }
                        std::copy_n(t->uv.data()+2*vtx,2,triangle[vtx].uv.begin());
                    }
                    drawDamagePanelHalf(triangle,CarDamageMesh::hasSide(part)?int(side):-1,[&](const auto& vertex){
                        glNormal3fv(vertex.normal.data());
                        glTexCoord3f(vertex.uv[0],vertex.uv[1],finish);
                        glVertex3fv(vertex.position.data());
                    });
                }
                glEnd();if(batch)glDisable(GL_TEXTURE_2D);
            }
            glShadeModel(GL_FLAT);sceneSurface(0);glEndList();
        }
}
constexpr GLsizei authoredCockpitPartCount=5;
GLuint authoredCockpitLists=0;

void drawCockpitPartGeometry(unsigned part){
    const bool glove=part==1||part==2;
    sceneSurface(glove?0xff000070u:part==0?0xff000080u:0u);
    glBegin(GL_TRIANGLES);
    for(const auto& triangle:originalCockpit.triangles){
        if(triangle.part!=part)continue;
        for(const auto& vertex:triangle.vertices){
            GLfloat rgb[3];
            for(size_t i=0;i<3;++i){
                const double x=vertex.rgb[i];
                rgb[i]=float(x<=.0031308?12.92*x:1.055*std::pow(x,1/2.4)-.055);
            }
            const auto& p=vertex.position;
            // Bind the fabric to the mirrored hands before steering rotation.
            if(glove){
                glTexCoord2f((std::abs(p[0])-.079f)/.067f,(p[1]-.54f+.34f*(p[2]-.24f))/.111f);
                glColor3f(.93f,.94f,.96f);
            }else{
                glTexCoord2f(p[0],p[1]);
                glColor3fv(rgb);
            }
            glNormal3fv(vertex.normal);glVertex3fv(p);
        }
    }
    glEnd();sceneSurface(0);
}

// AX26's unprinted inboard face has one bevel between two concentric
// rings. Emit the arc once per tread edge while compiling the near lists.
// The contact mesh, wheel pivots and distant lists keep the authored profile.
static bool drawInnerTyre(const apex::MeshTriangle& t,float pivotX,bool front){
    const float side=pivotX<0?1.f:-1.f;
    float radius[3];
    for(int k=0;k<3;++k){
        const float* p=t.vertices+3*k;
        if(p[0]*side<=0)return false;
        radius[k]=std::hypot(p[1],p[2]);
    }
    const float r=*std::max_element(radius,radius+3);
    if(r<.22f)return false;
    const int lo=int(std::min_element(radius,radius+3)-radius);
    const float inner=radius[lo];
    if(inner<.01f){
        // Replace each cap sector with a sidewall, turned rim and recessed
        // brake drum. Radii are relative to the inboard edge of the shoulder.
        const int a=(lo+1)%3,b=(lo+2)%3;
        if(std::abs(radius[a]-radius[b])>.001f)return false;
        // Only the outer ring moved. Preserve the original drum and rim.
        drawTyreFace(t.vertices+3*a,t.vertices+3*b,side,front?r*(.88f/.85f):r,t.vertices[3*a]);
        return true;
    }
    if(inner<.82f*r||inner>.96f*r)return false;
    const int a=(lo+1)%3,b=(lo+2)%3;
    if(radius[a]<r-.001f||radius[b]<r-.001f)return true; // other half of the quad
    const float x0=t.vertices[a*3],dx=t.vertices[lo*3]-x0;
    const float dr=r-inner;
    sceneSurface(0xff000040u);
    const int steps=front?4:3;
    // The AX26 wheel centre is offset from the pivot by .02 half-widths.
    // Reflect the same strip about that centre, reversing triangle winding.
    const float twiceCentre=-t.vertices[lo*3]*(.04f/.94f);
    auto vertex=[&](int k,int step,bool mirror){
        const float* p=t.vertices+3*k;
        const float t0=float(step)/steps;
        // Front quarter ellipse meets the tread and sidewall tangentially.
        const float angle=t0*float(apex::pi/2);
        const float u=front?std::sin(angle):t0*(2-t0);
        const float v=front?1-std::cos(angle):t0*(.3f+.7f*t0);
        const float y=p[1]/radius[k],z=p[2]/radius[k];
        const float axial=dr*(front?u:.3f+1.4f*t0);
        const float radial=std::abs(dx)*(front?1-v:2*(1-t0));
        const float inv=1/std::hypot(axial,radial);
        glTexCoord3f(0,t0,10.f);
        float normal[]={(mirror?-side:side)*axial*inv,y*radial*inv,z*radial*inv};
        glNormal3fv(normal);
        const float x=x0+dx*u;
        glVertex3f(mirror?twiceCentre-x:x,y*(r-dr*v),z*(r-dr*v));
    };
    auto strip=[&](int i,int k,bool mirror){
        for(int j=0;j<steps;++j){
            vertex(i,j,mirror);vertex(k,j,mirror);vertex(i,j+1,mirror);
            vertex(k,j,mirror);vertex(k,j+1,mirror);vertex(i,j+1,mirror);
        }
    };
    strip(a,b,false);
    if(front)strip(b,a,true);
    return true;
}

// Extend the two AX26 flap root sections into the nose. Match the same
// vertices on the skin and end caps, including the split damage lists.
static float wingRootX(const float* p){
    const float x=std::abs(p[0]);
    const bool upper=std::abs(x-.124f)<.0001f&&p[2]>2.17f&&p[2]<2.32f&&p[1]>.23f;
    const bool lower=std::abs(x-.114f)<.0001f&&p[2]>2.29f&&p[2]<2.49f&&p[1]>.15f;
    return upper||lower?std::copysign(.072f,p[0]):p[0];
}

// AX26 wishbones, uprights and half-shafts are exported in the fixed shell.
// Bind their two ends once. Keep the baked shell intact on other mesh families.
struct SuspensionFace {size_t index;int wheel;};
static std::array<std::vector<SuspensionFace>,carKindCount> suspensionFaces;
static std::vector<bool> bindSuspension(int kind){
    const auto& mesh=modelMesh(kind);
    const auto& parts=carDamageMeshes[kind].bodyParts;
    auto& faces=suspensionFaces[kind];
    faces.clear();
    std::vector<bool> bound(mesh.triangles.size());
    if(parts.empty()||mesh.liveryFaces.empty())return bound;
    std::vector<int> counts(mesh.pivots.size());
    for(size_t i=0;i<mesh.triangles.size();++i){
        const auto& t=mesh.triangles[i];
        if(t.group||t.tint||parts[i]||mesh.liveryFaces[i].image>=0)continue;
        const float* p=t.vertices;
        const float x=(p[0]+p[3]+p[6])/3,y=(p[1]+p[4]+p[7])/3,z=(p[2]+p[5]+p[8])/3;
        if(y<=.14f||y>=.51f||std::abs(z)<=.65f||std::abs(x)<=.05f)continue;
        int wheel=-1;
        float nearest=.32f;
        for(size_t w=0;w<mesh.pivots.size();++w){
            const auto& hub=mesh.pivots[w];
            const float dz=std::abs(z-hub[2]);
            if(x*hub[0]>0&&dz<nearest){wheel=int(w);nearest=dz;}
        }
        if(wheel<0)continue;
        ++counts[wheel];faces.push_back({i,wheel});
    }
    // Five links and an upright per wheel, plus a half-shaft at the rear.
    for(size_t w=0;w<counts.size();++w)
        if(counts[w]!=(mesh.pivots[w][2]>0?120:136)){faces.clear();return bound;}
    for(auto f:faces)bound[f.index]=true;
    return bound;
}

static double hubSteer(const Car& c,size_t wheel,size_t count){
    if(wheel<2)return c.wheelAngle;
    return c.kind==1&&wheel<count-2?.78*c.wheelAngle:0.;
}

static void drawSuspension(int kind,const Car& c){
    const auto& mesh=modelMesh(kind);
    if(suspensionFaces[kind].empty())return;
    const double cr=std::cos(c.roll),sr=std::sin(c.roll),cp=std::cos(c.pitch),sp=std::sin(c.pitch);
    double cs[6],sn[6];
    for(size_t w=0;w<mesh.pivots.size();++w){
        const double steer=hubSteer(c,w,mesh.pivots.size());
        cs[w]=std::cos(steer);sn[w]=std::sin(steer);
    }
    glShadeModel(GL_SMOOTH);glBegin(GL_TRIANGLES);
    for(auto f:suspensionFaces[kind]){
        const auto& t=mesh.triangles[f.index];
        const int w=f.wheel;
        const auto& hub=mesh.pivots[w];
        sceneSurface(hub[2]>0?0xff0000a0u:0u);
        glColor3fv(t.rgb);
        for(int j=0;j<3;++j){
            const float* p=t.vertices+3*j;
            const float* n=mesh.cornerNormals.empty()?t.normal:mesh.cornerNormals[f.index].data()+3*j;
            // The end rings have no intermediate vertices. Only the upright
            // follows steering; it never spins around the axle with the tyre.
            const bool outboard=std::abs(p[0])>.4f;
            auto rotate=[&](double x,double y,double z)->Vec{
                if(outboard)return {cs[w]*x+sn[w]*z,y,cs[w]*z-sn[w]*x};
                const double h=cp*y-sp*z;
                return {cr*x-sr*h,sr*x+cr*h,sp*y+cp*z};
            };
            const Vec pivot=outboard?Vec{hub[0],hub[1],hub[2]}:Vec{};
            const Vec normal=rotate(n[0],n[1],n[2]);
            float dir[]={float(normal.x),float(normal.y),float(normal.z)};
            glNormal3fv(dir);
            v(pivot+rotate(p[0]-pivot.x,p[1]-pivot.y,p[2]-pivot.z));
        }
    }
    glEnd();sceneSurface(0);glShadeModel(GL_FLAT);
}

// Signed inboard sidewall coordinate in wheel space, shared by all render passes.
static float frontInnerX[carKindCount][6]{};
static void widenFrontTyre(int kind,size_t wheel){
    const float x=frontInnerX[kind][wheel];
    if(!x)return;
    constexpr float widthScale=Race::frontWidthScale;
    glTranslatef((1.f-widthScale)*x,0,0);
    glScaled(widthScale,1,1);
}

void buildCars(){
    authoredCockpitLists=0;
    if(originalCockpit.loaded()&&originalCockpit.worldSpace){
        authoredCockpitLists=glGenLists(authoredCockpitPartCount);
        if(authoredCockpitLists)for(int part=0;part<authoredCockpitPartCount;++part){
            glNewList(authoredCockpitLists+part,GL_COMPILE);
            drawCockpitPartGeometry(part);
            glEndList();
        }
    }
    carDamageLists={};
    for(int k=0;k<carKindCount;k++)Race::configureCollisionMesh(k,modelMesh(k));
    for(int k=0;k<carKindCount;k++)pitTeamColors[k]=pitBodyColor(modelMesh(k));
    for(int k=0;k<carKindCount;k++){
        wheelGroundContacts[k]=GroundContact::contacts(modelMesh(k));
        exhaustPorts[k]=ExhaustSmoke::ports(modelMesh(k));
        vrGroundFX.wheelContacts[k]=wheelGroundContacts[k];
    }
    for(int k=0;k<carKindCount;k++)crashSupportMeshes[k].prepare(modelMesh(k));
    for(int kind=0;kind<carKindCount;kind++){
        auto&mesh=modelMesh(kind);
        std::fill_n(frontInnerX[kind],6,0.f);
        for(const auto& t:mesh.triangles)if(t.group&&!mesh.liveryFaces.empty()){
            const auto& pivot=mesh.pivots[t.group-1];
            if(pivot[2]<=0)continue;
            auto& x=frontInnerX[kind][t.group-1];
            for(int k=0;k<3;++k){
                const float vx=t.vertices[3*k];
                if(vx*pivot[0]<0&&std::abs(vx)>std::abs(x))x=vx;
            }
        }
        carFootprint[kind]={1,0,2};
        for(const auto&t:mesh.triangles)for(int v=0;v<3;v++){auto p=t.vertices+v*3;double px=0,pz=0;if(t.group){px=mesh.pivots[t.group-1][0];pz=mesh.pivots[t.group-1][2];}carFootprint[kind].x=std::max(carFootprint[kind].x,std::abs(p[0]+px));carFootprint[kind].z=std::max(carFootprint[kind].z,std::abs(p[2]+pz));}
        farShadowLists[kind]=glGenLists(1);glNewList(farShadowLists[kind],GL_COMPILE);glBegin(GL_TRIANGLES);
        auto footprint=carFootprint[kind];for(int n=0;n<8;n++){double a=n*apex::pi/4,b=(n+1)*apex::pi/4;glVertex3d(0,0,0);glVertex3d(std::sin(a)*footprint.x,0,std::cos(a)*footprint.z);glVertex3d(std::sin(b)*footprint.x,0,std::cos(b)*footprint.z);}glEnd();glEndList();
        ceremonyShadowLists[kind]=glGenLists(1);glNewList(ceremonyShadowLists[kind],GL_COMPILE);glBegin(GL_TRIANGLES);
        for(size_t i=0;i<mesh.triangles.size();i++){const auto&t=mesh.triangles[i];if(t.group==0&&!(t.tint>=2&&t.tint<=17)&&!carOccupants.occupied(kind,i))for(int vtx=0;vtx<3;vtx++)glVertex3fv(t.vertices+vtx*3);}glEnd();glEndList();
        carEnvelopeRadius[kind]=1;
        for(const auto&t:mesh.triangles)for(int v=0;v<3;v++){auto p=t.vertices+v*3;double pivot=0;if(t.group){const auto&q=mesh.pivots[t.group-1];pivot=length({q[0],q[1],q[2]});}carEnvelopeRadius[kind]=std::max(carEnvelopeRadius[kind],length({p[0],p[1],p[2]})+pivot);}
        for(size_t group=0;group<=mesh.pivots.size();group++){
            shadowLists[kind][group]=glGenLists(1);glNewList(shadowLists[kind][group],GL_COMPILE);glBegin(GL_TRIANGLES);
            for(auto&t:mesh.triangles)if(t.group==group&&!(t.tint>=2&&t.tint<=17)&&!(group&&t.tint)){
                for(int vtx=0;vtx<3;vtx++){auto p=t.vertices+vtx*3;glVertex3fv(p);}
            }
            glEnd();glEndList();
        }
    }
    for(int kind=0;kind<carKindCount;kind++){
      const auto& liveryMesh=modelMesh(kind);
      const auto articulated=bindSuspension(kind);
      std::vector<GLuint> textures(liveryMesh.liveryImages.size());
      if(!textures.empty())glGenTextures(GLsizei(textures.size()),textures.data());
      for(size_t i=0;i<textures.size();++i){
        const auto& image=liveryMesh.liveryImages[i];
        glBindTexture(GL_TEXTURE_2D,textures[i]);
        glPixelStorei(GL_UNPACK_ALIGNMENT,1);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,image.width,image.height,0,GL_RGB,GL_UNSIGNED_BYTE,image.rgb.data());
      }
      std::array<std::vector<std::vector<size_t>>,7> batches;
      for(auto& group:batches)group.resize(textures.size()+1);
      for(size_t i=0;i<liveryMesh.triangles.size();++i){
        int image=liveryMesh.liveryFaces.empty()?-1:liveryMesh.liveryFaces[i].image;
        batches[liveryMesh.triangles[i].group][image+1].push_back(i);
      }
      const auto& bodyParts=carDamageMeshes[kind].bodyParts;
      for(int car=0;car<16;car++)for(size_t group=0;group<=modelMesh(kind).pivots.size();group++)for(int detail=0;detail<(group?2:bodyParts.empty()?3:3+int(CarDamageLists::sections.size()));detail++){
        auto&mesh=modelMesh(kind);
        RGB carPaint=bodyPaint(kind,car);
        const int section=detail>=3?CarDamageLists::sections[detail-3]:-1;
        const int half=detail>=3?CarDamageLists::halves[detail-3]:-1;
        GLuint list=glGenLists(1);
        if(detail>=3)carDamageLists[kind].intact[car][detail-3]=list;
        else (detail==2?ceremonyCarLists[kind][car]:detail==1?farCarLists[kind][car][group]:carLists[kind][car][group])=list;
        glNewList(list,GL_COMPILE);glShadeModel(GL_SMOOTH);
        for(size_t batch=0;batch<batches[group].size();++batch){
          if(batches[group][batch].empty())continue;
          // AX26 wheels use a cylindrical tread strip and separate sidewall artwork.
          // Keep untextured spokes, hubs, and brake parts out of the rubber pass.
          const auto rubber=group&&batch
              ?(mesh.liveryImages[batch-1].width>mesh.liveryImages[batch-1].height?0xff000020u:0xff000030u):0u;
          if(batch){
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D,textures[batch-1]);
            glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
          }
          glBegin(GL_TRIANGLES);
          for(size_t triangleIndex:batches[group][batch]){
            const auto& source=mesh.triangles[triangleIndex];
            const float innerX=group?frontInnerX[kind][group-1]:0;
            apex::MeshTriangle adjusted;
            if(innerX){
                adjusted=source;
                // AX26 tread ends at ±.74, sidewalls at -.94 and +.98.
                // Move tread ends to -.60 and +.64 for equal .34 shoulders.
                bool outerTread=false,outerWall=false;
                for(int k=0;k<3;++k){
                    auto* p=adjusted.vertices+3*k;
                    const float position=p[0]/innerX;
                    if(std::abs(position-.74f/.94f)<.001f)p[0]=innerX*(.60f/.94f);
                    if(std::abs(position+.74f/.94f)<.001f)p[0]=-innerX*(.64f/.94f);
                    // Lower both shoulder seams to 85% radius, leaving the rims intact.
                    const bool inboard=std::abs(position-1.f)<.001f;
                    const bool outboard=std::abs(position+.98f/.94f)<.001f;
                    if(inboard||(outboard&&std::hypot(p[1],p[2])>.22f)){
                        const float scale=.85f/(inboard?.88f:.91f);
                        p[1]*=scale;
                        p[2]*=scale;
                    }
                    outerTread|=std::abs(position+.74f/.94f)<.001f;
                    outerWall|=std::abs(position+.98f/.94f)<.001f;
                }
                // Near lists emit both shoulders in the untextured rubber pass.
                if(!detail&&outerTread&&outerWall)continue;
            }
            const auto& t=innerX?adjusted:source;
            if(detail!=1&&articulated[triangleIndex])continue;
            if(detail==1&&!farCarTriangle(t))continue;
            if((detail==2||detail==11)&&carOccupants.occupied(kind,triangleIndex))continue;
            if(detail>=3&&bodyParts[triangleIndex]!=section)continue;
            if(t.tint>1&&t.tint<=17&&t.tint!=car+2)continue;
            if(!batch&&oldRearWingName(t))continue; // Keep UV-mapped AX26 rear race IDs.
            RGB col{t.rgb[0],t.rgb[1],t.rgb[2]};if(t.tint==1){float facet=.90f+.10f*std::clamp(t.rgb[0]/.9f,0.f,1.f);col={carPaint.r*facet,carPaint.g*facet,carPaint.b*facet};}
            if(t.tint==18&&car%2==1){float facet=.9f+.1f*t.rgb[0];col={carPaint.r*facet,carPaint.g*facet,carPaint.b*facet};}
            // White paint must not inherit the red-source material's baked gray
            // facet multiplier; directional and tunnel lights still shade it.
            if(t.tint==18&&car%2==0)col={1,1,1};
            // Clear-coated livery only; rubber has a separate broad reflection.
            float hi=std::max({col.r,col.g,col.b}),lo=std::min({col.r,col.g,col.b});
            bool livery=t.tint==1||t.tint==18||(t.tint==0&&(hi-lo>.08f||lo>.65f||darkBodyPaint(kind,t.rgb)));
            bool paint=group==0&&livery&&!carOccupants.occupied(kind,triangleIndex);
            // The 15 recessed AX26 lenses occupy the centre of the tail below the pipe.
            const bool tailLED=!group&&!batch&&col.r>.95f&&col.g<.12f&&col.b<.06f
                &&std::abs(t.vertices[0])<.045f&&t.vertices[1]>.28f&&t.vertices[1]<.39f&&t.vertices[2]<-2.22f;
            const bool nose=!group&&t.vertices[2]>.65f&&!mesh.liveryFaces.empty();
            const bool numeral=nose&&batch&&t.tint>=2&&t.tint<=17;
            const bool hardware=nose&&!batch&&t.tint==0&&hi<.20f&&(!paint||t.vertices[2]>2.f);
            // AX26 centre aerial: all three rings must be inside its local bounds.
            bool aerial=hardware;
            for(int k=0;k<3&&aerial;++k){
                const auto* p=t.vertices+3*k;
                aerial=std::abs(p[0])<.015f&&p[1]>.59f&&p[1]<.78f&&p[2]>.77f&&p[2]<.82f;
            }
            const bool flap=hardware&&t.vertices[2]>2.f;
            const bool noseSkin=nose&&batch&&paint&&mesh.liveryImages[batch-1].width==512&&mesh.liveryImages[batch-1].height==256;
            sceneSurface(aerial?0xff0000d0u:numeral?0xff000090u:flap?0xff0000b0u:noseSkin?0xff0000c0u:hardware?0xff0000a0u:
                         tailLED?0xff000010u:paint?0xff00000eu:rubber);
            color(batch?RGB{1,1,1}:col);
            if(group&&!batch&&!detail&&!mesh.liveryFaces.empty()&&
               drawInnerTyre(t,mesh.pivots[group-1][0],innerX!=0))continue;
            float finish=rubber?(rubber==0xff000020u?8.f:9.f):(batch?4.f:0.f)+(hardware?2.f:(paint||numeral||noseSkin)?1.f:0.f);
            if(half<0){
                for(int i=0;i<3;i++){
                    const float* point=t.vertices+i*3;
                    if(innerX&&!detail&&rubber==0xff000020u){
                        const float inv=1.f/std::hypot(point[1],point[2]);
                        float radial[]={0,point[1]*inv,point[2]*inv};
                        glNormal3fv(radial);
                    }else if(innerX&&!detail&&rubber==0xff000030u&&std::abs(point[0]/innerX+.98f/.94f)<.001f&&std::hypot(point[1],point[2])>.22f){
                        float lateral[]={innerX>0?-1.f:1.f,0,0};
                        glNormal3fv(lateral);
                    }else glNormal3fv(mesh.cornerNormals.empty()?t.normal:mesh.cornerNormals[triangleIndex].data()+i*3);
                    if(batch)glTexCoord3f(mesh.liveryFaces[triangleIndex].uv[i*2],mesh.liveryFaces[triangleIndex].uv[i*2+1],finish);
                    else glTexCoord3f(0,0,finish);
                    const float* p=t.vertices+i*3;
                    glVertex3f(nose?wingRootX(p):p[0],p[1],p[2]);
                }
            }else{
                std::array<DamagePanelVertex,3> triangle{};
                for(int i=0;i<3;i++){
                    std::copy_n(t.vertices+i*3,3,triangle[i].position.begin());
                    std::copy_n(mesh.cornerNormals.empty()?t.normal:mesh.cornerNormals[triangleIndex].data()+i*3,3,triangle[i].normal.begin());
                    if(batch)std::copy_n(mesh.liveryFaces[triangleIndex].uv.data()+i*2,2,triangle[i].uv.begin());
                    if(nose)triangle[i].position[0]=wingRootX(t.vertices+i*3);
                    if(flap){triangle[i].uv[0]=t.vertices[i*3];triangle[i].uv[1]=t.vertices[i*3+1];}
                }
                drawDamagePanelHalf(triangle,half,[&](const auto& vertex){
                    glNormal3fv(vertex.normal.data());
                    glTexCoord3f(vertex.uv[0],vertex.uv[1],finish);
                    glVertex3fv(vertex.position.data());
                });
            }
          }
          glEnd();
          if(batch)glDisable(GL_TEXTURE_2D);
        }
        glShadeModel(GL_FLAT);sceneSurface(0);glEndList();
      }
      buildDamageParts(kind,textures);
    }
}
void drawVehicleName(const CarMesh&mesh,int kind,int number,const char*name,RGB paint);
// Authored car-local cockpit. The same geometry is used in V1 and exterior views.
// The dashboard is fixed to the body; only the wheel/gloves and RPM needle turn.
void drawAuthoredCarCockpit(const Car&car,bool emptyCockpit){
    if(!originalCockpit.loaded()||!originalCockpit.worldSpace||toonRenderer.maskDrawing)return;
    double turn=OriginalCockpit::steeringTurn(car.steer);
    double rpm=car.vrReady?double(car.vrState.displayRPM):3500+car.speed*110;
    for(int part=0;part<authoredCockpitPartCount;part++){
        if(emptyCockpit&&(part==1||part==2))continue;
        glPushMatrix();
        if(part!=3){auto p=part==4?originalCockpit.needlePivot:originalCockpit.steeringPivot;glTranslated(p[0],p[1],p[2]);glRotated((part==4?OriginalCockpit::needleTurn(rpm):turn)*180/apex::pi,0,0,1);glTranslated(-p[0],-p[1],-p[2]);}
        if(authoredCockpitLists)glCallList(authoredCockpitLists+part);
        else drawCockpitPartGeometry(part);
        glPopMatrix();
    }
    // Fixed gear face: use current state rather than the Blender preview numeral.
    const auto&r=originalCockpit.gearRect;double x=r[0],y=r[1],z=r[2],w=r[3],h=r[4],t=.0024;
    // Glyph x increases to the driver's right, which is car -X. Keep the
    // numeric segments readable rather than reflecting 2 into 5, or R into Я.
    auto bar=[&](double bx,double by,double bw,double bh){double gx=2*x+w-bx;glBegin(GL_QUADS);glVertex3d(gx,by,z);glVertex3d(gx-bw,by,z);glVertex3d(gx-bw,by+bh,z);glVertex3d(gx,by+bh,z);glEnd();};
    const unsigned masks[]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07};
    int gear=std::clamp(car.vrReady?car.vrState.gear+1:1,1,7);unsigned mask=car.reversing?0x73:masks[gear];
    glPushAttrib(GL_ENABLE_BIT);glDisable(GL_LIGHTING);glColor3f(.83f,.97f,.87f);
    if(mask&1)bar(x,y+h-t,w,t);if(mask&2)bar(x+w-t,y+h/2,t,h/2);if(mask&4)bar(x+w-t,y,t,h/2);if(mask&8)bar(x,y,w,t);if(mask&16)bar(x,y,t,h/2);if(mask&32)bar(x,y+h/2,t,h/2);if(mask&64)bar(x,y+(h-t)/2,w,t);
    if(car.reversing)for(int i=0;i<5;i++)bar(x+w*.42+i*.0018,y+h*.48-i*.0022,.003,.003);
    glPopAttrib();
}
GLuint damagePartList(int kind,const CarDamage& damage,DamagePart part,int side=0){
    const auto index=static_cast<size_t>(part);
    const int level=part>=DamagePart::FrontRight?int(damage.tyreScuffed(part)):
        CarDamageMesh::hasSide(index)?damage.panelLevel(part,side):damage.level(part);
    if(!level)return 0;
    return carDamageLists[kind].damaged[index][side][level-1];
}

void drawCarContactShadow(const std::vector<Vec>& wheels,double floor,double lift,double weight){
    const double strength=1-softStep(std::max(0.,lift)/1.25);
    if(wheels.empty()||strength<.01)return;
    double halfWidth=0,front=wheels.front().z,rear=front;
    for(const Vec& wheel:wheels){
        halfWidth=std::max(halfWidth,std::abs(wheel.x));
        front=std::max(front,wheel.z);rear=std::min(rear,wheel.z);
    }
    static const auto outline=[]{
        std::array<Vec,16> points{};
        for(size_t i=0;i<points.size();i++){
            const double angle=i*2*apex::pi/points.size();
            const double x=std::cos(angle),z=std::sin(angle);
            points[i]={std::copysign(std::sqrt(std::abs(x)),x),0,std::copysign(std::sqrt(std::abs(z)),z)};
        }
        return points;
    }();
    constexpr std::array radii{0.,.52,.80,1.};
    constexpr std::array alpha{.54,.45,.20,0.};
    const double middle=(front+rear)*.5,halfLength=(front-rear)*.5+.62;
    glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_LIGHTING_BIT);
    glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);glShadeModel(GL_SMOOTH);
    const auto vertex=[&](size_t index,size_t ring){
        const Vec& p=outline[index];
        glColor4d(.012,.017,.026,weight*strength*alpha[ring]);
        glVertex3d(p.x*(halfWidth+.42)*radii[ring],floor,middle+p.z*halfLength*radii[ring]);
    };
    glBegin(GL_TRIANGLES);
    for(size_t i=0;i<outline.size();i++){vertex(i,0);vertex(i,1);vertex((i+1)%outline.size(),1);}
    for(size_t ring=1;ring+1<radii.size();ring++)for(size_t i=0;i<outline.size();i++){
        const size_t j=(i+1)%outline.size();
        vertex(i,ring);vertex(i,ring+1);vertex(j,ring+1);
        vertex(i,ring);vertex(j,ring+1);vertex(j,ring);
    }
    // Soft rubber contact patches share the underbody draw, including six-wheel cars.
    static const auto patch=[]{
        std::array<Vec,12> points{};
        for(size_t j=0;j<points.size();++j){
            double a=j*(2*apex::pi/points.size());
            points[j]={.36*std::cos(a),0,.48*std::sin(a)};
        }
        return points;
    }();
    for(const Vec& w:wheels)for(size_t j=0;j<patch.size();j++){
        glColor4d(.01,.012,.018,.88*strength*weight);
        glVertex3d(w.x,floor,w.z);
        glColor4d(.01,.012,.018,0);
        for(size_t k:{j,j+1}){
            const Vec& offset=patch[k%patch.size()];
            glVertex3d(w.x+offset.x,floor,w.z+offset.z);
        }
    }
    glEnd();glPopAttrib();
}

void drawVehicle(int i,const Car&c,double tunnel=0,bool cockpitFront=false,Vec localSun=daylightDirection,const PitStopPose* pit=nullptr,double shadowFloor=0,double shadowLift=0,bool lowDetail=false,bool emptyCockpit=false,bool showroom=false,bool highQualityShadow=true,float shadowOpacity=1.f,double contactWeight=0.){
    int number=linkedCarNumber?linkedCarNumber(i):i%16;
    int kind=int(clamp(c.kind,0,carKindCount-1));auto&mesh=modelMesh(kind);
    const bool showDamage=!lowDetail&&!showroom&&carDamageMeshes[kind].loaded();
    double shownTireAngle=showroom?0:wheelSpinPresentation.sample(i,kind,c.tireAngle);
    const bool directionalShadow=!toonRenderer.maskDrawing&&(!nightWorldLighting||showroom);
    if((nightWorldLighting||contactWeight>0.)&&!showroom&&!toonRenderer.maskDrawing)
        drawCarContactShadow(wheelGroundContacts[kind],shadowFloor+.028-roadBump(c),c.crashHeight+shadowLift,nightWorldLighting?1.:contactWeight);

    auto shadowPose=[&](){
        if(lowDetail){
            glCallList(farShadowLists[kind]);
        }else{
        glPushMatrix();glRotated(c.roll*180/apex::pi,0,0,1);glRotated(c.pitch*180/apex::pi,1,0,0);glCallList(emptyCockpit?ceremonyShadowLists[kind]:shadowLists[kind][0]);glPopMatrix();
        for(size_t group=1;group<=mesh.pivots.size();group++){
            if(pit&&pitMotion.loaded()&&pitMountedWheel(pit->time,int(group)-1)==PitMountedWheel::None)continue;
            const auto&p=mesh.pivots[group-1];auto w=pit&&!pitMotion.loaded()?pitWheelPose(pit->time,int(group)-1,2.05-std::abs(p[0])):PitWheelPose{};if(!w.visible)continue;glPushMatrix();glTranslatef(p[0]+(p[0]<0?-1:1)*w.offset,p[1]+w.raised*(.90-p[1]-c.crashHeight),p[2]+w.zOffset);
            if(double steer=hubSteer(c,group-1,mesh.pivots.size()))glRotated(steer*180/apex::pi,0,1,0);
            widenFrontTyre(kind,group-1);
            glRotated(shownTireAngle*180/apex::pi,1,0,0);
            glCallList(shadowLists[kind][group]);glPopMatrix();
        }
        }
    };
    const bool playerShade=i==vehicleRenderPlayer&&courseFX::program&&courseFX::sun&&courseFX::sun->depth&&
        fixedCourseShadowsEnabled&&!showroom&&!lowDetail&&!toonRenderer.maskDrawing&&tunnel==0&&
        (race.phase==Phase::Racing||race.phase==Phase::Countdown||raceReplay.playing);
    const bool self=playerShade&&directionalShadow&&!pit&&courseFX::vehicleShadow(localSun,carEnvelopeRadius[kind]+.12,[&]{
        glRotated(c.visualPitch*180/apex::pi,1,0,0);
        glRotated(c.visualRoll*180/apex::pi,0,0,1);
        shadowPose();
    });
    if(directionalShadow){glDepthMask(GL_FALSE);
    if(shadowStencil){glEnable(GL_STENCIL_TEST);glStencilMask(0xff);glStencilFunc(GL_NOTEQUAL,1,0xff);glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glColor4f(.025f,.035f,.045f,float(.64*(1-.9*tunnel)));}
    else{glDisable(GL_BLEND);glColor3f(.10f,.12f,.14f);}
    // Project the actual posed mesh onto the road's local tangent plane.
    // Wheel pivots retain height; crash lift lengthens/offsets the shadow.
    auto projection=sunlightProjection(localSun);
    glPushMatrix();glTranslated(0,shadowFloor+.028-roadBump(c),0);glMultMatrixd(projection.data());
    glTranslated(0,c.crashHeight+roadBump(c)+shadowLift,0);glRotated(c.visualPitch*180/apex::pi,1,0,0);glRotated(c.visualRoll*180/apex::pi,0,0,1);
    shadowPose();
    glPopMatrix();glDisable(GL_BLEND);glDisable(GL_STENCIL_TEST);glDepthMask(GL_TRUE);}
    glPushMatrix();glTranslated(0,c.crashHeight,0);glRotated(c.visualPitch*180/apex::pi,1,0,0);glRotated(c.visualRoll*180/apex::pi,0,0,1);
    glEnable(GL_LIGHTING);glEnable(GL_LIGHT0);glEnable(GL_COLOR_MATERIAL);glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);
    // Cool skylight fills the unlit sides; warm directional sun defines facets.
    GLfloat level=float(1-.65*tunnel),carAmbient[]={.24f*level,.28f*level,.34f*level,1};
    if(nightWorldLighting&&!showroom){
        const Vec point=race.track.position(c.s,c.d);
        const auto fill=nightScenery.illumination(float(point.x),float(point.y),float(point.z),NightScenery::roadReach);
        carAmbient[0]=(.176f+.294f*fill)*level;carAmbient[1]=(.204f+.256f*fill)*level;carAmbient[2]=(.284f+.186f*fill)*level;
    }
    const GLfloat showroomAmbient[]={.60f,.62f,.65f,1};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT,showroom?showroomAmbient:carAmbient);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE,GL_TRUE);glEnable(GL_NORMALIZE);
    glPushMatrix();glRotated(c.roll*180/apex::pi,0,0,1);glRotated(c.pitch*180/apex::pi,1,0,0);
    if(cockpitFront){
        // Cut the overhead frame above the coaming in the driver's view only.
        const GLdouble cockpitRim[]={0,-1,.025,.635};
        glClipPlane(GL_CLIP_PLANE0,cockpitRim);glEnable(GL_CLIP_PLANE0);
    }
    const auto& fixed=carDamageLists[kind].intact[number];
    std::array<GLuint,7> damagePanels{};
    if(showDamage)for(size_t panel=1;panel<=damagePanels.size();panel++){
        const auto part=static_cast<DamagePart>(CarDamageLists::sections[panel]-1);
        damagePanels[panel-1]=damagePartList(kind,c.damage,part,std::max(0,CarDamageLists::halves[panel]));
    }
    const bool damagedBody=std::any_of(damagePanels.begin(),damagePanels.end(),[](GLuint list){return list!=0;});
    const bool racing=race.phase==Phase::Racing||race.phase==Phase::Countdown;
    // Keep the original daylight pass selection. Kaze also lights damaged panels.
    const bool coat=courseFX::program&&!lowDetail&&!showroom&&!toonRenderer.maskDrawing&&
        (race.track.kind==4
            ? (racing||raceReplay.playing)&&tunnel==0&&(!cockpitFront||i==vehicleRenderPlayer)
            : (!cockpitFront||playerShade)&&(playerShade||(racing&&!raceReplay.playing&&!damagedBody)));
    if(coat)courseFX::body(self);
    if(damagedBody){
        glCallList(fixed[emptyCockpit||cockpitFront?fixed.size()-1:0]);
        for(size_t panel=0;panel<damagePanels.size();panel++)
            glCallList(damagePanels[panel]?damagePanels[panel]:fixed[panel+1]);
    }else glCallList((emptyCockpit||cockpitFront)?ceremonyCarLists[kind][number]:lowDetail?farCarLists[kind][number][0]:carLists[kind][number][0]);
    if(coat)courseFX::end();
    if(!showroom&&!lowDetail&&!cockpitFront&&!toonRenderer.maskDrawing)drawVehicleName(mesh,kind,number+1,driverLabel(i),bodyPaint(kind,number));
    if(cockpitFront)glDisable(GL_CLIP_PLANE0);
    if(cockpitFront){
        // Fixed matte lining behind the instruments, inside the cut coaming.
        glPushAttrib(GL_ENABLE_BIT|GL_CURRENT_BIT);
        glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);glDisable(GL_CULL_FACE);
        sceneSurface(0);
        glBegin(GL_QUADS);
        for(int side:{-1,1}){
            glColor3f(.035f,.038f,.043f);
            glVertex3d(0,.28,.50);glVertex3d(.184*side,.28,.408);
            glColor3f(.084f,.088f,.095f);
            glVertex3d(.184*side,.644,.408);glVertex3d(0,.646,.50);
            // Close the sightline under the nose when the chassis rolls.
            glVertex3d(0,.646,.50);glVertex3d(.184*side,.644,.408);
            glColor3f(.033f,.035f,.039f);
            glVertex3d(.138*side,.568,.89);glVertex3d(0,.568,.89);
        }
        glEnd();glPopAttrib();
        const GLfloat dashFill[]={.60f*level,.63f*level,.66f*level,1};
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT,dashFill);
    }
    if(!lowDetail){
        glPushMatrix();
        if(cockpitFront)glTranslated(0,.081,.052);
        drawAuthoredCarCockpit(c,emptyCockpit);
        glPopMatrix();
    }
    if(cockpitFront)glLightModelfv(GL_LIGHT_MODEL_AMBIENT,carAmbient);
    glPopMatrix();
    // The night course has no static sun map. Its tyres still need the
    // surface shader, including for the player in each split-screen pane.
    const bool wheelCoat=race.track.kind==4?(coat&&i==vehicleRenderPlayer):playerShade;
    if(wheelCoat){courseFX::body(self);glTexCoord3f(0,0,0);}
    if(!lowDetail)drawSuspension(kind,c);
    auto wheelDamage=c.damage;
    if(scuffPreview)wheelDamage.tyreScuffs=0xff;
    for(size_t group=1;group<=mesh.pivots.size();group++){
        if(pit&&pitMotion.loaded()&&pitMountedWheel(pit->time,int(group)-1)==PitMountedWheel::None)continue;
        const auto&pivot=mesh.pivots[group-1];auto w=pit&&!pitMotion.loaded()?pitWheelPose(pit->time,int(group)-1,2.05-std::abs(pivot[0])):PitWheelPose{};if(!w.visible)continue;glPushMatrix();glTranslatef(pivot[0]+(pivot[0]<0?-1:1)*w.offset,pivot[1]+w.raised*(.90-pivot[1]-c.crashHeight),pivot[2]+w.zOffset);
        if(double steer=hubSteer(c,group-1,mesh.pivots.size()))glRotated(steer*180/apex::pi,0,1,0);
        widenFrontTyre(kind,group-1);
        glRotated(shownTireAngle*180/apex::pi,1,0,0);
        const GLuint damaged=showDamage?damagePartList(kind,wheelDamage,CarDamageMesh::wheelPart(group-1,mesh.pivots.size())):0;
        glCallList(damaged?damaged:lowDetail?farCarLists[kind][number][group]:carLists[kind][number][group]);glPopMatrix();
    }
    if(wheelCoat)courseFX::end();
    glPopMatrix();glDisable(GL_COLOR_MATERIAL);glDisable(GL_LIGHTING);glDisable(GL_NORMALIZE);glLightModeli(GL_LIGHT_MODEL_TWO_SIDE,GL_FALSE);
    GLfloat sceneAmbient[]={.34f,.34f,.34f,1};glLightModelfv(GL_LIGHT_MODEL_AMBIENT,sceneAmbient);
}
void pitWorkerCap(RGB team){
    // Faceted team cap, fitted to the bare-headed worker's original head.
    constexpr int sides=8;
    for(int k=0;k<sides;k++){
        double a=k*2*apex::pi/sides,b=(k+1)*2*apex::pi/sides;
        Vec p{.112*std::cos(a),.193,.03+.103*std::sin(a)},q{.112*std::cos(b),.193,.03+.103*std::sin(b)};
        Vec r{.078*std::cos(b),.282,.025+.073*std::sin(b)},s{.078*std::cos(a),.282,.025+.073*std::sin(a)};
        quad(p,q,r,s,k%4==0?RGB{.035f,.035f,.035f}:team);
        quad(s,r,{0,.294,.025},{0,.294,.025},team);
    }
    // Broad forward brim makes the cap readable from the pit camera.
    quad({-.10,.202,.105},{.10,.202,.105},{.088,.192,.225},{-.088,.192,.225},team);
    quad({-.088,.192,.225},{.088,.192,.225},{.088,.180,.225},{-.088,.180,.225},{.025f,.025f,.025f});
    quad({-.10,.190,.105},{-.088,.180,.225},{.088,.180,.225},{.10,.190,.105},{.025f,.025f,.025f});
}
void pitHostessBrows(int model){
    // Each brow has its own raised centre: a gentle へ-shaped arch.
    double y=model==2?.015:.027;
    glColor3f(.10f,.038f,.012f);glBegin(GL_QUADS);
    for(int side:{-1,1})for(int segment=0;segment<2;segment++){
        double x0=side*(segment?.030:.011),x1=side*(segment?.050:.030);
        double y0=y+(segment?.009:0),y1=y+(segment?0:.009);
        auto depth=[](double x){return .091-std::abs(x)*.40;};
        glVertex3d(x0,y0,depth(x0));glVertex3d(x1,y1,depth(x1));
        glVertex3d(x1,y1-.0035,depth(x1));glVertex3d(x0,y0-.0035,depth(x0));
    }glEnd();
}
// Small black Polygon lettering fitted to the actual front chest surface.
void pitSwimsuitBadge(const std::vector<VRGroundTriangle>&mesh){
    const unsigned char glyphs[7][7]={{30,17,17,30,16,16,16},{0,0,14,17,17,17,14},{12,4,4,4,4,4,14},{0,0,17,17,15,1,14},{0,0,15,17,15,1,14},{0,0,14,17,17,17,14},{0,0,30,17,17,17,17}};
    auto front=[&](double x,double y){
        double z=-1;for(const auto&t:mesh){const float*v=t.vertices;
            double det=(v[4]-v[7])*(v[0]-v[6])+(v[6]-v[3])*(v[1]-v[7]);if(std::abs(det)<1e-9)continue;
            double a=((v[4]-v[7])*(x-v[6])+(v[6]-v[3])*(y-v[7]))/det;
            double b=((v[7]-v[1])*(x-v[6])+(v[0]-v[6])*(y-v[7]))/det,c=1-a-b;
            if(a>=-.001&&b>=-.001&&c>=-.001)z=std::max(z,a*v[2]+b*v[5]+c*v[8]);
        }return z;
    };
    glColor3f(.005f,.005f,.005f);glBegin(GL_QUADS);
    constexpr double cell=.0048;
    for(int letter=0;letter<7;letter++)for(int row=0;row<7;row++)for(int col=0;col<5;col++)if(glyphs[letter][row]&(1<<(4-col))){
        double x=-.0984+(letter*6+col)*cell,y=.190-row*cell;
        for(auto uv:std::array<std::array<double,2>,4>{{{{x,y}},{{x+cell,y}},{{x+cell,y-cell}},{{x,y-cell}}}}){double z=front(uv[0],uv[1]);glVertex3d(uv[0],uv[1],z+.001);}
    }glEnd();
}
void pitTyreShadow(int kind,int group,Vec centre){
    if(nightWorldLighting)return;
    glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
    glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);glDisable(GL_CULL_FACE);glEnable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);
    if(shadowStencil){
        glEnable(GL_STENCIL_TEST);glStencilMask(0xff);glStencilFunc(GL_NOTEQUAL,1,0xff);glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glColor4f(.025f,.035f,.045f,.64f);
    }else{glDisable(GL_BLEND);glColor3f(.10f,.12f,.14f);}
    double floor=titlePitAuthored(race.track)?.065:(centre.x<-1.5?.05:0);auto projection=sunlightProjection(pitSceneSun);
    glPushMatrix();glTranslated(0,floor+.027,0);glMultMatrixd(projection.data());glTranslated(centre.x,centre.y-floor,centre.z);
    glCallList(shadowLists[kind][group]);glPopMatrix();glPopAttrib();
}
void pitPersonShadow(int model,const std::array<VRPeopleMatrix,16>&pose,Vec foot,double yaw,double low){

    glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT|GL_POLYGON_BIT);
    glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);glDisable(GL_CULL_FACE);glEnable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);
    if(shadowStencil){
        // Share the vehicle shadow mask so overlapping triangles darken only once.
        glEnable(GL_STENCIL_TEST);glStencilMask(0xff);glStencilFunc(GL_NOTEQUAL,1,0xff);glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glColor4f(.025f,.035f,.045f,.64f);
    }else{glDisable(GL_BLEND);glColor3f(.10f,.12f,.14f);}
    double floor=titlePitAuthored(race.track)?.065:(foot.x<-1.5?.05:0);
    auto projection=sunlightProjection(pitSceneSun);
    glPushMatrix();glTranslated(foot.x,floor+.027,foot.z);glMultMatrixd(projection.data());
    glTranslated(0,foot.y-low-floor,0);glRotated(yaw*180/apex::pi,0,1,0);
    for(int part=0;part<16;part++){
        glPushMatrix();glMultMatrixd(pose[part].m.data());
        const auto&mesh=vrPeople.models[model>=3&&part==2?3:model].parts[part];
        glBegin(GL_TRIANGLES);for(const auto&t:mesh)for(int k=0;k<3;k++)glVertex3fv(t.vertices+k*3);glEnd();glPopMatrix();
    }
    glPopMatrix();glPopAttrib();
}
struct RacingSuitPalette {RGB main,side,accent;};
RacingSuitPalette racingSuitPalette(RGB team){
 if(team.r>team.g*1.4&&team.r>team.b*1.4)return {{.86f,.025f,.055f},{.94f,.94f,.91f},{.055f,.065f,.085f}};
 if(team.b>team.r*1.3)return {{.045f,.17f,.72f},{.94f,.94f,.91f},{.98f,.77f,.045f}};
 if(team.r>.65&&team.g>.45)return {{.045f,.05f,.075f},{.97f,.78f,.035f},{.94f,.035f,.39f}};
 return {team,{.055f,.065f,.09f},{.94f,.94f,.91f}};
}
void racingSuitDetails(int part,RacingSuitPalette p){
 if(part==1){
  // High collar, shoulder yoke, centre zip and small geometric team patches.
  box(0,.342,.018,.155,.065,.155,p.side);
  quad({-.17,.292,.145},{.17,.292,.145},{.14,.35,.112},{-.14,.35,.112},p.side);
  box(0,.04,.145,.012,.265,.008,p.accent);
  box(-.081,.23,.147,.057,.034,.009,p.accent);box(.081,.23,.147,.057,.034,.009,p.side);
  box(-.081,.235,.155,.037,.007,.005,p.side);
 }
 if(part==0){box(0,.008,.025,.268,.035,.205,p.accent);box(0,.013,.132,.045,.025,.012,p.side);}
}
// Independently generated white/red A-line skirt fitted to the existing hip joint.
void pitHostessSkirt(){
 for(int k=0;k<8;k++){
  double a=(k+.5)*2*apex::pi/8,b=(k+1.5)*2*apex::pi/8;
  auto ring=[](double a,double y,double x,double z){return Vec{std::sin(a)*x,y,std::cos(a)*z-.01};};
  RGB panel=k==1||k==5?RGB{.88f,.025f,.035f}:RGB{.94f,.94f,.91f};
  float shade=.80f+.04f*(k%4);panel={panel.r*shade,panel.g*shade,panel.b*shade};
  quad(ring(a,.065,.14,.095),ring(b,.065,.14,.095),ring(b,-.245,.21,.145),ring(a,-.245,.21,.145),panel);
  quad(ring(a,-.245,.21,.145),ring(b,-.245,.21,.145),ring(b,-.270,.212,.147),ring(a,-.270,.212,.147),{.88f,.025f,.035f});
 }
}
// Prepare immutable RGB textures before their first visible frame.
void preparePersonTexture(const auto&im,GLuint&id,RGB team,bool recolour){
 if(id)return;
 auto pixels=im.rgb;
 if(recolour)for(size_t j=0;j<pixels.size();j+=3){
  auto c=PeopleDesign::recolour({pixels[j],pixels[j+1],pixels[j+2]},{team.r,team.g,team.b});
  for(int k=0;k<3;k++)pixels[j+k]=c[k];
 }
 glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);glPixelStorei(GL_UNPACK_ALIGNMENT,1);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,im.width,im.height,0,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
}
void preparePitCrewTexture(int kind){
 auto&id=nativePitTextures.at(kind);if(id)return;
 // Keep the two attract palettes plus one user-selected service palette.
 if(kind!=0&&kind!=2)for(int other=0;other<8;other++)if(other!=0&&other!=2&&other!=kind&&nativePitTextures[other]){
  glDeleteTextures(1,&nativePitTextures[other]);nativePitTextures[other]=0;
 }
 auto pixels=pitSuit.pixels(nativePitCrew,kind);
 glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);glPixelStorei(GL_UNPACK_ALIGNMENT,1);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,nativePitCrew.width,nativePitCrew.height,0,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
}
void preparePitPresentationResources(){
 glPushAttrib(GL_ALL_ATTRIB_BITS);
 if(nativePitCrew.loaded()){
  for(int kind:{0,2})preparePitCrewTexture(kind);
  auto[it,added]=personLightingCache.try_emplace(&nativePitCrew);if(added)it->second.prepare(nativePitCrew);
 }
 if(nativePodium.loaded())for(int slot=0;slot<3;slot++){
  int actor=NativePodium::pitHostessActor(slot);const auto&mesh=nativePodium.models[actor];
  preparePersonTexture(mesh,nativePodiumTextures[actor],{1,1,1},false);
  auto[it,added]=personLightingCache.try_emplace(&mesh);if(added)it->second.prepare(mesh);
 }
 glPopAttrib();
}
void drawTexturedPerson(const std::vector<Vec>&points,const auto&mesh,const auto&im,GLuint&id,Vec foot,double yaw,double low,RGB team,bool recolour,int crew=-1){
 const PersonLighting*person=nullptr;std::vector<Vec>smoothNormals;
 if(personSmoothingEnabled){auto[it,added]=personLightingCache.try_emplace(&mesh);if(added)it->second.prepare(mesh);person=&it->second;smoothNormals=person->normals(mesh,points);}
 double cy=std::cos(yaw),sy=std::sin(yaw),sunLength=length(pitSceneSun);
 auto lightAt=[&](Vec n,bool bands,double height){
  Vec normal{cy*n.x+sy*n.z,n.y,-sy*n.x+cy*n.z};
  double magnitude=length(normal),d=magnitude*sunLength;
  double diffuse=d>1e-10?clamp((normal.x*pitSceneSun.x+normal.y*pitSceneSun.y+normal.z*pitSceneSun.z)/d,-1,1):0;
  if(bands&&toonRenderer.mode()!=0)diffuse=diffuse>.35?1:diffuse>-.35?0:-1;
  if(podiumPeopleRendering?!podiumLightingEnabled:nightWorldLighting){
   float v=whiteWallLitChannel(1,nightWorldLighting?.32+.22*diffuse:.70+.30*diffuse);
   return RGB{v,v,v};
  }
  // Cool sky, warm reflected pavement and a soft terminator at grazing incidence.
  double sky=.5+.5*normal.y/std::max(1e-9,magnitude);
  double key=std::max(0.,(diffuse+.16)/1.16);
  double occlusion=.75+.25*pitEase(height,0,.28);
  float v=whiteWallLitChannel(1,(.19+.24*sky+.64*key)*occlusion);
  float warm=float(.055-.10*sky+.065*key);
  return RGB{v*(1+warm),v,v*(1-warm)};
 };
 std::vector<RGB>smoothLight;
 if(person){
  smoothLight.reserve(smoothNormals.size());
  for(size_t i=0;i<smoothNormals.size();i++)smoothLight.push_back(lightAt(smoothNormals[i],false,points[i].y-low));
 }
 glPushAttrib(GL_ALL_ATTRIB_BITS);glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);glDepthMask(GL_TRUE);
 if(!podiumPeopleRendering){
  double floor=titlePitAuthored(race.track)?.065:0;auto projection=sunlightProjection(pitSceneSun);glDepthMask(GL_FALSE);
  if(shadowStencil){glEnable(GL_STENCIL_TEST);glStencilMask(0xff);glStencilFunc(GL_NOTEQUAL,1,0xff);glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glColor4f(.025f,.035f,.045f,.64f);}else glColor3f(.10f,.12f,.14f);
  glPushMatrix();glTranslated(foot.x,floor+.027,foot.z);glMultMatrixd(projection.data());glTranslated(0,foot.y-low-floor,0);glRotated(yaw*180/apex::pi,0,1,0);glBegin(GL_TRIANGLES);for(auto&t:mesh.triangles)for(auto i:t)v(points[i]);glEnd();glPopMatrix();glDepthMask(GL_TRUE);glDisable(GL_BLEND);glDisable(GL_STENCIL_TEST);
 }

 glEnable(GL_TEXTURE_2D);preparePersonTexture(im,id,team,recolour);glBindTexture(GL_TEXTURE_2D,id);
 glPushMatrix();glTranslated(foot.x,foot.y-low,foot.z);glRotated(yaw*180/apex::pi,0,1,0);glBegin(GL_TRIANGLES);
 for(const auto&t:mesh.triangles){RGB flat{};if(!person){Vec a=points[t[1]]-points[t[0]],b=points[t[2]]-points[t[0]],n{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};flat=lightAt(n,true,points[t[0]].y-low);}for(auto i:t){RGB shade=person?smoothLight[i]:flat;glColor3f(shade.r,shade.g,shade.b);
 glTexCoord2f(mesh.vertices[i].uv[0],mesh.vertices[i].uv[1]);v(points[i]);}}

 glEnd();
 // A photographer's near-camera flash lights the visible subject, not the HUD
 // or the entire screen. Reuse posed vertices/normals; no second skinning pass.
 if(podiumPeopleRendering&&podiumLightingEnabled&&podiumFlashAmount>.001){
  glDisable(GL_TEXTURE_2D);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);glDepthMask(GL_FALSE);glDepthFunc(GL_LEQUAL);glBegin(GL_TRIANGLES);
  for(const auto&t:mesh.triangles){Vec flat{};if(!person){Vec a=points[t[1]]-points[t[0]],b=points[t[2]]-points[t[0]];flat={a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
   for(auto i:t){Vec n=person?smoothNormals[i]:flat;double d=length(n),facing=d>1e-8?clamp((n.y*.25+n.z)/(d*1.0307764),0,1):0;glColor4f(.82f,.88f,1.f,float(podiumFlashAmount*.58*(.1+.9*facing)));v(points[i]);}
  }glEnd();
 }
 glPopMatrix();glPopAttrib();
}
void drawCharacterDesign(int model,const CharacterDesign::Pose&pose,Vec foot,double yaw,double low,RGB team){
 const auto&mesh=characterDesign.models[std::clamp(model,0,3)];std::vector<Vec>points;points.reserve(mesh.vertices.size());for(const auto&v:mesh.vertices)points.push_back(CharacterDesign::skin(v,pose));
 uint64_t palette=model==0?(uint64_t(std::lround(team.r*255))<<16|uint64_t(std::lround(team.g*255))<<8|uint64_t(std::lround(team.b*255))):0;
 auto&id=characterDesignTextures[(uint64_t(mesh.texture)<<32)|palette];drawTexturedPerson(points,mesh,characterDesign.textures[mesh.texture],id,foot,yaw,low,team,model==0);
}
void drawNativePitCrew(const NativePitCrew::Pose&pose,double floor,int kind,int crew=0){
 auto joints=nativePitCrew.deform(pose);std::vector<Vec>points;points.reserve(nativePitCrew.vertices.size());for(const auto&v:nativePitCrew.vertices)points.push_back(NativePitCrew::skin(v,joints));
 double low=1e9;for(auto p:points)low=std::min(low,p.y);Vec foot{};size_t count=0;for(auto p:points)if(p.y<low+.02){foot=foot+p;count++;}if(count)floor+=titlePitFloorOffset(race.track,foot*(1./count));
 kind=std::clamp(kind,0,7);preparePitCrewTexture(kind);
 drawTexturedPerson(points,nativePitCrew,nativePitCrew,nativePitTextures[kind],{0,floor,0},0,0,{1,1,1},false,crew);
}

void drawPeopleDesign(int model,const PeopleDesign::Pose&pose,Vec foot,double yaw,double low,RGB team){
 if(characterDesign.loaded()){drawCharacterDesign(model==2?1:0,pose,foot,yaw,low,team);return;}
 model=std::clamp(model,0,2);const auto&mesh=peopleDesign.models[model];std::vector<std::array<Vec,3>>points(mesh.size());
 for(size_t i=0;i<mesh.size();i++)for(int k=0;k<3;k++)points[i][k]=PeopleDesign::point(mesh[i],k,pose);
 glPushAttrib(GL_ALL_ATTRIB_BITS);glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);glDepthMask(GL_TRUE);
 if(!podiumPeopleRendering){
  double floor=titlePitAuthored(race.track)?.065:(foot.x<-1.5?.05:0);auto projection=sunlightProjection(pitSceneSun);glDepthMask(GL_FALSE);
  if(shadowStencil){glEnable(GL_STENCIL_TEST);glStencilMask(0xff);glStencilFunc(GL_NOTEQUAL,1,0xff);glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glColor4f(.025f,.035f,.045f,.64f);}else glColor3f(.10f,.12f,.14f);
  glPushMatrix();glTranslated(foot.x,floor+.027,foot.z);glMultMatrixd(projection.data());glTranslated(0,foot.y-low-floor,0);glRotated(yaw*180/apex::pi,0,1,0);glBegin(GL_TRIANGLES);for(auto&t:points)for(auto p:t)v(p);glEnd();glPopMatrix();glDepthMask(GL_TRUE);glDisable(GL_BLEND);glDisable(GL_STENCIL_TEST);
 }
 glPushMatrix();glTranslated(foot.x,foot.y-low,foot.z);glRotated(yaw*180/apex::pi,0,1,0);
 int texture=-2;bool begun=false;
 for(size_t i=0;i<mesh.size();i++){
  const auto&t=mesh[i];if(t.texture!=texture){if(begun)glEnd();texture=t.texture;
   if(texture<0)glDisable(GL_TEXTURE_2D);else{
    glEnable(GL_TEXTURE_2D);auto&im=peopleDesign.textures[texture];uint64_t palette=im.tint?uint64_t(std::lround(team.r*255))<<16|uint64_t(std::lround(team.g*255))<<8|uint64_t(std::lround(team.b*255)):0;auto&id=peopleDesignTextures[(uint64_t(texture)<<32)|palette];
    if(!id){auto pixels=im.rgb;if(im.tint)for(size_t j=0;j<pixels.size();j+=3){auto c=PeopleDesign::recolour({pixels[j],pixels[j+1],pixels[j+2]},{team.r,team.g,team.b});for(int k=0;k<3;k++)pixels[j+k]=c[k];}glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,im.width,im.height,0,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());}else glBindTexture(GL_TEXTURE_2D,id);
   }glBegin(GL_TRIANGLES);begun=true;
  }
  Vec a=points[i][1]-points[i][0],b=points[i][2]-points[i][0],n{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};Vec normal{std::cos(yaw)*n.x+std::sin(yaw)*n.z,n.y,-std::sin(yaw)*n.x+std::cos(yaw)*n.z};double d=length(normal)*length(pitSceneSun),diffuse=d>1e-10?clamp((normal.x*pitSceneSun.x+normal.y*pitSceneSun.y+normal.z*pitSceneSun.z)/d,-1,1):0;
  if(toonRenderer.mode()!=0)diffuse=diffuse>.35?1:diffuse>-.35?0:-1;
  float light=float(whiteWallLitChannel(1,nightWorldLighting?.32+.22*diffuse:.62+.38*diffuse));auto rgb=t.rgb;if(t.tint)rgb={team.r*t.rgb[0]/.88f,team.g*t.rgb[0]/.88f,team.b*t.rgb[0]/.88f};glColor3f(rgb[0]*light,rgb[1]*light,rgb[2]*light);
  for(int k=0;k<3;k++){glTexCoord2f(t.vertices[k].uv[0],t.vertices[k].uv[1]);v(points[i][k]);}
 }
 if(begun)glEnd();glPopMatrix();glPopAttrib();
}
void drawVRPerson(int model,int clip,double key,Vec foot,double yaw,bool loop=true,const Vec*grip=nullptr,double walk=0,double walkKey=0,bool greeting=false,double workerCrouch=-1,const RGB*team=nullptr,int driver=0,const PodiumCeremonyPose*gesture=nullptr,const std::array<VRPeopleMatrix,16>*pitPose=nullptr){
    // No reference people bank is loaded in current builds. Retained historical
    // adapter callers must never index an empty bank if a fallback is requested.
    if(!vrPeople.loaded())return;
    auto suitPalette=racingSuitPalette(team?*team:RGB{.85f,.03f,.04f});
    auto transforms=greeting?vrPeople.standingWave(model,key,model):vrPeople.pose(model,clip,key,loop);
    double low=0;
    if(pitPose){transforms=*pitPose;foot={};yaw=0;}else if(gesture&&podiumMotion.loaded()){
        transforms=podiumMotion.sample(gesture->rank,podiumCeremonyTime()).actors[driver?0:1];foot={};yaw=0;
        if(model<3)for(int c=0;c<3;c++)for(int r=0;r<3;r++)transforms[2].m[c*4+r]*=1.12;
    }else{
    if(workerCrouch>=0)transforms=vrPeople.workerPose(model,workerCrouch);
    // User-requested modest head enlargement, shared by face details and shadow.
    if(model<3)for(int column=0;column<3;column++)for(int row=0;row<3;row++)transforms[2].m[column*4+row]*=1.12;
    if(!greeting&&clip==53)vrPeople.workingFeet(model,transforms,walk,walkKey);
    low=1e9;
    for(int part=0;part<16;part++)for(const auto&t:vrPeople.models[model].parts[part])for(int k=0;k<3;k++){
        auto p=transforms[part].point({t.vertices[k*3],t.vertices[k*3+1],t.vertices[k*3+2]});low=std::min(low,p.y);
    }
    if(grip){
        Vec d=*grip-foot;double cs=std::cos(yaw),sn=std::sin(yaw);Vec local{d.x*cs-d.z*sn,d.y+low,d.x*sn+d.z*cs};
        if(workerCrouch>=0)vrPeople.reachTool(transforms,local);
        else{vrPeople.reach(transforms,3,4,5,local+Vec{.12,0,0});vrPeople.reach(transforms,6,7,8,local+Vec{-.12,0,0});}
    }
    if(gesture&&driver){
        Vec pivot=transforms[0].point({});
        auto bend=VRPeopleMatrix::translate(pivot)*VRPeopleMatrix::rotate(0,-gesture->driverBow*128/apex::pi)*VRPeopleMatrix::translate(pivot*-1);
        for(int part=0;part<=8;part++)transforms[part]=bend*transforms[part];
        if(gesture->driverWave>0){
            double wave=gesture->driverWave,phase=(key-6.35)*5.2;
            Vec shoulder=transforms[3].point({}),rest=transforms[5].point({});
            // Wrist beside the head, elbow down/forward; never a straight salute.
            Vec raised=shoulder+Vec{.12+.045*wave*std::sin(phase),.29+.008*wave*std::cos(phase),.34};
            Vec elbowBend=(transforms[4].point({})-shoulder)*(1-wave)+Vec{.075,-.18,.30}*wave;
            vrPeople.reach(transforms,3,4,5,rest*(1-wave)+raised*wave,elbowBend);
            Vec view=gesture->eye-foot;double angle=std::atan2(view.x,view.z)-yaw;
            auto desired=transforms[5];
            // Local -X is the palm, local -Y the fingers. Keep palm facing audience.
            Vec x{-std::sin(angle),0,-std::cos(angle)},y{0,-1,0};
            Vec z{x.y*y.z-x.z*y.y,x.z*y.x-x.x*y.z,x.x*y.y-x.y*y.x};
            for(int c=0;c<3;c++){Vec axis=c==0?x:c==1?y:z;desired.m[c*4]=axis.x;desired.m[c*4+1]=axis.y;desired.m[c*4+2]=axis.z;}
            desired=desired*VRPeopleMatrix::rotate(0,6*wave*std::sin(phase));
            transforms[5]=blendPersonOrientation(transforms[5],desired,wave);
        }
    }
    if(gesture&&!driver&&gesture->hostTurn>0){
        // Each foot stays planted in world space until its own half of the turn.
        double u=gesture->hostTurn,delta=.10-gesture->hostStartYaw;
        for(int side=0;side<2;side++){
            int thigh=side?13:10,shin=thigh+1,anklePart=thigh+2;
            double f=clamp(u*2-side,0,1),ease=f*f*(3-2*f);
            double angle=gesture->hostStartYaw+delta*ease-yaw,cs=std::cos(angle),sn=std::sin(angle);
            Vec ankle=transforms[anklePart].point({});
            Vec target{cs*ankle.x+sn*ankle.z,ankle.y+.065*std::sin(apex::pi*f),-sn*ankle.x+cs*ankle.z};
            vrPeople.reach(transforms,thigh,shin,anklePart,target);
            auto orient=VRPeopleMatrix::rotate(1,-angle*128/apex::pi);
            auto base=transforms[anklePart];base.m[12]=base.m[13]=base.m[14]=0;
            transforms[anklePart]=VRPeopleMatrix::translate(target)*orient*base;
        }
    }
    if(gesture&&!driver){
        // Constrain the whole shoe to the highest tread beneath its footprint.
        // This runs after walking/turn IK, and preserves the shoe's orientation.
        for(int side=0;side<2;side++){
            int thigh=side?13:10,shin=thigh+1,shoe=thigh+2;
            for(int iteration=0;iteration<4;iteration++){
                double sole=1e9,support=.016,cs=std::cos(yaw),sn=std::sin(yaw);
                for(const auto&t:vrPeople.models[model].parts[shoe])for(int k=0;k<3;k++){
                    Vec local=transforms[shoe].point({t.vertices[k*3],t.vertices[k*3+1],t.vertices[k*3+2]});
                    Vec world=foot+Vec{local.x*cs+local.z*sn,local.y-low,-local.x*sn+local.z*cs};
                    sole=std::min(sole,world.y);support=std::max(support,podiumSupportHeight(world,gesture->rank));
                }
                double lift=support-sole;if(lift<=.001)break;
                auto orientation=transforms[shoe];Vec ankle=orientation.point({});ankle.y+=lift+.003;
                vrPeople.reach(transforms,thigh,shin,shoe,ankle);
                Vec corrected=transforms[shoe].point({});orientation.m[12]=corrected.x;orientation.m[13]=corrected.y;orientation.m[14]=corrected.z;transforms[shoe]=orientation;
            }
            double sole=1e9,support=.016,cs=std::cos(yaw),sn=std::sin(yaw);
            for(const auto&t:vrPeople.models[model].parts[shoe])for(int k=0;k<3;k++){
                Vec local=transforms[shoe].point({t.vertices[k*3],t.vertices[k*3+1],t.vertices[k*3+2]});
                Vec world=foot+Vec{local.x*cs+local.z*sn,local.y-low,-local.x*sn+local.z*cs};
                sole=std::min(sole,world.y);support=std::max(support,podiumSupportHeight(world,gesture->rank));
            }
            podiumShoePenetration=std::max(podiumShoePenetration,support-sole);
        }
    }
    }
    if(model>=3&&characterDesign.loaded()){drawCharacterDesign(driver?0:1,transforms,foot,yaw,low,driver?suitPalette.main:RGB{1,1,1});return;}
    if(model>=3&&peopleDesign.loaded()){drawPeopleDesign(driver?(driver==2?1:0):2,transforms,foot,yaw,low,driver?suitPalette.main:(team?*team:RGB{.88f,.025f,.035f}));return;}
    if(!podiumPeopleRendering)pitPersonShadow(model,transforms,foot,yaw,low);
    glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_POLYGON_BIT);
    glDisable(GL_LIGHTING);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);glDepthMask(GL_TRUE);
    glPushMatrix();glTranslated(foot.x,foot.y-low,foot.z);glRotated(yaw*180/apex::pi,0,1,0);
    for(int part=0;part<16;part++){
        glPushMatrix();glMultMatrixd(transforms[part].m.data());GLdouble m[16];glGetDoublev(GL_MODELVIEW_MATRIX,m);
        // Use the bare-headed source variant for every worker; replace headgear with a cap.
        const auto&partMesh=vrPeople.models[model>=3&&part==2?3:model].parts[part];
        glBegin(GL_TRIANGLES);for(const auto&t:partMesh){
            const float*n=t.normal;Vec normal{m[0]*n[0]+m[4]*n[1]+m[8]*n[2],m[1]*n[0]+m[5]*n[1]+m[9]*n[2],-(m[2]*n[0]+m[6]*n[1]+m[10]*n[2])};
            auto material=t;
            if(model<3){
                if(part==0||part==1){material.rgb[0]=.94f;material.rgb[1]=.94f;material.rgb[2]=.91f;}
                if(part==3||part==4||part==6||part==7){material.rgb[0]=.88f;material.rgb[1]=.025f;material.rgb[2]=.035f;}
                if((part==9||part==12||part==15)&&t.rgb[0]>.98f&&t.rgb[1]>.98f&&t.rgb[2]>.98f){material.rgb[0]=.88f;material.rgb[1]=.025f;material.rgb[2]=.035f;}
            }
            if(model<3&&part==2){
                double loX=1,hiX=-1,loY=1,hiY=-1,loZ=1;
                for(int k=0;k<3;k++){loX=std::min(loX,double(t.vertices[k*3]));hiX=std::max(hiX,double(t.vertices[k*3]));loY=std::min(loY,double(t.vertices[k*3+1]));hiY=std::max(hiY,double(t.vertices[k*3+1]));loZ=std::min(loZ,double(t.vertices[k*3+2]));}
                bool hairColour=model==0?t.rgb[0]>.99f&&t.rgb[1]>.12f&&t.rgb[1]<.20f&&t.rgb[2]<.01f:t.rgb[0]<.11f&&t.rgb[1]<.01f&&t.rgb[2]<.01f;
                bool oldBrow=hairColour&&loY>.008&&hiY<.041&&loZ>.05&&hiX-loX>.035;
                if(oldBrow){material.rgb[0]=.935f;material.rgb[1]=.806f;material.rgb[2]=.548f;}
                else if(hairColour&&(hiY>.04||loY<-.04||loZ<.05)){material.rgb[0]=.32f;material.rgb[1]=.13f;material.rgb[2]=.045f;}
            }
            if(model>=3){
                if(part==2&&t.rgb[0]<.10f&&t.rgb[1]<.10f&&t.rgb[2]<.10f){
                    double top=-1,front=1;
                    for(int k=0;k<3;k++){top=std::max(top,double(t.vertices[k*3+1]));front=std::min(front,double(t.vertices[k*3+2]));}
                    if(top<.115&&front>.065){material.rgb[0]=.935f;material.rgb[1]=.742f;material.rgb[2]=.484f;}
                }
                if(driver&&part!=2&&part!=5&&part!=8){
                    Vec mid{};for(int k=0;k<3;k++)mid=mid+Vec{t.vertices[k*3],t.vertices[k*3+1],t.vertices[k*3+2]}*(1./3);
                    RGB c=suitPalette.main;
                    if(part==1&&(std::abs(mid.x)>.09||mid.y>.285))c=suitPalette.side;
                    if(part==0||part==9)c=suitPalette.main;
                    if(part==3||part==6)c=std::abs(mid.x)>.025?suitPalette.side:suitPalette.main;
                    if(part==4||part==7)c=mid.y<-.21?suitPalette.accent:suitPalette.main;
                    if(part==10||part==13)c=std::abs(mid.x)>.045?suitPalette.side:suitPalette.main;
                    if(part==11||part==14)c=mid.y<-.22?suitPalette.accent:suitPalette.main;
                    if(part==12||part==15)c=suitPalette.accent;
                    material.rgb[0]=c.r;material.rgb[1]=c.g;material.rgb[2]=c.b;
                }
                else if(!driver&&part>=9){material.rgb[0]=material.rgb[1]=material.rgb[2]=.018f;}
                else if(!driver&&(part==0||part==1||part==3||part==6)){
                    bool uniform=(t.rgb[0]>.99f&&t.rgb[1]<.01f&&t.rgb[2]<.01f)||(t.rgb[2]>.99f&&t.rgb[0]<.01f&&t.rgb[1]<.01f);
                    bool stripe=t.rgb[0]>.99f&&t.rgb[1]>.99f&&t.rgb[2]<.01f;
                    if(uniform&&team){material.rgb[0]=team->r;material.rgb[1]=team->g;material.rgb[2]=team->b;}
                    if(stripe){material.rgb[0]=material.rgb[1]=material.rgb[2]=.018f;}
                }
            }
            auto rgb=std::array<float,3>{material.rgb[0],material.rgb[1],material.rgb[2]};glColor3fv(rgb.data());for(int k=0;k<3;k++){
                Vec point{t.vertices[k*3],t.vertices[k*3+1],t.vertices[k*3+2]};
                if(driver){
                    if(part==1)point.x*=.83+.24*clamp((point.y+.004)/.406,0,1);
                    else if(part==0||part==9)point.x*=.88;
                    else if(part==3||part==4||part==6||part==7||part==10||part==11||part==13||part==14)point.x*=.90;
                }
                v(point);
            }
        }glEnd();if(driver)racingSuitDetails(part,suitPalette);if(model<3&&part==1){
            // Red diagonal sash on the white torso, following the supplied outfit.
            quad({-.10,.29,.112},{-.065,.29,.112},{.10,.055,.112},{.065,.055,.112},{.88f,.025f,.035f});
        }
        if(model<3&&part==9)pitHostessSkirt();if(model<3&&part==2)pitHostessBrows(model);if(model>=3&&part==2&&(!driver||driver==2))pitWorkerCap(team?*team:RGB{.86f,.025f,.035f});glPopMatrix();
    }
    glPopMatrix();glPopAttrib();
}
// Original faceted pit crew; articulated limbs keep hands on tools/tyres.
void pitCrew(Vec foot,Vec hands,double crouch,RGB suit,double sway=0,double walk=0,double walkPhase=0,bool holding=false,int workerModel=3){
    double floorDelta=titlePitFloorOffset(race.track,foot);foot.y+=floorDelta;hands.y+=floorDelta;
    if(vrPeople.loaded()){
        Vec facing=hands-foot;int model=workerModel;
        drawVRPerson(model,53,0,foot,std::atan2(facing.x,facing.z),true,holding||crouch>.1?&hands:nullptr,walk,walkPhase,false,crouch,&suit);return;
    }
    RGB dark{.045f,.055f,.07f},white{.91f,.93f,.94f};
    Vec forward=hands-foot;forward.y=0;double distance=length(forward);
    forward=distance>.01?forward*(1/distance):Vec{1,0,0};Vec side{forward.z,0,-forward.x};
    Vec hip=foot+Vec{0,1.12-.70*crouch,0},shoulder=hip+Vec{0,.46,0}+forward*(.14*crouch);
    hip.y+=.018*walk*std::abs(std::sin(walkPhase));shoulder.y+=.018*walk*std::abs(std::sin(walkPhase));
    for(int sign:{-1,1}){
        // Half-cycle planted foot, half-cycle raised return: avoid continuous skating.
        double phase=(walkPhase+(sign>0?apex::pi:0))/(2*apex::pi);phase-=std::floor(phase);
        double stride=(phase<.5?phase-.25:.75-phase)*(2*apex::pi/18)*walk;
        double stepLift=phase<.5?0:std::sin((phase-.5)*2*apex::pi)*.10*walk;
        Vec ankle=foot+side*(sign*.14)+Vec{0,.09+stepLift,0}+forward*stride,knee=foot+side*(sign*.18)+Vec{0,.56-.245*crouch+stepLift*.5,0}+forward*(.25*crouch+stride*.5);
        beam(ankle,knee,.19,suit);beam(knee,hip+side*(sign*.10),.22,suit);
        glPushMatrix();glTranslated(ankle.x,foot.y+stepLift,ankle.z);glRotated(std::atan2(forward.x,forward.z)*180/apex::pi,0,1,0);box(0,0,.07,.23,.13,.35,dark);glPopMatrix();
        Vec arm=shoulder+Vec{0,-.04,0}+side*(sign*.20),hand=hands+side*(sign*.12);
        // Fixed upper/forearm lengths: a distant tool cannot stretch the arms.
        Vec reach=hand-arm;double reachLength=length(reach);if(reachLength>.59)hand=arm+reach*(.59/reachLength);
        reach=hand-arm;reachLength=length(reach);Vec axis=reachLength>.001?reach*(1/reachLength):forward;
        Vec bend=side*sign+Vec{0,.25,0};bend=bend-axis*(bend.x*axis.x+bend.y*axis.y+bend.z*axis.z);bend=bend*(1/std::max(.001,length(bend)));
        Vec elbow=(arm+hand)*.5+bend*std::sqrt(std::max(0.,.30*.30-reachLength*reachLength*.25));
        beam(arm,elbow,.18,suit);beam(elbow,hand,.16,white);
        box(hand.x,hand.y-.07,hand.z,.16,.14,.17,dark);
    }
    beam(hip,shoulder,.36,suit);beam(shoulder+Vec{0,-.07,0}-side*.22,shoulder+Vec{0,-.07,0}+side*.22,.12,white);
    Vec head=shoulder+Vec{0,.25,0};
    beam(shoulder+Vec{0,.05,0},head+Vec{0,-.10,0},.105,{.79f,.58f,.43f});
    glPushMatrix();glTranslated(head.x,head.y,head.z);glScaled(.84,.84,.84);glTranslated(-head.x,-head.y,-head.z);
    // Smaller face and cap keep a natural head/body ratio.
    RGB skin{.79f,.58f,.43f},cap{suit.r*.70f,suit.g*.70f,suit.b*.70f};
    for(int row=0;row<3;row++)for(int k=0;k<8;k++){
        const double ys[]={-.13,-.055,.12,.17},rs[]={.075,.13,.125,.085};
        auto at=[&](int r,int n){double a=n*apex::pi/4;return head+side*(rs[r]*std::cos(a))+forward*(rs[r]*std::sin(a))+Vec{0,ys[r],0};};
        float shade=.80f+.045f*(k%4);RGB col=row==2?dark:skin;quad(at(row,k),at(row+1,k),at(row+1,k+1),at(row,k+1),{col.r*shade,col.g*shade,col.b*shade});
    }
    for(int k=0;k<8;k++){
        auto ring=[&](double y,double radius,int n){double a=n*apex::pi/4;return head+side*(radius*std::cos(a))+forward*(radius*std::sin(a))+Vec{0,y,0};};
        quad(ring(.11,.145,k),ring(.22,.10,k),ring(.22,.10,k+1),ring(.11,.145,k+1),cap);
        quad(ring(.22,.10,k),head+Vec{0,.245,0},head+Vec{0,.245,0},ring(.22,.10,k+1),cap);
    }
    Vec brim=head+forward*.13+Vec{0,.12,0};
    quad(brim-side*.15,brim+side*.15,brim+side*.13+forward*.18,brim-side*.13+forward*.18,cap);
    for(int sign:{-1,1}){Vec eye=head+forward*.126+side*(sign*.046)+Vec{0,.015,0};box(eye.x,eye.y,eye.z,.018,.018,.018,dark);}
    glPopMatrix();
}

// Original adult promotional staff with elongated fashion-model proportions.
void pitFigureLimb(Vec a,Vec b,double r0,double r1,RGB col){
    Vec axis=b-a;double len=length(axis);if(len<.001)return;axis=axis*(1/len);
    Vec side=std::abs(axis.y)>.95?Vec{1,0,0}:Vec{axis.z,0,-axis.x};side=side*(1/length(side));Vec depth{side.y*axis.z-side.z*axis.y,side.z*axis.x-side.x*axis.z,side.x*axis.y-side.y*axis.x};
    for(int k=0;k<6;k++){
        double u=k*apex::pi/3,w=(k+1)*apex::pi/3;Vec d0=side*std::cos(u)+depth*std::sin(u),d1=side*std::cos(w)+depth*std::sin(w);
        float shade=.78f+.055f*(k%4);quad(a+d0*r0,a+d1*r0,b+d1*r1,b+d0*r1,{col.r*shade,col.g*shade,col.b*shade});
    }
}
namespace courseTex {
constexpr RGB visitorShirts[]={{.92f,.16f,.09f},{.04f,.49f,.63f},{.94f,.68f,.09f},
    {.88f,.91f,.95f},{.26f,.28f,.71f},{.12f,.64f,.43f},{.96f,.52f,.08f},{.17f,.35f,.76f},
    {.72f,.13f,.24f},{.93f,.85f,.67f},{.35f,.23f,.59f},{.08f,.55f,.62f}};
constexpr RGB complexion[]={{.95f,.69f,.50f},{.70f,.41f,.25f},{.97f,.77f,.61f},{.49f,.28f,.17f}};
void visitorBody(int i){
    RGB skin=complexion[i%4],shirt=visitorShirts[i],hair=i%3==1?RGB{.31f,.15f,.065f}:RGB{.105f,.073f,.063f};
    RGB jeans=i%3==0?RGB{.13f,.17f,.24f}:RGB{.17f,.25f,.36f},white{.94f,.94f,.91f};
    for(int side:{-1,1}){
        Vec ankle{side*.15,.085,.055*side},knee{side*.123,.49,.055},hip{side*.095,.92,0};
        pitFigureLimb(ankle,knee,.064,.082,jeans);
        pitFigureLimb(knee,hip,.082,.10,jeans);
        stoneEllipsoid(ankle+Vec{0,-.02,.048},.084,.067,.148,white);
    }
    stoneEllipsoid({0,.915,0},.195,.12,.139,jeans);
    pitFigureLimb({0,.918,0},{0,1.38,0},.208,.247,shirt);
    stoneEllipsoid({0,1.36,0},.234,.107,.143,shirt);
    pitFigureLimb({0,1.42,0},{0,1.56,0},.076,.065,skin);
    stoneEllipsoid({0,1.45,0},.115,.023,.11,white);
    if(i%2==0)pitFigureLimb({0,1.149,0},{0,1.208,0},.233,.239,white);
    glPushMatrix();glTranslated(0,1.635,.024);glRotated(i%2?12:-9,0,1,0);
    stoneEllipsoid({0,0,0},.132,.165,.132,skin);
    stoneEllipsoid({0,.068,-.033},.147,.126,.138,hair);
    if(i%3==1)stoneEllipsoid({0,-.064,-.12},.153,.21,.083,hair);
    for(int side:{-1,1}){
        stoneEllipsoid({side*.124,-.008,0},.024,.038,.024,skin);
        stoneEllipsoid({side*.047,.002,.124},.014,.018,.011,hair);
    }
    stoneEllipsoid({0,-.033,.13},.018,.021,.018,skin);
    stoneEllipsoid({0,-.077,.111},.032,.009,.008,{.44f,.13f,.09f});
    if(i%3==0){
        stoneEllipsoid({0,.119,-.004},.155,.103,.156,shirt);
        stoneEllipsoid({0,.088,.132},.145,.015,.112,shirt);
    }
    glPopMatrix();
}
void drawBridgeVisitors(Vec eye,Vec target){
    if(!bridgeReady||race.track.kind!=0||forceProceduralScene)return;
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);
    glDisable(GL_ALPHA_TEST);glDepthMask(GL_TRUE);
    for(int i=0;i<12;i++){
        Vec foot=bridgeFeet[i],delta=foot+Vec{0,1,0}-eye;
        if(length(delta)>265||delta.x*(target.x-eye.x)+delta.z*(target.z-eye.z)<0)continue;
        glPushMatrix();glTranslated(foot.x,foot.y,foot.z);
        glRotated((i<6?77:96)+(i%2?6:-6),0,1,0);
        double scale=1.04+.017*((i*3+1)%4);
        glScaled(scale,scale,scale);
        if(visitorLists)glCallList(visitorLists+i);else visitorBody(i);
        const double phase=parkRideTime*(4.5+.25*(i%5))+2.37*i;
        const RGB skin=complexion[i%4],shirt=visitorShirts[i];
        for(int side:{-1,1}){
            Vec shoulder{.20*side,1.365,0},elbow,wrist;
            if(i%3==1){
                // Hands meet at the chest; the elbows stay below the shoulders.
                double spread=.122+.068*std::cos(phase*1.8);
                elbow={side*.276,1.15,.21};
                wrist={side*spread,1.35,.36};
            }else if(side==(i%2?1:-1)){
                double wave=.47*std::sin(phase);
                elbow={side*.39,1.58,.11};
                wrist=elbow+Vec{.29*std::sin(wave),.29*std::cos(wave),.04};
            }else{
                elbow={side*.268,1.09,.107};
                wrist={side*.24,.95,.36};
            }
            Vec cuff=shoulder+(elbow-shoulder)*.69;
            stoneEllipsoid(shoulder,.088,.096,.096,shirt);
            pitFigureLimb(shoulder,cuff,.09,.078,shirt);
            pitFigureLimb(cuff,elbow,.063,.058,skin);
            pitFigureLimb(elbow,wrist,.058,.043,skin);
            stoneEllipsoid(wrist,.055,.079,.046,skin);
        }
        glPopMatrix();
    }
    glPopAttrib();
}
}
void drawSideHostess(Vec foot,double time,int model,const SideHostess::Pose*authored=nullptr,double angle=26,bool alignFloor=true){
 model=std::clamp(model,0,2);auto pose=authored?*authored:sideHostess.pose(model,time);
 if(characterDesign.loaded()){CharacterDesign::Pose parts;for(int i=0;i<16;i++)parts[i]=pose[i]*CharacterDesign::inverseRigid(sideHostess.models[model].inverseBind[i]);double floor=alignFloor?(podiumPeopleRendering?.016:titlePitAuthored(race.track)?.065:0):0;foot.y+=floor;drawCharacterDesign(model==1?2:3,parts,foot,angle*apex::pi/180,0,{1,1,1});return;}
 const auto&mesh=sideHostess.models[model];
 std::vector<std::array<Vec,3>>points(mesh.triangles.size());
 for(size_t i=0;i<mesh.triangles.size();i++)for(int k=0;k<3;k++)points[i][k]=SideHostess::skin(mesh.triangles[i].vertices[k],pose);
 double floor=alignFloor?(podiumPeopleRendering?.016:titlePitAuthored(race.track)?.065:0):0;foot.y+=floor;
 glPushAttrib(GL_ALL_ATTRIB_BITS);glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);glDepthMask(GL_TRUE);
 if(!podiumPeopleRendering){
  auto projection=sunlightProjection(pitSceneSun);glDepthMask(GL_FALSE);
  if(shadowStencil){glEnable(GL_STENCIL_TEST);glStencilMask(0xff);glStencilFunc(GL_NOTEQUAL,1,0xff);glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glColor4f(.025f,.035f,.045f,.62f);}else glColor3f(.10f,.12f,.14f);
  glPushMatrix();glTranslated(foot.x,floor+.027,foot.z);glMultMatrixd(projection.data());glTranslated(0,foot.y-floor,0);glRotated(angle,0,1,0);
  glBegin(GL_TRIANGLES);for(const auto&t:points)for(auto p:t)v(p);glEnd();glPopMatrix();glDepthMask(GL_TRUE);glDisable(GL_BLEND);glDisable(GL_STENCIL_TEST);
 }
 glPushMatrix();glTranslated(foot.x,foot.y,foot.z);glRotated(angle,0,1,0);
 int texture=-2;bool begun=false;
 for(size_t i=0;i<mesh.triangles.size();i++){
  const auto&t=mesh.triangles[i];if(t.texture!=texture){
   if(begun)glEnd();texture=t.texture;
   if(texture<0)glDisable(GL_TEXTURE_2D);
   else{
    glEnable(GL_TEXTURE_2D);auto&id=sideHostessTextures[texture];auto&im=sideHostess.textures[texture];
    if(!id){glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,im.width,im.height,0,GL_RGB,GL_UNSIGNED_BYTE,im.rgb.data());}else glBindTexture(GL_TEXTURE_2D,id);
   }
   glBegin(GL_TRIANGLES);begun=true;
  }
  Vec a=points[i][1]-points[i][0],b=points[i][2]-points[i][0],n{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
  double yaw=angle*apex::pi/180;Vec normal{std::cos(yaw)*n.x+std::sin(yaw)*n.z,n.y,-std::sin(yaw)*n.x+std::cos(yaw)*n.z};
  double divisor=length(normal)*length(pitSceneSun),diffuse=divisor>1e-10?clamp((normal.x*pitSceneSun.x+normal.y*pitSceneSun.y+normal.z*pitSceneSun.z)/divisor,-1,1):0;
  if(toonRenderer.mode()!=0)diffuse=diffuse>.35?1:diffuse>-.35?0:-1;
  // Continuous light for the new UV artwork, with broad sky fill for white
  // cloth, with stronger facet contrast. Avoid the reference palette LUT on RGB textures.
  float light=float(whiteWallLitChannel(1,nightWorldLighting?.32+.22*diffuse:.62+.38*diffuse));
  glColor3f(t.vertices[0].rgb[0]*light,t.vertices[0].rgb[1]*light,t.vertices[0].rgb[2]*light);
  for(int k=0;k<3;k++){glTexCoord2f(t.vertices[k].uv[0],t.vertices[k].uv[1]);v(points[i][k]);}
 }
 if(begun)glEnd();glPopMatrix();glPopAttrib();
}
void pitHostess(Vec foot,double time,int index,bool original=false){
    foot.y+=titlePitFloorOffset(race.track,foot);
    if(!original&&nativePodium.loaded()){
      int actor=NativePodium::pitHostessActor(index);auto frame=podiumPeopleRendering?nativePodium.pitHostess(index,time):nativePodium.serviceHostess(index,time);const auto&mesh=nativePodium.models[actor];auto joints=nativePodium.deform(actor,frame);
      std::vector<Vec>points;points.reserve(mesh.vertices.size());double sole=100;
      for(size_t i=0;i<mesh.vertices.size();i++){auto p=nativePodium.skin(actor,i,frame,joints);points.push_back(p);sole=std::min(sole,p.y);}
      foot.y+=titlePitAuthored(race.track)?.065:0;
      drawTexturedPerson(points,mesh,mesh,nativePodiumTextures[actor],foot,podiumPeopleRendering?26*apex::pi/180:std::atan2(-foot.x,4.8),sole,{1,1,1},false);return;
    }
    if(!original&&sideHostess.loaded()){drawSideHostess(foot,time,index%3);return;}
    if(!original&&vrPeople.loaded()){drawVRPerson(index%3,57,time,foot,26*apex::pi/180,true,nullptr,0,0,true);return;}
    RGB white{.91f,.91f,.89f},black{.035f,.035f,.045f},skin{.88f,.66f,.50f},hair=index==1?RGB{.58f,.17f,.035f}:RGB{.035f,.03f,.035f};
    RGB trim{.83f,.025f,.045f},blue{.025f,.07f,.48f};
    glPushMatrix();glTranslated(foot.x,foot.y,foot.z);glRotated(26,0,1,0);
    // Longer bare legs, white heels and a relaxed weight-bearing stance.
    double hipShift=0;
    for(int sign:{-1,1}){
        Vec ankle{sign*.105,.10,sign*.035},knee{sign*.075,.64,sign*.02},hip{sign*.12+hipShift,1.155,0};
        pitFigureLimb(ankle,knee,.032,.054,skin);pitFigureLimb(knee,hip,.054,.082,skin);

        // Separate slim rear heel, raised arch and forward toe sole.
        box(ankle.x,.005,ankle.z-.055,.035,.095,.035,white);
        box(ankle.x,.015,ankle.z+.075,.105,.035,.105,white);
        beam({ankle.x,.10,ankle.z-.035},{ankle.x,.045,ankle.z+.105},.085,white);
    }
    glTranslated(0,.10,0); // Slightly longer legs, retaining the fitted torso proportions.
    auto section=[&](double y0,double x0,double z0,double y1,double x1,double z1,RGB col,bool checks=false){
        int rows=checks?std::max(1,int((y1-y0)/.045)):1,columns=checks?16:8;
        auto at=[&](double u,int n){double a=(n+.5)*2*apex::pi/columns;return Vec{hipShift+(x0+(x1-x0)*u)*std::cos(a),y0+(y1-y0)*u,(z0+(z1-z0)*u)*std::sin(a)};};
        for(int row=0;row<rows;row++)for(int k=0;k<columns;k++){
            float shade=.78f+.045f*((k/2)%5);RGB c=checks?((k+row)%2?white:black):col;
            quad(at(double(row)/rows,k),at(double(row)/rows,k+1),at(double(row+1)/rows,k+1),at(double(row+1)/rows,k),{c.r*shade,c.g*shade,c.b*shade});
        }
    };
    // Reference-inspired adult one-piece swimsuit: red body, blue top/hip borders.
    section(.98,.15,.105,1.07,.22,.13,skin);section(1.07,.22,.13,1.22,.095,.078,skin);
    section(1.135,.17,.108,1.22,.095,.078,trim);
    section(1.22,.095,.078,1.43,.155,.105,trim);
    section(1.43,.155,.105,1.49,.165,.10,blue);
    section(1.49,.165,.10,1.57,.17,.09,skin);
    for(int face:{-1,1}){
        double z=face*.14;
        quad({hipShift-.095,1.225,z},{hipShift+.095,1.225,z},{hipShift, .985,z},{hipShift,.985,z},trim);
        for(int sign:{-1,1})quad({hipShift+sign*.095,1.225,z+face*.002},{hipShift+sign*.22,1.11,z+face*.002},{hipShift+sign*.025,1.005,z+face*.002},{hipShift,.985,z+face*.002},blue);
    }
    for(int sign:{-1,1})beam({hipShift+sign*.13,1.47,.07},{hipShift+sign*.145,1.56,0},.018,blue);
    pitFigureLimb({hipShift,1.55,0},{hipShift,1.72,0},.05,.042,skin);
    // Small eight-sided head (roughly eight heads tall), with a tapered jaw.
    section(1.70,.055,.062,1.77,.094,.086,skin);section(1.77,.094,.086,1.89,.092,.084,skin);
    section(1.89,.092,.084,1.945,.066,.064,skin);
    section(1.93,.105,.093,1.975,.055,.055,hair);section(1.975,.055,.055,1.99,0,0,hair);
    for(int sign:{-1,1}){
        box(hipShift+sign*.096,1.76,-.025,.025,.175,.12,hair);
        box(hipShift+sign*.034,1.84,.085,.025,.016,.008,white);
        box(hipShift+sign*.032,1.841,.091,.014,.015,.006,{.055f,.045f,.04f});
        box(hipShift+sign*.030,1.848,.096,.006,.006,.004,white);
        box(hipShift+sign*.058,1.805,.078,.027,.012,.009,{.84f,.43f,.40f});
    }
    quad({hipShift-.019,1.790,.09},{hipShift,1.784,.094},{hipShift+.019,1.790,.09},{hipShift,1.780,.094},{.66f,.22f,.24f});
    box(hipShift,index==1?1.77:1.62,-.085,.18,index==1?.17:.32,.055,hair);
    // One hand rests at the hip; the other gives a slow, extended wave.
    Vec shoulder{hipShift-.17,1.55,0},elbow{hipShift-.28,1.30,.02},hand{hipShift-.16,1.13,.11};
    pitFigureLimb(shoulder,elbow,.041,.034,skin);pitFigureLimb(elbow,hand,.033,.025,skin);
    box(hand.x,hand.y-.025,hand.z,.065,.09,.035,skin);
    double wave=std::sin(time*3.2+index*1.8),bob=std::cos(time*3.2+index*1.8);
    elbow={hipShift+.32,1.80,.015};hand={hipShift+.40+wave*.075,2.075+bob*.02,.03};
    pitFigureLimb({hipShift+.17,1.55,0},elbow,.041,.032,skin);pitFigureLimb(elbow,hand,.032,.023,skin);
    glPushMatrix();glTranslated(hand.x,hand.y,hand.z);glRotated(-wave*16,0,0,1);box(0,-.02,0,.065,.105,.035,skin);glPopMatrix();
    glPopMatrix();
}
void drawAuthoredPit(int kind,double time){
 const auto&mesh=modelMesh(kind);auto frame=pitMotion.sample(time);auto team=pitTeamColors[kind];double floor=titlePitAuthored(race.track)?.065:0;
 for(size_t i=0;i<mesh.pivots.size();i++){
  const auto&p=mesh.pivots[i];auto wheel=pitMotion.wheel(time,int(i),{p[0],p[1],p[2]},int(mesh.pivots.size()));
  for(int role=0;role<2;role++){if(nativePitCrew.loaded()){drawNativePitCrew(nativePitCrew.wheel(time,int(i),role,{p[0],p[1],p[2]},int(mesh.pivots.size()),pitMotion),floor,kind,int(i)*2+role);}else{for(auto&m:wheel.actors[role])PitMotion::shift(m,{0,floor,0});drawVRPerson(3,53,0,{},0,true,nullptr,0,0,false,0,&team,0,nullptr,&wheel.actors[role]);}}
  for(int fresh=0;fresh<2;fresh++){
   if(!pitLooseTyreVisible(time,int(i),fresh))continue;
   auto m=fresh?wheel.newTyre:wheel.oldTyre;PitMotion::shift(m,{0,floor,0});auto position=m.point({});
   pitTyreShadow(kind,int(i)+1,position);glPushMatrix();glMultMatrixd(m.m.data());
   glEnable(GL_LIGHTING);glEnable(GL_COLOR_MATERIAL);glCallList(carLists[kind][0][i+1]);glDisable(GL_LIGHTING);glDisable(GL_COLOR_MATERIAL);glPopMatrix();
  }
  if(wheel.gunVisible){PitMotion::shift(wheel.gun,{0,floor,0});glPushMatrix();glMultMatrixd(wheel.gun.m.data());box(0,-.5,0,1,1,1,{.25f,.28f,.30f});glPopMatrix();}
 }
 for(int i=0;i<2;i++){
  bool gripBar=nativePitCrew.loaded()&&nativePitCrew.jointCount==66;
  if(nativePitCrew.loaded()){
   auto pose=nativePitCrew.jack(time,i,frame);
   drawNativePitCrew(pose,floor,kind,8+i);
   if(gripBar){
    // Follow the final palm positions after the front jack clearing steps.
    auto palm=[&](int wrist){return pose[wrist].point({})*.30+pose[wrist+13].point({})*.70+Vec{0,floor,0};};
    Vec a=palm(11),b=palm(35),mid=(a+b)*.5;
    Vec half=(b-a)*(.32/std::max(.001,length(b-a)));
    Vec hinge=frame.props[10+i].point({0,0,i?-.5:.5})+Vec{0,floor,0};
    beam(hinge,mid,.058,{.8f,.025f,.035f});
    beam(mid-half,mid+half,.036,{.10f,.11f,.12f});
   }
  }else{for(auto&m:frame.actors[8+i])PitMotion::shift(m,{0,floor,0});drawVRPerson(3,53,0,{},0,true,nullptr,0,0,false,0,&team,0,nullptr,&frame.actors[8+i]);}
  for(int part=0;part<3;part++){if(gripBar&&part==1)continue;PitMotion::shift(frame.props[8+part*2+i],{0,floor,0});glPushMatrix();glMultMatrixd(frame.props[8+part*2+i].m.data());box(0,-.5,0,1,1,1,part==1?RGB{.8f,.025f,.035f}:RGB{.42f,.46f,.48f});glPopMatrix();}
 }
 for(int i=0;i<3;i++)pitHostess({4.8+i,0,-4.8},time,i);
 if(nativePitCrew.loaded()&&nativePitCrew.actorCount>10)drawNativePitCrew(nativePitCrew.sample(10,time),floor,kind,10);
 else{Vec chief{-3.6,0,-3.3};double signal=pitEase(time,8.1,8.7);pitCrew(chief,chief+Vec{-.6,.9+signal*.8,0},0,{.12f,.23f,.36f},0,0,0,false,5);}
}
void drawTitlePit(const TitleShot&shot,int vehicleKind=-1){
    pitPeopleTime=shot.local;const auto pose=pitStopPose(shot.local);RGB red{.85f,.035f,.025f},steel{.47f,.53f,.57f};
    glDisable(GL_FOG);glDisable(GL_LIGHTING);
    if(!titlePitAuthored(race.track)){
    quad({-6.5,-.025,-17},{-6.5,-.025,20},{4.2,-.025,20},{4.2,-.025,-17},{.25f,.28f,.30f});
    // Pit apron, lane marking and three open garage bays.
    for(int side:{-1,1})box(side*3.35,.001,0,.09,.008,20,{.94f,.84f,.18f});
    box(-6,0,0,1,3.8,24,{.62f,.66f,.68f});
    for(double z:{-8.,0.,8.}){
        box(-4.1,0,z-3.8,4.8,3.7,.3,{.77f,.80f,.81f});
        box(-4.1,3.4,z,4.8,.35,7.6,{.18f,.24f,.30f});
        box(-3.4,.01,z,3.8,.04,6.5,{.33f,.37f,.40f});
        box(-5.3,0,z,1.1,1.1,2,red);box(-5.3,1.1,z,1.12,.08,2.1,steel);
        for(int drawer=0;drawer<3;drawer++)box(-4.73,.20+drawer*.27,z,.025,.035,1.7,steel);
    }
    box(-4.1,3.8,0,5,.28,25,{.9f,.91f,.91f});box(-1.55,3.65,0,.08,.4,25,red);
    }
    // Grounded spare tyres use the very same independently authored car mesh.
    int kind=vehicleKind>=0?vehicleKind:(shot.stage%2?2:0);const auto&mesh=modelMesh(kind);const RGB team=pitTeamColors[kind];
    if(pitMotion.loaded()){drawAuthoredPit(kind,pose.time);return;}
    Car show;show.kind=kind;show.crashHeight=pose.lift;show.tireAngle=pitWheelRotation(pose.time);
    // The serviced car is rendered in the shared course world below.
    for(size_t i=0;i<mesh.pivots.size();i++){
        const auto&p=mesh.pivots[i];double side=p[0]<0?-1:1;auto wheel=pitWheelPose(pose.time,int(i),2.05-std::abs(p[0]));
        // Replacement waits beside the carrier; removed tyre stays on the apron.
        double wheelTime=pose.time-i*.1;double tyreY=p[1],exchange=pitEase(pose.time-i*.1,4.6,5.2);
        if(wheel.newSpare)pitTyreShadow(kind,int(i)+1,{side*2.05,.90,p[2]+.62});
        if(wheelTime>=4.6)pitTyreShadow(kind,int(i)+1,{side*2.05,tyreY+pose.lift*(1-exchange),p[2]-.62});
        glEnable(GL_LIGHTING);glEnable(GL_COLOR_MATERIAL);
        if(wheel.newSpare){glPushMatrix();glTranslated(side*2.05,.90,p[2]+.62);glCallList(carLists[kind][0][i+1]);glPopMatrix();}
        if(pose.time-i*.1>=4.6){glPushMatrix();glTranslated(side*2.05,tyreY+pose.lift*(1-exchange),p[2]-.62);glCallList(carLists[kind][0][i+1]);glPopMatrix();}
        glDisable(GL_LIGHTING);glDisable(GL_COLOR_MATERIAL);
        double hubY=p[1]+pose.lift;
        Vec tool{p[0]+side*.28,hubY,p[2]};
        tool=tool*pose.work+Vec{side*2.9,.85,p[2]-.65}*(1-pose.work);
        double pulse=(pose.time>2.7&&pose.time<3.4)||(pose.time>6.5&&pose.time<7.7)?std::sin(pose.time*65)*.018:0;
        tool.y+=pulse;
        // The tyre mechanic also operates the gun; no second person at the hub.
        if((wheelTime>=2.85&&wheelTime<3.4)||(wheelTime>6.5&&wheelTime<7.7)){
            beam(tool,tool+Vec{side*.23,0,0},.13,steel);beam(tool+Vec{side*.18,0,0},tool+Vec{side*.18,-.16,0},.08,{.06f,.07f,.09f});

        }
        // Four removers and four fitters have independent hands, feet and exit times.
        double reach=2.05-std::abs(p[0]);
        auto before=pitWheelPose(pose.time-.025,int(i),reach),after=pitWheelPose(pose.time+.025,int(i),reach);
        double carryWalk=clamp((std::abs(after.offset-before.offset)+std::abs(after.zOffset-before.zOffset))/.05,0,1);
        for(bool fitting:{false,true}){
            auto crew=pitTyreCrewPose(pose.time,int(i),fitting);
            Vec hands;
            if(fitting){
                if(wheelTime<5.2)hands={side*2.17,.90,p[2]+.62};
                else hands={p[0]+side*(wheel.offset+.12),hubY+wheel.raised*(.90-hubY),p[2]+wheel.zOffset};
                if(wheelTime>=6.5)hands=tool+Vec{side*.10,0,0};
            }else{
                double removed=pitEase(wheelTime,3.4,4.6);
                hands={p[0]+side*(reach*removed+.12),hubY-pose.lift*exchange,p[2]-.62*removed};
                if(wheelTime<3.4)hands=tool+Vec{side*.10,0,0};
            }
            double workX=fitting&&wheelTime>=6?p[0]+side*.58:hands.x+side*.24,idleX=side*(fitting?3.1:3.5);
            double travel=crew.approach*(1-crew.retreat);
            double staffX=idleX+(workX-idleX)*travel;
            double staffZ=fitting?p[2]+.62+(hands.z-p[2]-.62)*travel:p[2]+(hands.z-p[2])*crew.approach;
            // Distinct parking paths keep the two people and old/new tyres apart.
            Vec idleHands{staffX-side*.18,.95,staffZ};
            double handling=fitting?1-pitEase(wheelTime,7.7,8.15):pitEase(wheelTime,2.5,2.85)*(1-pitEase(wheelTime,4.8,5.2));
            hands=hands*handling+idleHands*(1-handling);
            double moving=(fitting?wheelTime>=5.2&&wheelTime<6: wheelTime>=3.4&&wheelTime<4.6)?carryWalk:0;
            pitCrew({staffX,0,staffZ},hands,crew.crouch,team,0,std::max(crew.walk,moving),(staffX*side+staffZ)*18+i*apex::pi,fitting&&wheelTime<7.7);
        }
    }
    // Body supports stand at mid-left / mid-right, away from the four hubs.
    for(int side:{-1,1}){
        double x=side*(1.35+pose.clear*.95);
        Vec hands{side*.64,.48+pose.lift,-.15};
        if(pose.time<1.8||pose.time>8.5)hands={x-side*.2,.85,-.15};
        double moving=clamp(std::abs(pitStopPose(pose.time+.025).clear-pitStopPose(pose.time-.025).clear)/.05,0,1);
        pitCrew({x,0,-.15},hands,pose.work*.85,team,0,moving,x*18,false,4);
    }
    // Front/rear supports operate the jacks on the centreline, then step clear.
    for(int side:{-1,1}){
        double z=side*2.15,x=(1-pose.jack)*3.2;
        box(x,.03,z,.65,.12,.55,steel);beam({x,.12,z},{x,pose.lift+.18,z},.12,steel);
        beam({x,.14,z},{x,.6,z+side*.9},.075,red);
        double moving=clamp(std::abs(pitStopPose(pose.time+.025).jack-pitStopPose(pose.time-.025).jack)/.05,0,1);
        pitCrew({x,0,z+side*1.25},{x,.6,z+side*.85},pose.work*.35,team,0,moving,x*18,false,4);
    }
    // Three waving promotional staff stand behind the service area, clear of tyre/jack paths.
    for(int i=0;i<3;i++)pitHostess({4.8+i*1.0,0,-4.8},pose.time,i);
    // Team chief gives the release signal after every wheel has been tightened.
    Vec chief{-3.6,0,-3.3};double signal=pitEase(pose.time,8.1,8.7);
    pitCrew(chief,chief+Vec{-.6,.9+signal*.8,0},0,{.12f,.23f,.36f},0,0,0,false,5);
}
void drawTitlePitWorld(const TitleShot&shot,int vehicleKind=-1){
    glDisable(GL_LIGHTING);
    // Asphalt follows the actual road elevation and the same merge path as the car.
    if(!titlePitAuthored(race.track))for(double s=titlePitAlong(race.track)-35;s<titlePitAlong(race.track)+230;s+=2){
        auto point=[&](double along,double side,double lift){Vec p=race.track.position(along,titlePitLaneOffset(race.track,along)+side);p.y+=lift;return p;};
        float merge=float(pitEase(s,titlePitAlong(race.track)+130,titlePitAlong(race.track)+204));
        quad(point(s,-3.6,.045),point(s+2,-3.6,.045),point(s+2,3.6,.045),point(s,3.6,.045),{.25f+.15f*merge,.28f+.13f*merge,.30f+.12f*merge});
        if(s<titlePitAlong(race.track)+120)for(int side:{-1,1})quad(point(s,side*3.3-.04,.035),point(s+2,side*3.3-.04,.035),point(s+2,side*3.3+.04,.035),point(s,side*3.3+.04,.035),{.90f,.85f,.35f});
    }
    auto anchor=titlePitWorld(race.track,{});auto road=race.track.at(titlePitAlong(race.track));
    glPushMatrix();glTranslated(anchor.x,anchor.y,anchor.z);glRotated(road.yaw*180/apex::pi,0,1,0);
    double pitch=titlePitPitch(race.track),bank=race.track.kind!=0&&titlePitAuthored(race.track)?titlePitBank(race.track):0;glRotated(-pitch*180/apex::pi,1,0,0);glRotated(bank*180/apex::pi,0,0,1);
    pitSceneSun=sunlightInFrame(road.yaw,pitch,bank);TitleShot pit=shot;pit.local=std::min(12.,shot.shot==4?shot.local:12+shot.local);drawTitlePit(pit,vehicleKind);pitSceneSun=daylightDirection;glPopMatrix();
}
// CPU-side culling precedes vehicle lighting, shadows and display-list setup.
// Keep uncertain crash/service poses; their full support is still exact.
bool carNeedsDrawing(int i,int player){
    ++vehiclePrepareStats.considered;
    return true;
}
// During a live race only the camera car needs a self-shadow map.
// Projected shadows on the track are handled independently.
float vehicleShadowOpacity(int i){
    if(raceReplay.playing||(race.party&&cup.replaying())||
       (race.phase!=Phase::Racing&&race.phase!=Phase::Countdown))return 1.f;
    return i==vehicleRenderPlayer?1.f:0.f;
}
void drawCar(int i,bool cockpitFront=false,double chaseCorrection=0){
    const auto&c=race.cars[i];auto p=race.track.at(c.s);
    Car display=c;
    if(cockpitFront)cockpitYawFilters[i].applyBody(display);
    else display.driftYaw+=chaseCorrection;
    auto contact=grounded(cockpitFront?display:c);
    if(contact.raised)display.roughness=0;
    Vec pos=contact.position+Vec{0,roadBump(display),0};
    auto light=race.track.kind!=1?TunnelLight{}:tunnelLighting(race.track.size,c.s,c.d,1);
    GLfloat sun=float(1-light.interior),sunDiffuse[]={sceneDiffuse()[0]*sun,sceneDiffuse()[1]*sun,sceneDiffuse()[2]*sun,1};glLightfv(GL_LIGHT0,GL_DIFFUSE,sunDiffuse);
    // Four local point lights: the two closest rows, one bulb on each side.
    // Positions are set in world/view space, before the car's local transform.
    if(light.interior>0){
        double along=std::fmod(c.s,race.track.size);if(along<0)along+=race.track.size;
        int row=int(std::floor((along-tunnelLampAlong(race.track.size,0))/tunnelLampSpacing(race.track.size)));
        int slot=0;for(int r=row;r<=row+1;r++)for(int side:{-1,1}){
            GLenum id=GL_LIGHT1+slot++;
            if(r<0||r>=tunnelLampCount(race.track.size)){glDisable(id);continue;}
            Vec point=race.track.position(tunnelLampAlong(race.track.size,r),side*3.8)+Vec{0,8.85,0};
            GLfloat position[]={float(point.x),float(point.y),float(point.z),1};
            GLfloat diffuse[]={float(1.25*light.interior),float(.85*light.interior),float(.42*light.interior),1},ambient[]={0,0,0,1};
            glLightfv(id,GL_POSITION,position);glLightfv(id,GL_DIFFUSE,diffuse);glLightfv(id,GL_AMBIENT,ambient);
            glLightf(id,GL_CONSTANT_ATTENUATION,1);glLightf(id,GL_LINEAR_ATTENUATION,.03f);glLightf(id,GL_QUADRATIC_ATTENUATION,.018f);glEnable(id);
        }
    }
    double body=displayBodyYaw(display);
    glPushMatrix();glTranslated(pos.x,pos.y,pos.z);glRotated((p.yaw+body)*180/apex::pi,0,1,0);glRotated(contact.pitch*180/apex::pi,1,0,0);
    // Retain the actual nose/suspension/front wheels, removing the driver's head
    // and rear cockpit geometry that would otherwise enclose the eye.
    glRotated(contact.bank*180/apex::pi,0,0,1);
    PitStopPose pit{};
    bool servicing=false;
    if(i==0){
        double serviceTime=livePit.active?livePit.serviceTime():0;
        servicing=livePit.active&&!livePit.approaching()&&serviceTime<=12;
        if(race.phase==Phase::Title&&setupPage==SetupPage::Title){
            const auto shot=titleShot(titleElapsed,titleFirstCourse);
            servicing|=shot.shot==4;
            if(!livePit.active)serviceTime=shot.local;
        }
        if(servicing)pit=pitStopPose(livePit.active?std::min(12.,serviceTime):serviceTime);
    }
    double pitFloor=0;
    if(!race.track.clockwiseBeginner()&&titlePitAuthored(race.track)&&c.d*race.track.pitSide()>p.roadWidth/2+.025){
        const double along=race.track.pitEntryAlong(c.s);
        if(along>=-115&&along<310){
            const double center=along<-35?race.track.pitEntryCenter(along):titlePitLaneOffset(race.track,along);
            if(std::abs(c.d-center)<4.2)pitFloor=.065;
        }
    }
    // Limit distant-car work only when sustained misses exhaust the 60 Hz budget.
    const double detailRange=35.-10.*sceneLoad;
    const double distance=length(pos-vehicleRenderEye);
    const float opacity=vehicleShadowOpacity(i);
    bool lowDetail=farVehicleLOD&&i!=vehicleRenderPlayer&&!servicing&&!CrashSupportMesh::active(c)&&distance>(race.party&&cup.count>1?45.:detailRange);
    if(cockpitFront){auto shake=cockpitImpactVibration(runTime,cameraJolt[i]);display.pitch+=shake.x;display.roll+=shake.z;}
    drawVehicle(i,display,light.interior,cockpitFront,sunlightInFrame(p.yaw+body,contact.pitch,contact.bank),servicing?&pit:nullptr,pitFloor-contact.crashLift*std::cos(contact.pitch)*std::cos(contact.bank),contact.crashLift*std::cos(contact.pitch)*std::cos(contact.bank),lowDetail,false,false,true,opacity,(i==vehicleRenderPlayer?.86:.52)*(1.-softStep((distance-12.)/20.)));glPopMatrix();
    for(int slot=0;slot<4;slot++)glDisable(GL_LIGHT1+slot);
    glLightfv(GL_LIGHT0,GL_DIFFUSE,sceneDiffuse());
}
// Mesh digits stay sharp on Metal as well as desktop OpenGL (no raster fonts).
void podiumDigit(int digit,double x,double y,double z,double height,RGB ink={.025f,.03f,.035f}){
 const unsigned masks[]={0,0x06,0x5b,0x4f};unsigned mask=masks[std::clamp(digit,1,3)];
 auto bar=[&](double a,double b,double w,double h){quad({x+a,y+b,z},{x+a+w,y+b,z},{x+a+w,y+b+h,z},{x+a,y+b+h,z},ink);};
 double w=height*.54,t=height*.115; x-=w/2;
 if(mask&1)bar(0,height-t,w,t);if(mask&2)bar(w-t,height/2,t,height/2);if(mask&4)bar(w-t,0,t,height/2);
 if(mask&8)bar(0,0,w,t);if(mask&16)bar(0,0,t,height/2);if(mask&32)bar(0,height/2,t,height/2);if(mask&64)bar(0,(height-t)/2,w,t);
}
double podiumCeremonyTime();
void podiumDriver(Vec foot,RGB suit,int rank,bool cap,const PodiumCeremonyPose*gesture=nullptr){
 if(vrPeople.loaded()){
  auto reaction=podiumReactions.sample(rank+1,podiumCeremonyTime());
  const auto*authored=!gesture&&podiumReactions.loaded()?&reaction:nullptr;
  drawVRPerson(3,53,podiumCeremonyTime(),foot,gesture?gesture->driverYaw:8*apex::pi/180,true,nullptr,0,0,false,0,&suit,cap?2:1,gesture,authored);return;
 }
 RGB skin{.85f,.65f,.49f},boot{.035f,.045f,.06f},visor{.025f,.07f,.10f};
 glPushMatrix();glTranslated(foot.x,foot.y,foot.z);glRotated(8,0,1,0);
 for(int side:{-1,1}){
  Vec ankle{side*.13,.1,0},knee{side*.13,.52,0},hip{side*.12,.94,0};
  pitFigureLimb(ankle,knee,.075,.085,suit);pitFigureLimb(knee,hip,.085,.10,suit);box(ankle.x,0,.055,.18,.14,.32,boot);
  Vec shoulder{side*.22,1.42,0},elbow{side*.34,rank==0?1.68:1.12,.02},hand{side*.42,rank==0?1.98:.94,.07};
  pitFigureLimb(shoulder,elbow,.08,.065,suit);pitFigureLimb(elbow,hand,.065,.05,suit);box(hand.x,hand.y,hand.z,.11,.13,.10,skin);
 }
 box(0,.9,0,.38,.55,.26,suit);box(0,1.28,.145,.22,.12,.012,{.95f,.95f,.91f});
 box(0,1.46,0,.13,.12,.13,skin);pitFigureLimb({0,1.57,0},{0,1.78,0},.09,.085,skin);box(0,1.75,-.015,.17,.07,.15,{.10f,.065f,.045f});if(cap){glPushMatrix();glTranslated(0,1.55,0);pitWorkerCap(suit);glPopMatrix();}
 glPopMatrix();
}
double podiumCeremonyTime(){double duration=podiumDuration();return podiumDemo?std::min(std::fmod(std::max(0.,runTime-podiumDemoStarted),duration+2),duration):clamp(race.drivers[0].runoutTime-8,0,duration);}
void drawAwardMedal(const PodiumCeremonyPose&p){
 // Standard podium order: gold first, silver second, bronze third.
 const RGB metal=p.rank==2?RGB{.78f,.82f,.86f}:p.rank==3?RGB{.72f,.39f,.16f}:RGB{1,.73f,.12f};
 if(podiumMotion.loaded()){
  auto f=podiumMotion.sample(p.rank,podiumCeremonyTime());RGB blue{.035f,.18f,.75f},gold=metal;
  for(auto edge:std::array<std::array<int,2>,4>{{{0,2},{2,1},{1,3},{3,0}}})beam(f.ribbon[edge[0]],f.ribbon[edge[1]],.018,blue);
  glPushMatrix();glMultMatrixd(f.medal.m.data());
  for(int k=0;k<16;k++){
   double a=k*2*apex::pi/16,b=(k+1)*2*apex::pi/16;Vec x{.068*std::cos(a),.068*std::sin(a),0},y{.068*std::cos(b),.068*std::sin(b),0};
   quad({0,0,.006},x+Vec{0,0,.006},y+Vec{0,0,.006},{0,0,.006},gold);
   quad({0,0,-.006},y+Vec{0,0,-.006},x+Vec{0,0,-.006},{0,0,-.006},gold);
   quad(x+Vec{0,0,-.006},y+Vec{0,0,-.006},y+Vec{0,0,.006},x+Vec{0,0,.006},gold);
  }
  podiumDigit(p.rank,0,-.025,.012,.05);glPopMatrix();return;
 }

 RGB ribbon{.08f,.26f,.85f},gold=metal;Vec pendant=p.pendant;
 if(!p.awarded){
  for(int k=0;k<16;k++){
   double a=k*2*apex::pi/16,b=(k+1)*2*apex::pi/16;
   beam(p.medal+Vec{.14*std::sin(a),0,.10*std::cos(a)},p.medal+Vec{.14*std::sin(b),0,.10*std::cos(b)},.018,ribbon);
  }
  beam(p.medal+Vec{-.12,0,.08},pendant,.018,ribbon);beam(p.medal+Vec{.12,0,.08},pendant,.018,ribbon);
 }else{
  Vec front{std::sin(p.driverYaw)*.024,-.004,std::cos(p.driverYaw)*.024};
  Vec midLeft=(p.ribbonLeft+pendant)*.5+front,midRight=(p.ribbonRight+pendant)*.5+front;
  beam(p.ribbonLeft,midLeft,.018,ribbon);beam(midLeft,pendant,.018,ribbon);
  beam(p.ribbonRight,midRight,.018,ribbon);beam(midRight,pendant,.018,ribbon);
  beam(p.ribbonLeft,p.ribbonBack,.015,ribbon);beam(p.ribbonBack,p.ribbonRight,.015,ribbon);
 }
 for(int k=0;k<16;k++){
  double a=k*2*apex::pi/16,b=(k+1)*2*apex::pi/16;
  quad(pendant,pendant+Vec{.068*std::cos(a),.068*std::sin(a),0},pendant+Vec{.068*std::cos(b),.068*std::sin(b),0},pendant,gold);
 }
 podiumDigit(p.rank,pendant.x,pendant.y-.025,pendant.z+.009,.05);
}
void drawMedalPresenter(const PodiumCeremonyPose&p,double time){
 if(sideHostess.loaded()&&podiumMotion.loaded()){
  auto parts=podiumMotion.sample(p.rank,podiumCeremonyTime()).actors[1];
  auto pose=sideHostess.retarget(1,parts);drawSideHostess({},time,1,&pose,0,false);
 }else if(vrPeople.loaded())drawVRPerson(1,53,0,p.host,p.hostYaw,true,&p.hands,p.walk,time*7,false,0,nullptr,0,&p);
 else pitHostess(p.host,time,1,true);
 drawAwardMedal(p);
}
// Park the remaining finishers in the actual pit apron behind the ceremony.
void drawPodiumPitCars(){
 std::array<int,16> order;for(int i=0;i<16;i++)order[i]=i;
 if(race.drivers[0].finished)order=race.drivers[0].finishOrder;
 else std::stable_sort(order.begin(),order.end(),[](int a,int b){return race.cars[a].s>race.cars[b].s;});
 const auto&layout=pitLayouts.at(race.track.kind);
 auto road=race.track.at(titlePitAlong(race.track));
 const double yaw=road.yaw-apex::pi/2; // Match the ceremony front, not the pit travel direction.
 for(int rank=3;rank<16;rank++){
  // Bring this decorative row 2m towards the podium audience. Pit-local -X
  // faces the ceremony camera regardless of which side has the garages.
  // Actual racing/pit traffic and the three foreground display cars are unchanged.
  Vec point=titlePitWorld(race.track,{layout.garageSide*1.-2.,.08,-40.+(rank-3)*8.});
  Car show;show.kind=race.cars[order[rank]].kind;
  glPushMatrix();glTranslated(point.x,point.y,point.z);glRotated(yaw*180/apex::pi,0,1,0);
  drawVehicle(order[rank]%16,show,0,false,sunlightInFrame(yaw,0,0),nullptr,0,0,false,true);glPopMatrix();
 }
}
int podiumDriverCarKind(int actor,int rank){
 int place=DriverSuit::place(actor,rank);int driver=race.drivers[0].finishOrder[place-1];
 return race.cars[std::clamp(driver,0,15)].kind;
}
void preparePodiumDriverSuit(int actor,int kind){
 if(actor<0||actor>=3||driverSuit.mask.empty())return;
 auto&id=nativePodiumTextures[actor];if(id&&driverSuitKinds[actor]==kind)return;
 auto pixels=driverSuit.pixels(nativePodium.models,actor,kind);
 // The 28-joint driver atlas has more saturated skin than the PIT atlas.
 // Tint the original skin range once on upload, outside both suit masks.
 constexpr float tone[3][3]={{.48f,.37f,.34f},{1.04f,1.27f,1.38f},{.84f,.77f,.72f}};
 for(size_t i=0;i<driverSuit.mask.size();i++){
  if(driverSuit.mask[i])continue;
  auto*rgb=pixels.data()+3*i;
  int r=rgb[0],g=rgb[1],b=rgb[2];
  if(r<=105||g<=54||r<=g+15||g<=b+6||g*10<r*4)continue;
  double weight=pitEase(r,105,175)*pitEase(g-b,6,28)*pitEase(r-g,15,48);
  for(int c=0;c<3;c++)rgb[c]=uint8_t(std::min(255.,.5+rgb[c]*(1+weight*(tone[actor][c]-1))));
 }
 glPushAttrib(GL_ALL_ATTRIB_BITS);if(!id)glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);glPixelStorei(GL_UNPACK_ALIGNMENT,1);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,driverSuit.width,driverSuit.height,0,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());glPopAttrib();driverSuitKinds[actor]=kind;
}
void drawNativePodiumPeople(int rank,double time){
 auto frame=nativePodium.ceremony(time);
 for(int actor=0;actor<10;actor++){
  if(actor<3)preparePodiumDriverSuit(actor,podiumDriverCarKind(actor,rank));
  const auto&m=nativePodium.models[actor];auto a=nativePodium.placed(actor,rank,time,frame.actors[actor]);auto dq=nativePodium.deform(actor,a);std::vector<Vec>points;points.reserve(m.vertices.size());
  for(size_t i=0;i<m.vertices.size();i++)points.push_back(nativePodium.skin(actor,i,a,dq));
  drawTexturedPerson(points,m,m,nativePodiumTextures[actor],{},0,0,{1,1,1},false);
 }
 // Actual authored curved ribbon follows both hands, then the driver's neck.
 Vec delta=NativePodium::rankOffset(3,rank,time)+Vec{0,.002,0};RGB blue{.035f,.18f,.75f};
 for(auto interval:std::array<std::array<int,2>,3>{{{0,33},{33,42},{42,51}}})for(int i=interval[0]+1;i<interval[1];i++)beam(frame.ribbon[i-1]+delta,frame.ribbon[i]+delta,.011,blue);
 RGB metal=rank==2?RGB{.78f,.82f,.86f}:rank==3?RGB{.72f,.39f,.16f}:RGB{1,.73f,.12f};
 glPushMatrix();glTranslated(delta.x,delta.y,delta.z);glMultMatrixd(frame.medal.m.data());color(metal);glBegin(GL_TRIANGLES);for(auto&t:nativePodium.coinTriangles)for(auto i:t)v(nativePodium.coin[i]);glEnd();
 glRotated(-90,1,0,0);podiumDigit(rank,0,-.021,.0115,.042);glPopMatrix();
}
void drawPodium(){
    struct PersonShadowScope {
      bool previous=podiumPeopleRendering;Vec previousSun=pitSceneSun;double previousFlash=podiumFlashAmount;
      PersonShadowScope(){glPushAttrib(GL_LIGHTING_BIT);podiumPeopleRendering=true;podiumFlashAmount=podiumFlashesEnabled?PodiumAudio::flash(podiumCeremonyTime()):0;if(podiumLightingEnabled){pitSceneSun=podiumLightDirection;GLfloat light[]={float(pitSceneSun.x),float(pitSceneSun.y),float(pitSceneSun.z),0},ambient[]={.34f,.36f,.40f,1},diffuse[]={.92f,.88f,.82f,1};glLightfv(GL_LIGHT0,GL_POSITION,light);glLightfv(GL_LIGHT0,GL_DIFFUSE,diffuse);glLightModelfv(GL_LIGHT_MODEL_AMBIENT,ambient);}}
      ~PersonShadowScope(){podiumPeopleRendering=previous;pitSceneSun=previousSun;podiumFlashAmount=previousFlash;glPopAttrib();}
    } personShadowScope;
    if(!toonRenderer.maskDrawing){double carpet=nativePodium.loaded()?0:.01;quad({-5.5,carpet,-2},{-5.5,carpet,3.4},{5.5,carpet,3.4},{5.5,carpet,-2},{.49f,.030f,.065f});}
    std::array<int,16> order;for(int i=0;i<16;i++)order[i]=i;
    if(race.drivers[0].finished)order=race.drivers[0].finishOrder;
    else std::stable_sort(order.begin(),order.end(),[](int a,int b){return race.cars[a].s>race.cars[b].s;});
    for(int rank=0;rank<3;rank++){
        double x=nativePodium.loaded()?NativePodium::stand(rank+1).x:rank==0?0:rank==1?-1.15:1.15,y=nativePodium.loaded()?NativePodium::stand(rank+1).y:rank==0?.80:rank==1?.52:.30;
        if(!toonRenderer.maskDrawing)box(x,0,0,nativePodium.loaded()?.85:1.1,y,nativePodium.loaded()?.75:1.15,{.96f,.96f,.94f});
        if(!toonRenderer.maskDrawing&&!nativePodium.loaded()){auto gesture=gamePodiumCeremony(podiumCeremonyTime(),rank+1);podiumDriver(order[rank]==0?gesture.driver:Vec{x,y,0},paint[order[rank]%16],rank,order[rank]!=0,order[rank]==0?&gesture:nullptr);}
        if(!toonRenderer.maskDrawing){
            // Direct black numerals on the white front face; no backing plaque.
            double h=y*.76,bottom=(y-h)/2;
            podiumDigit(rank+1,x,bottom,nativePodium.loaded()?.38:.585,h);
        }
    }
    // Match the podium order from the audience: second, winner, third.
    for(int rank=0;rank<3;rank++){
        Car show;show.kind=race.cars[order[rank]].kind;
        double x=rank==0?0:rank==1?-3.8:3.8;
        glPushMatrix();glTranslated(x,.025,5.7);glRotated(12,0,1,0);
        drawVehicle(order[rank]%16,show,0,false,sunlightInFrame(12*apex::pi/180,0,0),nullptr,0,0,false,true);glPopMatrix();
    }
    if(toonRenderer.maskDrawing)return;
    if(nativePodium.loaded()){
      int rank=std::clamp(race.drivers[0].rank,1,3);auto stand=NativePodium::stand(rank);
      double ratio=stand.y/.42;
      box(stand.x+.35,0,1.05,.44,.14*ratio,.40,{.96f,.96f,.94f});box(stand.x+.35,0,.61,.44,.28*ratio,.48,{.96f,.96f,.94f});
      drawNativePodiumPeople(rank,podiumCeremonyTime());
    }else{
    auto playerStand=podiumStand(race.drivers[0].rank);
    for(int i=0;i<3;i++)box(playerStand.x+.32,0,-.715-i*.28,.5,playerStand.y*(3-i)/3,.28,{.96f,.96f,.94f});
    // Same local event models as PIT presentation, three on each side.
    for(int side:{-1,1})for(int i=0;i<3;i++)if(!(side==(race.drivers[0].rank==2?-1:1)&&i==0))pitHostess({side*(2.5+i*.75),0,.30-i*.20},runTime,i);
    drawMedalPresenter(gamePodiumCeremony(podiumCeremonyTime(),race.drivers[0].rank),podiumCeremonyTime());
    }
    for(int side:{-1,1}){
        box(side*5.15,0,-2.8,.22,4.2,.22,{.12f,.22f,.31f});
        box(side*5.15,4.1,-2.8,.5,.12,.45,{1,.83f,.27f});
        for(int row=0;row<4;row++)box(side*5.15,.6+row*.85,-2.66,.12,.42,.025,row%2?RGB{1,.70f,.19f}:RGB{.1f,.86f,1});
    }
    glPointSize(4);glBegin(GL_POINTS);
    for(int i=0;i<180;i++){color(paint[i%16]);double x=std::sin(i*17.3)*11,z=std::cos(i*11.7)*4,y=12-std::fmod(runTime*(1.4+(i%5)*.12)+i*.73,12);v({x,y,z});}
    glEnd();glPointSize(1);
}
// Reference mesh helper. Skid MOIRE remains; soft tyre smoke is drawn separately.
// Road-space ribbon follows banking/elevation and remains occluded by cars/bridges.
void drawDrivingAssist(int player){
    const auto&drivingAssist=playerDrivingAssists[std::clamp(player,0,3)];
    if(!drivingAssistVisible||race.phase==Phase::Title||race.driverDone(player)||(player==0&&livePit.active)||drivingAssist.samples.empty())return;
    glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_POLYGON_BIT|GL_CURRENT_BIT|GL_LIGHTING_BIT);
    glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);glDisable(GL_CULL_FACE);glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);
    glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(-3,-3);
    const auto&t=race.track;double start=std::floor((race.cars[player].s-20)/3)*3;
    // Consecutive segments share a cross-section, but not necessarily a width.
    struct GuideRow {
        Vec center,axis;
        double lateral;
        Vec point(double side)const{return center+axis*(lateral+side)+Vec{0,.055,0};}
    };
    auto row=[&](double s){
        const auto road=t.at(s);
        return GuideRow{road.p,Track::lateralAxis(road),drivingAssist.at(s).lateral};
    };
    auto from=row(start);
    glBegin(GL_QUADS);
    for(double s=start;s<start+480;s+=3){
        double ahead=s-race.cars[player].s,fade=clamp((480-ahead)/100,0,1)*clamp((ahead+20)/10,0,1);
        bool brake=drivingAssist.brakingAt(s+1.5,race.cars[player].s,race.cars[player].speed);double half=brake?.48:.34;
        if(brake)glColor4d(1,.045,.02,.62*fade);else glColor4d(1,.43,.055,.28*fade);
        const auto to=row(s+3);
        v(from.point(-half));v(to.point(-half));v(to.point(half));v(from.point(half));
        // Short red cross-bars make the deceleration region readable at speed.
        if(brake&&int(std::floor(s/3))%4==0){
            const auto bar=row(s+.35);
            glColor4d(1,.035,.015,.48*fade);
            v(from.point(-1.25));v(bar.point(-1.25));v(bar.point(1.25));v(from.point(1.25));
        }
        from=to;
    }
    glEnd();glPopAttrib();
}
Vec cross(Vec a,Vec b);
void drawSurfaceTrails(bool debris,Vec eye={},Vec target={}){
    Vec right{},up{};
    if(debris){
        Vec dir=(target-eye)*(1/std::max(.001,length(target-eye)));
        right=cross(dir,{0,1,0});right=right*(1/std::max(.001,length(right)));
        up=cross(right,dir);
    }
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);
    if(debris){
        glEnable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);
        if(!sprayTexture){
            auto pixels=SurfaceSprayTexture::pixels();
            glGenTextures(1,&sprayTexture);glBindTexture(GL_TEXTURE_2D,sprayTexture);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,SurfaceSprayTexture::width,SurfaceSprayTexture::tile,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        }else glBindTexture(GL_TEXTURE_2D,sprayTexture);
    }
    glBegin(GL_TRIANGLES);
    auto vertex=[](Vec p){glVertex3d(p.x,p.y+.035,p.z);};
    for(int i=0;i<std::min(4,localPlayers);++i)for(const auto& t:vrGroundFX.trails[i]){
        if(debris){
            auto drawChip=[&](const SurfaceTrail::Chip& f){
                const double angle=f.phase+f.left*(f.grass?12:23);
                const double cs=std::cos(angle),sn=std::sin(angle);
                Vec x=(right*cs+up*sn)*f.size,y=(up*cs-right*sn)*f.size;
                double alpha=std::min(1.,f.left*9), light=f.grass?.85+.15*sn:.72+.28*sn;
                int tile=(f.grass?2:0)+(std::sin(f.phase)>0);
                x=x*(f.grass?.68+.21*cs:1.12);
                y=y*(f.grass?1.76:.91);
                // Pale sandstone flecks alternate with darker grit as they tumble.
                if(!f.grass&&std::cos(f.phase)>.28)glColor4d(1.,.96,.78,alpha);
                else glColor4d(light,light,light,alpha);
                auto corner=[&](int u,int v){
                    glTexCoord2d((tile+u)*.25,v);
                    vertex(f.p+x*(2*u-1)+y*(2*v-1));
                };
                corner(0,0);corner(1,0);corner(1,1);
                corner(0,0);corner(1,1);corner(0,1);
            };
            for(const auto& f:t.chips)if(f.left>0)drawChip(f);
            for(const auto& f:t.frontChips)if(f.left>0)drawChip(f);
        }else for(auto& m:t.marks)if(m.left>0){
            Vec d=m.b-m.a,w=Vec{-d.z,0,d.x}*(.135/std::hypot(d.x,d.z));
            glColor4d(.04,.04,.05,.45*std::min(1.,m.left));
            vertex(m.a+w);vertex(m.a-w);vertex(m.b+w);
            vertex(m.b+w);vertex(m.a-w);vertex(m.b-w);
        }
    }
    glEnd();glPopAttrib();
}
Vec cross(Vec a,Vec b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
bool prepareSurfacePreview(){
    if(raisedVergePreview){
        double best=0;Car candidate=race.cars[0];auto wheels=GroundContact::contacts(modelMesh(candidate.kind));
        for(size_t i=20;i<race.track.points.size();i+=4)for(int side:{-1,1})for(double d:{12.,13.5,15.}){
            candidate.s=i*race.track.step;candidate.d=side*d*race.track.widthAt(candidate.s)/14;
            if(race.track.guardrail(candidate.s,side)||std::abs(candidate.d)+2>=race.track.boundaryEdge(candidate.s,side))continue;
            auto pose=GroundContact::resolve(race.track,candidate,wheels,&groundSurfaces[race.track.kind]);double lift=pose.position.y-race.track.position(candidate.s,candidate.d).y;
            if(pose.raised&&lift>best){best=lift;surfacePreviewS=candidate.s;surfacePreviewD=candidate.d;}
        }
        if(best<(race.track.kind==2?.05:.5))return false;
        race.phase=Phase::Racing;race.clock=5;demo=true;
        for(int i=0;i<16;i++)race.cars[i].s=surfacePreviewS+150+i*25;
        race.cars[0].s=surfacePreviewS;race.cars[0].d=surfacePreviewD;race.cars[0].speed=0;
        std::printf("APEX_RAISED_VERGE_PREVIEW lift=%.4f s=%.3f d=%.3f\n",best,surfacePreviewS,surfacePreviewD);return true;
    }
    for(size_t i=20;i<race.track.points.size();i++)for(int sign:{-1,1})for(double offset:{3.5,5.,7.}){
        double along=i*race.track.step,lateral=sign*(race.track.widthAt(along)/2+offset);
        if(race.track.guardrail(along,sign)||std::abs(lateral)+3.5>=race.track.boundaryEdge(along,sign))continue;
        bool match=true;for(double side:{-1.3,1.3})match&=groundSurfaces[race.track.kind].sample(race.track,along-1.8,lateral+side).kind==(surfacePreview==0?GroundKind::Soil:GroundKind::Grass);
        if(!match)continue;
        surfacePreviewS=along;surfacePreviewD=lateral;race.phase=Phase::Racing;demo=true;
        for(int car=0;car<16;car++)race.cars[car].s=along+150+car*25;
        race.cars[0].s=along;race.cars[0].d=lateral;race.cars[0].speed=48;return true;
    }
    return false;
}
void tickVehicleParticles(double dt,bool active){
    vehicleParticles.tick(race.track,race.cars,dt,active,&groundSurfaces[race.track.kind]);
    vehicleParticles.damagedChassis(race.track,race.cars,dt,active&&race.damageEnabled(),livePit.active);
}
void drawVehicleParticles(Vec eye,Vec target){
    glPushAttrib(GL_ENABLE_BIT|GL_LIGHTING_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);glDisable(GL_CULL_FACE);glShadeModel(GL_SMOOTH);
    // Keep the window framebuffer opaque while blending spark RGB.
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_FALSE);
    Vec forward=(target-eye)*(1/std::max(.001,length(target-eye))),right=cross(forward,{0,1,0});right=right*(1/std::max(.001,length(right)));
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);glDepthMask(GL_FALSE);glBegin(GL_TRIANGLES);
    for(const auto&p:vehicleParticles.particles)if(p.age>=0&&p.age<p.life&&(p.kind==FumeKind::ContactSpark||p.kind==FumeKind::ChassisSpark)){
        const double distance=length(p.position-eye);
        if(distance>=180)continue;
        const double fade=(1-p.age/p.life)*clamp((distance-.65)/1.7,0,1);
        const Vec drift=p.velocity-p.carry;
        const Vec sideways=cross(forward,drift);
        const double width=length(sideways);
        const Vec wide=(width>.001?sideways*(1/width):right)*(p.size*(.45+.55*fade));
        Vec tail=p.position-drift*((.029+.012*p.shade)*VehicleParticles::contactSparkScale);
        tail.y=std::max(tail.y,p.ground+.01);
        glColor4d(1,.30,.035,.65*fade);v(p.position+wide);v(p.position-wide);
        glColor4d(1,.12,.01,0);v(tail);
        glColor4d(1,.74+.21*p.shade,.33+.46*p.shade,fade);
        v(p.position+wide*.44);v(p.position-wide*.44);
        glColor4d(1,.28,.045,0);v(p.position*.34+tail*.66);
    }
    glEnd();glPopAttrib();
}
#include "../original/TireSmokeRenderer.inc"
void buildClouds(){
    // One upload at startup. A missing optional photo retains a clean gradient.
    if(skyPhoto.pixels.empty()){
        skyPhoto.width=512;skyPhoto.height=128;skyPhoto.pixels.resize(512*128*3);
        for(unsigned y=0;y<128;y++)for(unsigned x=0;x<512;x++){
            double blend=softStep(std::sin(y/127.0*apex::pi/2)/.38);
            const double low[]={.94,.97,1},high[]={.10,.45,.84};
            for(int c=0;c<3;c++)skyPhoto.pixels[(y*512+x)*3+c]=static_cast<unsigned char>(255*(low[c]+(high[c]-low[c])*blend));
        }
    }
    glGenTextures(1,&cloudTexture);glBindTexture(GL_TEXTURE_2D,cloudTexture);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,0x812F /* GL_CLAMP_TO_EDGE */);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,skyPhoto.width,skyPhoto.height,0,GL_RGB,GL_UNSIGNED_BYTE,skyPhoto.pixels.data());
}
void drawClouds(Vec eye,bool showSun,const CourseEnvironment* environment){
    // Camera-centred panorama: direction/pitch follow the view; no parallax or sprites.
    glDisable(GL_LIGHTING);glDisable(GL_FOG);glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);
    glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,race.track.kind==0&&courseTex::id[courseTex::Sky]?courseTex::id[courseTex::Sky]:cloudTexture);glDisable(GL_BLEND);glColor3f(1,1,1);
    glShadeModel(GL_SMOOTH);
    const bool parkSky=courseFX::program&&race.track.kind==0&&courseTex::id[courseTex::Clouds]&&courseTex::id[courseTex::Islands];
    const bool desertSky=courseFX::program&&race.track.kind==1&&courseTex::id[courseTex::Mesa];
    if(parkSky)courseFX::begin(10,courseTex::Clouds,courseTex::Islands,courseTex::Sea,eye);
    if(desertSky)courseFX::begin(11,courseTex::Mesa,0,0,eye);
    bool mesas=false,coast=false,parkPhoto=false;
    coast=coast||parkPhoto;
    if(coast)sceneSurface(parkPhoto?0x41140000u:0x41100000u);
    else if((race.track.kind==0||race.track.kind==6)&&polishedCourseMaterials)sceneSurface(0x41090000u);
    glBegin(GL_QUADS);
    constexpr int sectors=96,rings=32;
    auto vertex=[&](int column,int row){
        double u=double(column)/sectors,elevation=-apex::pi/2+apex::pi*row/rings,a=u*apex::pi*2;
        // Subtle blue only near the horizon; retain the photographed clouds overhead.
        double tint=1-softStep(clamp(elevation/.24,0,1));
        if(environment)glColor3d(1,.98-.05*tint,.94-.12*tint);
        else glColor3d(1-.14*tint,1-.06*tint,1);
        glTexCoord2d(u,race.track.kind==0&&courseTex::id[courseTex::Sky]?clamp(.72-elevation*.95,0,1):clamp(elevation/(apex::pi/2),0,1));
        v(eye+Vec{std::sin(a)*std::cos(elevation)*800,std::sin(elevation)*800,std::cos(a)*std::cos(elevation)*800});
    };
    for(int j=0;j<rings;j++)for(int i=0;i<sectors;i++){vertex(i,j);vertex(i+1,j);vertex(i+1,j+1);vertex(i,j+1);}
    glEnd();if(parkSky||desertSky)courseFX::end();sceneSurface(0);glDisable(GL_TEXTURE_2D);
    if(race.track.kind==6){
        // 0.5 degree GSI samples around the crossover, ordered by game yaw.
        static constexpr float skyline[2][720]={
#include "../original/SuzukaHorizon.inc"
        };
        glBegin(GL_QUADS);
        for(int layer=0;layer<2;++layer){
            auto edge=[&](int j,int row){
                double slope=row==2?skyline[layer][j%720]:row==1?-.055:-.85;
                if(row!=2)glColor3f(.79f,.86f,.89f);
                else if(layer==0)glColor3f(.54f,.65f,.74f);
                else glColor3f(.52f,.64f,.67f);
                double a=(j%720)*apex::pi/360;
                v(eye+Vec{std::sin(a)*620,slope*620,std::cos(a)*620});
            };
            // Extend below the landscape for aerial views. The lower band
            // is constant haze and needs only one quad every five degrees.
            if(layer==0)for(int j=0;j<720;j+=10){
                edge(j,0);edge(j+10,0);edge(j+10,1);edge(j,1);
            }
            for(int j=0;j<720;++j){
                edge(j,1);edge(j+1,1);edge(j+1,2);edge(j,2);
            }
        }
        glEnd();glColor3f(1,1,1);
    }
    if(mesas||coast){
        // Draw only the horizon band in front of the drifting cloud dome.
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        const bool riviera=false;
        sceneSurface(riviera?0x41260000u:parkPhoto?0x41150000u:coast?0x41110000u:0x420f0000u);
        glBegin(GL_QUADS);
        for(int i=0;i<sectors;i++){
            auto edge=[&](int j,double y){
                double a=j*2*apex::pi/sectors;
                v(eye+Vec{std::sin(a)*760,y*760,std::cos(a)*760});
            };
            edge(i,coast?-.09:-.34);edge(i+1,coast?-.09:-.34);edge(i+1,riviera?.42:.18);edge(i,riviera?.42:.18);
        }
        glEnd();sceneSurface(0);glDisable(GL_BLEND);
    }
    if(environment&&!mesas&&!coast){
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glBegin(GL_QUADS);
        auto hazeVertex=[&](int column,double elevation,float opacity){
            double a=column*2*apex::pi/sectors;
            glColor4f(.945f,.863f,.757f,opacity);
            v(eye+Vec{std::sin(a)*std::cos(elevation)*798,std::sin(elevation)*798,std::cos(a)*std::cos(elevation)*798});
        };
        for(int i=0;i<sectors;i++){
            hazeVertex(i,-.23,.98f);hazeVertex(i+1,-.23,.98f);hazeVertex(i+1,.025,.84f);hazeVertex(i,.025,.84f);
            hazeVertex(i,.025,.84f);hazeVertex(i+1,.025,.84f);hazeVertex(i+1,.24,.32f);hazeVertex(i,.24,.32f);
            hazeVertex(i,.24,.32f);hazeVertex(i+1,.24,.32f);hazeVertex(i+1,.58,0);hazeVertex(i,.58,0);
        }
        glEnd();glDisable(GL_BLEND);
    }
    if(showSun){
        const Vec sun=daylightDirection*(1/length(daylightDirection));
        const Vec horizon=cross(Vec{0,1,0},sun);
        const Vec right=horizon*(1/length(horizon));
        const Vec up=cross(sun,right);
        const Vec center=eye+sun*790;
        const float glow=environment?desertQuality(desertQualityIndex).sunGlow:.41f;
        struct SunRing {double radius;float intensity;RGB color;};
        const SunRing rings[]{
            {0,1,{1,1,1}},
            {10,1,{1,1,.98f}},
            {15,.87f,{1,.96f,.84f}},
            {24,.24f+glow*.70f,{1,.92f,.76f}},
            {45,glow*.55f,{1,.89f,.69f}},
            {77,glow*.16f,{1,.87f,.65f}},
            {environment?116.:105.,0,{1,.87f,.65f}},
        };
        constexpr int sides=48;
        std::array<Vec,sides> offsets;
        for(int side=0;side<sides;side++){
            const double angle=side*2*apex::pi/sides;
            offsets[side]=right*std::cos(angle)+up*std::sin(angle);
        }
        // Add light to the sky before terrain, so the horizon still covers the disc.
        glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT);
        glDisable(GL_CULL_FACE);
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);
        glBegin(GL_QUADS);
        auto point=[&](int side,const SunRing& ring){
            glColor4f(ring.color.r,ring.color.g,ring.color.b,ring.intensity*(parkPhoto?.66f:1.f));
            v(center+offsets[side%sides]*(ring.radius*(parkPhoto?.72:1.)));
        };
        for(size_t index=1;index<std::size(rings);index++)for(int side=0;side<sides;side++){
            point(side,rings[index-1]);point(side+1,rings[index-1]);
            point(side+1,rings[index]);point(side,rings[index]);
        }
        glEnd();
        glPopAttrib();
    }
    glColor3f(1,1,1);glShadeModel(GL_FLAT);glDepthMask(GL_TRUE);glEnable(GL_DEPTH_TEST);glEnable(GL_FOG);
}
void drawNightSky(Vec eye){
    glPushAttrib(GL_ALL_ATTRIB_BITS);glDisable(GL_LIGHTING);glDisable(GL_FOG);glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);glShadeModel(GL_SMOOTH);
    if(courseTex::id[courseTex::Bay]){glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,courseTex::id[courseTex::Bay]);}
    bool bayFX=courseFX::program&&courseTex::id[courseTex::Bay];
    if(bayFX)courseFX::begin(14,courseTex::Bay,0,0,eye);
    glBegin(GL_QUADS);auto skyVertex=[&](int j,int k){
        double a=j*2*apex::pi/64,e=-apex::pi/2+k*apex::pi/16;
        const double horizon=std::exp(-3.4*std::abs(std::sin(e)));
        if(courseTex::id[courseTex::Bay]){glColor3f(1,1,1);glTexCoord2d(j/64.,clamp(.69-e*.95,0,1));}else glColor3d(.007+.033*horizon,.014+.049*horizon,.049+.066*horizon);
        v(eye+Vec{std::sin(a)*std::cos(e)*800,std::sin(e)*800,std::cos(a)*std::cos(e)*800});
    };
    for(int k=0;k<16;k++)for(int j=0;j<64;j++){skyVertex(j,k);skyVertex(j+1,k);skyVertex(j+1,k+1);skyVertex(j,k+1);}glEnd();
    if(bayFX)courseFX::end();
    glDisable(GL_TEXTURE_2D);sceneSurface(0);glPointSize(1.2f);glBegin(GL_POINTS);for(int i=0;i<170;i++){double a=i*2.3999632297,e=.20+1.25*std::fmod(i*.6180339887,1.);double b=.22+.32*std::fmod(i*.317,1.);glColor3d(b*.75,b*.84,b);v(eye+Vec{std::sin(a)*std::cos(e)*790,std::sin(e)*790,std::cos(a)*std::cos(e)*790});}glEnd();glPopAttrib();
}
void drawNightGlows(Vec eye){
    if(!nightWorldLighting)return;
    GLdouble m[16];glGetDoublev(GL_MODELVIEW_MATRIX,m);Vec right{m[0],m[4],m[8]},up{m[1],m[5],m[9]};
    glPushAttrib(GL_ALL_ATTRIB_BITS);glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);glDisable(GL_FOG);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);glDepthMask(GL_FALSE);glDisable(GL_CULL_FACE);glDepthFunc(GL_LEQUAL);glShadeModel(GL_SMOOTH);
    // Broken highlights on the authored sea plane, aimed towards the viewer.
    glBegin(GL_QUADS);
    for(const auto& tower:kazeBridge.towers){
        Vec direction{eye.x-tower.x,0,eye.z-tower.z};
        const double distance=length(direction);
        if(distance<12.||distance>850.)continue;
        direction=direction*(1./distance);
        const Vec side{-direction.z,0,direction.x};
        for(int i=0;i<24;i++){
            const double offset=6.+i*2.05;
            const double ripple=.6+.4*std::sin(i*2.18+tower.x);
            const Vec center=tower+direction*offset+side*(std::sin(i*.92)*2.1)+Vec{0,.065,0};
            const Vec span=side*((2.8+i*.10)*ripple);
            const Vec depth=direction*(.17+.20*ripple);
            const float glow=float((1.-i/24.)*.20*ripple*clamp((850-distance)/270,0,1));
            glColor4f(1.f,.65f,.28f,0);v(center-span-depth);v(center+span-depth);
            glColor4f(1.f,.65f,.28f,glow);v(center+span+depth);v(center-span+depth);
        }
    }
    glEnd();
    glBegin(GL_TRIANGLES);
    auto halo=[&](Vec p,RGB tint,double size,float brightness){
        double distance=length(p-eye);
        if(distance>700)return;
        p=p+(eye-p)*(.18/std::max(1.,distance));
        const double radius=size+distance*.0022,fade=clamp((700-distance)/260,0,1);
        Vec prior=p+right*radius;
        for(int j=1;j<=12;j++){
            const double angle=j*2*apex::pi/12;
            const Vec edge=p+right*(std::cos(angle)*radius)+up*(std::sin(angle)*radius);
            glColor4f(tint.r,tint.g,tint.b,float(brightness*fade));v(p);
            glColor4f(tint.r,tint.g,tint.b,0);v(prior);v(edge);
            prior=edge;
        }
    };
    for(const auto& lamp:nightScenery.lamps)
        halo({lamp.position[0],lamp.position[1],lamp.position[2]},{1.f,.64f,.32f},1.38,.48f);
    for(const auto& seat:kazeBridge.seats)
        halo(seat.light,{.34f,.84f,1.f},.62,.36f);
    glEnd();
    glPopAttrib();
}
// Standard Windows typeface rasterized once at high resolution. The texture
// atlas carries grayscale coverage; HUD size/centering uses actual advances.
struct UiGlyph {double advance=0,left=0,top=0,width=0,height=0,u0=0,v0=0,u1=0,v1=0;};
std::array<UiGlyph,128> uiGlyphs{},largeHudGlyphs{};
double largeHudCapTop=0,largeHudCapHeight=1;
bool regularFontReady=false;double uiCapTop=0,uiCapHeight=1,uiHorizontalScale=1;size_t uiAntialiasPixels=0;
bool buildRegularFont(){
    if(regularFontReady&&(!context||regularFontTexture))return true;
    constexpr int atlasWidth=2048,atlasHeight=2048,cellWidth=128,cellHeight=160,pad=4;
    HDC memory=CreateCompatibleDC(nullptr);if(!memory)return false;
    HFONT font=CreateFontW(-96,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH|FF_SWISS,L"Segoe UI");
    if(!font){DeleteDC(memory);return false;}
    BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=atlasWidth;info.bmiHeader.biHeight=-atlasHeight;
    info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
    void*bits=nullptr;HBITMAP bitmap=CreateDIBSection(memory,&info,DIB_RGB_COLORS,&bits,nullptr,0);
    if(!bitmap){DeleteObject(font);DeleteDC(memory);return false;}
    auto oldBitmap=SelectObject(memory,bitmap),oldFont=SelectObject(memory,font);
    std::memset(bits,0,size_t(atlasWidth)*atlasHeight*4);
    SetTextColor(memory,RGB(255,255,255));SetBkColor(memory,RGB(0,0,0));SetBkMode(memory,OPAQUE);
    SetTextAlign(memory,TA_LEFT|TA_TOP|TA_NOUPDATECP);TEXTMETRICW metrics{};GetTextMetricsW(memory,&metrics);
    bool valid=metrics.tmHeight+pad*2<cellHeight;
    for(int code=32;code<127;code++){
        wchar_t ch=wchar_t(code);SIZE size{};GetTextExtentPoint32W(memory,&ch,1,&size);
        valid=valid&&size.cx+pad*2<cellWidth;uiGlyphs[code].advance=size.cx;
        TextOutW(memory,(code%16)*cellWidth+pad,(code/16)*cellHeight+pad,&ch,1);
    }
    GdiFlush();const auto*coverage=static_cast<const unsigned char*>(bits);
    for(int code=32;code<127;code++){
        int cellX=(code%16)*cellWidth,cellY=(code/16)*cellHeight,loX=cellWidth,loY=cellHeight,hiX=-1,hiY=-1;
        for(int y=0;y<cellHeight;y++)for(int x=0;x<cellWidth;x++)if(coverage[((cellY+y)*atlasWidth+cellX+x)*4]){
            loX=std::min(loX,x);hiX=std::max(hiX,x);loY=std::min(loY,y);hiY=std::max(hiY,y);
        }
        if(hiX<0)continue;
        if(code=='H'){uiCapTop=loY-pad;uiCapHeight=hiY-loY+1;}
        auto&g=uiGlyphs[code];g.left=loX-pad-1;g.top=loY-pad-1;g.width=hiX-loX+3;g.height=hiY-loY+3;
        g.u0=double(cellX+loX-1)/atlasWidth;g.v0=double(cellY+loY-1)/atlasHeight;
        g.u1=double(cellX+hiX+2)/atlasWidth;g.v1=double(cellY+hiY+2)/atlasHeight;
    }
    std::vector<unsigned char> rgba(size_t(atlasWidth)*atlasHeight*4,255);uiAntialiasPixels=0;
    for(size_t i=0;i<size_t(atlasWidth)*atlasHeight;i++){
        unsigned char alpha=coverage[i*4];rgba[i*4+3]=alpha;uiAntialiasPixels+=alpha>0&&alpha<255;
    }
    SelectObject(memory,oldFont);SelectObject(memory,oldBitmap);DeleteObject(font);DeleteObject(bitmap);DeleteDC(memory);
    regularFontReady=valid&&uiCapHeight>1;
    if(regularFontReady&&context){
        glGenTextures(1,&regularFontTexture);glBindTexture(GL_TEXTURE_2D,regularFontTexture);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,atlasWidth,atlasHeight,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
    }
    return regularFontReady;
}
bool useLargeHudFont(const std::string&s,double height){
    return false;
}
double arcadeWidth(const std::string&s,double height){
    if(!regularFontReady&&!buildRegularFont())return s.size()*height*.6;
    bool large=useLargeHudFont(s,height);const auto&glyphs=large?largeHudGlyphs:uiGlyphs;
    double advance=0;for(unsigned char ch:s)advance+=glyphs[ch<128?ch:'?'].advance;
    return advance*height/(large?largeHudCapHeight:uiCapHeight)*uiHorizontalScale;
}
void arcadeText(double x,double y,const std::string&s,double height,RGB face={1,1,1},bool outline=true){
    if(!regularFontTexture&&!buildRegularFont())return;
    if(!regularFontTexture)return;
    glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,useLargeHudFont(s,height)?largeHudFontTexture:regularFontTexture);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    bool large=useLargeHudFont(s,height);const auto&glyphs=large?largeHudGlyphs:uiGlyphs;double capTop=large?largeHudCapTop:uiCapTop;
    double scale=height/(large?largeHudCapHeight:uiCapHeight),scaleX=scale*uiHorizontalScale,stroke=clamp(height*.028,.9,2.3);
    auto draw=[&](double dx,double dy){
        double pen=x+dx;for(unsigned char ch:s){const auto&g=glyphs[ch<128?ch:'?'];
            if(g.width>0){
                double left=pen+g.left*scaleX,top=y+dy+(g.top-capTop)*scale,right=left+g.width*scaleX,bottom=top+g.height*scale;
                glTexCoord2d(g.u0,g.v0);glVertex2d(left,top);glTexCoord2d(g.u1,g.v0);glVertex2d(right,top);
                glTexCoord2d(g.u1,g.v1);glVertex2d(right,bottom);glTexCoord2d(g.u0,g.v1);glVertex2d(left,bottom);
            }pen+=g.advance*scaleX;
        }
    };
    color({.015f,.02f,.045f});glBegin(GL_QUADS);
    if(outline)for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)if(dx||dy)draw(dx*stroke*uiHorizontalScale,dy*stroke);
    glEnd();color(face);glBegin(GL_QUADS);draw(0,0);glEnd();
    glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);
}
void arcadeCenter(double x,double y,const std::string&s,double height,RGB face={1,1,1}){arcadeText(x-arcadeWidth(s,height)*.5,y,s,height,face);}
bool buildCarSideFont(std::array<UiGlyph,128>&glyphs){
    if(sideFontTexture)return true;
    std::vector<unsigned char> rgba(size_t(sideAtlasWidth)*sideAtlasHeight*4,255);
    size_t pixel=0;
    for(size_t run=0;run<sizeof(sideCoverageRuns);run+=2){
        for(int i=0;i<sideCoverageRuns[run];++i)rgba[pixel++*4+3]=sideCoverageRuns[run+1];
    }
    for(int i=0;i<95;++i){
        int x=i%8*64,y=i/8*42;
        auto&g=glyphs[i+32];
        g.advance=sideAdvances[i];
        int left=64,right=-1,top=42,bottom=-1;
        for(int row=0;row<42;++row)for(int column=0;column<64;++column){
            if(!rgba[(size_t(y+row)*sideAtlasWidth+x+column)*4+3])continue;
            left=std::min(left,column);right=std::max(right,column);
            top=std::min(top,row);bottom=std::max(bottom,row);
        }
        if(right<0)continue;
        g.left=left-5;g.top=top-33;g.width=right-left+3;g.height=bottom-top+3;
        g.u0=double(x+left-1)/sideAtlasWidth;g.u1=double(x+right+2)/sideAtlasWidth;
        g.v0=double(y+top-1)/sideAtlasHeight;g.v1=double(y+bottom+2)/sideAtlasHeight;
    }
    glGenTextures(1,&sideFontTexture);glBindTexture(GL_TEXTURE_2D,sideFontTexture);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,sideAtlasWidth,sideAtlasHeight,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
    return sideFontTexture!=0;
}
void drawCarLettering(const std::vector<BodyNameTriangle>&triangles,GLuint texture,RGB paint,std::optional<RGB> ink=std::nullopt){
    glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,texture);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);glBegin(GL_TRIANGLES);
    for(const auto&t:triangles){float luminance=t.tint==1?.2126f*paint.r+.7152f*paint.g+.0722f*paint.b:t.luminance;bool dark=luminance>.54;
        color(ink.value_or(dark?RGB{.035f,.04f,.05f}:RGB{.96f,.97f,.94f}));GLfloat normal[]={float(t.side),t.side?0.f:1.f,0};glNormal3fv(normal);
        for(auto&v:t.vertex){glTexCoord2f(v.u,v.v);glVertex3f(v.x,v.y,v.z);}
    }glEnd();glDepthMask(GL_TRUE);glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);
}
void drawVehicleName(const CarMesh&mesh,int kind,int number,const char*name,RGB paint){
    static std::array<UiGlyph,128> sideGlyphs{};
    if(!buildCarSideFont(sideGlyphs)||(!regularFontTexture&&!buildRegularFont()))return;
    std::string text(name?name:"");
    struct Lettering {std::vector<BodyNameTriangle> side,wing,number,numberOutline;};
    static std::map<std::tuple<int,int,std::string,const CarMesh*>,Lettering> cache;
    auto key=std::make_tuple(kind,number,text,&mesh);
    auto found=cache.find(key);
    if(found==cache.end()){
        if(cache.size()>256)cache.clear();
        Lettering lettering;
        auto appendSide=[&](const std::string&label,double centre,double height,double width, std::vector<BodyNameTriangle>& destination, double dx=0, double dy=0){
            double advance=0,inkTop=1e9,inkBottom=-1e9;
            for(unsigned char c:label){
                const auto&glyph=sideGlyphs[c<128?c:'?'];
                advance+=glyph.advance;
                if(glyph.width>0){
                    inkTop=std::min(inkTop,glyph.top);
                    inkBottom=std::max(inkBottom,glyph.top+glyph.height);
                }
            }
            if(inkTop>=inkBottom)return;
            double scale=std::min(height/(inkBottom-inkTop),width/std::max(1.,advance+10));
            const double baseline=.33+(inkTop+inkBottom)*scale*.5+dy;
            for(int side:{-1,1}){
                double pen=-advance*scale/2;
                for(unsigned char c:label){
                    const auto&g=sideGlyphs[c<128?c:'?'];
                    if(g.width>0){
                        double left=pen+g.left*scale,right=left+g.width*scale;
                        double top=baseline-g.top*scale,bottom=top-g.height*scale;
                        auto glyph=bodyNameGlyph(mesh,side,centre-side*(left+dx),centre-side*(right+dx),bottom,top,g.u0,g.u1,g.v0,g.v1);
                        destination.insert(destination.end(),glyph.begin(),glyph.end());
                    }
                    pen+=g.advance*scale;
                }
            }
        };
        const auto digits=std::to_string(number);
        // AX26 sidepods narrow sharply behind the cockpit on all eight cars.
        const double numberZ=-.235, nameZ=-.575;
        for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x)if(x||y)
            appendSide(digits,numberZ,.137,.20,lettering.numberOutline,x*.006,y*.006);
        appendSide(digits,numberZ,.137,.20,lettering.number);
        appendSide(text,nameZ,.092,kind==6?.49:.445,lettering.side);
        double advance=0;
        for(unsigned char c:text)advance+=uiGlyphs[c<128?c:'?'].advance;
        auto bounds=rearWingNameBounds(mesh);double wingWidth=bounds[1]-bounds[0];
        if(wingWidth>0){
            // Fit the name to the upper flap rather than splitting characters across all three elements.
            constexpr double cap=.078;
            double scale=std::min(cap/uiCapHeight,wingWidth*.67/std::max(1.,advance));
            double pen=-advance*scale/2,centreZ=-2.232;
            for(unsigned char c:text){const auto&g=uiGlyphs[c<128?c:'?'];if(g.width>0){
                double left=pen+g.left*scale,right=left+g.width*scale;
                double top=centreZ+cap*.5-(g.top-uiCapTop)*scale,bottom=top-g.height*scale;
                auto glyph=wingNameGlyph(mesh,-left,-right,top,bottom,g.u0,g.u1,g.v0,g.v1);lettering.wing.insert(lettering.wing.end(),glyph.begin(),glyph.end());
            }pen+=g.advance*scale;}
        }
        found=cache.emplace(std::move(key),std::move(lettering)).first;
    }
    drawCarLettering(found->second.numberOutline,sideFontTexture,paint,RGB{0,0,0});
    drawCarLettering(found->second.number,sideFontTexture,paint,RGB{1,1,1});
    drawCarLettering(found->second.side,sideFontTexture,paint);
    drawCarLettering(found->second.wing,regularFontTexture,paint);
}
void drawGateLabels(int player){
    bool park=parkGateScene();const auto&scene=courseScenes[race.track.kind];
    if(std::any_of(scene.names.begin(),scene.names.end(),[](const std::string&name){
        return name.rfind("C1_START_Wordmark",0)==0;
    }))return;
    if(!park&&scene.present&&scene.includesRoad()&&!forceProceduralScene)return;
    double horizontal=uiHorizontalScale;uiHorizontalScale=1;
    glPushAttrib(GL_ENABLE_BIT|GL_DEPTH_BUFFER_BIT|GL_COLOR_BUFFER_BIT);glDisable(GL_LIGHTING);glDisable(GL_FOG);glDepthMask(GL_FALSE);
    for(int gate=0;gate<race.gateSegments();gate++){
        if(park&&gate)continue; // Editable CHECK POINT meshes are in the park scene.
        double s=race.track.checkpointAlong(gate,race.gateSegments());
        auto road=race.track.at(s);std::string label=gate?"CHECK POINT":race.gateLabel(player);
        double scale=std::min((park?1.65:.70)/64,(park?24.:18.)/std::max(1.,arcadeWidth(label,64)));
        glPushMatrix();glTranslated(road.p.x,road.p.y,road.p.z);glRotated(road.yaw*180/apex::pi,0,1,0);
        if(park&&race.track.kind==1&&!gate){
            glPushAttrib(GL_DEPTH_BUFFER_BIT);
            glDepthMask(GL_TRUE);
            bool waiting=race.phase==Phase::Countdown&&!race.rollingStart();
            for(int i=-2;i<=2;i++){
                box(i*1.85,7.07,-.72,1.25,1.74,.6,{.085f,.09f,.093f});
                for(double y:{7.55,8.31}){
                    glBegin(GL_TRIANGLE_FAN);
                    color(waiting?RGB{1,.33f,.15f}:RGB{.46f,.056f,.029f});
                    glVertex3d(i*1.85,y,-1.04);
                    for(int j=0;j<=12;j++){
                        double theta=j*apex::pi/6;
                        float gleam=float(std::max(0.,-std::sin(theta)));
                        color(waiting?RGB{.97f,.07f,.022f}:RGB{.13f+.18f*gleam,.024f,.018f});
                        glVertex3d(i*1.85+.32*std::cos(theta),y-.32*std::sin(theta),-1.04);
                    }
                    glEnd();
                }
            }
            glPopAttrib();
        }
        glTranslated(0,park?10.2:7.6,park?-1.43:-.33);glScaled(-scale,-scale,scale);
        arcadeText(-arcadeWidth(label,64)/2,-32,label,64,{1,.96f,.75f});glPopMatrix();
    }
    glPopAttrib();uiHorizontalScale=horizontal;
}

// Fixed menu phrases share resolution-independent masks across both viewports.
struct MenuPhrase {GLuint texture=0;int w=0,h=0;};
std::map<std::wstring,MenuPhrase> phrases;
void clearJapaneseFont(){
    for(auto& [key,v]:phrases)glDeleteTextures(1,&v.texture);
    phrases.clear();
}
int fontCanvasWidth=0;
void resizeFonts(int canvasWidth=1280){
    uiHorizontalScale=double(viewHeight)*canvasWidth/(720.0*std::max(1,viewWidth));
    buildRegularFont();
    if(fontWidth==viewWidth&&fontHeight==viewHeight&&fontCanvasWidth==canvasWidth)return;
    fontCanvasWidth=canvasWidth;
    fontWidth=viewWidth;fontHeight=viewHeight;
    for(int i=0;i<3;i++){
        if(fonts[i])glDeleteLists(fonts[i],128);
        int h=i==0?18:i==1?24:42;
        HFONT f=CreateFontW(-std::max(10,h*viewHeight/720),0,0,0,FW_BOLD,FALSE,FALSE,FALSE,ANSI_CHARSET,OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,FF_DONTCARE,L"Segoe UI");
        auto old=SelectObject(dc,f);fonts[i]=glGenLists(128);wglUseFontBitmapsW(dc,0,128,fonts[i]);SelectObject(dc,old);DeleteObject(f);
    }
}
void label(double x,double y,const std::string&s,int size=0,RGB c={1,1,1}){double h=size==0?14:size==1?20:34;arcadeText(x,y-h,s,h,c);}
double fittedTextHeight(const std::string&s,double height,double width){return height*std::min(1.0,width/std::max(.001,arcadeWidth(s,height)));}
void fittedLabel(double x,double y,const std::string&s,double width,int size=0,RGB c={1,1,1}){
    double h=fittedTextHeight(s,size==0?14:size==1?20:34,width);arcadeText(x,y-h,s,h,c);
}
void jp(double cx,double cy,const std::wstring& text,double size=17,double limit=1160,RGB tint={.96f,.98f,1}){
    if(text.empty())return;
    glPushAttrib(GL_ENABLE_BIT|GL_TEXTURE_BIT|GL_COLOR_BUFFER_BIT|GL_CURRENT_BIT);
    glDisable(GL_ALPHA_TEST);glDisable(GL_CULL_FACE);glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
    auto& v=phrases[text];
    if(!v.texture){
        HDC mem=CreateCompatibleDC(nullptr);
        HFONT font=CreateFontW(-36,0,0,0,FW_BOLD,0,0,0,SHIFTJIS_CHARSET,OUT_TT_PRECIS,
                               CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Meiryo");
        auto old=SelectObject(mem,font);
        SIZE extent{};GetTextExtentPoint32W(mem,text.c_str(),int(text.size()),&extent);
        v.w=(extent.cx+7)&~3;v.h=extent.cy+4;
        BITMAPINFO info{};auto& h=info.bmiHeader;
        h.biSize=sizeof(h);h.biWidth=v.w;h.biHeight=-v.h;h.biPlanes=1;h.biBitCount=32;
        void* pixels=nullptr;
        HBITMAP bmp=CreateDIBSection(mem,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
        if(bmp){
            auto prev=SelectObject(mem,bmp);
            PatBlt(mem,0,0,v.w,v.h,BLACKNESS);SetBkColor(mem,0);SetTextColor(mem,0xffffff);
            TextOutW(mem,2,2,text.c_str(),int(text.size()));GdiFlush();
            std::vector<unsigned char> mask(v.w*v.h);
            for(size_t i=0;i<mask.size();++i)mask[i]=static_cast<unsigned char*>(pixels)[4*i];
            SelectObject(mem,prev);DeleteObject(bmp);
            glGenTextures(1,&v.texture);glBindTexture(GL_TEXTURE_2D,v.texture);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
            glTexImage2D(GL_TEXTURE_2D,0,GL_ALPHA,v.w,v.h,0,GL_ALPHA,GL_UNSIGNED_BYTE,mask.data());
        }
        SelectObject(mem,old);DeleteObject(font);DeleteDC(mem);
        if(!v.texture){glPopAttrib();return;}
    }
    glBindTexture(GL_TEXTURE_2D,v.texture);
    double scale=std::min(size/36.,limit/v.w),w=v.w*scale,h=v.h*scale,x=cx-w/2;
    auto draw=[&](double y){
        glBegin(GL_QUADS);
        glTexCoord2f(0,0);glVertex2d(x,y);glTexCoord2f(1,0);glVertex2d(x+w,y);
        glTexCoord2f(1,1);glVertex2d(x+w,y+h);glTexCoord2f(0,1);glVertex2d(x,y+h);
        glEnd();
    };
    glColor4f(0,0,0,.85f);draw(cy-h/2+1.3);color(tint);draw(cy-h/2);
    glPopAttrib();
}
void panel(double x,double y,double w,double h){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glColor4f(.015f,.035f,.18f,.77f);glBegin(GL_QUADS);glVertex2d(x,y);glVertex2d(x+w,y);glVertex2d(x+w,y+h);glVertex2d(x,y+h);glEnd();glDisable(GL_BLEND);color({.85f,.91f,1});glBegin(GL_LINE_LOOP);glVertex2d(x,y);glVertex2d(x+w,y);glVertex2d(x+w,y+h);glVertex2d(x,y+h);glEnd();}
std::string number(double n,int decimals=0){std::ostringstream out;out<<std::fixed<<std::setprecision(decimals)<<n;return out.str();}
void selectionClip(){
    // The focused card starts at y=235. Leave room above its centred outline
    // and round the top outward when converting to bottom-origin pixels.
    constexpr int top=235-10;
    int bottom=150*viewHeight/720;
    int upper=viewHeight-top*viewHeight/720;
    glEnable(GL_SCISSOR_TEST);
    glScissor(viewX+100*viewWidth/1280,viewY+bottom,1080*viewWidth/1280,upper-bottom);
}
void selectionCar(int kind,int x,int y,int w,int h,double zoom=1,bool clipCard=false){
    int px=viewX+x*viewWidth/1280,py=viewY+(720-y-h)*viewHeight/720,pw=w*viewWidth/1280,ph=h*viewHeight/720;
    glViewport(px,py,pw,ph);glEnable(GL_SCISSOR_TEST);glScissor(px,py,pw,ph);glClear(GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);glDisable(GL_SCISSOR_TEST);if(clipCard)selectionClip();
    glMatrixMode(GL_PROJECTION);glLoadIdentity();gluPerspective(38,double(w)/h,.1,50);glMatrixMode(GL_MODELVIEW);glLoadIdentity();gluLookAt(5/zoom,.5+2.2/zoom,5/zoom,0,.5,0,0,1,0);
    GLfloat sun[]={float(daylightDirection.x),float(daylightDirection.y),float(daylightDirection.z),0};glLightfv(GL_LIGHT0,GL_POSITION,sun);glLightfv(GL_LIGHT0,GL_DIFFUSE,daylightDiffuse.data());
    glEnable(GL_DEPTH_TEST);glRotated(std::sin(runTime*.5)*14,0,1,0);Car show;show.kind=kind;drawVehicle(choosingPlayer,show,0,false,sunlightInFrame(std::sin(runTime*.5)*14*apex::pi/180));glDisable(GL_DEPTH_TEST);
    glViewport(viewX,viewY,viewWidth,viewHeight);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,1280,720,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
}
// Course cards render the saved world geometry with real height and depth.
void selectionCourse3D(const Track&t,int x,int y,int w,int h,bool active){
    if(drawCourseArtwork(t.kind,x,y,w,h))return;
    struct Preview {GLuint texture=0;int width=0,height=0;unsigned revision=0;};
    static std::array<std::array<Preview,2>,maxCourseCount> previews{};
    auto&preview=previews[t.kind][active?1:0];int pw=std::max(1,w*viewWidth/1280),ph=std::max(1,h*viewHeight/720);
    auto image=[&](){glPushAttrib(GL_ALL_ATTRIB_BITS);glDisable(GL_DEPTH_TEST);glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,preview.texture);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);glColor3f(1,1,1);glBegin(GL_QUADS);glTexCoord2d(0,1);glVertex2d(x,y);glTexCoord2d(1,1);glVertex2d(x+w,y);glTexCoord2d(1,0);glVertex2d(x+w,y+h);glTexCoord2d(0,0);glVertex2d(x,y+h);glEnd();glPopAttrib();};
    // The scenery is static in a card. Cache pixels after the first real 3D draw.
    if(preview.texture&&preview.width==pw&&preview.height==ph&&preview.revision==coursePreviewRevision){image();return;}

    double yaw=t.kind==4?1.27:.62,pitch=t.kind==4?1.05:.92,sy=std::sin(yaw),cy=std::cos(yaw),sp=std::sin(pitch),cp=std::cos(pitch);
    double left=1e9,right=-1e9,bottom=1e9,top=-1e9;
    for(size_t i=0;i<t.points.size();i++)for(double side:{-1.,1.}){
        Vec p=t.position(i*t.step,side*(t.widthAt(i*t.step)/2+35));
        double u=cy*p.x-sy*p.z,v=-sy*sp*p.x+cp*p.y-cy*sp*p.z;
        left=std::min(left,u);right=std::max(right,u);bottom=std::min(bottom,v);top=std::max(top,v);
    }
    if(t.kind==4){
        const auto&scenery=courseScenes[t.kind];
        for(const auto&triangle:scenery.triangles)if(scenery.names[triangle.object]=="KAZE_CRUISE_LINER_HULL")for(const auto&p:triangle.vertices){
            double u=cy*p.x-sy*p.z,v=-sy*sp*p.x+cp*p.y-cy*sp*p.z;
            left=std::min(left,u);right=std::max(right,u);bottom=std::min(bottom,v);top=std::max(top,v);
        }
    }
    double span=std::max((right-left)/std::max(.1,double(w)/h),top-bottom)*(t.kind==4?1.06:1.16);
    double midU=(left+right)/2,midV=(bottom+top)/2;
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glViewport(viewX+x*viewWidth/1280,viewY+(720-y-h)*viewHeight/720,std::max(1,w*viewWidth/1280),std::max(1,h*viewHeight/720));
    glEnable(GL_SCISSOR_TEST);glScissor(viewX+x*viewWidth/1280,viewY+(720-y-h)*viewHeight/720,std::max(1,w*viewWidth/1280),std::max(1,h*viewHeight/720));
    glClearColor(.025f,.07f,.10f,1);glDepthMask(GL_TRUE);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(-span*w/h/2,span*w/h/2,-span/2,span/2,-20000,20000);
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    gluLookAt(sy*cp*10000,sp*10000,cy*cp*10000,0,0,0,0,1,0);glTranslated(-cy*midU+sy*sp*midV,-cp*midV,sy*midU+cy*sp*midV);
    glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDisable(GL_LIGHTING);glDisable(GL_CULL_FACE);glDisable(GL_FOG);glDisable(GL_TEXTURE_2D);
    const auto&scene=courseScenes[t.kind];
    if(scene.present)drawAuthoredBackground(scene,t);
    if(!scene.includesRoad()){
        color({.38f,.40f,.42f});glBegin(GL_QUADS);
        for(size_t i=0;i<t.points.size();i++)for(auto q:std::array<std::array<double,2>,4>{{{{double(i),-1}},{{double(i),1}},{{double(i+1),1}},{{double(i+1),-1}}}}){double s=q[0]*t.step;Vec p=t.position(s,q[1]*t.widthAt(s)/2);glVertex3d(p.x,p.y+.2,p.z);}glEnd();
    }

    // Depth testing keeps the lower road hidden beneath a genuine overpass.
    glLineWidth(active?2.5f:1.5f);color(active?RGB{1,.75f,.18f}:RGB{.8f,.9f,.92f});glBegin(GL_LINE_LOOP);
    for(const auto&p:t.points)glVertex3d(p.p.x,p.p.y+1.2,p.p.z);glEnd();
    auto start=t.position(0);glPointSize(6);color({1,.2f,.12f});glBegin(GL_POINTS);glVertex3d(start.x,start.y+2,start.z);glEnd();
    if(!preview.texture)glGenTextures(1,&preview.texture);glBindTexture(GL_TEXTURE_2D,preview.texture);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glCopyTexImage2D(GL_TEXTURE_2D,0,GL_RGB,viewX+x*viewWidth/1280,viewY+(720-y-h)*viewHeight/720,pw,ph,0);
    preview.width=pw;preview.height=ph;preview.revision=coursePreviewRevision;
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);glPopAttrib();
}
constexpr double soundtrackBarX=145,soundtrackBarY=590,soundtrackBarWidth=990,soundtrackBarHeight=14;
void soundtrackUI(){
 panel(105,65,1070,600);arcadeText(145,88,"APEX CIRCUIT / SOUNDTRACK",29,{.25f,.9f,1});
 jp(640,142,L"曲を選んで試聴できます。上下で選曲、下のボタンで再生位置を変更できます。");
 auto items=backgroundMusic.soundtrackItems();for(size_t slot=0;slot<items.size();slot++){int i=items[slot];double x=145+(slot/9)*500,y=175+(slot%9)*41;bool selected=i==backgroundMusic.soundtrackIndex;
  arcadeText(x,y,std::to_string(slot+1)+"  "+BackgroundMusic::soundtrackName(i),16,selected?RGB{1,.86f,.3f}:RGB{.8f,.89f,.95f});
 }
 const auto&t=backgroundMusic.soundtrackTrack(backgroundMusic.soundtrackIndex);
 const size_t frames=t.frames(),cursor=backgroundMusic.soundtrackCursor;
 const double progress=frames?double(cursor)/frames:0.;
 const double duration=frames/22050.,elapsed=cursor/22050.;
 auto clock=[](double v){int n=int(v);return std::to_string(n/60)+":"+(n%60<10?"0":"")+std::to_string(n%60);};
 arcadeText(145,552,std::string(!frames?"NO TRACKS  ":backgroundMusic.soundtrackPaused?"PAUSED  ":"PLAYING  ")+clock(elapsed)+" / "+clock(duration),18,{1,.86f,.3f});
 const double centerY=soundtrackBarY+soundtrackBarHeight*.5;
 const double head=soundtrackBarX+progress*soundtrackBarWidth;
 glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
 glBegin(GL_QUADS);
 auto bar=[](double x,double y,double w,double h){
  glVertex2d(x,y);glVertex2d(x+w,y);glVertex2d(x+w,y+h);glVertex2d(x,y+h);
 };
 glColor4f(.66f,.78f,.85f,.17f);
 bar(soundtrackBarX,centerY-1,soundtrackBarWidth,2);
 if(frames){
  constexpr size_t columns=160,samplesPerColumn=16;
  constexpr double pitch=soundtrackBarWidth/columns;
  for(size_t i=0;i<columns;++i){
   int peak=0;
   for(size_t j=0;j<samplesPerColumn;++j){
    const size_t offset=((i*samplesPerColumn+j)*frames/(columns*samplesPerColumn))*2;
    peak=std::max({peak,std::abs(int(t.pcm[offset])),std::abs(int(t.pcm[offset+1]))});
   }
   const double x=soundtrackBarX+(i+.25)*pitch;
   const double halfHeight=1.+5.*std::sqrt(peak/32768.);
   glColor4f(.53f,.83f,.9f,x<head?.31f:.17f);
   bar(x,centerY-halfHeight,pitch*.5,halfHeight*2);
  }
  glColor4f(.58f,.92f,1.f,.72f);
  bar(head-1,centerY-8,2,16);
 }
 glEnd();glDisable(GL_BLEND);
 jp(640,632,L"↑ ↓　選曲　　　　　再生・一時停止　　　　　Page Up / Down　曲内移動　　　　　戻る");
}
void toggleLighting(int row){
    if(row==4)environmentMapEnabled=!environmentMapEnabled;
    if(row==5)fixedCourseShadowsEnabled=!fixedCourseShadowsEnabled;
    saveUserSettings();
}
void settingsUI(){
    const RGB gold{1,.86f,.35f},text{.8f,.88f,1},muted{.44f,.57f,.71f};
    panel(230,85,820,590);
    arcadeText(290,119,"SETUP",32,gold);
    auto label=[&](int id,int y,const char* title){
        if(settingsFocus==id)arcadeText(266,y,">",19,gold);
        arcadeText(300,y,title,19,settingsFocus==id?gold:text);
    };
    auto toggle=[&](int id,int y,const char* name,bool enabled){
        label(id,y,name);
        arcadeCenter(748,y,"OFF",18,enabled?muted:gold);
        arcadeCenter(890,y,"ON",18,enabled?gold:muted);
    };
    toggle(4,206,"CAR REFLECTIONS",environmentMapEnabled);
    toggle(5,274,"SCENERY SHADOWS",fixedCourseShadowsEnabled);
    label(1,355,"BGM VOLUME");
    arcadeText(850,355,std::to_string(int(std::round(bgmVolume*100)))+"%",20,gold);
    panel(320,410,610,16);color({.15f,.7f,.9f});glBegin(GL_QUADS);glVertex2d(320,410);glVertex2d(320+610*bgmVolume,410);glVertex2d(320+610*bgmVolume,426);glVertex2d(320,426);glEnd();panel(314+610*bgmVolume,400,12,36);
    toggle(7,453,"MOUSE DRIVE  1P",mouseDriving);
    label(2,505,"DESERT QUALITY");
    constexpr std::array<const char*,3> labels{"LOW","MEDIUM","HIGH"};
    for(int level=0;level<3;level++)arcadeCenter(664+120*level,507,labels[level],17,level==desertQualityIndex?gold:muted);
    label(6,553,"2P DISPLAY");
    arcadeCenter(691,554,"SPLIT",16,dualRequested?muted:gold);
    arcadeCenter(880,554,"DUAL FHD",16,dualRequested?gold:muted);
    const bool available=!windowed&&GetSystemMetrics(SM_CMONITORS)>1;
    static const wchar_t* help[]={L"",L"音楽の音量を調整します。バーをドラッグしても変更できます。",
        L"砂漠コースの画質です。動きが重いときは LOW（低画質）を選んでください。",
        L"設定を閉じて前の画面に戻ります。",L"車体に周囲の景色を映します。動きが重いときは OFF にしてください。",
        L"コースの建物や木が落とす影を表示します。",L"２人対戦の表示を、１画面の分割と２台のフルHDモニターから選びます。",
        L"１Ｐをマウスで運転します。左右に動かして操舵、左ボタンで加速、右でブレーキ。"};
    jp(640,177,help[settingsFocus],18,750);
    jp(640,590,dualRequested?(available?L"１Ｐはメイン画面、２Ｐはサブ画面に表示します（各 1920 × 1080）。":L"現在は画面分割です。２画面で遊ぶにはモニター２台と全画面表示が必要です。"):L"↑ ↓ で項目を選択　　← → で変更　　BACK で戻る",15,755);
    panel(460,610,360,44);arcadeCenter(640,621,"BACK",20,settingsFocus==3?gold:text);
}
void optionsUI(){
    panel(35,75,1210,605);arcadeText(65,90,"OPTION / MODEL & CRASH VIEWER",25,{1,.86f,.35f});
    for(int k=0;k<carKindCount;k++){double x=65+k*145;panel(x,133,137,38);fittedLabel(x+7,157,carNames[k],123,0,k==modelViewer.kind?RGB{1,.86f,.35f}:RGB{.65f,.8f,.85f});}
    int x=65,y=187,w=850,h=410;
    int px=viewX+x*viewWidth/1280,py=viewY+(720-y-h)*viewHeight/720,pw=w*viewWidth/1280,ph=h*viewHeight/720;
    glViewport(px,py,pw,ph);glEnable(GL_SCISSOR_TEST);glScissor(px,py,pw,ph);glClearColor(.025f,.04f,.065f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);glDisable(GL_SCISSOR_TEST);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();gluPerspective(38,double(w)/h,.1,100);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    double a=modelViewer.yaw*apex::pi/180,b=modelViewer.pitch*apex::pi/180,d=modelViewer.distance;
    gluLookAt(std::sin(a)*std::cos(b)*d,.65+std::sin(b)*d,std::cos(a)*std::cos(b)*d,0,.65,0,0,1,0);
    GLfloat sun[]={float(daylightDirection.x),float(daylightDirection.y),float(daylightDirection.z),0};glLightfv(GL_LIGHT0,GL_POSITION,sun);glLightfv(GL_LIGHT0,GL_DIFFUSE,daylightDiffuse.data());glEnable(GL_DEPTH_TEST);
    color({.10f,.16f,.20f});glBegin(GL_LINES);for(int n=-7;n<=7;n++){glVertex3d(n,-.03,-7);glVertex3d(n,-.03,7);glVertex3d(-7,-.03,n);glVertex3d(7,-.03,n);}glEnd();
    Car show;show.kind=modelViewer.kind;auto&e=modelViewer.event;
    show.visualPitch=angle(e.extraPitch*vr::turn/65536);show.visualRoll=angle(e.extraRoll*vr::turn/65536);show.crashHeight=e.crashHeight;
    glPushMatrix();glRotated(-(e.spinAngle+e.extraYaw)*360./65536,0,1,0);drawVehicle(0,show,0,false,sunlightInFrame(-(e.spinAngle+e.extraYaw)*vr::turn/65536));glPopMatrix();glDisable(GL_DEPTH_TEST);
    glViewport(viewX,viewY,viewWidth,viewHeight);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,1280,720,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    auto button=[&](int y,const std::string&t){panel(945,y,265,44);fittedLabel(957,y+28,t,241,0,{1,.86f,.35f});};
    button(190,"MODE: "+std::string(modelViewer.mode==0?"MODEL":modelViewer.mode==1?"CRASH":"SPIN"));
    button(250,"<  PROFILE "+std::to_string(modelViewer.profile+1)+" / 114  >");
    button(310,modelViewer.playing?"PAUSE PREVIEW":"REPLAY PREVIEW");button(370,"ZOOM +");button(430,"ZOOM -");button(490,"RESET VIEW");button(550,"BACK");
    arcadeText(80,615,carNames[modelViewer.kind],21,{1,.86f,.35f});
    jp(790,628,L"ドラッグで回転　ZOOM で拡大・縮小　RESET VIEW で視点を戻す",16,750);
    if(modelViewer.mode&&!vr::tables.crashReady)arcadeText(80,580,"CRASH DATA UNAVAILABLE - LOAD LOCAL HANDLING TABLES",15,{1,.6f,.3f});
    else if(modelViewer.mode)arcadeText(80,580,modelViewer.playing?"PLAYING": "STOPPED",15,{.8f,.88f,1});
}
void selectionUI(){
    bool cars=setupPage==SetupPage::Car;panel(100,120,1080,540);
    label(150,170,cars?"SELECT CAR / PLAYER "+std::to_string(choosingPlayer+1):practiceSelected?"PRACTICE / SELECT COURSE":"SELECT COURSE",2);
    jp(640,201,cars?L"左右で車を選んで決定してください。":practiceSelected?L"左右で練習するコースを選んでください。":L"左右でコースを選び、上下で周回数を変更します。",18);
    static const std::array<Track,maxCourseCount> maps{{Track(0),Track(1),Track(2),Track(3),Track(4),Track(5),Track(6)}};
    const char* levels[]={"BEGINNER","BEGINNER","INTERMEDIATE","","ADVANCED","SPECIAL","CLUB ERA CIRCUIT"};
    auto ids=selectionCourses();auto selected=std::find(ids.begin(),ids.end(),courseChoice);
    int centre=selected==ids.end()?0:int(selected-ids.begin()),count=int(ids.size());
    double progress=std::clamp(selectionScrollProgress,-1.,1.);
    // Two offscreen neighbours make the three-card carousel seamless at wraps.
    std::array<int,5> cardOffsets{{-2,-1,0,1,2}};
    std::stable_sort(cardOffsets.begin(),cardOffsets.end(),[&](int a,int b){return std::abs(a-progress)>std::abs(b-progress);});
    for(int offset:cardOffsets){
        double relative=offset-progress,focus=std::max(0.,1-std::abs(relative));
        double w=240+180*focus,h=230+80*focus,x=640+370*relative-w/2,y=282-47*focus;
        if(x+w<=100||x>=1180)continue;
        int ordinal=(centre+offset+count)%count;
        int choice=cars?(carChoices[choosingPlayer]+offset+carKindCount)%carKindCount:ids[ordinal];
        selectionClip();panel(x,y,w,h);
        RGB highlight{float(.5+.5*focus),float(.68+.17*focus),float(.7-.4*focus)};
        color(highlight);glLineWidth(float(1+2*focus));glBegin(GL_LINE_LOOP);glVertex2d(x,y);glVertex2d(x+w,y);glVertex2d(x+w,y+h);glVertex2d(x,y+h);glEnd();glLineWidth(1);
        std::string title=cars?carNames[choice]:levels[choice];double heading=fittedTextHeight(title,14+6*focus,w-32);
        arcadeText(x+16,y+30-heading,title,heading,highlight);
        if(cars){
            selectionCar(choice,int(x+8),int(y+43),int(w-16),int(130+75*focus),1+.5*focus,true);
            selectionClip();fittedLabel(x+16,y+h-16,choice==1?"6 WHEELS":"4 WHEELS",w-32,0,highlight);
        }else{
            const auto&t=maps[choice];selectionCourse3D(t,int(x+8),int(y+47),int(w-16),int(126+79*focus),focus>.5);
            selectionClip();std::string serial=ordinal<9?"0"+std::to_string(ordinal+1):std::to_string(ordinal+1);
            fittedLabel(x+16,y+h-16,serial+" / "+number(t.size/1000,2)+" KM",w-32,0,highlight);
        }
    }
    glDisable(GL_SCISSOR_TEST);
    if(cars){
        int focused=(carChoices[choosingPlayer]+int(std::round(progress))+carKindCount)%carKindCount;
        const auto&spec=performanceForKind(focused);
        arcadeCenter(640,554,spec.type,16,{1,.86f,.35f});
        const std::array<const char*,5> names={"SPEED","ACCEL","RESPONSE","GRIP","BRAKES"};
        const std::array<double,5> values={spec.speed,spec.acceleration,spec.response,spec.grip,spec.braking};
        for(int i=0;i<5;i++){
            double x=350+i*143;
            int rating=i==1?accelerationRating(spec.acceleration):performanceRating(values[i]);
            arcadeCenter(x,581,names[i],13,{.55f,.80f,.87f});
            for(int level=0;level<5;level++){
                color(level<rating?RGB{.16f,.86f,.96f}:RGB{.20f,.27f,.36f});
                double left=x-49+level*20;
                glBegin(GL_QUADS);glVertex2d(left,603);glVertex2d(left+16,603);glVertex2d(left+16,615);glVertex2d(left,615);glEnd();
            }
        }
    }
    if(!cars){panel(485,592,310,43);arcadeCenter(640,604,"<   "+std::to_string(lapChoice)+" LAPS   >",17,{1,.86f,.35f});}
    panel(130,595,150,42);arcadeCenter(205,603,"BACK",25,{.4f,.85f,1});
    panel(325,535,70,34);arcadeCenter(360,540,"<",24,{.4f,.85f,1});
    panel(885,535,70,34);arcadeCenter(920,540,">",24,{.4f,.85f,1});
}

void circuitMap(double x,double y,double w,double h,int player,const char* courseLabel=nullptr,double labelSize=0){
    // Keep the existing marker scale while fitting the requested screen rectangle.
    glPushMatrix();glTranslated(x,y,0);glScaled(2,2,1);
    const auto&self=race.cars[player];
    double heading=mapRotations[player].sample(race.track,self);
    // Fix course orientation to the start-line direction; only the player pointer turns.
    HeadingMap map(race.track,race.track.at(0).yaw,0,0,w*.5,h*.5);
    if(courseLabel)map.cx=12+(map.maxX-map.minX)*map.scale*.5;
    auto at=[&](Vec p){auto q=map.at(p);glVertex2d(q[0],q[1]);};
    // Metal expands in scene pixels. Keep the track stroke constant in HUD units.
    const float mapPixels=std::max(1,viewHeight)/720.f;
    constexpr float outlineWidth=4.f;
    glLineWidth(std::max(1.f,outlineWidth*mapPixels));color({0,0,0});
    glBegin(GL_LINE_LOOP);for(auto&p:race.track.points)at(p.p);glEnd();
    if(nightCourse(race.track.kind)){glLineWidth(std::max(1.f,2.2f*mapPixels));color({.66f,.73f,.87f});glBegin(GL_LINE_LOOP);for(auto&p:race.track.points)at(p.p);glEnd();}
    glLineWidth(1);glPointSize(4);color({1,.85f,.03f});glBegin(GL_POINTS);
    for(int gate=0;gate<race.gateSegments();gate++)at(race.track.position(race.track.checkpointAlong(gate,race.gateSegments())));glEnd();
    // Filled markers use output pixels. Metal line expansion above uses scene pixels.
    double markerHeight=std::max(1,viewHeight);
    double markerScaleX=uiHorizontalScale;
    // Emit all traffic dots in map coordinates under one transform.
    static const auto circle=[]{
        std::array<std::array<double,2>,21> points{};
        for(int v=0;v<=20;v++){
            double a=v*2*apex::pi/20;
            points[v]={std::cos(a),std::sin(a)};
        }
        return points;
    }();
    for(int i=race.fieldSize()-1;i>=0;i--)if(i!=player&&!race.practice){
        auto dot=map.at(race.track.position(race.cars[i].s,race.cars[i].d));
        for(int pass=0;pass<2;pass++){
            double radius=(pass?3.2:4.5)*720/(2*markerHeight);color(pass?bodyPaint(race.cars[i].kind,i%16):RGB{0,0,0});
            glBegin(GL_TRIANGLE_FAN);glVertex2d(dot[0],dot[1]);
            for(auto& v:circle)glVertex2d(dot[0]+markerScaleX*radius*v[0],dot[1]+radius*v[1]);
            glEnd();
        }
    }
    glPointSize(1);auto q=map.at(race.track.position(self.s,self.d));
    // A larger round marker pulses without losing the player's position.
    double pulse=.25+.75*(.5+.5*std::sin(runTime*2*apex::pi*1.2));
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    auto disk=[&](double radius){
        glBegin(GL_TRIANGLE_FAN);glVertex2d(q[0],q[1]);
        for(int i=0;i<=48;i++){double a=i*2*apex::pi/48;glVertex2d(q[0]+radius*std::cos(a),q[1]+radius*std::sin(a));}glEnd();
    };
    double radius=7.5*720/(2*markerHeight);
    glPushMatrix();glTranslated(q[0],q[1],0);glScaled(markerScaleX,1,1);glTranslated(-q[0],-q[1],0);
    glColor4f(0,0,0,.9f);disk(radius*1.3);
    glColor4f(1,1,1,float(pulse));disk(radius);
    auto direction=map.local({std::sin(heading),0,std::cos(heading)});
    double dx=direction[0],dy=direction[1];
    auto pointer=[&](double tip,double width,double back){
        glBegin(GL_TRIANGLES);
        glVertex2d(q[0]+dx*radius*tip,q[1]+dy*radius*tip);
        glVertex2d(q[0]+(dx*back-dy*width)*radius,q[1]+(dy*back+dx*width)*radius);
        glVertex2d(q[0]+(dx*back+dy*width)*radius,q[1]+(dy*back-dx*width)*radius);
        glEnd();
    };
    glColor4f(0,0,0,.9f);pointer(2.3,.85,.35);
    glColor4f(1,1,1,float(pulse));pointer(1.9,.48,.55);
    glPopMatrix();
    glDisable(GL_BLEND);glLineWidth(1);
    glPopMatrix();
    if(courseLabel){
        const double labelHalf=arcadeWidth(courseLabel,labelSize)*.5;
        arcadeCenter(x+std::max(map.cx*2,labelHalf+7),y-labelSize-3,courseLabel,labelSize,{.06f,.82f,1});
    }
}
std::string lapClock(double seconds){
    int cs=int(std::max(0.0,seconds)*100);std::ostringstream s;
    s<<cs/6000<<"'"<<std::setfill('0')<<std::setw(2)<<(cs/100)%60<<'"'<<std::setw(2)<<cs%100;return s.str();
}
void tachometer(double x,double y,double radius,const Car&c,bool small=false){
    double rpm=clamp(c.vrReady?c.vrState.displayRPM:3500+c.speed*110,0,18000);
    glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(.015f,.025f,.035f,.85f);glBegin(GL_TRIANGLE_FAN);glVertex2d(x,y);for(int i=0;i<=48;i++){double a=i*2*apex::pi/48;glVertex2d(x+radius*std::cos(a),y+radius*std::sin(a));}glEnd();glDisable(GL_BLEND);
    auto pt=[&](double a,double r){glVertex2d(x+r*std::cos(a),y+r*std::sin(a));};
    glLineWidth(2);for(int k=0;k<=18;k++){double a=(150+k*240./18)*apex::pi/180;color(k>=15?RGB{1,.18f,.07f}:RGB{.88f,.9f,.88f});glBegin(GL_LINES);pt(a,radius*.78);pt(a,radius*.94);glEnd();if(!small&&k%3==0)arcadeCenter(x+radius*.61*std::cos(a),y+radius*.61*std::sin(a)-5,std::to_string(k),10,{1,1,.95f});}
    double a=(150+rpm/18000*240)*apex::pi/180;color({1,.25f,.05f});glLineWidth(3);glBegin(GL_LINES);pt(a,-radius*.12);pt(a,radius*.75);glEnd();glLineWidth(1);
    arcadeCenter(x,y+radius*.46,small?"RPM":"x1000 RPM",small?9:11,{1,.87f,.12f});
}
// Project compact labels with the same camera and depth buffer as the cars.
// No depth-buffer readback or per-car render targets.
enum class SplitLayout { SideBySide, TopBottom };
bool panoramicTitle=false;
double titleDriveRemaining=0;
bool titleDrive(){
    return panoramicTitle&&titleDriveRemaining>0.;
}
SplitLayout splitLayout=SplitLayout::SideBySide;
struct RacePane {int x,y,width,height;};
RacePane racePane(int player){
    if(splitLayout==SplitLayout::TopBottom){
        const int lower=height/2;
        return player==0?RacePane{0,lower,width,height-lower}:RacePane{0,0,width,lower};
    }
    const int left=width/2;
    return player==0?RacePane{0,0,left,height}:RacePane{left,0,width-left,height};
}
int raceHUDWidth(bool split,int paneWidth,int paneHeight){
    if(race.party)return std::max(640,int(720.*paneWidth/std::max(1,paneHeight)));
    if(!split)return 1280;
    if(!dualDisplayActive&&splitLayout==SplitLayout::SideBySide)return 640;
    return std::max(640,int(720.0*paneWidth/std::max(1,paneHeight)));
}
double raceHUDScale(bool split){
    if(race.party)return split&&cup.count==2&&cup.mode==PartyGP::Classic?1.5:1.;
    return split&&splitLayout==SplitLayout::TopBottom?1.5:1.0;
}
bool sharedSideHUD(bool split){
    return split&&!dualDisplayActive&&(race.party ? cup.count==2&&cup.mode!=PartyGP::Classic
                                                  : splitLayout==SplitLayout::SideBySide);
}
double leaderboardLeft(bool split){
    return split?12:16;
}
double leaderboardPanelWidth(bool split){
    return split?222:294;
}
double statusScale(bool split){return split?1.04:1.08;}
double statusLeft(double width,bool split){return width-(split?13:23)-110*statusScale(split);}
double statusTop(bool split){return 78*raceHUDScale(split)+7;}
struct RaceMapRect {double x,y,w,h;};
RaceMapRect raceMapRect(double width,bool split){
    const double scale=raceHUDScale(split);
    if(familyGP.live&&sharedSideHUD(split))return {16.,163.,162.,142.};
    if(sharedSideHUD(split))return {leaderboardLeft(split),90.,190.,166.};
    const double left=leaderboardLeft(split)+.85*scale*leaderboardPanelWidth(split)+8;
    const double mapWidth=std::min((split?190.:250.)*scale,statusLeft(width,split)-left-12);
    const bool timerInNarrowPane=split&&splitLayout==SplitLayout::SideBySide&&race.checkpointTimeLimit;
    return {left,timerInNarrowPane?82.:split?40.:31.,mapWidth,(split?166.:221.)*scale};
}
void rivalLabels(int player,bool split,Vec eye){
    if(race.phase!=Phase::Racing&&race.phase!=Phase::Countdown)return;
    double w=raceHUDWidth(split,viewWidth,viewHeight);
    const auto mapRect=raceMapRect(w,split);
    GLdouble model[16],projection[16];GLint viewport[4];
    glGetDoublev(GL_MODELVIEW_MATRIX,model);glGetDoublev(GL_PROJECTION_MATRIX,projection);glGetIntegerv(GL_VIEWPORT,viewport);
    struct Tag{int car;double distance,x,y,z,width;};std::vector<Tag> tags,placed;
    auto&self=race.cars[player];auto road=race.track.at(self.s);
    Vec forward{std::sin(road.yaw+self.heading),0,std::cos(road.yaw+self.heading)};
    Vec here=race.track.position(self.s,self.d);
    for(int i=0;i<race.fieldSize();i++)if(i!=player){
        const auto&c=race.cars[i];++vehiclePrepareStats.labelConsidered;
        if(earlyVehicleCulling){
            Vec cheap=race.track.position(c.s,c.d),delta=cheap-here;
            // Ground support changes Y only: these are conservative exact
            // rejections before potentially expensive full-mesh grounding.
            if(std::hypot(cheap.x-eye.x,cheap.z-eye.z)>160.001||delta.x*forward.x+delta.z*forward.z<3){++vehiclePrepareStats.labelSkipped;continue;}
        }
        Vec pos=grounded(c).position,delta=pos-here;
        double distance=length(pos-eye);
        if(distance>160||delta.x*forward.x+delta.z*forward.z<3)continue;
        GLdouble x,y,z;if(!gluProject(pos.x,pos.y+c.crashHeight+2.35,pos.z,model,projection,viewport,&x,&y,&z)||z<=0||z>=1)continue;
        x=(x-viewport[0])*w/viewport[2];y=(viewport[1]+viewport[3]-y)*720/viewport[3];
        double width=arcadeWidth(driverLabel(i),split?9:10.5)+38;
        if(x-width/2<8||x+width/2>w-8||y<155||y>545)continue;
        if((x-width/2<mapRect.x&&y<(split?317:336))||
           (x+width/2>mapRect.x&&x-width/2<mapRect.x+mapRect.w&&y<mapRect.y+mapRect.h+25)||
           (x+width/2>statusLeft(w,split)&&y<statusTop(split)+234*statusScale(split)+25))continue;
        tags.push_back({i,distance,x,y,z,width});
    }
    std::sort(tags.begin(),tags.end(),[](const Tag&a,const Tag&b){return a.distance<b.distance;});
    glPushAttrib(GL_ENABLE_BIT|GL_DEPTH_BUFFER_BIT|GL_COLOR_BUFFER_BIT);glDisable(GL_FOG);glDisable(GL_LIGHTING);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthMask(GL_FALSE);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(0,w,720,0,-1,1);
    glMatrixMode(GL_MODELVIEW);glPushMatrix();
    for(const auto&t:tags){
        bool overlap=false;for(const auto&p:placed)if(std::abs(t.y-p.y)<29&&std::abs(t.x-p.x)<(t.width+p.width)/2+8)overlap=true;
        if(overlap)continue;
        glLoadIdentity();glTranslated(0,0,1-2*t.z);
        double x=t.x-t.width/2,y=t.y-25;
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glColor4f(.015f,.025f,.04f,.42f);
        glBegin(GL_QUADS);glVertex2d(x,y);glVertex2d(x+t.width,y);glVertex2d(x+t.width,y+24);glVertex2d(x,y+24);glEnd();
        glColor4f(1,1,1,.15f);glBegin(GL_QUADS);glVertex2d(x+28,y+4);glVertex2d(x+29,y+4);glVertex2d(x+29,y+20);glVertex2d(x+28,y+20);glEnd();glDisable(GL_BLEND);
        arcadeCenter(x+14,y+5,std::to_string(race.position(t.car)),11.5,{1,1,1});
        arcadeText(x+36,y+6,driverLabel(t.car),split?9:10.5,{.94f,.97f,1});
        placed.push_back(t);if(placed.size()>=size_t(split?3:5))break;
    }
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);glPopAttrib();
}
void drivingInstruments(int player,bool split,bool cockpit=false){
    const auto& c=race.cars[player];
    const bool sideBySide=split&&(race.party ? cup.count==2&&cup.mode!=PartyGP::Classic
                                             : splitLayout==SplitLayout::SideBySide);
    const double hudScale=raceHUDScale(split);
    const double cx=cockpit&&!sideBySide ? (split?144:198)*hudScale
                                         : raceHUDWidth(split,viewWidth,viewHeight)*.5;
    const double scale=cockpit?(split?.58:.80):(split?.72:1);
    glPushMatrix();glTranslated(cx,720-690*hudScale,0);glScaled(scale*hudScale,hudScale,1);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(.015f,.022f,.035f,.46f);glBegin(GL_POLYGON);
    for(auto p:std::array<std::array<double,2>,6>{{{{-226,614}},{{-226,646}},{{-176,686}},{{176,686}},{{226,646}},{{226,614}}}})glVertex2dv(p.data());glEnd();
    double rpm=clamp(c.vrReady?c.vrState.displayRPM:3500+c.speed*110,0,18000);
    // A broad segmented rev arc: neutral white, amber, then red near redline.
    for(int i=0;i<72;i++){
        double x=-213+i*6,y=610-10*std::sin((i+.5)/72*apex::pi);bool active=(i+.5)*250<=rpm;
        RGB tint=i>=60?RGB{1,.22f,.16f}:i>=52?RGB{1,.72f,.2f}:RGB{.89f,.95f,1};
        glColor4f(tint.r,tint.g,tint.b,active?.95f:.16f);glBegin(GL_QUADS);glVertex2d(x,y);glVertex2d(x+3.5,y);glVertex2d(x+3.5,y+10);glVertex2d(x,y+10);glEnd();
    }
    glColor4f(1,1,1,.35f);glBegin(GL_LINES);glVertex2d(37,629);glVertex2d(37,677);glEnd();
    glDisable(GL_BLEND);
    arcadeText(-133,635,number(c.speed*3.6),36,{1,1,1});
    arcadeText(-130,674,"km/h",9,{.75f,.83f,.89f});
    arcadeCenter(95,633,c.reversing?"R":std::to_string(c.vrReady?c.vrState.gear+1:(livePit.active?1+int(clamp(c.speed/15,0,5)):1)),40,{1,1,1});
    arcadeText(133,670,race.manual[player]?"MT":"AT",9,{.75f,.83f,.89f});
    arcadeText(-209,620,"RPM",8,{.65f,.76f,.84f});arcadeText(-209,634,number(rpm),11,{.86f,.92f,1});
    glPopMatrix();
}
void leaderboard(int player,bool split){
    // Shrink the entire block uniformly while keeping its top-left anchor.
    glPushMatrix();
    glTranslated(leaderboardLeft(split),split?40:24,0);
    const double scale=.85*raceHUDScale(split);
    glScaled(scale,scale,1);glTranslated(-(split?16:24),-109,0);
    const auto&self=race.drivers[player];
    double x=split?16:24,width=leaderboardPanelWidth(split),rowHeight=split?26:30,font=split?10:12;
    auto plate=[&](double y,double height,bool selected){
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        if(selected)glColor4f(.12f,.36f,.44f,.84f);else glColor4f(.01f,.02f,.035f,.60f);
        glBegin(GL_QUADS);glVertex2d(x,y);glVertex2d(x+width,y);glVertex2d(x+width,y+height);glVertex2d(x,y+height);glEnd();glDisable(GL_BLEND);
    };
    double bottom=109;
    if(!sharedSideHUD(split)){
        std::array<int,16> order{};for(int i=0;i<16;i++)order[i]=i;
        if(self.finished)order=self.finishOrder;
        else std::stable_sort(order.begin(),order.end(),[](int a,int b){return race.cars[a].s>race.cars[b].s;});
        plate(109,22,false);arcadeText(x+8,115,"POS",9,{.70f,.79f,.85f});arcadeText(x+43,115,"CAR",9,{.70f,.79f,.85f});arcadeText(x+width-64,115,"GAP",9,{.70f,.79f,.85f});
        int rows=0;bool included=false;
        auto draw=[&](int index,int rank){
            bool selected=index==player;included|=selected;double y=134+rows++*rowHeight;
            plate(y,rowHeight-2,selected);
            RGB ink=selected?RGB{1,1,1}:RGB{.91f,.95f,.98f};
            arcadeCenter(x+18,y+7,std::to_string(rank),font+1,ink);
            double nameHeight=std::min(font,fittedTextHeight(driverLabel(index),font,width-120));
            arcadeText(x+43,y+8,driverLabel(index),nameHeight,ink);
            std::string gap="--";
            if(rank==1)gap="LEADER";
            else if(auto measured=raceTiming.gap(index,order[0])){std::ostringstream out;out<<'+'<<std::fixed<<std::setprecision(3)<<*measured;gap=out.str();}
            double gh=std::min(font-1,fittedTextHeight(gap,font-1,65));
            arcadeText(x+width-8-arcadeWidth(gap,gh),y+8,gap,gh,ink);
        };
        for(int r=0;r<8;r++)draw(order[r],r+1);
        if(!included){int rank=1;for(int r=0;r<16;r++)if(order[r]==player)rank=r+1;draw(player,rank);}
        bottom=140+rows*rowHeight;
    }
    double lap=race.driverDone(player)?self.finishLapTime:race.clock-race.cars[player].lapStart;
    plate(bottom,split?49:54,false);
    arcadeText(x+9,bottom+8,"LAP TIME",split?9:10,{.70f,.79f,.85f});
    arcadeText(x+94,bottom+6,lapClock(lap),split?14:18,{1,1,1});
    double best=player==0?race.bestLap:self.bestLap;
    arcadeText(x+9,bottom+30,best>0?"BEST  "+lapClock(best):"BEST  --",split?9:11,{.70f,.79f,.85f});
    glPopMatrix();
}
void drawDamageDiagramGL(const Car& car){
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    damageDiagram(car.damage,car.kind,[](std::initializer_list<DamagePoint> path,DamageInk ink,double stroke,bool closed){
        glColor4f(ink.r,ink.g,ink.b,ink.a);
        if(stroke>0)glLineWidth(float(stroke));
        glBegin(stroke==0?GL_POLYGON:closed?GL_LINE_LOOP:GL_LINE_STRIP);
        for(auto point:path)glVertex2d(point.x,point.y);
        glEnd();
        if(stroke>0)glLineWidth(1);
    });
}
void damageHUD(const Car&car,double width,bool split,int player){
    const double scale=statusScale(split);
    const double x=statusLeft(width,split);
    const double y=statusTop(split);
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glPushMatrix();glTranslated(x,y,0);glScaled(scale,scale,1);
    arcadeCenter(55,8,"DAMAGE",11,{.83f,.90f,.96f});
    glPushMatrix();glTranslated(8,21,0);glScaled(.94,.94,1);
        drawDamageDiagramGL(car);
    glPopMatrix();
    const auto worst=std::max_element(car.damage.parts.begin(),car.damage.parts.end());
    if(*worst){
        const auto index=std::distance(car.damage.parts.begin(),worst);
        const auto ink=damageInk(car.damage.level(static_cast<DamagePart>(index)));
        arcadeCenter(55,207,damageDisplayNames[index],8,{ink.r,ink.g,ink.b});
    }else arcadeCenter(55,207,"OK",8,{.65f,.81f,.89f});
    const auto tread=std::max(car.damage.frontTreadWear,car.damage.rearTreadWear);
    const auto wearColor=damageInk(tread>=.60?3:tread>=.30?2:tread>=.10?1:0);
    arcadeCenter(55,224,"TYRE WEAR "+std::to_string(int(std::lround(tread*100)))+"%",7,
        {wearColor.r,wearColor.g,wearColor.b});
    glPopMatrix();glPopAttrib();
}
void pausedDamageHUD(const Car& car,double x){
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0,0,0,.66f);
    glBegin(GL_QUADS);glVertex2d(x,100);glVertex2d(x+456,100);glVertex2d(x+456,600);glVertex2d(x,600);glEnd();
    glPopAttrib();
    const int total=overallDamage(car.damage,car.kind);
    const auto tone=damageInk(total>=60?3:total>=30?2:total>0?1:0);
    arcadeText(x+20,125,"VEHICLE DAMAGE",22,{.85f,.93f,1});
    arcadeText(x+345,122,std::to_string(total)+"%",26,{tone.r,tone.g,tone.b});
    glPushMatrix();glTranslated(x+31,185,0);glScaled(1.47,1.47,1);
    drawDamageDiagramGL(car);glPopMatrix();
    constexpr const char* levels[]={"OK","LIGHT","MEDIUM","HEAVY"};
    double y=180;
    for(auto part:damageDisplayOrder){
        if(!damagePartVisible(part,car.kind))continue;
        const int level=car.damage.level(part);
        const auto ink=damageInk(level);
        arcadeText(x+197,y,damageDisplayNames[size_t(part)],12,{.86f,.91f,.96f});
        arcadeText(x+328,y,levels[level],11,{ink.r,ink.g,ink.b});
        const double bar=x+391,extent=46*car.damage.wear(part);
        glBegin(GL_QUADS);
        glColor3f(.23f,.28f,.36f);glVertex2d(bar,y+3);glVertex2d(bar+46,y+3);glVertex2d(bar+46,y+9);glVertex2d(bar,y+9);
        glColor3f(ink.r,ink.g,ink.b);glVertex2d(bar,y+3);glVertex2d(bar+extent,y+3);glVertex2d(bar+extent,y+9);glVertex2d(bar,y+9);
        glEnd();
        y+=21;
    }
    if(car.damage.at(DamagePart::FrontWing)||car.damage.frontTyres(car.kind))
        arcadeText(x+25,482,"FRONT DAMAGE REDUCES STEERING CONTROL",12,{1,.83f,.35f});
    if(car.damage.rearLoss(70,car.kind)>0)
        arcadeText(x+25,504,"REAR DAMAGE REDUCES GRIP IN CORNERS",12,{1,.83f,.35f});
    if(car.damage.at(DamagePart::Engine)||car.damage.at(DamagePart::Body))
        arcadeText(x+25,526,"ENGINE OR BODY DAMAGE REDUCES TOP SPEED",12,{1,.83f,.35f});
    if(localPlayers==2)arcadeCenter(x+228,563,pauseDriver?"<  PLAYER 2  >":"<  PLAYER 1  >",15,{.78f,.89f,.96f});
}
#include "FamilyView.inc"
void racingHUD(int player,bool split){
    if(paused)return;
    const auto&c=race.cars[player];const auto&state=race.drivers[player];double w=raceHUDWidth(split,viewWidth,viewHeight);
    if(!demo&&wheels.slots[player].online&&!wheels.slots[player].armed)
        arcadeCenter(w*.5,186,"RELEASE PEDALS   F8 SETUP",split?13:18,{1,.81f,.19f});
    RGB gold{1,.88f,.035f},white{1,1,.96f},cyan{.06f,.82f,1};
    const double hudScale=raceHUDScale(split);
    auto centerText=[&](double x,double y,const std::string& text,double size,RGB ink){
        arcadeCenter(x,y,text,size*hudScale,ink);
    };
    bool reverse=reverseWarnings[player].observe(race.clock,race.phase==Phase::Racing&&race.clock>=.75&&!paused&&!race.driverDone(player),c.speed,c.heading);
    if(reverse)centerText(w*.5,232,"REVERSE!",split?22:32,gold);
    if(race.practice){
        arcadeText(30,25,"PRACTICE",22,cyan);
        arcadeText(30,60,"LAP "+std::to_string(race.lap()),17,white);
        arcadeText(30,92,"LAP TIME  "+lapClock(race.clock-c.lapStart),17,white);
        arcadeText(30,122,race.bestLap>0?"BEST  "+lapClock(race.bestLap):"BEST  --",17,white);
        drivingInstruments(player,false,camera==0&&!livePit.active&&!raceReplay.playing&&!race.driverDone(player));circuitMap(w-384,110,360,260,player);

        return;
    }
    int rank=race.driverDone(player)?state.rank:race.position(player);double remaining=race.remaining(player);
    double posX=w-(split?220:360),timeX=w*.5,lapX=w-(split?103:175);
    glPushMatrix();glTranslated(w,0,0);glScaled(hudScale,hudScale,1);glTranslated(-w,0,0);
    arcadeText(posX,21,"POSITION",11,white);
    std::string rankText=std::to_string(rank);double rankHeight=split?35:43;
    arcadeText(posX,44,rankText,rankHeight,white);
    arcadeText(posX+arcadeWidth(rankText,rankHeight)+8,66,familyGP.live?"/ "+std::to_string(race.players):"/ 16",13,{.72f,.80f,.86f});
    arcadeText(lapX,21,"LAP",11,{.72f,.80f,.86f});
    arcadeText(lapX,48,std::to_string(race.lap(player))+" / "+std::to_string(race.laps),split?20:25,white);
    glPopMatrix();
    if(race.checkpointTimeLimit){
        arcadeCenter(timeX,22,"TIME LEFT",11,{.72f,.80f,.86f});
        arcadeCenter(timeX,43,number(std::ceil(remaining)),split?31:39,remaining<10?RGB{1,.25f,.035f}:white);
    }
    if(split)arcadeText(16,18,"PLAYER "+std::to_string(player+1),9*hudScale,cyan);
    if(player==0&&livePit.active)centerText(w*.5,548,livePit.approaching()?"PIT IN":livePit.serviceTime()<LivePitStop::repairTime?"PIT SERVICE":"PIT OUT",split?14:20,white);
    if(familyGP.live){
        auto& g=familyGP;
        double best=player?state.bestLap:race.bestLap;
        arcadeText(18,42,driverLabel(player),16,player?family::blue:family::red);
        arcadeText(18,70,family::easy[player]?"BEGINNER":"PRO",13,white);
        arcadeText(18,95,"LAP   "+family::stamp(c.lapStart>0&&state.finished?state.finishLapTime:race.clock-c.lapStart),14,white);
        arcadeText(18,120,"BEST "+family::stamp(best),14,gold);
        arcadeCenter(timeX,23,g.heats.empty()?"QUALIFYING":"TEAM BATTLE",15,cyan);
    }else leaderboard(player,split);
    drivingInstruments(player,split,camera==0&&!livePit.active&&!raceReplay.playing&&!race.driverDone(player));
    const char* levels[]={"BEGINNER","BEGINNER","INTERMEDIATE","","ADVANCED","SPECIAL","CLUB ERA CIRCUIT"};
    const auto map=raceMapRect(w,split);
    circuitMap(map.x,map.y+16*hudScale,map.w,map.h,player,levels[race.track.kind],(split?14:20)*hudScale);
    if(race.damageEnabled()&&race.phase==Phase::Racing&&!race.driverDone(player))damageHUD(c,w,split,player);
    if(std::abs(c.slip)>.1&&c.speed>10)centerText(w*.5,568-65*(hudScale-1),std::abs(c.slip)>.7?"COUNTERSTEER!":"DRIFT",split?17:23,{1,.59f,.08f});
    if(race.checkpointTimeLimit&&!race.driverDone(player)&&(player==0?race.checkpointFlash:state.checkpointFlash)>0){
        const int gate=player==0?race.creditedChecks:state.creditedChecks;
        arcadeCenter(timeX,split?81:90,"+"+number(race.gateSeconds(gate))+" SEC",split?11:15,gold);
    }
    if(race.phase==Phase::Countdown){
        centerText(w*.5,214,race.rollingStart()?"ROLLING START":"GRID START",split?20:28,cyan);
        if(!race.rollingStart())centerText(w*.5,270,std::to_string(CountdownAudio::stage(race.countdown)),split?70:100,gold);
    }else if(race.phase==Phase::Racing&&race.clock<.75)centerText(w*.5,270,"GO!",split?70:100,gold);
    if(race.driverDone(player)){
        bool goal=state.finished,cinematic=goal&&state.runoutTime>=2;centerText(w*.5,cinematic?142:260,goal?"GOAL!":"TIME UP",cinematic?(split?25:34):(split?48:72),gold);
        centerText(w*.5,cinematic?184:split?325:350,"POSITION "+std::to_string(rank)+" / "+std::to_string(race.fieldSize()),cinematic?(split?16:22):(split?21:30),white);
        if(race.phase==Phase::Racing)centerText(w*.5,cinematic?216:390,"WAITING FOR PLAYER",split?16:22,white);
        else{
            if(split){int winner=race.matchWinner();centerText(w*.5,389,winner<0?"DRAW":"PLAYER "+std::to_string(winner+1)+" WINS",23,cyan);}
            else if(race.phase==Phase::GameOver)centerText(w*.5,400,"GAME OVER",36,cyan);
            else if(!cinematic)centerText(w*.5,400,rank<=3?"TOP THREE!":"RACE COMPLETE",27,cyan);
        }
    }

}
// Project the same body pose as the nose onto the cockpit overlay. No separate
// oscillation or accumulating spring: clearing body motion clears this transform.
std::array<double,16> cockpitBodyPose(int player,bool split){
    std::array<double,16> out={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    const auto&c=race.cars[player];auto contact=grounded(c);Car display=c;if(contact.raised)display.roughness=0;
    double grade=(race.track.at(c.s+2).p.y-race.track.at(c.s-2).p.y)/4,w=raceHUDWidth(split,viewWidth,viewHeight);
    GLdouble projection[16];GLint viewport[4];glGetDoublev(GL_PROJECTION_MATRIX,projection);glGetIntegerv(GL_VIEWPORT,viewport);
    std::array<Vec,3> actual{},rest{};bool valid=true;
    for(int posed=0;posed<2;posed++){
        glPushMatrix();Vec pos=contact.position+Vec{0,posed?roadBump(display):0,0};glTranslated(pos.x,pos.y,pos.z);
        glRotated((race.track.at(c.s).yaw+displayBodyYaw(c))*180/apex::pi,0,1,0);
        glRotated((posed?contact.pitch:-std::atan(grade))*180/apex::pi,1,0,0);
        if(posed)glRotated(contact.bank*180/apex::pi,0,0,1);
        glTranslated(0,c.crashHeight,0);
        if(posed){glRotated(c.visualPitch*180/apex::pi,1,0,0);glRotated(c.visualRoll*180/apex::pi,0,0,1);glRotated(c.roll*180/apex::pi,0,0,1);glRotated(c.pitch*180/apex::pi,1,0,0);}
        GLdouble model[16];glGetDoublev(GL_MODELVIEW_MATRIX,model);
        const std::array<Vec,3> anchors={Vec{0,.50,.80},Vec{.50,.50,.80},Vec{0,.80,.80}};
        for(int i=0;i<3;i++){
            GLdouble x,y,z;auto p=anchors[i];
            if(posed){
                if(!gluProject(p.x,p.y,p.z,model,projection,viewport,&x,&y,&z)){valid=false;continue;}
            }else{
                // The fixed HUD has no horizon rotation. Its neutral reference
                // must also be unrotated; otherwise the camera roll cancels out
                // here while the nose still receives it in the world pass.
                double v[4]={p.x,p.y,p.z,1},eye[4]={},clip[4]={};
                for(int row=0;row<4;row++)for(int col=0;col<4;col++)eye[row]+=model[col*4+row]*v[col];
                for(int row=0;row<4;row++)for(int col=0;col<4;col++)clip[row]+=projection[col*4+row]*eye[col];
                if(clip[3]<=0){valid=false;continue;}
                x=viewport[0]+(clip[0]/clip[3]+1)*viewport[2]/2;
                y=viewport[1]+(clip[1]/clip[3]+1)*viewport[3]/2;
                z=(clip[2]/clip[3]+1)/2;
            }
            if(z<=0||z>=1){valid=false;continue;}
            (posed?actual:rest)[i]={(x-viewport[0])*w/viewport[2],(viewport[1]+viewport[3]-y)*720/viewport[3],0};
        }
        glPopMatrix();
    }
    if(!valid)return out;
    Vec bx=rest[1]-rest[0],by=rest[2]-rest[0],ax=actual[1]-actual[0],ay=actual[2]-actual[0];double det=bx.x*by.y-by.x*bx.y;
    if(std::abs(det)<1e-6)return out;
    double xx=(ax.x*by.y-ay.x*bx.y)/det,xy=(-ax.x*by.x+ay.x*bx.x)/det;
    double yx=(ax.y*by.y-ay.y*bx.y)/det,yy=(-ax.y*by.x+ay.y*bx.x)/det;
    for(double v:{xx,xy,yx,yy})if(!std::isfinite(v)||std::abs(v)>4)return out;
    double cx=w*.5,cy=520;Vec shift=actual[0]-rest[0];
    out={xx,yx,0,0,xy,yy,0,0,0,0,1,0,shift.x+cx-xx*cx-xy*cy,shift.y+cy-yx*cx-yy*cy,0,1};return out;
}

// Pulled-back cockpit framing keeps the dashboard and steering wheel visible.
void drawCockpit(int player,bool split){
    if(originalCockpit.worldSpace)return; // Already drawn on the actual car in V1.
    const auto&car=race.cars[player];
    double w=raceHUDWidth(split,viewWidth,viewHeight),r=split?120:170,cx=w*.5,cy=660;
    double sx=double(viewHeight)*w/(720.0*std::max(1,viewWidth));
    if(originalCockpit.loaded()){
        double well=(split?210:260)*sx;
        color({.025f,.03f,.038f});glBegin(GL_QUADS);
        glVertex2d(cx-well*.72,520);glVertex2d(cx+well*.72,520);
        glVertex2d(cx+well,720);glVertex2d(cx-well,720);glEnd();
        // Preserve the existing display steering angle and body-pose transform.
        double turn=clamp(car.steer,-1,1)*127*128*apex::vr::turn/65536;
        auto project=[&](Vec p){return OriginalCockpit::project(p,turn,w,sx);};
        glPushAttrib(GL_ENABLE_BIT|GL_DEPTH_BUFFER_BIT|GL_POLYGON_BIT);
        glDisable(GL_TEXTURE_2D);glDisable(GL_LIGHTING);glDisable(GL_FOG);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);
        glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthMask(GL_TRUE);glDepthRange(0,.1);
        glBegin(GL_TRIANGLES);
        for(const auto&t:originalCockpit.triangles)for(const auto&v:t.vertices){
            auto rgb=OriginalCockpit::shade(v,turn);glColor3fv(rgb.data());
            auto p=project({v.position[0],v.position[1],v.position[2]});glVertex3d(p.x,p.y,1-p.z*2);
        }
        glEnd();
        // The authored screen is blank: gear and RPM always follow this car.
        auto panelQuad=[&](double x,double y,double dx,double dy,RGB rgb){
            color(rgb);glBegin(GL_QUADS);for(auto q:std::array<Vec,4>{{{x,y,-.021},{x+dx,y,-.021},{x+dx,y+dy,-.021},{x,y+dy,-.021}}}){auto p=project(q);glVertex3d(p.x,p.y,1-p.z*2);}glEnd();
        };
        const unsigned masks[]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07};
        int gear=car.reversing?0:std::clamp(car.vrReady?car.vrState.gear+1:1,1,7);
        unsigned mask=car.reversing?0x73:masks[gear];RGB ink{.48f,.91f,.65f};
        constexpr double x=-.007,y=-.003,gw=.014,gh=.026,t=.0025;
        if(mask&1)panelQuad(x,y+gh-t,gw,t,ink);if(mask&2)panelQuad(x+gw-t,y+gh/2,t,gh/2,ink);
        if(mask&4)panelQuad(x+gw-t,y,t,gh/2,ink);if(mask&8)panelQuad(x,y,gw,t,ink);
        if(mask&16)panelQuad(x,y,t,gh/2,ink);if(mask&32)panelQuad(x,y+gh/2,t,gh/2,ink);if(mask&64)panelQuad(x,y+(gh-t)/2,gw,t,ink);
        if(car.reversing)for(int i=0;i<5;i++)panelQuad(x+.004+i*.0018,y+.011-i*.0022,.003,.003,ink);
        int lit=int(clamp(car.vrReady?double(car.vrState.displayRPM):3500+car.speed*110,0,18000)/18000*9);
        for(int i=0;i<9;i++)panelQuad((i-4)*.0075-.0024,.0365,.0048,.003,i<lit?(i<6?RGB{.35f,.95f,.48f}:RGB{1,.55f,.08f}):RGB{.055f,.10f,.065f});
        glPopAttrib();return;
    }
    panel(cx-(split?85:120),590,split?170:240,115);tachometer(cx,628,split?38:44,car,true);
    double turn=clamp(-car.steer*.38,-.38,.38),cs=std::cos(turn),sn=std::sin(turn);
    auto point=[&](double x,double y){return std::array<double,2>{{cx+(cs*x-sn*y)*sx,cy+sn*x+cs*y}};};
    auto vertex=[&](double x,double y){auto p=point(x,y);glVertex2d(p[0],p[1]);};
    auto disk=[&](double x,double y,double rx,double ry,RGB c){color(c);glBegin(GL_TRIANGLE_FAN);vertex(x,y);for(int i=0;i<=12;i++){double a=i*2*apex::pi/12;vertex(x+rx*std::cos(a),y+ry*std::sin(a));}glEnd();};
    glDisable(GL_TEXTURE_2D);glDisable(GL_LIGHTING);glDisable(GL_FOG);glDisable(GL_DEPTH_TEST);
    // Polygonal rim with a narrow bevel, preserving the low-poly car style.
    for(int i=0;i<64;i++){
        double a=i*2*apex::pi/64,b=(i+1)*2*apex::pi/64;
        float shade=float(.065+.025*(.5+.5*std::sin(a)));
        color({shade,shade+.008f,shade+.015f});glBegin(GL_QUADS);
        vertex(r*std::cos(a),r*std::sin(a));vertex(r*std::cos(b),r*std::sin(b));vertex((r-19)*std::cos(b),(r-19)*std::sin(b));vertex((r-19)*std::cos(a),(r-19)*std::sin(a));glEnd();
        color({.09f,.09f,.09f});glBegin(GL_QUADS);
        vertex((r-3)*std::cos(a),(r-3)*std::sin(a));vertex((r-3)*std::cos(b),(r-3)*std::sin(b));vertex((r-6)*std::cos(b),(r-6)*std::sin(b));vertex((r-6)*std::cos(a),(r-6)*std::sin(a));glEnd();
    }
    // Upper spoke and dark centre mark rotate with the actual filtered steer.
    color({.045f,.045f,.045f});glBegin(GL_QUADS);vertex(-17,0);vertex(17,0);vertex(12,-r+23);vertex(-12,-r+23);glEnd();
    color({.09f,.09f,.09f});glBegin(GL_QUADS);vertex(-7,-r-1);vertex(7,-r-1);vertex(7,-r+20);vertex(-7,-r+20);glEnd();
    // Two gloves at ten and two, with cuffs continuing below the image edge.
    double hand=split?.75:1;
    for(int side:{-1,1}){
        double a=(-90+side*40)*apex::pi/180,x=std::cos(a)*(r-8),y=std::sin(a)*(r-8);
        color({.14f,.17f,.20f});glBegin(GL_QUADS);vertex(x-17*hand,y+7*hand);vertex(x+17*hand,y+7*hand);vertex(x+side*21+27*hand,y+130);vertex(x+side*21-27*hand,y+130);glEnd();
        disk(x,y+23*hand,24*hand,22*hand,{.28f,.28f,.28f});
        disk(x,y,25*hand,33*hand,{.43f,.43f,.43f});
        disk(x-side*3*hand,y-4*hand,21*hand,27*hand,{.56f,.56f,.56f});
        disk(x-side*18*hand,y+9*hand,11*hand,17*hand,{.48f,.48f,.48f});
        color({.24f,.24f,.24f});glLineWidth(1.5f);glBegin(GL_LINES);
        for(int finger=-1;finger<=1;finger++){vertex(x+finger*8*hand,y-22*hand);vertex(x+finger*8*hand,y-5*hand);}glEnd();
    }
    glLineWidth(1);
}
double highSpeedEffectStrength(double speed){
    const double t=clamp((speed*3.6-130.)/140.,0.,1.);
    return t*t*(3.-2.*t);
}
bool onPitApproach(const Car&car){
    const double offset=car.d*race.track.pitSide();
    return offset>race.track.widthAt(car.s)*.5&&offset<=race.track.pitEdge(car.s);
}
#include "PartyView.inc"
// Preserve depth-tested world labels in the scene. Composite once, after
// all cameras have finished, then replay only screen-space instruments.
struct SplitHUD {
    struct Entry {RacePane pane; int player,view;};
    std::array<Entry,4> entries{};
    int count=0;
    void draw(){
        if(!count)return;
        const int saved=camera;
        for(int i=0;i<count;i++){
            auto [pane,p,v]=entries[i];
            if(p<0){cupBoard(pane);continue;}
            camera=v;
            viewX=pane.x;viewY=pane.y;viewWidth=pane.width;viewHeight=pane.height;
            glViewport(viewX,viewY,viewWidth,viewHeight);
            const int w=raceHUDWidth(true,viewWidth,viewHeight);
            resizeFonts(w);
            glDisable(GL_FOG);glDisable(GL_DEPTH_TEST);
            glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,w,720,0,-1,1);
            glMatrixMode(GL_MODELVIEW);glLoadIdentity();
            if(race.party)cupHUD(p,true);
            else if(raceReplay.playing)arcadeText(38,42,"REPLAY",20,{1,.87f,.3f});
            else if(!courseInspectionHideHUD)racingHUD(p,true);
        }
        camera=saved;
    }
};
int wheelFocus=0;
namespace titleMenu {
int tool=-1;
bool exiting=false;
constexpr int tools=7;
int footer(double x){return x>=112&&x<1168?int((x-112)*tools/1056):-1;}

constexpr int top=551, span=350, half=170, high=78;
int hit(double x,double y){
    if(y<top||y>top+high)return -1;
    x+=(y-top-high*.5)*.28;
    for(int i=0;i<3;++i)if(std::abs(x-(640+(i-1)*span))<=half)return i;
    return -1;
}
void draw(){
    glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_CURRENT_BIT|GL_POLYGON_BIT|GL_LIGHTING_BIT);
    glShadeModel(GL_SMOOTH);glDisable(GL_TEXTURE_2D);glDisable(GL_CULL_FACE);
    const RGB white{1,1,1},silver{.80f,.845f,.90f},grey{.55f,.63f,.72f},black{.037f,.049f,.073f};
    auto band=[](double x,double y,double w,double h,RGB a,RGB b,float opacity,float end,double skew=0.){
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glBegin(GL_QUADS);glColor4f(a.r,a.g,a.b,opacity);
        glVertex2d(x+skew,y);glVertex2d(x+w+skew,y);
        glColor4f(b.r,b.g,b.b,end);glVertex2d(x+w,y+h);glVertex2d(x,y+h);glEnd();
    };
    auto solid=[&](double x,double y,double w,double h,RGB c,double slope=0.){band(x,y,w,h,c,c,1,1,slope);};
    auto print=[&](double x,double y,const std::string& s,double h,RGB c){arcadeText(x,y,s,h,c,false);};
    band(0,451,1280,269,black,black,0,.96f);
    int selected=family::menu?1:titleSettingsFocus?2:0;
    const char* labels[]={"RACE","FAMILY GP","SETTINGS"};
    for(int i=0;i<3;i++){
        bool on=i==selected;
        RGB ink=on?white:silver;
        glPushMatrix();glTranslated(640+(i-1)*span-half-11,top,0);
        band(0,5,340,78,black,black,.38f,.55f,22);
        band(0,0,340,78,on?RGB{1,.135f,.105f}:RGB{.125f,.156f,.20f},
            on?RGB{.76f,.012f,.055f}:black,on?1:.94f,on?1:.96f,22);
        band(22,0,340,1,white,white,on?.66f:.24f,on?.66f:.24f);
        if(on){
            solid(0,0,5,78,white,22);
            for(int k=0;k<4;k++)band(288+k*12,0,8,78,white,white,.03f+k*.034f,.02f+k*.03f,22);
        }
        // Pictograms share the same 40-unit grid.
        glPushMatrix();glTranslated(63,39,0);
        if(i==0){
            solid(-22,-18,3,39,ink,6);
            for(int r=0;r<4;r++)for(int c=0;c<5;c++)if(!((r+c)%2))
                solid(-13+c*7-r,-18+r*7,7,7,ink,1);
        }else if(i==1){
            for(int k:{-1,1}){
                solid(k==1?10:-20,-13,10,3,ink);
                solid(k==1?17:-20,-12,3,10,ink);
                solid(k==1?8:-16,-3,8,3,ink);
            }
            solid(-12,-17,24,14,ink);solid(-9,-4,18,7,ink);
            solid(-5,3,10,3,ink);solid(-2,5,4,10,ink);solid(-12,14,24,4,ink);
        }else{
            for(int j=0;j<3;j++){
                solid(-18,j*13-14,36,3,ink);
                solid(j==1?5:-11,j*13-17,6,9,ink);
            }
        }
        glPopMatrix();
        band(96,21,1,36,ink,ink,.32f,.32f,10);
        glTranslated(124,27,0);
        const GLdouble italic[]={1,0,0,0,-.16,1,0,0,0,0,1,0,0,0,0,1};glMultMatrixd(italic);
        print(0,0,labels[i],24,ink);
        glPopMatrix();
    }
    band(112,659,1056,1,grey,grey,.45f,.45f);
    const char* names[]={localPlayers==1?"1 PLAYER":"2 PLAYERS","MUSIC","WHEELS","GARAGE","PIT VIEW","PODIUM","EXIT"};
    const char* shortcuts[]={"1/2","M","F8","O","I","V","ESC"};
    for(int i=0;i<tools;++i){
        double x=112+1056.*i/tools;
        bool hot=tool==i;
        if(hot)solid(x,659,143,3,{1,.16f,.13f});
        solid(x+2,676,35,22,hot?white:silver);solid(x+3,677,33,20,black);
        print(x+20-arcadeWidth(shortcuts[i],10)/2,682,shortcuts[i],10,white);
        print(x+45,682,hot&&exiting?"QUIT?":names[i],11,hot?white:silver);
    }
    static const wchar_t* mainHelp[]={
        L"通常レース　車とコースを選んで走ります。人数を変えるには ↓ で下のメニューへ。",
        L"家族大会　１人でも２人でも予選に挑戦できます。予選タイムでチームを決めて対戦します。",
        L"設定　画質や音量、マウス操作、２人対戦の画面表示を変更します。"};
    static const wchar_t* toolHelp[]={
        L"プレイ人数　通常レースを１人で走るか、２人で対戦するかを選びます。",
        L"音楽　ゲーム内の曲を選んで試聴できます。",L"ハンドル設定　接続を確認し、ハンドルとペダルの動きを調整します。",
        L"ガレージ　車を拡大して眺めたり、衝突やスピンの動きを確認したりできます。",
        L"ピット　車を切り替えてピットの様子を見られます。",L"表彰台　レース後の表彰シーンを再生します。",
        L"終了　ゲームを閉じます。"};
    band(0,630,1280,28,black,black,.78f,.78f);
    jp(640,644,exiting?L"ゲームを終了しますか？　もう一度決定で終了　／　戻るでキャンセル":tool<0?mainHelp[selected]:toolHelp[tool],17);
    glPopAttrib();
}
}


void renderView(int player,RacePane pane,bool split,SplitHUD* hud=nullptr){
    auto&c=race.cars[player];auto road=race.track.at(c.s);Vec pos=grounded(c).position+Vec{0,c.crashHeight,0},forward{std::sin(road.yaw+chaseCameraHeading(c)),0,std::cos(road.yaw+chaseCameraHeading(c))};
    double aspect=(split||panoramicTitle)?double(pane.width)/std::max(1,pane.height):displayAspect;bool title=race.phase==Phase::Title&&!titleDrive();
    ResultStage result=resultStage(race.phase,race.drivers[player].rank,race.drivers[player].rank<=3?podiumResultElapsed(race.drivers[player].runoutTime):race.drivers[player].runoutTime);if(raceReplay.ready&&!raceReplay.playing&&result==ResultStage::GameOver)result=race.drivers[player].rank<=3?ResultStage::Podium:ResultStage::Goal;
    bool podium=(!race.party||(cup.results&&!cup.replaying()))&&!raceReplay.playing&&!split&&result==ResultStage::Podium;
    bool finishCamera=!raceReplay.playing&&race.drivers[player].finished&&race.drivers[player].runoutTime>=2;
    const bool cockpitViewSelected=usesCockpitView(camera);
    const bool pitCamera=livePit.active&&player==0&&!title&&!raceReplay.playing;
    const double pitLag=(!paused&&(focused||demo))?(1-clamp(renderAlpha,0,1))/120.:0.;
    const double pitTime=pitCamera?livePit.serviceTime(pitLag):0.;
    const double returning=pitCamera?pitEase(pitTime,13.,16.):1.;
    const bool stableCockpit=cockpitViewSelected&&!title&&!podium&&!finishCamera&&returning>0&&!raceReplay.playing&&carPreview<0;
    auto& onboardYaw=cockpitYawFilters[player];
    if(stableCockpit)onboardYaw.sample(c,frameDelta,!cameraReady);
    else onboardYaw.ready=false;
    const bool cockpitVisible=stableCockpit&&returning>.96;
    const bool hidePlayerCar=camera==clearCockpitCamera&&cockpitVisible&&landmarkPreview<0&&!courseInspectionCamera;
    viewWidth=pane.width;viewHeight=split?pane.height:int(pane.width/aspect);
    if(viewHeight>pane.height){viewHeight=pane.height;viewWidth=int(pane.height*aspect);}
    viewX=pane.x+(pane.width-viewWidth)/2;viewY=pane.y+(pane.height-viewHeight)/2;
    resizeFonts(raceHUDWidth(split,viewWidth,viewHeight));
    nightWorldLighting=nightCourse(race.track.kind)&&carPreview<0;const auto&sky=nightWorldLighting?NightScenery::sky:sceneSky;
    glViewport(viewX,viewY,viewWidth,viewHeight);glEnable(GL_SCISSOR_TEST);glScissor(viewX,viewY,viewWidth,viewHeight);glClearColor(sky[0],sky[1],sky[2],1);glClear(GL_COLOR_BUFFER_BIT);glDisable(GL_SCISSOR_TEST);
    // Keep HUD and output native. Reserve fill bandwidth on the 780M for
    // the two courses that miss vblank even before the load filter settles.
    static const bool shared780=std::string(reinterpret_cast<const char*>(glGetString(GL_RENDERER))).find("780M")!=std::string::npos;
    const bool heavy=shared780&&(race.track.kind==0||race.track.kind==1);
    static bool trimUHD=false;
    if(!split||sceneLoad<.018)trimUHD=false;
    else if(sceneLoad>.055)trimUHD=true;
    const bool dualTrim=dualRendering&&dualBudget.level==2&&viewWidth==1920&&viewHeight==1080;
    const bool trim=(dualTrim||((heavy||trimUHD)&&double(viewWidth)*viewHeight>3600000.))&&split&&courseFX::resolveProgram&&!title&&!podium&&!courseInspectionCamera&&
        (race.phase==Phase::Racing||race.phase==Phase::Countdown)&&player<2;
    const int scale=trim?(heavy?6:7):8;
    const int sceneW=trim&&dualTrim?1600:viewWidth*scale/8;
    const int sceneH=trim&&dualTrim?900:viewHeight*scale/8;
    static int lastSceneW=0;
    if(secondsLimit>0&&player==0&&sceneW!=lastSceneW){
        printf("SCENE %dx%d pane %dx%d\n",sceneW,sceneH,viewWidth,viewHeight);lastSceneW=sceneW;
    }
    if(trim)glViewport(viewX,viewY,sceneW,sceneH);
    const bool regularDriving=(titleDrive()||race.phase==Phase::Racing||race.phase==Phase::Countdown)
        &&!finishCamera&&returning>0&&!raceReplay.playing&&carPreview<0&&landmarkPreview<0&&!courseInspectionCamera;
    auto& chaseYaw=chaseYawFilters[player];
    const bool chaseView=regularDriving&&(camera==1||camera==2);
    if(!chaseView)chaseYaw.ready=false;
    const double chaseCorrection=chaseView?chaseYaw.sample(c,paused?0.:frameDelta,!cameraReady,cameraJolt[player]>.001):0.;
    auto&viewBlend=drivingViewBlends[player];
    // Extra optical magnification above 1x. Keep special cameras independent.
    // View 1 crops the whole scene to the reference width (944 of 1550).
    // Limit magnification on narrower panes so both front wheels stay in view.
    const bool driverCrop=regularDriving&&camera==0;
    const double cropZoom=clamp((1550./944.)*aspect/(16./9.)-1.,0.,1550./944.-1.);
    // Only half-width panes on a shared screen need extra peripheral vision.
    // Keep the wider cockpit lens and ease the change during view transitions.
    const bool twoDrivers=split&&(race.party?cup.count==2:localPlayers==2);
    const bool sharedSides=twoDrivers&&!dualDisplayActive&&pane.width<width&&pane.height==height;
    const double desiredFov=twoDrivers&&chaseView?(sharedSides?70.:64.):(split?78.:64.);
    const double desiredZoom=driverCrop?cropZoom:
        regularDriving&&(camera==1||camera==2)?.5:(camera==1?.2:0.);
    const double desiredShift=driverCrop?.27*cropZoom:
        .6*desiredZoom+(regularDriving&&camera==1?.17:0.);
    double blend=1.;
    if(regularDriving){
        constexpr double duration=.28;
        if(race.party&&!cameraReady)viewBlend={};
        if(viewBlend.view<0){
            viewBlend.elapsed=duration;
        }else if(viewBlend.view!=camera){
            viewBlend.elapsed=0;
            viewBlend.fromEye=viewBlend.eye;
            viewBlend.fromTarget=viewBlend.target;
            viewBlend.fromFov=viewBlend.fov;
            viewBlend.fromZoom=viewBlend.zoom;
            viewBlend.fromShift=viewBlend.shift;
        }else if(!paused){
            viewBlend.elapsed+=clamp(frameDelta,0.,.05);
        }
        viewBlend.view=camera;
        const double t=clamp(viewBlend.elapsed/duration,0.,1.);
        blend=t*t*(3-2*t);
        viewBlend.fov=viewBlend.fromFov*(1-blend)+desiredFov*blend;
        viewBlend.zoom=viewBlend.fromZoom*(1-blend)+desiredZoom*blend;
        viewBlend.shift=viewBlend.fromShift*(1-blend)+desiredShift*blend;
    }else{
        viewBlend={};
    }
    // Match the lens and framing to the camera motion before control returns.
    const double pitZoom=camera==1?.2:0.;
    const double zoom=regularDriving?pitZoom*(1-returning)+viewBlend.zoom*returning:desiredZoom;
    glMatrixMode(GL_PROJECTION);glLoadIdentity();
    if(courseInspectionCamera&&courseInspectionHideHUD)gluPerspective(courseInspectionCamera->fov,aspect,.35,12000);
    else if(podium)gluPerspective(nativePodium.loaded()?nativePodium.sample(podiumCeremonyTime()).fov:42,aspect,.35,2500);
    else if(raceReplay.playing)gluPerspective(raceReplay.shot()==4?38:52,aspect,.35,2500);
    else if(zoom>0&&!finishCamera&&!title){
        // Shift the common lens without changing the eye or the HUD.
        const double fov=regularDriving?viewBlend.fov:desiredFov;
        double half=.35*std::tan(fov*apex::pi/360)/(1+zoom);
        const double shift=regularDriving?.6*pitZoom*(1-returning)+viewBlend.shift*returning:desiredShift;
        glFrustum(-half*aspect,half*aspect,-half*(1+shift),half*(1-shift),.35,2500);
    }else if(title&&setupPage==SetupPage::Title){
        const auto shot=titleShot(titleElapsed,titleFirstCourse);
        const double originalFov=titleCamera(race.track,race.cars[shot.car],shot,titleRoadside).fov*.90;
        const double baseZoom=shot.shot<4?1.5:1.;
        const double magnification=baseZoom*(titlePitPreview?1.:1.5);
        const double fov=std::atan(std::tan(originalFov*apex::pi/360)/magnification)*360/apex::pi;
        gluPerspective(fov,aspect,.35,2500);
    }else gluPerspective(split?78:64,aspect,.35,2500);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    double behind=camera==1?7.0:10.5,heightOffset=camera==1?2.5:3.45;
    Vec eye=pos-forward*behind+Vec{0,heightOffset,0},target=pos+forward*24+Vec{0,camera==1?1.6:1.0,0};
    if(sharedSides&&chaseView){
        // Tilt around the car so the higher eye keeps the same framing.
        const double rise=heightOffset*.15;
        eye.y+=rise;
        target.y-=rise*24./behind;
    }
    if(cockpitViewSelected){
        if(stableCockpit){
            // Resolve camera support without cosmetic spin/wobble or the body
            // envelope's crash lift. The original car keeps its full animation.
            auto supportCar=cockpitSupportCar(c);
            auto support=GroundContact::resolve(race.track,supportCar,wheelGroundContacts.at(c.kind),forceProceduralScene?nullptr:&groundSurfaces[race.track.kind]);
            auto view=cockpitView(race.track,c,support.position,onboardYaw.value,
                camera==0?onboardYaw.look:std::numeric_limits<double>::quiet_NaN());pos=view.anchor;eye=view.eye;target=view.target;
        }else{
            Vec bodyForward{std::sin(road.yaw+displayBodyYaw(c)),0,std::cos(road.yaw+displayBodyYaw(c))};
            double grade=(race.track.at(c.s+2).p.y-race.track.at(c.s-2).p.y)/4;
            eye=pos-bodyForward*.30+Vec{0,1.05,0};target=eye+bodyForward*40+Vec{0,grade*40-6,0};
        }
    }
    if(regularDriving&&player<2&&camera>=0&&camera<4){
        const auto& trim=wheelViewTrims[player][camera];
        const double lift=trim.lift(camera),advance=trim.advance(camera);
        if(cockpitViewSelected){
            Vec look=target-eye;
            Vec delta=look*(advance/std::max(.001,std::hypot(look.x,look.z)));
            delta.y=lift;
            eye=eye+delta;target=target+delta;
        }else if(chaseView&&(lift||advance)){
            // Keep the car in frame when changing elevation or following distance.
            const double h=eye.y-pos.y;
            target.y+=24.*(h/behind-(h+lift)/(behind-advance));
            eye=eye+forward*advance+Vec{0,lift,0};
        }
    }
    if(!title&&!podium){
        Vec eyeOffset=eye-pos,targetOffset=target-pos;
        if(chaseView){
            viewBlend.chase.step(cameraEye,cameraTarget,eyeOffset,targetOffset,paused?0.:frameDelta,!cameraReady);
            cameraReady=true;
        }else if(!cameraReady||cockpitViewSelected){viewBlend.chase.valid=false;cameraEye=eyeOffset;cameraTarget=targetOffset;cameraReady=true;}
        else{double blend=1-std::exp(-std::min(.1,frameDelta)*12);cameraEye=cameraEye*(1-blend)+eyeOffset*blend;cameraTarget=cameraTarget*(1-blend)+targetOffset*blend;}
        eye=pos+cameraEye;target=pos+cameraTarget;
        if(!stableCockpit){
            double jolt=cameraJolt[player];eye=eye+Vec{std::sin(runTime*73)*.18*jolt,std::cos(runTime*91)*.10*jolt,0};
            eye.y+=roadBump(c)*.6;target.y+=roadBump(c)*.25;
        }
    }
    if(pitCamera){
        auto view=livePitCamera(race.track,c,pitTime);
        double weight=1-returning;
        if(livePit.approaching()){
            Vec anchor=race.track.position(c.s,c.d),axis{std::sin(road.yaw),0,std::cos(road.yaw)};
            view={anchor-axis*9+Vec{0,2.7,0},anchor+Vec{0,.8,0},56};
            weight=pitEase(livePit.elapsed-pitLag,livePit.approach-1.2,livePit.approach);
        }
        eye=eye*(1-weight)+view.eye*weight;
        target=target*(1-weight)+view.target*weight;
        if(cockpitViewSelected&&!livePit.approaching()){
            // Clear the engine cover and driver's helmet before settling in.
            double arc=returning*weight;
            eye.y+=13.*arc*returning*returning;
        }
    }
    if(finishCamera){
        // Authored finish presentation: keep the driving view for two seconds,
        // then blend to a moving trackside view without changing the saved VIEW.
        double t=race.drivers[player].runoutTime-2,blend=clamp(t/1.25,0,1);blend=blend*blend*(3-2*blend);
        double yaw=road.yaw+.65+std::sin(t*.32)*.65;
        Vec cinematicEye=pos+Vec{std::sin(yaw)*17,5.2+std::sin(t*.2),std::cos(yaw)*17};
        eye=eye*(1-blend)+cinematicEye*blend;target=target*(1-blend)+(pos+Vec{0,1,0})*blend;
    }
    if(title){
        if(setupPage==SetupPage::Title){
            const auto shot=titleShot(titleElapsed,titleFirstCourse);
            const auto pose=titleCamera(race.track,race.cars[shot.car],shot,titleRoadside);
            eye=pose.eye;target=pose.target;
            if(shot.shot>=4&&!titlePitPreview){
                const double pitTime=(shot.shot==4?0.:12.)+shot.local;
                const auto pitCar=titlePitCar(race.track,shot.stage,pitTime);
                const Vec centre=race.track.position(pitCar.s,pitCar.d)+Vec{0,.3,0};
                target=target*.3+centre*.7;
                // Leave room for the front wing during the close service orbit.
                target.y-=1.05*pitEase(pitTime,.25,4.)*(1-pitEase(pitTime,8.5,12.));
            }
        }
        else{auto p=race.track.at(c.s-18);eye=p.p+Vec{std::cos(p.yaw)*18,11,-std::sin(p.yaw)*18};target=pos+Vec{0,1,0};}
    }
    if(landmarkPreview>=0&&landmarkPreview<4){
        const double fractions[]={.18,.46,.55,.10},sides[]={66,78,50,-28},heights[]={32,22,10,16};
        double s=landmarkPreview==3?100:race.track.size*fractions[landmarkPreview];Terrain land(race.track);
        target=race.track.position(s,sides[landmarkPreview]);target.y=land.sample(target.x,target.z).p.y+heights[landmarkPreview];
        eye=race.track.position(s-(landmarkPreview==0?130:110),0)+Vec{0,landmarkPreview==0?16.0:10.0,0};
    }
    if(landmarkPreview==4){eye={-65,34,150};target={-205,37,-10};}
    if(landmarkPreview==5){eye={-260,380,650};target={-280,-8,430};}
    if(landmarkPreview==6){eye={-135,105,320};target={100,-4,-220};}
    if(landmarkPreview==10){eye={-360,12,680};target={-520,22,815};}
    if(landmarkPreview==11&&coasterRide.ready()){auto train=coasterRide.pose(parkRideTime,1);target=train.position+train.up*.9;eye=target+train.right*12-train.forward*15+Vec{0,7,0};}
    if(landmarkPreview==8){eye={130,38,-20};target={245,24,165};}
    if(landmarkPreview==9){eye={-250,160,-300};target={-450,35,600};}
    if(landmarkPreview==7){double s=race.track.size*.01;eye=race.track.position(s,150)+Vec{0,180,0};target=race.track.position(s,-61)+Vec{0,22,0};}
    if(podium){if(nativePodium.loaded()){auto shot=nativePodium.presentationCamera(race.drivers[0].rank,podiumCeremonyTime());eye=shot.eye;target=shot.target;}else{auto ceremony=gamePodiumCeremony(podiumCeremonyTime(),race.drivers[0].rank);eye=ceremony.eye;target=ceremony.target;}}
    if(carPreview>=0){eye=camera==0?Vec{3.5,6.8,4.0}:camera==2?Vec{-4.2,1.4,.4}:Vec{4.5,2.0,3.8};target={0,.6,0};}
    if(race.party&&cup.replaying()){
        Vec f{std::sin(road.yaw),0,std::cos(road.yaw)},side{f.z,0,-f.x};
        double t=cup.elapsed;
        bool front=int(t/5.35)%2&&!race.track.tunnel(c.s);
        eye=pos+f*(front?11.:-12.)+side*(front?3.5:-3.)+Vec{0,front?2.3:4.,0};
        target=pos+f*(front?0.:4.)+side*(front?-5.5:7.)+Vec{0,1,0};
        tunnelPresentationCamera(race.track,c,eye,target);
    }
    if(raceReplay.playing){
        Vec f{std::sin(road.yaw),0,std::cos(road.yaw)},side{std::cos(road.yaw),0,-std::sin(road.yaw)};
        int shot=race.track.tunnel(c.s)?0:raceReplay.shot();double t=std::fmod(raceReplay.playhead,6.);
        if(shot==0){eye=pos-f*12+side*3+Vec{0,3,0};target=pos+f*6+Vec{0,1,0};}
        else if(shot==1){eye=pos+side*8-f*3+Vec{0,1.6,0};target=pos+Vec{0,.8,0};}
        else if(shot==2){eye=pos+f*13-side*4+Vec{0,2.3,0};target=pos+Vec{0,.8,0};}
        else if(shot==3){double a=.25+t*.09;eye=pos-f*(22*std::cos(a))+side*(20*std::sin(a))+Vec{0,15,0};target=pos+f*7+Vec{0,.7,0};}
        else {double s=c.s+(3-t)*clamp(c.speed*.3,10,18);eye=race.track.position(s,8);eye.y+=5;target=pos+Vec{0,.8,0};}
        if(race.track.kind==0||race.track.kind==2)eye.y=groundSurfaces[race.track.kind].raisedHeight(eye)+.1;
    }
    if(!podium&&(raceReplay.playing||(title&&setupPage==SetupPage::Title&&titleShot(titleElapsed,titleFirstCourse).shot<4))){
        int viewed=title?titleShot(titleElapsed,titleFirstCourse).car:player;
        tunnelPresentationCamera(race.track,race.cars[viewed],eye,target);
    }
    if(courseInspectionCamera){eye=courseInspectionCamera->eye;target=courseInspectionCamera->target;}
    if(regularDriving){
        viewBlend.eye=viewBlend.fromEye*(1-blend)+(eye-pos)*blend;
        viewBlend.target=viewBlend.fromTarget*(1-blend)+(target-pos)*blend;
        eye=pos+viewBlend.eye;
        target=pos+viewBlend.target;
    }
    if(race.party&&cup.rear[player]){eye=pos+forward*5+Vec{0,2,0};target=pos-forward*18;}
    if(ridgePreview==0){eye={-155,19,330};target={-475,28,215};}
    else if(ridgePreview==1){eye={-335,29,220};target={-460,28,248};}
    else if(ridgePreview==2){eye={-100,12,390};target={200,22,604};}
    else if(ridgePreview==3){eye={62,6,168};target={111,-2,234};}
    else if(ridgePreview==4){eye={-153,5,105};target={-221,0,143};}
    else if(ridgePreview==5){eye={-103,9,15};target={-57,7,-39};}
    else if(ridgePreview==13){eye={-12,11,-8};target={-35,12,1};}
    else if(ridgePreview==14){eye={-6,10,-28};target={-31,12,6};}
    else if(ridgePreview==12){eye={-6.7,9.36,5};target={-9,8.70,9};}
    else if(ridgePreview==16){eye={-16,3,274};target={-20,-2,292};}
    else if(ridgePreview==17){eye={20,13,-80};target={19,8,-60};}
    else if(ridgePreview==18){eye={15,1,-80};target={14,-3,-60};}
    else if(ridgePreview==25){eye={-187,5,35};target={-188,1.8,27};}
    else if(ridgePreview==26){eye={-275,6,236};target={-273,2,246};}
    else if(ridgePreview==27){eye={-101,10,-208};target={-88,8,-219};}
    else if(ridgePreview==28){eye={-495,29,444};target={-501,27,442};}
    else if(ridgePreview==30){eye={170,11,191};target={146,23,212};}
    else if(ridgePreview==31){eye={156,16,209};target={146,26,218};}
    else if(ridgePreview==29){eye={-215,-5,-248};target={-223,-9,-242};}
    else if(ridgePreview==21){eye={-349,5,478};target={-358,2,482};}
    else if(ridgePreview==22){eye={14,3,455};target={16,.4,466};}
    else if(ridgePreview==23){eye={-185,4,54};target={-179,1.6,62};}
    else if(ridgePreview==24){eye={-179,6,221};target={-169,3,224};}
    else if(ridgePreview==20){eye={-21,4,298};target={-22,-2,319};}
    else if(ridgePreview==19){eye={-20,4,433};target={-21,-2,456};}
    else if(ridgePreview==15){eye={25,13.8,-47};target={49,12.6,-26};}
    else if(ridgePreview==9){eye={18,16,-26};target={53,20,5};}
    else if(ridgePreview==10){eye={-464,49,488};target={-620,43,620};}
    else if(ridgePreview==11){eye={26,12,-16};target={69,14,18};}
    else if(ridgePreview>=6&&race.track.kind==1){
        target={-520.3,.85,-50.38};
        eye=target+(ridgePreview==6?Vec{5,1,15}:ridgePreview==7?Vec{-5,1,-15}:Vec{14,1,4});
    }
    else if(garagePreview){eye={-29,1.4,380};target={-56,1.0,392};}
    else if(courseTex::bridgePreview>=0&&courseTex::bridgeReady&&race.track.kind==0){
        const auto& visitor=courseTex::bridgeFeet[6*courseTex::bridgePreview];
        target={visitor.x,visitor.y+1.,visitor.z-1.4};eye=target+Vec{10,.45,2.};
    }else if(edgePreview>=0&&length(edgeEye-edgeTarget)>1){eye=edgeEye;target=edgeTarget;}
    else if(treePreview>=0&&race.track.kind==1&&length(shrubEye-shrubTarget)>.01){eye=shrubEye;target=shrubTarget;}
    else if(treePreview>=0&&size_t(treePreview)<courseTex::parkTrees.items.size()){
        auto& t=courseTex::parkTrees.items[treePreview];
        target={t.x,t.y+.48*t.height,t.z};eye=target+Vec{.6*t.height,-.24*t.height,1.28*t.height};
    }else if(towerPreview){eye={-57,21,439};target={30.424,22,491.342};}
    else if(tyrePreview>=0&&stackIndex>tyrePreview){
        target=previewCentre-Vec{0,.25,0};eye=target+Vec{2,1.8,3.4};
    }
    vehicleRenderEye=eye;vehicleRenderPlayer=player;
    gluLookAt(eye.x,eye.y,eye.z,target.x,target.y,target.z,0,1,0);
    courseFX::captureCamera();
    if(nightWorldLighting&&courseFX::program)courseFX::selectLights(eye);
    std::array<double,16> cockpitPose{};
    if(!originalCockpit.worldSpace&&camera==0&&!title&&!podium&&!finishCamera&&!livePit.active&&!raceReplay.playing)cockpitPose=cockpitBodyPose(player,split);
    const auto* environment=!nightWorldLighting&&carPreview<0?courseEnvironment(race.track.kind):nullptr;
    GLfloat sun[]={float(daylightDirection.x),float(daylightDirection.y),float(daylightDirection.z),0},ambient[]={.24f,.28f,.34f,1};
    glLightfv(GL_LIGHT0,GL_POSITION,sun);glLightfv(GL_LIGHT0,GL_DIFFUSE,sceneDiffuse());glLightModelfv(GL_LIGHT_MODEL_AMBIENT,nightWorldLighting?NightScenery::ambient.data():environment?environment->ambient.data():ambient);
    // Horizon light for the race view. Rear cameras set their own short fog range.
    const std::array<float,4> air=nightWorldLighting?std::array<float,4>{.075f,.115f,.205f,1}:
        environment?environment->haze:
        race.track.kind==5?std::array<float,4>{.855f,.835f,.80f,1}: // city
        race.track.kind==0?std::array<float,4>{.78f,.865f,.93f,1}: // sea
        std::array<float,4>{.755f,.815f,.87f,1}; // hills
    glEnable(GL_DEPTH_TEST);glEnable(GL_FOG);
    glFogfv(GL_FOG_COLOR,air.data());
    glFogi(GL_FOG_MODE,environment?GL_EXP2:GL_LINEAR);
    if(environment)glFogf(GL_FOG_DENSITY,environment->density);
    glFogf(GL_FOG_START,80);
    glFogf(GL_FOG_END,nightWorldLighting?2650:1920);
    if(courseInspectionCamera&&courseInspectionHideHUD&&eye.y>300)glDisable(GL_FOG);
    if(carPreview<0){if(nightWorldLighting)drawNightSky(eye);else drawClouds(eye,(race.track.kind==0||race.track.kind==1||race.track.kind==2||race.track.kind==6)&&!podium,environment);}
    if(carPreview>=0){
        glDisable(GL_FOG);quad({-20,-.01,-20},{-20,-.01,20},{20,-.01,20},{20,-.01,-20},{.18f,.22f,.25f});
        Car show;show.kind=carChoices[0];drawVehicle(carPreview,show);return;
    }
    if(podium){
        // Use the actual current course pit scenery behind the presentation stage.
        double along=titlePitAlong(race.track)-20;auto road=race.track.at(along);
        double offset=titlePitOffset(race.track);Vec anchor=race.track.position(along,offset-std::copysign(16.,offset));
        glPushMatrix();glRotated(-(road.yaw-apex::pi/2)*180/apex::pi,0,1,0);glTranslated(-anchor.x,-anchor.y-.06,-anchor.z);
        drawCourseList(courseList);
        drawPodiumPitCars();glPopMatrix();
        glClear(GL_DEPTH_BUFFER_BIT);glDisable(GL_FOG);
        drawPodium();
    }else{
        bool pitView=title&&setupPage==SetupPage::Title&&titleShot(titleElapsed,titleFirstCourse).shot>=4;

        if(pitView&&titlePitNeedsAlternateCourse()&&!titlePitCourseList)buildCourse(true);
        drawCourseList(pitView&&titlePitNeedsAlternateCourse()?titlePitCourseList:courseList);
        if(race.track.kind==1&&courseScenes[1].present&&!forceProceduralScene){
            if(tunnelFixtureList)glCallList(tunnelFixtureList);else buildTunnelFixtures();
        }
        courseTex::spectators(race.track.kind,eye,target);
        drawKazeHalls(eye);
        courseTex::drawBridgeVisitors(eye,target);
        drawParkRides(eye);drawCoasterCars();drawCheckpointFlags(eye,target);if(pitView)drawTitlePitWorld(titleShot(titleElapsed,titleFirstCourse),titlePitPreview?pitPreviewKind:-1);
        else if(livePit.active)drawTitlePitWorld({0,0,4,0,std::min(12.,livePit.serviceTime())},race.cars[0].kind);
        drawSurfaceTrails(false);
        drawSlipSkidMarks(eye);
        if(race.party&&cup.mode!=PartyGP::Classic&&cup.assist[player]&&!cup.results)drawDrivingAssist(player);
        if(!race.party){if(!familyGP.live||family::easy[player])drawDrivingAssist(player);if(!familyGP.live){drawGates();drawGateLabels(player);}}
        // Reject rivals beyond the horizontal frustum before ground and mesh work.
        // The vertical camera shift leaves the horizontal projection symmetric.
        GLfloat lens[16];glGetFloatv(GL_PROJECTION_MATRIX,lens);
        const auto drawRaceCars=[&]{
            for(int i=0;i<(race.practice&&!title?1:race.fieldSize());i++){
                if(hidePlayerCar&&i==player)continue;
                if(race.party&&cup.timed()&&i!=player&&!cup.results&&std::abs(race.cars[i].s-race.cars[player].s)<5&&std::abs(race.cars[i].d-race.cars[player].d)<2.3)continue;
                Vec p=race.track.position(race.cars[i].s,race.cars[i].d);
                const Vec view=target-eye,delta=p-eye;
                if(delta.x*view.x+delta.y*view.y+delta.z*view.z < -20.*length(view))continue;
                if(i!=player&&!CrashSupportMesh::active(race.cars[i])&&!livePit.active){
                    const auto& m=courseFX::view;
                    double x=m[0]*delta.x+m[4]*delta.y+m[8]*delta.z;
                    double depth=-(m[2]*delta.x+m[6]*delta.y+m[10]*delta.z);
                    if(std::abs(x*lens[0])>depth+10.*(1.+std::abs(lens[0])))continue;
                }
                if(length(p-eye)>=(race.party&&cup.count>1?365:700)||!carNeedsDrawing(i,player))continue;
                const bool onboard=i==player&&camera==0&&cockpitVisible&&!courseInspectionCamera&&landmarkPreview<0;
                // View 1 shares the road and rivals' projection and depth.
                drawCar(i,onboard,i==player?chaseCorrection:0.);
            }
        };
        drawRaceCars();
        if(race.party&&cup.mode==PartyGP::Attack&&!cup.results&&cup.tracing){
            double frame=(race.clock-cup.driver[0].lapTime)*30;
            if(frame>=0&&frame+1<cup.bestTrace.size()){
                size_t k=size_t(frame);double t=frame-k;
                auto a=cup.bestTrace[k],b=cup.bestTrace[k+1];
                Car saved=race.cars[1];auto&ghost=race.cars[1];
                ghost=race.cars[0];ghost.kind=7;ghost.s=a.s+(b.s-a.s)*t;ghost.d=a.d+(b.d-a.d)*t;
                ghost.heading=a.heading+angle(b.heading-a.heading)*t;
                if(length(race.track.position(ghost.s,ghost.d)-eye)<300&&
                   (std::abs(std::remainder(ghost.s-race.cars[0].s,race.track.size))>5||std::abs(ghost.d-race.cars[0].d)>2.3))drawCar(1,false,0.);
                ghost=saved;
            }
        }
        drawSurfaceTrails(true,eye,target);drawVehicleParticles(eye,target);drawNightGlows(eye);
        if(!title)drawTireSmoke(eye,target);
        if(!title&&!courseInspectionCamera)courseFX::resolveScene(player,viewX,viewY,sceneW,sceneH,nightWorldLighting,sceneLoad,split,viewWidth,viewHeight);
        if(trim)glViewport(viewX,viewY,viewWidth,viewHeight);
        if(race.party&&!cup.results)projectFamily(player,eye);
        if(!race.party&&!raceReplay.playing&&!title&&!finishCamera)rivalLabels(player,split,eye);
    }
    nightWorldLighting=false;
    if(ridgePreview>=0||garagePreview||courseTex::bridgePreview>=0||edgePreview>=0||shadowPreview>=0||treePreview>=0||towerPreview||tyrePreview>=0||(courseInspectionCamera&&courseInspectionHideHUD)){return;}
    glDisable(GL_FOG);glDisable(GL_DEPTH_TEST);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,raceHUDWidth(split,viewWidth,viewHeight),720,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    if(race.party&&!podium){
        if(!cup.replaying()&&camera==0&&!finishCamera&&!cup.rear[player]){glPushMatrix();glMultMatrixd(cockpitPose.data());drawCockpit(player,split);glPopMatrix();}
        if(!cup.replaying())cupHUD(player,split);return;}
    if(raceReplay.playing){arcadeText(38,42,"REPLAY",20,{1,.87f,.3f});return;}
    if(!title&&!podium){if(camera==0&&!finishCamera&&!livePit.active){glPushMatrix();glMultMatrixd(cockpitPose.data());drawCockpit(player,split);glPopMatrix();}if(!courseInspectionHideHUD)racingHUD(player,split);return;}
    if(podium){
        int rank=std::clamp(race.drivers[0].rank,1,3);const char* place=rank==1?"1ST":rank==2?"2ND":"3RD";
        arcadeCenter(640,26,"CONGRATULATIONS!",48,{1,.87f,.30f});
        if(!race.party)arcadeCenter(640,88,std::string(place)+" PLACE  /  "+driverLabel(race.party?cup.table[0]:0),25,{.92f,.98f,1});
        bool closeup=(podiumMotion.loaded()?podiumLegacyTime(podiumCeremonyTime()):podiumCeremonyTime())>5.3;
        if(!race.party&&(podiumDemo||!closeup))arcadeCenter(640,podiumDemo?690:636,podiumDemo?"PREVIEW  /  ENTER: NEXT PLACE + CAR  /  ESC: BACK":"APEX CIRCUIT  /  PODIUM CEREMONY",podiumDemo?13:17,{.52f,.83f,.91f});
        if(!race.party&&!closeup)for(int i=0;i<3;i++){
            int car=race.drivers[0].finishOrder[i];
            double x=i==0?640:i==1?300:980;
            arcadeCenter(x,580,std::string(i==0?"1ST":i==1?"2ND":"3RD")+"  "+driverLabel(car),20,i==0?RGB{1,.87f,.3f}:RGB{.88f,.94f,1});
        }

    }else if(title&&setupPage==SetupPage::Family){family::ui();
    }else if(title&&setupPage==SetupPage::Soundtrack){soundtrackUI();
    }else if(title&&setupPage==SetupPage::Settings){settingsUI();
    }else if(title&&setupPage==SetupPage::Options){optionsUI();
    }else if(title&&setupPage!=SetupPage::Title){selectionUI();
    }else if(titlePitPreview){
        arcadeCenter(640,30,"PIT PREVIEW",30,{.85f,.95f,1});
        jp(640,684,L"Enter で次の車へ　　Esc で戻る");
    }else if(title){
        // One wide 3D camera, with independent 1280x720 title artwork per display.
        const double previousScale=uiHorizontalScale;
        if(panoramicTitle)uiHorizontalScale=1.;
        const int panels=panoramicTitle?2:1;
        for(int panel=0;panel<panels;++panel){
        if(panoramicTitle)glViewport(viewX+panel*viewWidth/2,viewY,viewWidth/2,viewHeight);
        bool returning=titleShot(titleElapsed,titleFirstCourse).shot>=4;
        if(!titleLogoPixels.empty())drawTitleLogo(returning);else arcadeCenter(returning?210:640,returning?24:172,"APEX CIRCUIT",returning?24:67,{1,.88f,.035f});
        titleMenu::draw();
        }
        uiHorizontalScale=previousScale;
        if(panoramicTitle)glViewport(viewX,viewY,viewWidth,viewHeight);
    }
}
constexpr int pauseTop=210,pauseStride=74,pauseHeight=60;
constexpr const char* pauseNames[]={"RESUME","RESTART","SETTINGS","RETURN TO TITLE"};
constexpr int pauseCount=std::size(pauseNames);
int pauseLeft(){return race.damageEnabled()?666:412;}
void wheelPanel(){
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_DEPTH_TEST);glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);glDisable(GL_FOG);
    glDisable(GL_SCISSOR_TEST);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(0,1280,720,0,-1,1);
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    auto rect=[](float x,float y,float w,float h,RGB c){
        color(c);glBegin(GL_QUADS);glVertex2f(x,y);glVertex2f(x+w,y);glVertex2f(x+w,y+h);glVertex2f(x,y+h);glEnd();
    };
    RGB cyan{.08f,.86f,1},gold{1,.83f,.12f},dim{.62f,.72f,.82f},green{.28f,.92f,.65f};
    for(int screen=0;screen<(dualDisplayActive?2:1);screen++){
        int span=width/(dualDisplayActive?2:1);glViewport(screen*span,0,span,height);
        rect(62,51,1156,618,{.025f,.047f,.086f});
        rect(62,51,1156,5,cyan);
        arcadeText(105,90,"WHEEL SETUP",32);
        arcadeText(895,100,localPlayers==2?"2 PLAYER RACE":"1 PLAYER RACE",19,gold);
        for(int i=0;i<2;i++){
            auto& s=wheels.slots[i];int x=104+548*i;
            RGB accent=i?gold:cyan;
            if(i==wheelFocus)rect(x-3,155,528,324,gold);
            rect(x,158,522,318,{.063f,.098f,.155f});rect(x,158,5,318,accent);
            arcadeText(x+22,180,i?"PLAYER 2":"PLAYER 1",20,accent);
            arcadeText(x+416,182,s.profile.manual?"MT":"AT",17,dim);
            arcadeText(x+22,227,s.online?s.label.substr(0,31):"NO WHEEL DETECTED",15,s.online?green:dim);
            auto meter=[&](int y,const char* name,double v,RGB ink,bool steer=false){
                arcadeText(x+22,y,name,14,dim);rect(x+168,y+2,246,11,{.15f,.21f,.29f});
                if(steer){rect(x+290,y-2,2,19,dim);rect(x+288+120*v,y-2,6,19,ink);}
                else rect(x+168,y+2,246*v,11,ink);
                arcadeText(x+429,y,std::to_string(int(std::round(100*v))),14,ink);
            };
            Input in=s.online?s.profile.decode(s.raw):Input{};
            meter(276,"STEERING",-in.steer,accent,true);meter(317,"THROTTLE",in.gas,green);meter(358,"BRAKE",in.brake,{1,.32f,.26f});
            arcadeText(x+22,415,i?"F6 CALIBRATE    W AT / MT":"F5 CALIBRATE    Q AT / MT",14,dim);
            if(s.online&&!s.armed)arcadeText(x+22,445,"RELEASE PEDALS TO ARM",12,gold);
            else if(s.online)arcadeText(x+22,445,(s.previous&16)?"SHIFT UP":(s.previous&32)?"SHIFT DOWN":"READY",12,green);
        }
        if(wheels.editing>=0){
            const wchar_t* prompts[]={L"ハンドルを中央に戻し、両ペダルから足を離してください。",L"右に最大まで切ったときの位置に合わせてください。",L"ハンドルを中央に戻し、アクセルを最後まで踏んでください。",L"アクセルを離し、ブレーキを最後まで踏んでください。"};
            jp(640,516,std::to_wstring(wheels.editing+1)+L"Ｐ　"+prompts[wheels.step],20,1050,gold);
            jp(640,614,L"Enter / A で決定　　　Esc / B でキャンセル");
        }else{
            jp(640,516,L"F7 / X　１Ｐと２Ｐを交換　　　R / LB　再検索　　　Y　オートマ・マニュアル切替");
            jp(640,614,L"F5 で１Ｐを調整　　F6 で２Ｐを調整　　A で調整開始　　START / F8 で保存して閉じる");
        }
        static const std::map<std::string,const wchar_t*> messages={
            {"",L"右パドルでシフトアップ、左パドルでシフトダウン"},
            {"SAVE FAILED - SESSION ONLY",L"保存できませんでした。今回のみ有効です。"},{"DIRECTINPUT UNAVAILABLE",L"DirectInput が利用できません。"},
            {"USB SCAN FAILED",L"USB機器を検索できませんでした。"},{"SCAN COMPLETE",L"検索が完了しました。"},{"NO WHEEL DETECTED",L"ハンドルが見つかりません。"},
            {"CANCELLED",L"調整を中止しました。"},{"SCANNING USB",L"USB機器を検索しています。"},{"CONNECT WHEEL FIRST",L"ハンドルを接続してください。"},
            {"WHEEL DISCONNECTED",L"ハンドルの接続が切れました。"},{"MOVE CONTROL FURTHER",L"もう少し大きく操作してください。"},
            {"CENTER WHEEL AND RESTART SETUP",L"ハンドルを中央に戻し、最初から調整してください。"},{"RELEASE GAS AND PRESS BRAKE",L"アクセルを離してブレーキを踏んでください。"},
            {"SAVED - RELEASE BOTH PEDALS",L"保存しました。両ペダルから足を離してください。"}};
        auto msg=messages.find(wheels.notice);
        if(msg!=messages.end())jp(640,565,msg->second,17,1050,gold);
        else arcadeText(105,556,wheels.notice,15,gold);
    }
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);glPopAttrib();
}
void pauseUI(){
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_DEPTH_TEST);glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);glDisable(GL_FOG);
    glDisable(GL_SCISSOR_TEST);glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(0,1280,720,0,-1,1);
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    const int screens=dualDisplayActive?2:1;
    for(int i=0;i<screens;i++){
        int span=width/screens;
        glViewport(i*span,0,span,height);
        auto fill=[](int x,int y,int w,int h,RGB c,float a){
            glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
            glColor4f(c.r,c.g,c.b,a);glRecti(x,y,x+w,y+h);glDisable(GL_BLEND);
        };
        fill(0,0,1280,720,{.01f,.025f,.06f},.52f);
        if(pauseSettings){settingsUI();continue;}
        if(race.damageEnabled())pausedDamageHUD(race.cars[pauseDriver],158);
        const RGB gold{1,.84f,.20f},ink{.035f,.075f,.14f},ice{.8f,.91f,1};
        const int x=pauseLeft();
        fill(x,100,456,500,{.018f,.043f,.095f},.96f);
        fill(x,100,456,5,gold,1);
        arcadeText(x+32,143,"PAUSED",38,gold);
        const char* shortcuts[]={"P","R","S","ESC"};
        for(int k=0;k<pauseCount;k++){
            int y=pauseTop+k*pauseStride;
            bool selected=pauseFocus==k;
            fill(x+30,y,396,pauseHeight,selected?gold:RGB{.08f,.15f,.26f},1);
            arcadeText(x+50,y+19,pauseNames[k],20,selected?ink:ice);
            arcadeCenter(x+387,y+22,shortcuts[k],15,selected?ink:ice);
        }
        jp(x+228,526,pauseFocus==0?L"中断したところから再開します。":pauseFocus==1?L"このレースを最初からやり直します。":pauseFocus==2?L"画質や音量などを変更します。":L"レースを終了してタイトルに戻ります。",17,398);
        jp(x+228,562,L"↑ ↓ で選択　Enter で決定　Esc でタイトルへ",15,396,ice);
    }
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);glPopAttrib();
}
void render(){
    rideFrame.invalidate();
    SplitHUD hud;
    podiumShoePenetration=0;vehiclePrepareStats={};
    struct GroundScope {bool previous;GroundScope():previous(renderGroundActive){renderGroundActive=true;renderGroundReady.fill(false);}~GroundScope(){renderGroundActive=previous;renderGroundReady.fill(false);}} groundScope;
    struct Restore {Race::GridCars cars;~Restore(){race.cars=cars;}} restore{race.cars};
    if(interpolationReady&&!paused&&(focused||demo||race.phase==Phase::Title))for(int i=0;i<race.fieldSize();i++)race.cars[i]=renderCarBetween(previousCars[i],restore.cars[i],renderAlpha);
    if(race.phase==Phase::Title&&setupPage==SetupPage::Title){
        auto shot=titleShot(titleElapsed,titleFirstCourse);
        if(shot.shot>=4){
            double t=shot.shot==4?shot.local:12+shot.local;race.cars[0]=titlePitCar(race.track,shot.stage,t);if(titlePitPreview)race.cars[0].kind=pitPreviewKind;
            for(int i=1;i<16;i++){int kind=race.cars[i].kind;race.cars[i]=Car{};race.cars[i].kind=kind;race.cars[i].s=titlePitAlong(race.track)+65*t+(i-8)*100;race.cars[i].d=(i%3-1)*3.;race.cars[i].speed=65;race.cars[i].tireAngle=t*80;}
        }
    }
    glViewport(0,0,width,height);glClearColor(0,0,0,1);glStencilMask(0xff);glClearStencil(0);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
    if(race.party){
        int saved=camera;
        if(cup.replaying()){
            int focus=cup.replay(race.cars);
            camera=1;cameraReady=false;
            renderView(focus,{0,0,width,height},false);
        }else if(cup.results&&cup.round==3){
            auto driver=race.drivers[0];
            race.drivers[0].rank=1;
            std::copy_n(cup.table.begin(),16,race.drivers[0].finishOrder.begin());
            race.drivers[0].finished=true;race.drivers[0].runoutTime=8+std::min(cup.elapsed,podiumDuration()-.01);
            renderView(0,{0,0,width,height},false);
            race.drivers[0]=driver;
        }else for(int p=0;p<(cup.count==3?4:cup.count);p++){
            int w=cup.count>2?width/2:width,h=cup.count>1?height/2:height;
            int x=(p%2)*w,y=p<(cup.count>2?2:1)?h:0;
            if(cup.count<3)x=0;
            if(cup.count==1)y=0;
            if(cup.count==2&&(dualDisplayActive||cup.mode!=PartyGP::Classic)){w=width/2;h=height;x=p*w;y=0;}
            RacePane pane{x,y,x?width-x:w,y?height-y:h};
            if(p==3&&cup.count==3){
                cupBoard(pane);
                break;
            }
            auto&v=cupCameras[p];camera=cup.camera[p];cameraEye=v.eye;cameraTarget=v.target;cameraReady=v.ready;
            renderView(p,pane,cup.count>1,&hud);v={cameraReady,cameraEye,cameraTarget};
        }
        hud.draw();camera=saved;cameraReady=false;return;
    }
    if(titleDrive()){
        // The attract simulation continues driving both cars. Keep user camera choices.
        int saved=camera;
        for(int i=0;i<2;++i){
            camera=1;
            cameraReady=false;
            renderView(i,racePane(i),true,&hud);
        }
        hud.draw();
        for(int i=0;i<2;++i){
            glViewport(i*width/2,0,width/2,height);
            arcadeText(30,668,"DEMO   /   PRESS START",17,{1,.86f,.24f});
        }
        camera=saved;cameraReady=false;
        return;
    }
    if(localPlayers!=2||race.phase==Phase::Title||carPreview>=0||podiumDemo){renderView(0,{0,0,width,height},false);return;}
    renderView(0,racePane(0),true,&hud);
    int firstCamera=camera;double firstFlash=cameraFlash;bool firstReady=cameraReady;Vec firstEye=cameraEye,firstTarget=cameraTarget;
    camera=secondCamera;cameraFlash=secondCameraFlash;cameraReady=secondCameraReady;cameraEye=secondEye;cameraTarget=secondTarget;
    renderView(1,racePane(1),true,&hud);
    hud.draw();
    secondCameraReady=cameraReady;secondEye=cameraEye;secondTarget=cameraTarget;
    camera=firstCamera;cameraFlash=firstFlash;cameraReady=firstReady;cameraEye=firstEye;cameraTarget=firstTarget;
}
bool capture(const std::wstring&path){
    if(path.empty())return true;
    int stride=(width*3+3)&~3;std::vector<unsigned char> pixels(size_t(stride)*height);
    glReadBuffer(dualRendering?GL_COLOR_ATTACHMENT0:GL_BACK);glPixelStorei(GL_PACK_ALIGNMENT,4);glReadPixels(0,0,width,height,GL_BGR_EXT,GL_UNSIGNED_BYTE,pixels.data());
    HANDLE f=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);if(f==INVALID_HANDLE_VALUE)return false;
    BITMAPFILEHEADER file{};file.bfType=0x4d42;file.bfOffBits=sizeof(file)+sizeof(BITMAPINFOHEADER);file.bfSize=file.bfOffBits+DWORD(pixels.size());
    BITMAPINFOHEADER info{};info.biSize=sizeof(info);info.biWidth=width;info.biHeight=height;info.biPlanes=1;info.biBitCount=24;info.biSizeImage=DWORD(pixels.size());DWORD wrote;
    bool ok=WriteFile(f,&file,sizeof(file),&wrote,nullptr)&&WriteFile(f,&info,sizeof(info),&wrote,nullptr)&&WriteFile(f,pixels.data(),DWORD(pixels.size()),&wrote,nullptr);CloseHandle(f);return ok;
}
// Keep rail strikes separate from body impacts and camera shake.
struct WheelContact {
    CollisionFeedback body;
    double rail=0,cooldown=0;
    void step(int p){
        constexpr double dt=1./120;
        body.tick(dt,race.cars[p].vrState.crashRemaining>0);
        rail=std::max(0.,rail-dt/.105);
        cooldown=std::max(0.,cooldown-dt);
        for(size_t k=0;k<race.impactCount;k++){
            const auto&hit=race.impacts[k];
            if((hit.a!=p&&hit.b!=p)||hit.strength<=0||hit.feedbackGain<=0)continue;
            if(!hit.wall){body.contact(hit.strength,hit.feedbackGain);continue;}
            if(cooldown<=0)rail=std::min(1.,.68+.32*std::sqrt(hit.feedbackGain));
            cooldown=.16;
        }
    }
};
std::array<WheelContact,2> wheelContact{};
void clearRaceEffects(){wheelContact={};chaseYawFilters={};cockpitYawFilters={};drivingViewBlends={};countdownAudio.clear();startGridAudio.clear();musicCreditedChecks=0;musicLap=1;raceTiming.clear();audioVoices={};originalEngineAudio.clearVoices();originalTireAudio.clearVoices();originalSpinAudio.clearVoices();originalImpactAudio.clear();originalGearAudio.clearVoices();originalGravelAudio.clearVoices();originalGrassAudio.clearVoices();originalCurbAudio.clearVoices();raceVoiceAudio.clear();pitServiceAudio.clear();podiumAudio.clear();originalScrapeAudio.clear();originalPassbyAudio.clear();prestartEngineAudio.clear();trafficAudioState={};audioFilteredNoise=0;audioSkidPhase=0;audioNoise=1;mapRotations={};for(auto&warning:reverseWarnings)warning.clear();vehicleParticles.clear();tireSmoke.clear();desertDust.clear();exhaustSmoke.clear();slipSkidMarks.clear();wheelSpinPresentation.clear();impactSynth.clear();chassisScrapeSynth.clear();coasterCrowdAudio.clear();chassisScrapeContacts={};vrGroundFX.clear();cameraJolt={};for(auto&feedback:collisionFeedback)feedback.clear();interpolationReady=false;}
void startSelectedRace(){
    mouseInput={};livePit.reset();
    race.practice=false;
    if(practiceSelected)lapChoice=3;
    if(courseChoice==3)courseChoice=0;courseChoice=Track::resolveCourse(courseChoice);
    if(race.track.kind!=courseChoice){race.track=Track(courseChoice);if(context)buildCourse();}
    std::copy(carChoices.begin(),carChoices.end(),race.carChoices.begin());race.reset(lapChoice,localPlayers,localPlayers!=2);race.manual=normalManual;
    if(familyGP.live){
        std::memset(familyGP.laps,0,sizeof(familyGP.laps));
        race.humanField=true;race.nonContact=familyGP.heats.empty();race.checkpointTimeLimit=false;
        for(int i=0;i<localPlayers;i++){
            race.cars[i].s=0;race.cars[i].d=localPlayers==1?0:i?2.2:-2.2;
        }
    }finishAt=-1;paused=false;
    // A new car on the same course must not inherit the preceding car's advice.
    buildDrivingAssists();
    clearRaceEffects();raceReplay.arm();cameraReady=secondCameraReady=false;
}
#include "FamilyControl.inc"
void confirmSetup(){
    if(setupPage==SetupPage::Settings){if(settingsFocus==6)chooseDual(!dualRequested);else if(settingsFocus>=4)toggleLighting(settingsFocus);else if(settingsFocus==3){setupPage=SetupPage::Title;titleSettingsFocus=false;saveUserSettings();}return;}
    if(setupPage==SetupPage::Options){modelViewer.replay();return;}
    if(setupPage==SetupPage::Title){if(titleSettingsFocus){setupPage=SetupPage::Settings;settingsFocus=1;return;}practiceSelected=false;race.practice=false;if(courseChoice==3)courseChoice=0;courseChoice=Track::resolveCourse(courseChoice);setupPage=SetupPage::Car;choosingPlayer=0;}
    else if(setupPage==SetupPage::Car){if(choosingPlayer+1<localPlayers)choosingPlayer++;else setupPage=SetupPage::Course;}
    else startSelectedRace();
}
// In-race playback borrows only presentation poses. Keep the live simulation frozen.
struct InstantReplayReturn {
    bool active=false;
    decltype(race.cars) cars{};
    LivePitStop pit{};
    double ride=0, throttle=0;
    decltype(race.impactCount) impacts=0;
    bool restore(){
        if(!active)return false;
        active=false;race.cars=cars;livePit=pit;parkRideTime=ride;engineThrottle=throttle;
        race.impactCount=impacts;previousCars=cars;interpolationReady=false;
        raceReplay.playing=false;raceReplay.playhead=0;raceReplay.cursor=0;raceReplay.viewOffset=0;
        openPause();cameraReady=secondCameraReady=false;
        return true;
    }
} instantReplayReturn;
void returnReplayTitle(){if(familyGP.live){family::leave();family::exitMenu();return;}if(instantReplayReturn.restore())return;raceReplay.reset();livePit.reset();race.phase=Phase::Title;setupPage=SetupPage::Title;paused=false;finishAt=-1;titleActive=false;clearRaceEffects();cameraReady=secondCameraReady=false;}
void previewPodium(int rank=1,int carStep=0){
 if(!podiumDemo){podiumSavedRace=race;podiumDemo=true;podiumDemoCar=std::clamp(carChoices[0],0,7);}
 podiumDemoCar=(podiumDemoCar+carStep+8)%8;
 // Always derive preview cars from the saved race, never compound a prior cycle.
 for(int i=0;i<16;i++)race.cars[i].kind=(podiumSavedRace.cars[i].kind+podiumDemoCar-podiumSavedRace.cars[0].kind+8)%8;
 podiumDemoStarted=runTime;race.phase=Phase::Finished;race.drivers[0].finished=true;race.drivers[0].rank=std::clamp(rank,1,3);race.drivers[0].runoutTime=9;
 for(int i=0;i<16;i++)race.drivers[0].finishOrder[i]=i;
 std::swap(race.drivers[0].finishOrder[0],race.drivers[0].finishOrder[race.drivers[0].rank-1]);
 paused=false;cameraReady=false;
}
void closePodiumPreview(){if(!podiumDemo)return;race=podiumSavedRace;podiumDemo=false;cameraReady=false;titleActive=false;}
void closePitPreview(){if(!titlePitPreview)return;int current=race.track.kind;race=pitPreviewSavedRace;titleElapsed=pitPreviewSavedElapsed;titlePitPreview=false;titleActive=false;cameraReady=false;if(context&&current!=race.track.kind)buildCourse();}
void closeSettings(){
    if(paused)pauseSettings=false;
    else{setupPage=SetupPage::Title;titleSettingsFocus=false;}
    settingsBgmDragging=false;saveUserSettings();
}
void settingsKey(int key){
    if(key==VK_ESCAPE||(key==VK_RETURN&&settingsFocus==3))closeSettings();
    else if(key==VK_UP||key==VK_DOWN){
        constexpr int order[]={4,5,1,7,2,6,3};
        for(int i=0;i<7;i++)if(settingsFocus==order[i]){
            settingsFocus=order[(i+(key==VK_UP?6:1))%7];break;
        }
    }else if(settingsFocus==7&&(key==VK_LEFT||key==VK_RIGHT||key==VK_RETURN)){
        mouseDriving=key==VK_RETURN?!mouseDriving:key==VK_RIGHT;mouseInput={};
    }else if(settingsFocus==6&&(key==VK_LEFT||key==VK_RIGHT||key==VK_RETURN))
        chooseDual(key==VK_RETURN?!dualRequested:key==VK_RIGHT);
    else if(key==VK_LEFT||key==VK_RIGHT){
        if(settingsFocus>=4){bool enabled=settingsFocus==4?environmentMapEnabled:fixedCourseShadowsEnabled;if(enabled!=(key==VK_RIGHT))toggleLighting(settingsFocus);}
        if(settingsFocus==1){changeBgmVolume(bgmVolume+(key==VK_LEFT?-.05:.05));saveUserSettings();}
        if(settingsFocus==2){desertQualityIndex=std::clamp(desertQualityIndex+(key==VK_LEFT?-1:1),0,2);saveUserSettings();}
    }
    else if(key==VK_RETURN&&settingsFocus>=4)toggleLighting(settingsFocus);
}
void action(int key){
    if(race.phase==Phase::Title&&setupPage==SetupPage::Family){family::key(key);return;}
    if(race.phase==Phase::Title&&setupPage==SetupPage::Title&&!titlePitPreview){
        using namespace titleMenu;
        if(key==VK_ESCAPE){
            if(tool>=0){tool=-1;exiting=false;}else{tool=6;exiting=true;}
            return;
        }
        if(key==VK_TAB||key==VK_DOWN||key==VK_UP){
            tool=tool>=0?-1:0;exiting=false;return;
        }
        if(tool>=0){
            if(key==VK_LEFT||key==VK_RIGHT){tool=(tool+tools+(key==VK_LEFT?-1:1))%tools;exiting=false;return;}
            if(key==VK_RETURN){
                if(tool==6){if(exiting)running=false;else exiting=true;return;}
                if(tool==0){localPlayers=3-localPlayers;return;}
                int id=tool;tool=-1;
                if(id==2){SendMessageW(window,WM_KEYDOWN,VK_F8,0);return;}
                key=id==1?'M':id==3?'O':id==4?'I':'V';
            }else if(key=='1'||key=='2'||key=='O'||key=='M'||key=='I'||key=='V'||key=='S'||key=='F'){tool=-1;exiting=false;}
        }
        if(key=='F'||(key==VK_RETURN&&family::menu)){family::open();return;}
        if(key=='1'||key=='2'||key=='S'||key=='M'||key=='O')family::menu=false;
    }
    if(paused&&race.phase==Phase::Racing){
        if(pauseSettings){settingsKey(key);return;}
        if(key==VK_UP||key==VK_DOWN)pauseFocus=(pauseFocus+(key==VK_UP?pauseCount-1:1))%pauseCount;
        else if((key==VK_LEFT||key==VK_RIGHT)&&localPlayers==2)pauseDriver^=1;
        else if(key==VK_ESCAPE||(key==VK_RETURN&&pauseFocus==3))returnReplayTitle();
        else if(key=='P'||key==VK_PAUSE||(key==VK_RETURN&&pauseFocus==0))paused=false;
        else if(key=='R'||(key==VK_RETURN&&pauseFocus==1))startSelectedRace();
        else if(key=='S'||(key==VK_RETURN&&pauseFocus==2)){pauseFocus=2;pauseSettings=true;settingsFocus=4;}
        return;
    }
    if(race.phase==Phase::Title&&setupPage==SetupPage::Soundtrack){
      if(key==VK_ESCAPE){backgroundMusic.closeSoundtrack();setupPage=SetupPage::Title;titleActive=false;}
      else if(key==VK_PRIOR||key==VK_NEXT){
        double n=backgroundMusic.soundtrackTrack(backgroundMusic.soundtrackIndex).frames();
        if(n>0)backgroundMusic.seekSoundtrack(clamp((backgroundMusic.soundtrackCursor+(key==VK_NEXT?220500.:-220500.))/n,0,1));
      }
      else if(key==VK_RETURN||key==' ')backgroundMusic.soundtrackPaused=!backgroundMusic.soundtrackPaused;
      else if(key==VK_UP||key==VK_DOWN||key==VK_LEFT||key==VK_RIGHT){
        const bool wasPaused=backgroundMusic.soundtrackPaused;
        backgroundMusic.stepSoundtrack(key==VK_UP||key==VK_LEFT?-1:1);
        backgroundMusic.soundtrackPaused=wasPaused;
      }
      return;
    }
    if(race.phase==Phase::Title&&setupPage==SetupPage::Title&&key=='M'&&!titlePitPreview){setupPage=SetupPage::Soundtrack;clearRaceEffects();backgroundMusic.openSoundtrack();return;}

    if(titlePitPreview){if(key==VK_ESCAPE){closePitPreview();return;}if(key==VK_RETURN||key==VK_RIGHT||key=='I'||key=='B'){pitPreviewKind=(pitPreviewKind+1)%carKindCount;titleElapsed=24;cameraReady=false;clearRaceEffects();return;}if(key==VK_LEFT){pitPreviewKind=(pitPreviewKind+carKindCount-1)%carKindCount;titleElapsed=24;cameraReady=false;clearRaceEffects();return;}return;}
    if(podiumDemo){if(key==VK_ESCAPE){closePodiumPreview();return;}if(key==VK_RETURN||key=='V'||key==VK_RIGHT){previewPodium(race.drivers[0].rank%3+1,1);return;}if(key==VK_LEFT){previewPodium((race.drivers[0].rank+1)%3+1,-1);return;}return;}
    if(race.phase==Phase::Title&&setupPage==SetupPage::Title&&key=='V'){previewPodium();return;}
    if(raceReplay.playing){if(key=='C'||key==VK_TAB){raceReplay.viewOffset++;cameraReady=false;}else if(key==VK_RETURN||key==VK_ESCAPE||key=='R')returnReplayTitle();return;}
    if(race.phase==Phase::Finished)raceReplay.idle=0;
    if(key=='H'&&!(race.phase==Phase::Title&&setupPage==SetupPage::Options)){drivingAssistVisible=!drivingAssistVisible;saveUserSettings();std::printf("APEX_DRIVING_ASSIST visible=%d\n",int(drivingAssistVisible));return;}
    if((key=='B'||key=='I')&&race.phase==Phase::Title&&setupPage==SetupPage::Title){
        pitPreviewSavedRace=race;pitPreviewSavedElapsed=titleElapsed;pitPreviewKind=carChoices[0];
        race.phase=Phase::Title;setupPage=SetupPage::Title;paused=false;finishAt=-1;
        modelViewer.dragging=false;clearRaceEffects();cameraReady=secondCameraReady=false;
        titlePitPreview=true;titleActive=true;titleElapsed=24;
        titleFirstCourse=race.track.kind;titleStage=-1;titleCameraSerial=-1;
        std::printf("APEX_PIT_SHORTCUT restart=1\n");std::fflush(stdout);return;
    }
    if(titlePitPreview&&key==VK_ESCAPE){
        titlePitPreview=false;titleActive=false;titleElapsed=0;return;
    }
    if(race.phase==Phase::Title){
        if(setupPage==SetupPage::Title&&(key=='1'||key=='2')){
            localPlayers=key-'0';titleSettingsFocus=false;confirmSetup();return;
        }
        if(key=='P'&&setupPage==SetupPage::Title)return; // Practice mode removed by user.
        if(key=='S'&&(setupPage==SetupPage::Title||setupPage==SetupPage::Options)){setupPage=SetupPage::Settings;settingsFocus=1;modelViewer.dragging=false;return;}
        if(setupPage==SetupPage::Settings){settingsKey(key);return;}
        if(setupPage==SetupPage::Options){
            if(key==VK_ESCAPE){setupPage=SetupPage::Title;modelViewer.dragging=false;}
            else if(key==VK_RETURN)modelViewer.replay();
            else if(key=='P')modelViewer.playing=!modelViewer.playing;
            else if(key==VK_TAB){modelViewer.mode=(modelViewer.mode+1)%3;modelViewer.replay();}
            else if(key==VK_LEFT||key==VK_RIGHT){modelViewer.orbit(key==VK_LEFT?-20:20,0);}
            else if(key==VK_UP||key==VK_DOWN)modelViewer.orbit(0,key==VK_UP?10:-10);
            else if(key=='+'||key=='=')modelViewer.zoom(1);
            else if(key=='-')modelViewer.zoom(-1);
            else if(key=='R')modelViewer.resetView();
            else if(key=='A'||key=='D'){modelViewer.kind=(modelViewer.kind+(key=='A'?7:1))%8;}
            return;
        }
        if(setupPage==SetupPage::Title&&(key==VK_UP||key==VK_DOWN||key==VK_LEFT||key==VK_RIGHT)){titlePracticeFocus=false;
            int at=family::menu?1:titleSettingsFocus?2:0;
            at=(at+((key==VK_LEFT||key==VK_UP)?2:1))%3;
            family::menu=at==1;titleSettingsFocus=at==2;return;}
        if(setupPage==SetupPage::Title&&key=='O'){setupPage=SetupPage::Options;return;}
        if(key==VK_ESCAPE){
            if(setupPage==SetupPage::Course){setupPage=SetupPage::Car;choosingPlayer=localPlayers-1;}
            else if(setupPage==SetupPage::Car){if(choosingPlayer>0)choosingPlayer--;else setupPage=SetupPage::Title;}
            else running=false;
        }else if(key==VK_RETURN)confirmSetup();
        else if(key==VK_LEFT||key==VK_RIGHT||key=='A'||key=='D'){
            if(setupPage==SetupPage::Car)carChoices[choosingPlayer]=(carChoices[choosingPlayer]+((key==VK_LEFT||key=='A')?carKindCount-1:1))%carKindCount;
            else if(setupPage==SetupPage::Course){courseChoice=practiceSelected?Track::nextPracticeCourse(courseChoice,(key==VK_LEFT||key=='A')?-1:1):Track::nextRaceCourse(courseChoice,(key==VK_LEFT||key=='A')?-1:1);lapChoice=defaultRaceLaps(courseChoice);}
        }else if(setupPage==SetupPage::Course&&!practiceSelected&&(key==VK_UP||key==VK_DOWN||key=='3'||key=='5'))lapChoice=key=='3'?3:key=='5'?5:8-lapChoice;
        else if(key=='C'||key==VK_TAB)cycleCamera();
        return;
    }
    if(race.phase==Phase::Racing&&(key=='Q'||key=='E'||key==VK_PRIOR||key==VK_NEXT)){
        int i=(key=='Q'||key=='E')?0:localPlayers-1;
        race.shift(i,(key=='E'||key==VK_PRIOR)?1:-1);return;
    }
    if(key==VK_ESCAPE){returnReplayTitle();}
    else if(key=='C'||key==VK_TAB)cycleCamera();
    else if(localPlayers==2&&(key==VK_RSHIFT||key==VK_NUMPAD0))cycleCamera(1);
    else if(race.phase!=Phase::Title&&key>='0'&&key<='3')selectCamera(key=='0'?clearCockpitCamera:key-'1');
    else if((key=='P'||key==VK_PAUSE)&&race.phase==Phase::Racing)openPause();
    else if(key=='R'&&race.phase!=Phase::Title)startSelectedRace();
    else if(key==VK_RETURN){
        if(localPlayers==1&&race.phase==Phase::Finished&&resultStage(race.phase,race.drivers[0].rank,race.drivers[0].rank<=3?podiumResultElapsed(race.drivers[0].runoutTime):race.drivers[0].runoutTime)!=ResultStage::GameOver){race.drivers[0].runoutTime=8+podiumDuration();return;}
        if(race.phase==Phase::Finished||race.phase==Phase::GameOver){race.phase=Phase::Title;setupPage=SetupPage::Car;choosingPlayer=0;finishAt=-1;paused=false;clearRaceEffects();}
    }
    else if(race.phase==Phase::Title&&(key==VK_LEFT||key==VK_RIGHT||key=='3'||key=='5'))lapChoice=key=='3'?3:key=='5'?5:8-lapChoice;
}
void settingsClick(double x,double y){
    if(x>=260&&x<=980&&y>=447&&y<488){settingsFocus=7;settingsKey(x<650?VK_RETURN:x>=820?VK_RIGHT:VK_LEFT);return;}
    if(x>=260&&x<=980&&y>=185&&y<=320){
        settingsFocus=y<250?4:5;
        bool enabled=settingsFocus==4?environmentMapEnabled:fixedCourseShadowsEnabled;
        if(x<674||enabled!=(x>=820))toggleLighting(settingsFocus);
    }else if(x>=300&&x<=980&&y>=355&&y<=470){settingsFocus=1;changeBgmVolume((x-320)/610);saveUserSettings();}
    else if(x>=604&&x<964&&y>=492&&y<=544){settingsFocus=2;desertQualityIndex=int((x-604)/120);saveUserSettings();}
    else if(x>=260&&x<=980&&y>=545&&y<584){settingsFocus=6;chooseDual(x<600?!dualRequested:x>=785);}
    else if(x>=460&&x<=820&&y>=610&&y<=654)closeSettings();
}
int pauseSpan(){return std::max(1,width/(dualDisplayActive?2:1));}
void clickAt(int pixelX,int pixelY){
    if(podiumDemo||titlePitPreview||raceReplay.playing||race.phase==Phase::Finished||race.phase==Phase::GameOver){action(VK_RETURN);return;}
    if(paused&&race.phase==Phase::Racing){
        int span=pauseSpan();
        double x=(pixelX%span)*1280./span,y=pixelY*720./std::max(1,height);
        if(pauseSettings){settingsClick(x,y);return;}
        if(x>=pauseLeft()+30&&x<pauseLeft()+426&&y>=pauseTop&&y<pauseTop+pauseCount*pauseStride&&int(y-pauseTop)%pauseStride<pauseHeight){
            pauseFocus=int(y-pauseTop)/pauseStride;action(VK_RETURN);
        }else if(localPlayers==2&&x>=158&&x<=614&&y>=540&&y<600)pauseDriver^=1;
        return;
    }
    if(race.phase==Phase::Title){
        double x=(pixelX-viewX)*1280.0/std::max(1,viewWidth);
        double y=(pixelY-(height-viewY-viewHeight))*720.0/std::max(1,viewHeight);
        if(setupPage==SetupPage::Soundtrack){
            if(y>=610&&y<660){action(x<340?(x<240?VK_UP:VK_DOWN):x<620?VK_RETURN:x<950?(x<790?VK_PRIOR:VK_NEXT):VK_ESCAPE);return;}
            if(x>=soundtrackBarX-8&&x<=soundtrackBarX+soundtrackBarWidth+8&&
               y>=soundtrackBarY-18&&y<=soundtrackBarY+soundtrackBarHeight+18)
                backgroundMusic.seekSoundtrack((x-soundtrackBarX)/soundtrackBarWidth);
            else if(x>=137&&x<1130&&y>=170&&y<539){int col=x>=645?1:0,row=int((y-170)/41);auto items=backgroundMusic.soundtrackItems();int slot=col*9+row;if(slot<int(items.size()))backgroundMusic.chooseSoundtrack(items[slot]);}
            return;
        }
        if(setupPage==SetupPage::Settings){settingsClick(x,y);return;}
        if(setupPage==SetupPage::Options){
            if(y>=133&&y<=171&&x>=65&&x<1225){modelViewer.kind=std::min(7,int((x-65)/145));return;}
            if(x>=945&&x<=1210){
                if(y>=190&&y<=234){modelViewer.mode=(modelViewer.mode+1)%3;modelViewer.replay();}
                else if(y>=250&&y<=294){int count=114;modelViewer.profile=(modelViewer.profile%count+(x<1077?count-1:1))%count;modelViewer.replay();}
                else if(y>=310&&y<=354){if(modelViewer.playing)modelViewer.playing=false;else modelViewer.replay();}
                else if(y>=370&&y<=414)modelViewer.zoom(1);
                else if(y>=430&&y<=474)modelViewer.zoom(-1);
                else if(y>=490&&y<=534)modelViewer.resetView();
                else if(y>=550&&y<=594)action(VK_ESCAPE);
            }
            return;
        }
        if(setupPage==SetupPage::Course&&x>=485&&x<=795&&y>=592&&y<=635){action(VK_UP);return;}
        if((setupPage==SetupPage::Car||setupPage==SetupPage::Course)&&x>=130&&x<=280&&y>=595&&y<=637){action(VK_ESCAPE);return;}
        if(setupPage==SetupPage::Family){
            for(auto box:family::boxes)if(x>=box.x&&x<box.x+box.w&&y>=box.y&&y<box.y+box.h){
                familyGP.focus=box.id;action(VK_RETURN);break;
            }
            return;
        }
        if(setupPage==SetupPage::Title){
            if(dualDisplayActive){
                x=(pixelX%pauseSpan())*1280./pauseSpan();y=pixelY*720./std::max(1,height);
            }
            int item=titleMenu::hit(x,y);
            if(item<0&&y>659){
                int t=titleMenu::footer(x);
                if(t>=0){titleMenu::tool=t;action(VK_RETURN);}
                return;
            }
            titleMenu::tool=-1;titleMenu::exiting=false;
            if(item<0&&y>=titleMenu::top&&y<=titleMenu::top+titleMenu::high)return;
            titlePracticeFocus=false;family::menu=item==1;titleSettingsFocus=item==2;action(VK_RETURN);
        }
        else if((setupPage==SetupPage::Car||setupPage==SetupPage::Course)&&y>=235&&y<570&&x>=150&&x<=1130){
            if(x<430)action(VK_LEFT);else if(x>850)action(VK_RIGHT);else if(y<545)action(VK_RETURN);
        }
        return;
    }
    if(race.phase!=Phase::Title){
        const bool split=localPlayers==2;
        const bool secondPane=splitLayout==SplitLayout::TopBottom?pixelY>=height-height/2:pixelX>=width/2;
        const int player=split&&secondPane?1:0;
        const auto pane=split?racePane(player):RacePane{viewX,viewY,viewWidth,viewHeight};
        const double hudWidth=raceHUDWidth(split,pane.width,pane.height);
        const double x=(pixelX-pane.x)*hudWidth/std::max(1,pane.width);
        const double y=(pixelY-(height-pane.y-pane.height))*720.0/std::max(1,pane.height);
        if(x>=(split?hudWidth*.5-108:923)&&x<=(split?hudWidth*.5+108:1256)&&y>=648&&y<=696)
            cycleCamera(player);
        return;
    }
}
bool viewerPointerDown(int x,int y){
    if(paused&&pauseSettings){
        double ux=(x%pauseSpan())*1280./pauseSpan(),uy=y*720./std::max(1,height);
        if(ux>=300&&ux<=980&&uy>=390&&uy<=445){
            settingsFocus=1;settingsBgmDragging=true;changeBgmVolume((ux-320)/610);return true;
        }
    }
    if(race.phase!=Phase::Title)return false;
    double ux=(x-viewX)*1280./std::max(1,viewWidth),uy=(y-(height-viewY-viewHeight))*720./std::max(1,viewHeight);
    if(setupPage==SetupPage::Settings&&ux>=300&&ux<=980&&uy>=390&&uy<=445){settingsFocus=1;settingsBgmDragging=true;changeBgmVolume((ux-320)/610);return true;}
    if(setupPage!=SetupPage::Options||ux<65||ux>915||uy<187||uy>597)return false;
    modelViewer.dragging=true;modelViewer.pointerX=x;modelViewer.pointerY=y;return true;
}
void viewerPointerMove(int x,int y){if(settingsBgmDragging){double ux=paused?(x%pauseSpan())*1280./pauseSpan():(x-viewX)*1280./std::max(1,viewWidth);changeBgmVolume((ux-320)/610);return;}if(!modelViewer.dragging)return;modelViewer.orbit((x-modelViewer.pointerX)*1280./std::max(1,viewWidth),(y-modelViewer.pointerY)*720./std::max(1,viewHeight));modelViewer.pointerX=x;modelViewer.pointerY=y;}
void viewerScroll(double steps){if(((paused&&pauseSettings)||(race.phase==Phase::Title&&setupPage==SetupPage::Settings))&&settingsFocus==1){changeBgmVolume(bgmVolume+steps*.05);saveUserSettings();return;}if(race.phase==Phase::Title&&setupPage==SetupPage::Options)modelViewer.zoom(steps);}
// Keep both drivers on one frame clock. Render the HUD and scene together
// at 1920x1080 per seat, then scale independently into each physical panel.
struct DualFHD {
    GLuint target=0,colour=0,depth=0;
    PFNGLBINDFRAMEBUFFERPROC bind=nullptr;
    PFNGLBLITFRAMEBUFFERPROC blit=nullptr;
    RECT panel[2]{};
    int physicalW=0,physicalH=0;
    static BOOL CALLBACK findSecond(HMONITOR monitor,HDC,LPRECT,LPARAM data){
        MONITORINFO info{};info.cbSize=sizeof(info);
        if(GetMonitorInfoW(monitor,&info)&&!(info.dwFlags&MONITORINFOF_PRIMARY)){
            *reinterpret_cast<RECT*>(data)=info.rcMonitor;return FALSE;
        }
        return TRUE;
    }
    void release(){
        auto del=reinterpret_cast<PFNGLDELETEFRAMEBUFFERSPROC>(wglGetProcAddress("glDeleteFramebuffers"));
        if(target&&del)del(1,&target);
        glDeleteTextures(1,&colour);glDeleteTextures(1,&depth);
        target=colour=depth=0;
    }
    bool prepare(){
        if(target)return true;
        bind=reinterpret_cast<PFNGLBINDFRAMEBUFFERPROC>(wglGetProcAddress("glBindFramebuffer"));
        blit=reinterpret_cast<PFNGLBLITFRAMEBUFFERPROC>(wglGetProcAddress("glBlitFramebuffer"));
        auto gen=reinterpret_cast<PFNGLGENFRAMEBUFFERSPROC>(wglGetProcAddress("glGenFramebuffers"));
        auto attach=reinterpret_cast<PFNGLFRAMEBUFFERTEXTURE2DPROC>(wglGetProcAddress("glFramebufferTexture2D"));
        auto status=reinterpret_cast<PFNGLCHECKFRAMEBUFFERSTATUSPROC>(wglGetProcAddress("glCheckFramebufferStatus"));
        if(!bind||!blit||!gen||!attach||!status)return false;
        gen(1,&target);bind(GL_FRAMEBUFFER,target);
        for(int i=0;i<2;i++){
            GLuint& tex=i?depth:colour;
            glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
            glTexImage2D(GL_TEXTURE_2D,0,i?GL_DEPTH24_STENCIL8:GL_RGBA8,3840,1080,0,
                         i?GL_DEPTH_STENCIL:GL_RGBA,i?GL_UNSIGNED_INT_24_8:GL_UNSIGNED_BYTE,nullptr);
            attach(GL_FRAMEBUFFER,i?GL_DEPTH_STENCIL_ATTACHMENT:GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
        }
        bool ok=status(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
        bind(GL_FRAMEBUFFER,0);glBindTexture(GL_TEXTURE_2D,0);
        if(!ok)release();
        return ok;
    }
    bool letterbox=false;
    void begin(){
        dualRendering=true;physicalW=width;physicalH=height;width=3840;height=1080;
        bind(GL_FRAMEBUFFER,target);
    }
    void finish(){
        dualRendering=false;width=physicalW;height=physicalH;
        bind(GL_DRAW_FRAMEBUFFER,0);
        glPushAttrib(GL_COLOR_BUFFER_BIT|GL_SCISSOR_BIT);
        glDisable(GL_SCISSOR_TEST);glColorMask(1,1,1,1);
        // Blits cover both visible monitors. The unused desktop gap is off-screen.
        if(letterbox){glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);}
        for(int i=0;i<2;i++){
            // Panorama follows physical left-to-right order. Race seats follow primary/secondary.
            const auto& r=panel[panoramicTitle&&!titleDrive()&&panel[1].left<panel[0].left?1-i:i];
            blit(1920*i,0,1920*(i+1),1080,r.left,height-r.bottom,r.right,height-r.top,GL_COLOR_BUFFER_BIT,GL_LINEAR);
        }
        glPopAttrib();bind(GL_FRAMEBUFFER,0);
    }
    bool pointer(LPARAM& lp){
        POINT p{short(LOWORD(lp)),short(HIWORD(lp))};
        for(int i=0;i<2;i++){
            auto r=panel[i];
            if(!PtInRect(&r,p))continue;
            int x=(p.x-r.left)*pauseSpan()/(r.right-r.left);
            int y=(p.y-r.top)*height/(r.bottom-r.top);
            lp=MAKELPARAM(x+i*pauseSpan(),y);return true;
        }
        return false;
    }
} dualFHD;
void updateWindowsDisplays(){
    const bool pairRace=race.party?cup.count==2&&!cup.replaying()&&!(cup.results&&cup.round==3):localPlayers==2;
    const bool title=race.phase==Phase::Title&&setupPage==SetupPage::Title&&!titlePitPreview;
    const bool want=dualRequested&&!windowed&&carPreview<0&&!podiumDemo&&
                    (title||(race.phase!=Phase::Title&&pairRace));
    static bool last=false;
    if(!displayChanged&&want==last)return;
    last=want;displayChanged=false;
    RECT base{0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN)},other{},area=base;
    if(want)EnumDisplayMonitors(nullptr,nullptr,DualFHD::findSecond,reinterpret_cast<LPARAM>(&other));
    bool paired=want&&!IsRectEmpty(&other)&&dualFHD.prepare();
    if(paired){
        UnionRect(&area,&base,&other);
        dualFHD.letterbox=false;
        for(int i=0;i<2;i++){
            RECT r=i?other:base;
            OffsetRect(&r,-area.left,-area.top);
            int w=r.right-r.left,h=r.bottom-r.top;
            int fitW=std::min(w,h*16/9),fitH=std::min(h,w*9/16);
            int x=r.left+(w-fitW)/2,y=r.top+(h-fitH)/2;
            dualFHD.letterbox|=fitW!=w||fitH!=h;
            dualFHD.panel[i]={x,y,x+fitW,y+fitH};
            if(secondsLimit>0)printf("DISPLAY P%d 1920x1080 -> %dx%d at %d,%d\n",i+1,fitW,fitH,x,y);
        }
    }
    if(!windowed&&(paired||dualDisplayActive||want!=paired)){
        if(SetWindowPos(window,nullptr,area.left,area.top,area.right-area.left,area.bottom,SWP_NOZORDER|SWP_NOACTIVATE))
            dualDisplayActive=paired;
    }
    if(!paired&&!dualDisplayActive&&dualFHD.target)dualFHD.release();
    if(secondsLimit>0)printf("DISPLAY dual=%d canvas=%dx%d\n",dualDisplayActive,width,height);
}
// DirectInput wheel and XInput pad share a single set of menu actions.
namespace controls {
constexpr WORD ok=XINPUT_GAMEPAD_A,cancel=XINPUT_GAMEPAD_B,alt=XINPUT_GAMEPAD_X,view=XINPUT_GAMEPAD_Y,
    start=XINPUT_GAMEPAD_START,back=XINPUT_GAMEPAD_BACK,left=XINPUT_GAMEPAD_DPAD_LEFT,right=XINPUT_GAMEPAD_DPAD_RIGHT,
    up=XINPUT_GAMEPAD_DPAD_UP,down=XINPUT_GAMEPAD_DPAD_DOWN,lb=XINPUT_GAMEPAD_LEFT_SHOULDER,rb=XINPUT_GAMEPAD_RIGHT_SHOULDER;
WORD wheelButtons(DWORD mask){
    WORD result=0;
    constexpr WORD buttons[]={alt,ok,cancel,view,rb,lb,XINPUT_GAMEPAD_LEFT_THUMB,XINPUT_GAMEPAD_RIGHT_THUMB,back,start};
    for(int j=0;j<10;j++)if(mask&(1u<<j))result|=buttons[j];
    if(mask&65536)result|=up;
    if(mask&131072)result|=right;
    if(mask&262144)result|=down;
    if(mask&524288)result|=left;
    return result;
}
WORD padMask(const XINPUT_GAMEPAD& pad,WORD prev){
    WORD b=pad.wButtons;
    auto axis=[&](int v,WORD pos,WORD neg){
        if(v>(prev&pos?12500:21000))b|=pos;
        if(v<-(prev&neg?12500:21000))b|=neg;
    };
    if(std::abs(int(pad.sThumbLX))>std::abs(int(pad.sThumbLY)))axis(pad.sThumbLX,right,left);
    else axis(pad.sThumbLY,up,down);
    return b;
}
int arrow(WORD b){return b&up?VK_UP:b&down?VK_DOWN:b&left?VK_LEFT:b&right?VK_RIGHT:0;}
void setupKey(int k){SendMessageW(window,WM_KEYDOWN,k,0);}
void dispatch(WORD b){
    if(!b)return;
    bool accept=b&(ok|start),reject=b&(cancel|back);
    int dir=arrow(b);
    if(wheels.visible){
        if(reject)setupKey(VK_ESCAPE);
        else if(wheels.editing>=0){if(accept)setupKey(VK_RETURN);}
        else if(b&start)setupKey(VK_F8);
        else if(b&alt)setupKey(VK_F7);
        else if(b&view)setupKey(wheelFocus?'W':'Q');
        else if(b&lb)setupKey('R');
        else if(b&rb)setupKey(localPlayers==1?'2':'1');
        else if(dir)wheelFocus=dir==VK_RIGHT||dir==VK_DOWN;
        else if(accept)setupKey(wheelFocus?VK_F6:VK_F5);
        return;
    }
    if(paused){
        if(reject)action(pauseSettings?VK_ESCAPE:'P');
        else if(b&view)setupKey(VK_F8);
        else if(accept)action(VK_RETURN);
        else if(dir)action(dir);
        return;
    }
    if(raceReplay.playing){if(b&view)action('C');else if(accept||reject)action(VK_RETURN);return;}
    if(race.phase!=Phase::Title){
        if(race.phase==Phase::Racing){
            if(b&(start|back))action('P');
            else if(b&alt)action('H');
        }else if(race.phase!=Phase::Countdown){
            if(accept)action(VK_RETURN);else if(reject)action(VK_ESCAPE);else if(b&alt)action('R');
        }
        return;
    }
    const bool home=setupPage==SetupPage::Title&&!titlePitPreview;
    if(reject){
        if(home&&titleMenu::tool<0){family::menu=false;titleSettingsFocus=false;}
        else action(VK_ESCAPE);
    }else if(accept)action(VK_RETURN);
    else if(home&&(b&alt))localPlayers=3-localPlayers;
    else if(home&&(b&view))setupKey(VK_F8);
    else if(home&&(b&lb))action('M');
    else if(home&&(b&rb))action('O');
    else if(setupPage==SetupPage::Options){
        if(b&alt)action(VK_TAB);
        else if(b&view)action('P');
        else if(b&(lb|rb))action(b&lb?'A':'D');
        else if(b&(XINPUT_GAMEPAD_LEFT_THUMB|XINPUT_GAMEPAD_RIGHT_THUMB))action('R');
        else if(dir)action(dir);
    }else if(setupPage==SetupPage::Soundtrack&&(b&(lb|rb)))action(b&lb?VK_PRIOR:VK_NEXT);
    else if(dir)action(dir);
    else if(b&(lb|rb))action(b&lb?VK_LEFT:VK_RIGHT);
}
void poll(){
    static WORD held[2]{};
    static double repeat[2]{};
    WORD combined=0;
    bool navigating=paused||wheels.visible||race.phase==Phase::Title;
    for(int i=0;i<2;i++){
        auto& w=wheels.slots[i];WORD pressed=wheelButtons(w.pressed),now=wheelButtons(w.previous);
        auto& prev=i?secondPadPrevious:padPrevious;
        if(getPad&&runTime>=retryPad[i]){
            XINPUT_STATE pad{};
            if(getPad(i,&pad)==ERROR_SUCCESS){
                WORD buttons=padMask(pad.Gamepad,prev);
                now|=buttons;pressed|=buttons&~prev;prev=buttons;
            }else{prev=0;retryPad[i]=runTime+1.;}
        }
        WORD arrows=now&(left|right|up|down);
        if(!navigating||!arrows||arrows!=held[i])repeat[i]=runTime+.42;
        else if(runTime>repeat[i]){pressed|=arrows;repeat[i]=runTime+.145;}
        held[i]=arrows;
        if(!navigating&&i>=localPlayers)continue;
        if(!navigating&&!demo&&race.phase==Phase::Racing&&!raceReplay.playing){
            if((pressed&(lb|rb))==lb||(pressed&(lb|rb))==rb)race.shift(i,pressed&rb?1:-1);
            if(pressed&view)cycleCamera(i);
        }
        if(navigating&&setupPage==SetupPage::Options&&!wheels.visible&&!paused&&race.phase==Phase::Title){

            if(pressed&(start|ok|cancel|back))combined|=pressed;
            else if((now&alt)&&(pressed&(left|right|up|down))){
                if(pressed&(left|right)){modelViewer.profile=(modelViewer.profile+(pressed&left?113:1))%114;modelViewer.replay();}
                else action(pressed&up?'=':'-');
            }else combined|=pressed;
        }else combined|=pressed;
    }
    dispatch(combined);
}
bool selfTest(){
    XINPUT_GAMEPAD pad{};pad.sThumbLX=24500;
    if(padMask(pad,0)!=right||wheelButtons(2)!=ok||wheelButtons(4)!=cancel||
       wheelButtons(512)!=start||wheelButtons(16)!=rb||wheelButtons(32)!=lb)return false;
    pad.sThumbLX=15500;
    if(padMask(pad,right)!=right||padMask(pad,0))return false;
    race.phase=Phase::Title;setupPage=SetupPage::Title;localPlayers=1;
    dispatch(wheelButtons(131072));dispatch(wheelButtons(2));
    if(setupPage!=SetupPage::Family)return false;
    dispatch(cancel);dispatch(alt);
    if(localPlayers!=2||setupPage!=SetupPage::Title)return false;
    dispatch(ok);if(setupPage!=SetupPage::Car)return false;
    dispatch(ok);dispatch(ok);if(setupPage!=SetupPage::Course)return false;
    dispatch(cancel);dispatch(cancel);dispatch(cancel);
    if(setupPage!=SetupPage::Title)return false;
    dispatch(down);dispatch(ok);dispatch(up);
    if(localPlayers!=1||titleMenu::tool!=-1)return false;
    dispatch(left);dispatch(ok);if(setupPage!=SetupPage::Settings)return false;
    dispatch(cancel);
    race.phase=Phase::Racing;dispatch(start);if(!paused)return false;
    dispatch(cancel);if(paused)return false;
    race.phase=Phase::Title;
    printf("Menu inputs OK: G923 buttons, stick, 2P selection, family, back, settings, pause\n");
    return true;
}
}


LRESULT CALLBACK procedure(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_DEVICECHANGE)wheels.rescan=true;
    if(msg==WM_KEYDOWN&&(wp==VK_F8||wheels.visible)){
        if(lp&(1L<<30))return 0;
        if(!wheels.visible){
            if(race.phase==Phase::Racing&&!paused)openPause();
            if(race.phase==Phase::Title||paused){wheels.visible=true;wheels.notice.clear();wheels.rescan=true;}
        }else{
            if(wheels.editing<0){
                if(wp==VK_LEFT||wp==VK_UP){wheelFocus=0;return 0;}
                if(wp==VK_RIGHT||wp==VK_DOWN){wheelFocus=1;return 0;}
                if(wp==VK_RETURN)wp=wheelFocus?VK_F6:VK_F5;
                if(wp==VK_F5||wp==VK_F6)wheelFocus=wp==VK_F6;
            }
            wheels.setup(int(wp),localPlayers,race.phase==Phase::Title&&setupPage==SetupPage::Title);
            if(!wheels.visible)for(int i=0;i<2;i++){
                normalManual[i]=wheels.slots[i].profile.manual;
                if(paused)race.manual[i]=normalManual[i];
            }
        }
        return 0;
    }

    if(msg==WM_DISPLAYCHANGE)displayChanged=true;
    if((msg==WM_KEYDOWN||msg==WM_SYSKEYDOWN)&&wp==VK_F10){
        if(!(lp&(1L<<30)))chooseDual(!dualRequested);
        return 0;
    }
    if(msg==WM_CLOSE){running=false;return 0;}
    if(msg==WM_SIZE){width=std::max(1,int(LOWORD(lp)));height=std::max(1,int(HIWORD(lp)));return 0;}
    if(msg==WM_ACTIVATEAPP){mouseInput={};focused=wp!=0;if(!focused){for(auto& slot:wheels.slots)slot.clear();if(settingsBgmDragging)saveUserSettings();settingsBgmDragging=false;modelViewer.dragging=false;std::fill(std::begin(keys),std::end(keys),false);padPrevious=secondPadPrevious=0;if(race.phase==Phase::Racing&&!paused)openPause();}return 0;}
    if((msg==WM_KEYDOWN||msg==WM_KEYUP)&&wp<256){
        int key=int(wp);if(key==VK_SHIFT)key=int(MapVirtualKeyW(UINT((lp>>16)&255),MAPVK_VSC_TO_VK_EX));
        if(key==VK_CONTROL)key=(lp&(1<<24))?VK_RCONTROL:VK_LCONTROL;
        if(msg==WM_KEYDOWN){if(!keys[key])action(key);keys[key]=true;}else keys[key]=false;return 0;
    }
    if(msg==WM_CAPTURECHANGED||msg==WM_CANCELMODE)mouseInput={};
    if(msg==WM_LBUTTONUP)mouseInput.gas=false;
    if(msg==WM_RBUTTONUP)mouseInput.brake=false;
    if(dualDisplayActive&&(msg==WM_LBUTTONDOWN||msg==WM_RBUTTONDOWN||msg==WM_MOUSEMOVE)&&!dualFHD.pointer(lp))return 0;
    if(wheels.visible){
        if(msg==WM_RBUTTONDOWN)SendMessageW(w,WM_KEYDOWN,VK_ESCAPE,0);
        if(msg==WM_LBUTTONDOWN){
            double x=(LOWORD(lp)%pauseSpan())*1280./pauseSpan(),y=HIWORD(lp)*720./std::max(1,height);
            int k=0;
            if(wheels.editing>=0){if(y>=580)k=x<488?VK_RETURN:VK_ESCAPE;}
            else if(y>=158&&y<=476){
                wheelFocus=x>=640;
                if(y>=396)k=(x-(wheelFocus?652:104)>185)?(wheelFocus?'W':'Q'):(wheelFocus?VK_F6:VK_F5);
            }else if(y>=485&&y<=542)k=x<370?VK_F7:x<650?'R':wheelFocus?'W':'Q';
            else if(y>=585&&y<=650)k=x<330?(localPlayers==1?'2':'1'):x<620?VK_RETURN:VK_F8;
            if(k)SendMessageW(w,WM_KEYDOWN,k,0);
        }
        if(msg>=WM_MOUSEFIRST&&msg<=WM_MOUSELAST)return 0;
    }
    if(mouseDriving&&focused&&!paused&&(race.phase==Phase::Racing||race.phase==Phase::Countdown)&&!raceReplay.playing){
        if(msg==WM_MBUTTONDOWN){action('P');return 0;}
        if(msg==WM_LBUTTONDOWN||msg==WM_RBUTTONDOWN||msg==WM_MOUSEMOVE){
            int px=short(LOWORD(lp));
            int span=dualDisplayActive?pauseSpan():localPlayers==2&&splitLayout==SplitLayout::SideBySide?width/2:width;
            if(msg==WM_LBUTTONDOWN)mouseInput.gas=true;
            if(msg==WM_RBUTTONDOWN)mouseInput.brake=true;
            if(msg!=WM_MOUSEMOVE)SetCapture(w);
            mouseInput.steer=clamp((.5-px/double(std::max(1,span)))*2.8,-1.,1.);
            return 0;
        }
        if((msg==WM_LBUTTONUP||msg==WM_RBUTTONUP)&&!mouseInput.gas&&!mouseInput.brake)ReleaseCapture();
    }
    if(msg==WM_RBUTTONDOWN){
        if(paused)action(pauseSettings?VK_ESCAPE:'P');
        else if(race.phase==Phase::Racing)action('P');
        else if(race.phase!=Phase::Countdown)action(VK_ESCAPE);
        return 0;
    }
    if(msg==WM_MBUTTONDOWN){if(race.phase==Phase::Racing&&!paused)cycleCamera();return 0;}
    if(msg==WM_LBUTTONDOWN){int x=int(short(LOWORD(lp))),y=int(short(HIWORD(lp)));if(viewerPointerDown(x,y))SetCapture(w);else clickAt(x,y);return 0;}
    if(msg==WM_MOUSEMOVE){
        if(race.phase==Phase::Title&&setupPage==SetupPage::Title&&!titlePitPreview&&!wheels.visible&&!titleDrive()){
            int px=short(LOWORD(lp)),py=short(HIWORD(lp));
            double x=dualDisplayActive?(px%pauseSpan())*1280./pauseSpan():(px-viewX)*1280./std::max(1,viewWidth);
            double y=dualDisplayActive?py*720./std::max(1,height):(py-height+viewY+viewHeight)*720./std::max(1,viewHeight);
            int item=titleMenu::hit(x,y);
            if(y>659&&titleMenu::footer(x)>=0){
                if(titleMenu::tool!=titleMenu::footer(x))titleMenu::exiting=false;
                titleMenu::tool=titleMenu::footer(x);
            }
            if(item>=0){titleMenu::tool=-1;titleMenu::exiting=false;family::menu=item==1;titleSettingsFocus=item==2;}
        }
        viewerPointerMove(int(short(LOWORD(lp))),int(short(HIWORD(lp))));return 0;}
    if(msg==WM_LBUTTONUP){if(settingsBgmDragging)saveUserSettings();settingsBgmDragging=false;modelViewer.dragging=false;ReleaseCapture();return 0;}
    if(msg==WM_MOUSEWHEEL&&race.phase==Phase::Racing&&!paused){if(race.manual[0])race.shift(0,short(HIWORD(wp))>0?1:-1);else cycleCamera();return 0;}
    if(msg==WM_MOUSEWHEEL){viewerScroll(double(short(HIWORD(wp)))/120);return 0;}
    return DefWindowProcW(w,msg,wp,lp);
}
std::array<KeyboardSteering,2> keyboardSteering;
// Zero dt is a raw input query for diagnostics; the fixed simulation supplies dt.
Input readInput(int player=0,double keyboardDt=0){
    if(!focused||paused)return{};
    auto& wheel=wheels.slots[player];
    // Keyboard and pad can take over without unplugging the wheel.
    // +Z forward, +Y up is right-handed: positive yaw is screen-left.
    Input in;
    if(localPlayers==1)in={double(keys[VK_LEFT]||keys['A'])-double(keys[VK_RIGHT]||keys['D']),double(keys[VK_UP]||keys['W']),double(keys[VK_DOWN]||keys['S'])};
    else if(player==0)in={double(keys['A'])-double(keys['D']),double(keys['W']),double(keys['S'])};
    else in={double(keys[VK_LEFT])-double(keys[VK_RIGHT]),double(keys[VK_UP]),double(keys[VK_DOWN])};
    if(player==0&&mouseDriving&&(mouseInput.gas||mouseInput.brake||std::abs(mouseInput.steer)>.04)){
        if(!in.steer)in.steer=mouseInput.steer;
        if(mouseInput.brake){in.brake=1;in.gas=0;}else if(mouseInput.gas)in.gas=1;
    }
    if(keyboardDt>0)in.steer=keyboardSteering[player].tick(in.steer,keyboardDt);
    XINPUT_STATE pad{};if(getPad&&runTime>=retryPad[player]&&getPad(DWORD(player),&pad)==ERROR_SUCCESS){
        auto&p=pad.Gamepad;double axis=p.sThumbLX/32767.0;if(!in.steer&&std::abs(axis)>.15)in.steer=-clamp((axis-std::copysign(.15,axis))/.85,-1,1);
        in.gas=std::max(in.gas,p.bRightTrigger/255.0);in.brake=std::max(in.brake,p.bLeftTrigger/255.0);
    }
    if(wheel.online&&wheel.armed&&in.gas==0&&in.brake==0&&!in.steer)return wheel.input;
    return in;
}
// Historical entry-point name retained for isolated tests. Only user-recorded
// gear audio is scheduled; the retired ROM PCM bank is never loaded or played.
void updateVRSoundEvents(){
    for(int player=0;player<localPlayers;player++)if(originalGearAudio.loaded){
        bool enabled=focused&&!paused&&(race.phase==Phase::Racing||race.phase==Phase::Finished)&&race.cars[player].vrReady;
        originalGearAudio.observeGear(player,race.cars[player].vrState.gear,enabled);
    }
}
void tickTitlePresentation(double dt){
    race.practice=false;
    if(!titleActive||!dualDisplayActive||titlePitPreview)titleDriveRemaining=0.;
    if(titleDriveRemaining>0.){
        titleDriveRemaining=std::max(0.,titleDriveRemaining-dt);
        if(titleDriveRemaining>0.)return;
        titleCameraSerial=-1;
        if(secondsLimit>0)printf("TITLE panorama resumed\n");
    }
    if(!titleActive){titleActive=true;titleElapsed=0;titleFirstCourse=race.track.kind;titleStage=-1;titleCameraSerial=-1;}
    double stageBase=std::floor(titleElapsed/46.)*46.+24.;
    const double previous=titleElapsed;
    titleElapsed=stageBase+pitMotionTime(pitElapsedTime(titleElapsed-stageBase)+dt);if(titlePitPreview&&titleElapsed>=46)titleElapsed=24+std::fmod(titleElapsed-24,22.);
    auto shot=titleShot(titleElapsed,titleFirstCourse);
    if(dualDisplayActive&&!titlePitPreview&&shot.shot==2&&titleShot(previous,titleFirstCourse).shot==1){
        titleDriveRemaining=8.;
        if(secondsLimit>0)printf("TITLE dual driving demo\n");
        return;
    }
    if(shot.stage!=titleStage){
        titleStage=shot.stage;
        if(race.track.kind!=shot.course){race.track=Track(shot.course);std::copy(carChoices.begin(),carChoices.end(),race.carChoices.begin());race.reset(lapChoice,localPlayers);race.phase=Phase::Title;for(auto&car:race.cars)car.speed=65;clearRaceEffects();cameraReady=secondCameraReady=false;
        if(context)buildCourse();
        }
        if(context&&titlePitNeedsAlternateCourse()&&!titlePitCourseList)buildCourse(true);
        titleCameraSerial=-1;
        std::printf("APEX_TITLE_STAGE stage=%d course=%d selectedCourse=%d\n",shot.stage,shot.course,courseChoice);std::fflush(stdout);
    }
    int serial=shot.stage*6+shot.shot;
    if(serial!=titleCameraSerial){
        titleCameraSerial=serial;const auto&car=race.cars[shot.car];double along=car.s+65;titleRoadside=race.track.position(along,race.track.widthAt(along)/2+3)+Vec{0,4.5,0};
        std::printf("APEX_TITLE_SHOT course=%d shot=%d car=%d\n",shot.course,shot.shot,shot.car);std::fflush(stdout);
    }
}
void playChassisScrape(double strength){
    if(originalScrapeAudio.loaded)originalScrapeAudio.trigger(strength);else chassisScrapeSynth.trigger(strength);
}
void updateChassisScrape(){
    for(int p=0;p<localPlayers;p++){
        const auto&c=race.cars[p];const auto&before=previousCars[p];
        bool enabled=race.phase==Phase::Racing&&!livePit.active&&!race.driverDone(p)&&c.crashHeight<.01&&c.vrState.crashRemaining<=0;
        double clearance=1;
        if(enabled&&c.crestLift<=.025&&c.speed>=8){
            auto contact=grounded(c);auto road=race.track.at(c.s);Car display=c;if(contact.raised)display.roughness=0;
            // Sample the belly, excluding the tyres. Use the same rigid pose and
            // authored raised-earth support as the rendered chassis.
            for(double x:{-.6,0.,.6})for(double z:{-1.5,0.,1.5}){
                Vec q=GroundContact::rotate({x,.10,z},0,c.pitch,0);
                q=GroundContact::rotate(q,0,0,c.roll);
                q=contact.position+GroundContact::rotate(q,contact.yaw,contact.pitch,contact.bank);
                q.y+=roadBump(display);
                double dx=q.x-road.p.x,dz=q.z-road.p.z;
                double ds=dx*std::sin(road.yaw)+dz*std::cos(road.yaw),dd=dx*std::cos(road.yaw)-dz*std::sin(road.yaw);
                double floor=race.track.position(c.s+ds,dd).y;
                if(race.track.kind==0&&groundSurfaces[0].beginnerRoadsideSupport)floor=GroundContact::roadsideHeight(race.track,c,q,groundSurfaces[0]);
                else if(race.track.kind==0||race.track.kind==2){Vec probe=q;probe.y=floor;floor=groundSurfaces[race.track.kind].raisedHeight(probe);}
                clearance=std::min(clearance,q.y-floor);
            }
        }
        playChassisScrape(chassisScrapeContacts[p].tick(enabled,before.crestLift,c.crestLift,before.crestVelocity,c.speed,clearance,1./120));
    }
}
void confirmedImpact(const Impact&hit){
    if(hit.wall)vehicleParticles.wallSparks(hit);
    else vehicleParticles.carContactEffects(hit);
            for(int p=0;p<localPlayers;p++)if(hit.a==p||hit.b==p){if(!hit.tyreOnly)cameraJolt[p]=std::max(cameraJolt[p],hit.strength);collisionFeedback[p].contact(hit.strength,hit.feedbackGain);if(impactPreview)std::printf("APEX_COLLISION_FEEDBACK player=%d strength=%.3f level=%.3f duration=%.3f\n",p,hit.strength,collisionFeedback[p].level(),collisionFeedback[p].remaining);}
            double distance=length(hit.position-race.track.position(race.cars[0].s,race.cars[0].d));
            if((hit.a>=0&&hit.a<localPlayers)||(hit.b>=0&&hit.b<localPlayers)){if(originalImpactAudio.loaded)originalImpactAudio.trigger(hit.strength);else impactSynth.trigger(hit.strength);}
            else if(distance<30){double strength=hit.strength*.35*(1-distance/30);if(originalImpactAudio.loaded)originalImpactAudio.trigger(strength);else impactSynth.trigger(strength);}
}


std::function<bool()> linkedSimulationStep;
bool linkedRace=false;
void updateWheelContacts(){
    const int seats=race.party?std::min(2,cup.count):localPlayers;
    for(int p=0;p<2;p++){
        if(p<seats&&race.phase==Phase::Racing&&!race.driverDone(p))wheelContact[p].step(p);
        else wheelContact[p]={};
    }
}
void simulationStep(){
    if(podiumDemo)return;
    if(race.party){
        if(!paused&&focused){
            previousCars=race.cars;interpolationReady=true;cup.tick(race);updateWheelContacts();
            if(cup.results){engineThrottle=0;interpolationReady=false;return;}
            engineThrottle=race.cars[0].throttle;parkRideTime+=1./120;
            updateVRSoundEvents();
        }
        return;
    }
    if(linkedSimulationStep&&linkedSimulationStep())return;
    if(raceReplay.playing){
        if(!paused&&(focused||demo)){
            if(!raceReplay.tick(1./120,race.cars,livePit.active,livePit.elapsed,livePit.approach)){returnReplayTitle();return;}
            previousCars=race.cars;interpolationReady=false;engineThrottle=race.cars[0].throttle;race.impactCount=0;parkRideTime=raceReplay.parkStart+std::min(raceReplay.playhead,raceReplay.duration());
            vrGroundFX.tick(race.track,race.cars,1./120,true,&groundSurfaces[race.track.kind],localPlayers);tickVehicleParticles(1./120,true);tickTireSmoke(1./120,true);
        }return;
    }
    if(race.phase==Phase::Title&&(raceReplay.armed||raceReplay.ready))raceReplay.reset();
    if(!linkedRace&&!paused&&(focused||demo)&&race.phase==Phase::Finished&&localPlayers==1&&raceReplay.wait(1./120,backgroundMusic.currentScene==int(MusicScene::Finish)&&backgroundMusic.goalRemaining==0)){
        clearRaceEffects();livePit.reset();cameraReady=false;return;
    }
    if(paused||!focused||demo||race.phase!=Phase::Racing||livePit.active)for(auto&steer:keyboardSteering)steer.reset();
    if(race.phase!=Phase::Racing)livePit.reset();
    if(!paused&&(focused||demo))parkRideTime+=1./120;
    for(int p=0;p<2;p++)if((paused||(!focused&&!demo)||race.phase!=Phase::Racing||p>=localPlayers||race.driverDone(p))&&(collisionFeedback[p].remaining>0||collisionFeedback[p].wasCrashing))collisionFeedback[p].clear();
    if(race.phase!=Phase::Title||setupPage!=SetupPage::Title){titleActive=false;titlePitPreview=false;}
    if(race.phase==Phase::Title&&setupPage==SetupPage::Title)tickTitlePresentation(1./120);
    if(race.phase==Phase::Title&&setupPage==SetupPage::Options){if(focused)modelViewer.tick(1./120);return;}
    if(race.phase==Phase::Title){previousCars=race.cars;interpolationReady=true;race.tickAttract(1.0/120);}
    else if(!paused&&(focused||demo)){
        if(surfacePreview>=0&&!surfaceDrivePreview){race.cars[0].s=surfacePreviewS;race.cars[0].d=surfacePreviewD;race.cars[0].speed=48;race.cars[0].heading=race.cars[0].slip=0;}
        Input input=demo?race.ai(0):readInput(0,1./120),second=localPlayers==2?(demo?race.ai(1):readInput(1,1./120)):Input{};
        if(oversteerPreview)input={1,1,0};
        if(brakeSmokePreview)input={0,0,1};
        if(exhaustPreview||wallPreview||offroadPreview||surfacePreview>=0)input={0,1,0};
        if(!familyGP.live&&race.phase==Phase::Racing&&!livePit.active&&livePit.enter(race.track,race.cars[0])){std::printf("APEX_LIVE_PIT_ENTER s=%.3f d=%.3f kind=%d\n",race.cars[0].s,race.cars[0].d,race.cars[0].kind);std::fflush(stdout);}
        if(livePit.active)input={};
        if(familyGP.live){
            if(!livePit.active)family::brake(0,input);
            if(localPlayers==2)family::brake(1,second);
        }else if(normalDriving&&!demo&&!race.party){
            if(!livePit.active)race.assistNormal(0,input);
            if(localPlayers==2)race.assistNormal(1,second);
        }
        previousCars=race.cars;interpolationReady=true;engineThrottle=input.gas;secondEngineThrottle=second.gas;race.tick(input,1.0/120,second);if(familyGP.live){family::step();if(!familyGP.live)return;}updateWheelContacts();updateChassisScrape();if(livePit.active){livePit.tick(race.track,race.cars[0],1.0/120);engineThrottle=race.cars[0].throttle;if(!livePit.active){std::printf("APEX_LIVE_PIT_RELEASE s=%.3f d=%.3f completed=%d\n",race.cars[0].s,race.cars[0].d,livePit.completed);std::fflush(stdout);}}for(int p=0;p<localPlayers;p++)collisionFeedback[p].tick(1.0/120,race.cars[p].vrState.crashRemaining>0);if(race.drivers[0].finished)engineThrottle=race.cars[0].throttle;if(localPlayers==2&&race.drivers[1].finished)secondEngineThrottle=race.cars[1].throttle;updateVRSoundEvents();
        if(localPlayers==1&&raceReplay.armed&&(race.phase==Phase::Racing||race.phase==Phase::Finished)){if(raceReplay.frames.empty())raceReplay.parkStart=parkRideTime;raceReplay.record(race.cars,1./120,race.drivers[0].finished,livePit.active,livePit.elapsed,livePit.approach);}
        if(race.phase==Phase::Racing||race.phase==Phase::Finished)raceTiming.tick(race.cars,race.clock);
        vrGroundFX.tick(race.track,race.cars,1.0/120,race.phase==Phase::Racing,&groundSurfaces[race.track.kind],localPlayers);tickVehicleParticles(1.0/120,race.phase==Phase::Racing);tickTireSmoke(1./120,race.phase==Phase::Racing);
        for(size_t i=0;i<race.impactCount;i++)confirmedImpact(race.impacts[i]);
    }
}
// Original user engine/tire samples; other surface/effect sounds remain separate.


MusicScene sceneMusic(){
    if(race.phase==Phase::Title)return setupPage==SetupPage::Title?MusicScene::Title:MusicScene::Selection;
    if(race.phase==Phase::Finished)return MusicScene::Finish;
    if(race.phase==Phase::GameOver)return MusicScene::GameOver;
    return MusicScene::Race; // Fixed continuous music for the current course.
}
// Interleaved signed 16-bit stereo. count is the number of scalar samples.
void renderAudio(short*samples,size_t count){
    if(backgroundMusic.soundtrackActive){
      for(size_t i=0;i+1<count;i+=2){auto v=backgroundMusic.sampleSoundtrack(focused&&!paused);samples[i]=audioPCM(v[0]*bgmMixGain());samples[i+1]=audioPCM(v[1]*bgmMixGain());}if(count&1)samples[count-1]=0;return;
    }
    struct Target {double left=0,right=0,pitch=0,weight=0,air=0;};std::array<Target,16> targets{};
    bool engineRunning=!(race.party&&cup.results)&&(race.phase==Phase::Racing||race.phase==Phase::Finished||race.phase==Phase::Countdown);
    bool audible=focused&&!paused;bool musicAudible=audible;if(musicAudible){auto scene=sceneMusic();if(scene==MusicScene::Race)backgroundMusic.configureCourse(race.track.kind);if(backgroundMusic.currentScene!=int(scene)){std::printf("APEX_BGM_SCENE scene=%d track=%d\n",int(scene),musicTrackForScene(scene));std::fflush(stdout);}backgroundMusic.selectScene(scene);}
    if(race.party&&cup.results){
        // Keep the music track running without synthesizing any vehicle voices.
        for(size_t i=0;i+1<count;i+=2){
            auto v=backgroundMusic.sample(musicAudible);
            samples[i]=audioPCM(v[0]*bgmMixGain());samples[i+1]=audioPCM(v[1]*bgmMixGain());
        }
        if(count&1)samples[count-1]=0;
        return;
    }
    if(!race.practice&&race.phase==Phase::Racing&&race.lap()==race.laps&&musicLap<race.laps){
        backgroundMusic.finalLap();std::printf("APEX_BGM_FINAL_LAP lap=%d\n",race.lap());
    }else if(race.phase==Phase::Racing&&race.creditedChecks>musicCreditedChecks){
        backgroundMusic.checkpoint();std::printf("APEX_BGM_CHECKPOINT count=%d\n",race.creditedChecks);std::fflush(stdout);
    }
    musicCreditedChecks=race.creditedChecks;musicLap=race.lap();
    raceVoiceAudio.observe(race.phase==Phase::Racing&&!race.practice&&!demo&&!raceReplay.playing,race.creditedChecks,race.lap(),race.laps,audible&&volume>0);
    bool service=false;double serviceTime=0;int pitKind=race.cars[0].kind;
    if(!raceReplay.playing){
        if(race.phase==Phase::Racing&&!demo&&livePit.active&&!livePit.approaching()){service=true;serviceTime=livePit.serviceTime();}
        else if(race.phase==Phase::Title&&setupPage==SetupPage::Title){auto shot=titleShot(titleElapsed,titleFirstCourse);if(shot.shot==4){service=true;serviceTime=shot.local;pitKind=titlePitPreview?pitPreviewKind:(shot.stage%2?2:0);}}
    }
    pitServiceAudio.observe(service,serviceTime,int(modelMesh(pitKind).pivots.size()),audible&&volume>0);
    auto result=resultStage(race.phase,race.drivers[0].rank,race.drivers[0].rank<=3?podiumResultElapsed(race.drivers[0].runoutTime):race.drivers[0].runoutTime);
    bool ceremony=localPlayers==1&&!raceReplay.playing&&(podiumDemo||result==ResultStage::Podium||(raceReplay.ready&&race.drivers[0].rank<=3&&result==ResultStage::GameOver));
    double ceremonyTime=podiumDemo?std::fmod(std::max(0.,runTime-podiumDemoStarted),podiumDuration()+2):std::max(0.,race.drivers[0].runoutTime-8);
    podiumAudio.observe(ceremony,ceremonyTime);
    int startCue=countdownAudio.observe(!race.rollingStart()&&race.phase==Phase::Countdown,!race.rollingStart()&&race.phase==Phase::Racing,race.countdown,audible);
    if(startCue>=0){std::printf("APEX_START_CUE cue=%d\n",startCue);std::fflush(stdout);}
    startGridAudio.tick(audible&&race.phase==Phase::Countdown,count/2./22050.);
    double gain=audible&&engineRunning?volume*.32/localPlayers:0;
    // Party keeps localPlayers at one for the legacy listener and two-slot effects.
    const int enginePlayers=race.party?cup.count:localPlayers;
    const bool columns=race.party?(cup.count>2||cup.mode!=PartyGP::Classic):splitLayout==SplitLayout::SideBySide;
    const double engineGain=audible&&engineRunning?volume*.32*26000:0;
    double hz[4]={};
    std::array<double,4> throttle{engineThrottle,secondEngineThrottle};
    if(race.party)for(int p=0;p<enginePlayers;p++)
        throttle[p]=race.phase==Phase::Countdown?cup.controls[p].gas:race.cars[p].throttle;
    prestartEngineAudio.tick(race.phase==Phase::Countdown,race.phase==Phase::Racing,audible,throttle,count/2./22050.);
    double playerRPM[4]={};
    for(int p=0;p<enginePlayers;p++){const auto&car=race.cars[p];double actual=car.vrReady?clamp(double(car.vrState.displayRPM),800,18000):EngineVoice::firingFrequency(car.speed,throttle[p])*15;playerRPM[p]=prestartEngineAudio.selectedRPM(p,actual);hz[p]=playerRPM[p]/15.;}
    // Share positions only within this audio block. Driver and listener counts
    // differ in Party, and a timed run has no other entries in the parked slots.
    if(engineRunning){
        struct AudioPose {Vec position,velocity;double yaw;};
        std::array<AudioPose,16> poses{};
        const int field=std::min(int(poses.size()),race.fieldSize());
        for(int i=0;i<field;i++){
            const auto&car=race.cars[i];
            const auto road=race.track.at(car.s);
            const double yaw=road.yaw+car.heading;
            poses[i]={Track::positionAt(road,car.d),{std::sin(yaw)*car.speed,0,std::cos(yaw)*car.speed},yaw};
        }
        for(int p=0;p<localPlayers&&p<field;p++){
            const auto&listener=poses[p];
            std::array<std::pair<double,int>,16> nearby{};
            int n=0;
            for(int i=enginePlayers;i<field;i++){
                const auto relative=poses[i].position-listener.position;
                const double d=length(relative);
                if(d<105)nearby[n++]={d,i};
                if(audible)originalPassbyAudio.observe(p,i,relative,poses[i].velocity-listener.velocity,listener.yaw,1./localPlayers);
            }
            std::sort(nearby.begin(),nearby.begin()+n);
            for(int k=0;k<std::min(n,startGridAudio.sourceLimit());k++){
                const int i=nearby[k].second;
                auto spatial=startGridAudio.spatial(poses[i].position-listener.position,poses[i].velocity-listener.velocity,listener.yaw,k);
                auto&t=targets[i];double w=spatial.left+spatial.right;t.left+=spatial.left/localPlayers;t.right+=spatial.right/localPlayers;t.pitch+=spatial.pitch*w;t.weight+=w;t.air+=spatial.air/localPlayers;
            }
        }
    }
    if(!audible||!engineRunning)originalPassbyAudio.clear();
    for(auto&t:targets)t.pitch=t.weight>0?t.pitch/t.weight:1;
    if(originalEngineAudio.loaded){
        for(int p=0;p<enginePlayers;p++){
            const auto& car=race.cars[p];
            const bool racing=race.phase==Phase::Racing&&!raceReplay.playing&&!race.driverDone(p)
                &&!car.reversing&&!(p==0&&livePit.active)&&!onPitApproach(car);
            const double highSpeedBlend=racing?highSpeedEffectStrength(car.speed):0.;
            if(!audible||!engineRunning)originalEngineAudio.voices[p].response={};
            originalEngineAudio.configurePlayer(p,playerRPM[p],throttle[p],car.kind,highSpeedBlend,
                                                audible&&racing&&car.vrReady?car.vrState.gear:-1);
        }
        for(int i=enginePlayers;i<16;i++){auto&car=race.cars[i];double drivingGas=clamp(car.throttle,.4,1.),gas=startGridAudio.throttle(i,drivingGas);double rpm=startGridAudio.rpm(i,car.kind,EngineVoice::firingFrequency(car.speed,drivingGas)*15);originalEngineAudio.configure(i,rpm,gas,targets[i].pitch,car.kind);}
    }
    for(int p=0;p<localPlayers;p++){
        const auto&car=race.cars[p];const auto&state=car.vrState;
        double level=
            (car.roughness<=.25?clamp((std::abs(car.slip)-.08)/.45,0,1)*clamp(std::abs(car.speed)/25.,0,1):0);
        bool activeSpin=car.vrReady&&state.spinPhase!=0;
        originalSpinAudio.observeSpin(p,activeSpin,audible&&engineRunning);
        originalTireAudio.configure(p,engineRunning&&!(activeSpin&&originalSpinAudio.loaded)?level:0);
    }
    double soilFraction[2]={},grassFraction[2]={};
    for(int p=0;p<localPlayers;p++){
        const auto&car=race.cars[p];double curb=0;
        if(engineRunning&&(originalGravelAudio.loaded||originalGrassAudio.loaded||originalCurbAudio.loaded)){
            if(originalCurbAudio.loaded){
                auto hit=curbContacts[race.track.kind].contacts(race.track,car,[&](double s,double d){return titlePitAuthored(race.track)&&d*titlePitOffset(race.track)>0&&titlePitRoadOpening(race.track,s);},forceProceduralScene,&groundSurfaces[race.track.kind]);
                if(originalGravelAudio.loaded)soilFraction[p]=hit.soil;
                if(originalGrassAudio.loaded)grassFraction[p]=hit.grass;
                if(race.phase==Phase::Racing||race.phase==Phase::Finished)curb=hit.curb;
            }else{
                auto hit=surfaceAudioContacts(race.track,car,groundSurfaces[race.track.kind]);
                if(originalGravelAudio.loaded)soilFraction[p]=hit.soil;
                if(originalGrassAudio.loaded)grassFraction[p]=hit.grass;
            }
        }
        originalGravelAudio.configure(p,soilFraction[p],car.speed);
        originalGrassAudio.configure(p,grassFraction[p],car.speed);
        originalCurbAudio.configure(p,curb,car.speed);
    }
    bool coasterAudible=audible&&engineRunning&&race.track.kind==0&&coasterRide.ready()&&!forceProceduralScene;
    double coasterLeft=0,coasterRight=0,coasterExcitement=0;
    if(coasterAudible){auto train=coasterRide.pose(parkRideTime,1);coasterExcitement=clamp(-train.forward.y*2.5,0,1)*clamp(train.speed/15.,0,1);
        for(int player=0;player<localPlayers;player++){const auto&listener=race.cars[player];auto p=race.track.position(listener.s,listener.d);double yaw=race.track.at(listener.s).yaw+listener.heading+listener.slip;auto spatial=CoasterCrowdAudio::spatial(train.position+train.up*1.5-p,yaw);coasterLeft+=spatial[0]/localPlayers;coasterRight+=spatial[1]/localPlayers;}
    }
    coasterCrowdAudio.target(coasterExcitement,coasterLeft,coasterRight);

    for(size_t sampleIndex=0;sampleIndex+1<count;sampleIndex+=2){
        audioNoise=audioNoise*1664525u+1013904223u;double white=double(audioNoise>>8)/8388607.5-1;audioFilteredNoise+=.2*(white-audioFilteredNoise);
        apex::PlayerEngineMix motors;
        double effects=0,skid=0,gravel=0;
        for(int p=0;p<enginePlayers;p++){
            auto&car=race.cars[p];double speed=car.speed;
            double motor=0;
            if(originalEngineAudio.loaded){
                if(audible&&engineRunning)motor=originalEngineAudio.samplePlayer(p)*2.55;
                else originalEngineAudio.sample(p);
            }
            else motor=audioVoices[p].sample(hz[p],throttle[p],speed,audioFilteredNoise)*1.7;
            motors.add(motor,p,enginePlayers,columns);
        }
        for(int p=0;p<localPlayers;p++){
            const auto&car=race.cars[p];double speed=car.speed;
            effects+=originalGravelAudio.sample(p,audible&&engineRunning)*OriginalGravelAudio::mixGain;
            effects+=originalGrassAudio.sample(p,audible&&engineRunning)*OriginalGrassAudio::mixGain;
            effects+=originalCurbAudio.sample(p,audible&&engineRunning)*OriginalCurbAudio::mixGain;
            effects+=originalTireAudio.sample(p,audible&&engineRunning)*1.25;
            effects+=originalSpinAudio.sample(p,audible&&engineRunning)*1.6;
            if(!car.reversing)skid=std::max(skid,clamp((std::abs(car.slip)-.08)/.45,0,1)*clamp(speed/25,0,1));
            if(!(originalGravelAudio.loaded&&originalGrassAudio.loaded))gravel=std::max(gravel,car.roughness*(1-soilFraction[p]-grassFraction[p])*clamp(speed/20,0,1));
        }
        double trafficLeft=0,trafficRight=0;
        for(int i=enginePlayers;i<16;i++){
            auto&state=trafficAudioState[i];const auto&t=targets[i];state[0]+=(t.left-state[0])*.003;state[1]+=(t.right-state[1])*.003;
            if(state[0]+state[1]<.00001)continue;
            auto&car=race.cars[i];double gas=clamp(car.throttle,.4,1.);
            double engine=originalEngineAudio.loaded?originalEngineAudio.sample(i)*1.55:audioVoices[i].sample(EngineVoice::firingFrequency(car.speed,gas)*t.pitch,gas,car.speed,audioFilteredNoise)*1.15;
            double air=originalPassbyAudio.loaded?0:audioFilteredNoise*(.05+t.air*.30);trafficLeft+=(engine+air)*state[0];trafficRight+=(engine+air)*state[1];
        }
        bool scrapeAudible=audible&&engineRunning;
        double chassisScrape=(originalScrapeAudio.loaded?originalScrapeAudio.sample(scrapeAudible):scrapeAudible?chassisScrapeSynth.sample():0)*volume*11000;
        bool impactAudible=audible&&race.phase!=Phase::Title&&race.phase!=Phase::Countdown;
        double impact=(originalImpactAudio.loaded?originalImpactAudio.sample(impactAudible):impactSynth.sample())*volume*17000;if(!impactAudible)impact=0;
        audioSkidPhase+=(1350+250*std::sin(runTime*9))/22050;audioSkidPhase-=std::floor(audioSkidPhase);
        double squeal=(originalTireAudio.loaded?0:skid)*(.28*std::sin(audioSkidPhase*2*apex::pi)+audioFilteredNoise*.45)+gravel*audioFilteredNoise*.55;
        double gearCue=originalGearAudio.sample(audible&&engineRunning)*volume*12000;
        double announcer=raceVoiceAudio.sample(audible&&volume>0)*volume*22000;
        auto pitSound=pitServiceAudio.sample(audible&&volume>0);
        double centre=volume*(pitSound[0]*16000+pitSound[1]*22000)+announcer+gearCue+gain*26000*(effects+squeal)+impact+chassisScrape+countdownAudio.sample(audible)*volume*(countdownAudio.loaded?22000*RaceVoiceAudio::checkpointGain:20000);
        double trafficGain=audible&&engineRunning?volume*11000*startGridAudio.gain(countdownAudio.duck):0;
        auto celebration=podiumAudio.sample(audible&&volume>0);
        auto music=backgroundMusic.sample(musicAudible);
        auto crowd=coasterCrowdAudio.sample(coasterAudible);double crowdGain=coasterAudible?volume*11000:0;
        auto passby=originalPassbyAudio.sample();double passbyGain=volume*14000;
        samples[sampleIndex]=audioPCM(centre+engineGain*motors.left+passby[0]*passbyGain+trafficLeft*trafficGain+music[0]*bgmMixGain()*std::min({raceVoiceAudio.musicGain(),pitServiceAudio.musicGain(),podiumAudio.musicGain(),volume>0?countdownAudio.musicGain():1.})+crowd[0]*crowdGain+celebration[0]*volume*30000);samples[sampleIndex+1]=audioPCM(centre+engineGain*motors.right+passby[1]*passbyGain+trafficRight*trafficGain+music[1]*bgmMixGain()*std::min({raceVoiceAudio.musicGain(),pitServiceAudio.musicGain(),podiumAudio.musicGain(),volume>0?countdownAudio.musicGain():1.})+crowd[1]*crowdGain+celebration[1]*volume*30000);
    }
    if(count&1)samples[count-1]=0;
}

// The mixer reads live race state, so service it on the game thread.
struct Sound {
    static constexpr int slots=10;
    HWAVEOUT out=nullptr;
    WAVEHDR header[slots]{};
    std::array<std::array<short,512>,slots> data{};
    int head=0,queued=0,blocks=0,drains=0,errors=0;
    bool ready=false;
    void open(){
        WAVEFORMATEX fmt{WAVE_FORMAT_PCM,2,22050,88200,4,16,0};
        if(waveOutOpen(&out,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){
            out=nullptr; ++errors;return;
        }
        for(int i=0;i<slots;i++){
            auto& h=header[i];
            h.lpData=reinterpret_cast<LPSTR>(data[i].data());
            h.dwBufferLength=DWORD(data[i].size()*sizeof(short));
            if(waveOutPrepareHeader(out,&h,sizeof(h))!=MMSYSERR_NOERROR){++errors;return;}
        }
        ready=true;
        audioPump=[this]{tick();};
    }
    void tick(){
        if(!ready)return;
        while(queued&&(header[head].dwFlags&WHDR_DONE)){
            head=(head+1)%slots;
            --queued;
        }
        const bool prime=queued==0;
        if(prime){
            if(blocks){++drains;if(secondsLimit>0)printf("audio empty at %.3f s\n",runTime);}
            waveOutPause(out);
        }
        // About 93 ms for driving, 116 ms while title scenery changes.
        const int target=race.phase==Phase::Title?slots:8;
        while(queued<target){
            const int i=(head+queued)%slots;
            auto& h=header[i];
            renderAudio(data[i].data(),data[i].size());
            if(prime&&queued==0){
                // Ramp the first 2 ms after startup or an output interruption.
                for(int j=0;j<44;j++)for(int c=0;c<2;c++)data[i][2*j+c]=short(int(data[i][2*j+c])*j/44);
            }
            if(waveOutWrite(out,&h,sizeof(h))!=MMSYSERR_NOERROR){++errors;break;}
            ++queued;++blocks;
        }
        if(prime&&waveOutRestart(out)!=MMSYSERR_NOERROR)++errors;
    }
    ~Sound(){
        audioPump={};
        if(secondsLimit>0)printf("audio blocks=%d empty=%d errors=%d\n",blocks,drains,errors);
        if(!out)return;
        waveOutReset(out);
        for(auto&h:header)if(h.dwFlags&WHDR_PREPARED)waveOutUnprepareHeader(out,&h,sizeof(h));
        waveOutClose(out);
    }
};
std::array<XINPUT_STATE,2> simulatedPads{};
DWORD WINAPI simulatedGetPad(DWORD index,XINPUT_STATE*out){if(index>=2)return ERROR_DEVICE_NOT_CONNECTED;*out=simulatedPads[index];return ERROR_SUCCESS;}
}
// The composed Windows desktop can pace a completed frame without the
// driver blocking once for each viewport. Swap only after both HUDs.
class DisplaySync {
    using SwapInterval=BOOL(WINAPI*)(int);
    using Compositor=HRESULT(WINAPI*)();
    HMODULE module=nullptr;
    Compositor flush=nullptr;
    HWND hwnd=nullptr;
    HMONITOR monitor=nullptr;
    int hz=0;
    bool driver=false;
    double nextCheck=0;
public:
    ~DisplaySync(){if(module)FreeLibrary(module);}
    void refresh(){
        auto current=MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST);
        MONITORINFOEXW info{};info.cbSize=sizeof(info);
        DEVMODEW mode{};mode.dmSize=sizeof(mode);
        int rate=0;
        if(GetMonitorInfoW(current,&info)&&EnumDisplaySettingsW(info.szDevice,ENUM_CURRENT_SETTINGS,&mode))
            rate=int(mode.dmDisplayFrequency);
        if(current!=monitor||rate!=hz){
            monitor=current;hz=rate;
            if(secondsLimit>0)printf("PRESENT double=1 mode=%s hz=%d\n",driver?"driver":flush?"desktop":"timer",hz);
        }
    }
    void init(HWND window){
        hwnd=window;
        const wchar_t* setting=_wgetenv(L"APEX_VSYNC");
        const bool off=setting&&(!wcscmp(setting,L"0")||!_wcsicmp(setting,L"off"));
        const bool explicitDriver=setting&&!_wcsicmp(setting,L"driver");
        if(!off&&!explicitDriver){
            module=LoadLibraryExW(L"dwmapi.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
            if(module)flush=reinterpret_cast<Compositor>(GetProcAddress(module,"DwmFlush"));
        }
        auto proc=wglGetProcAddress("wglSwapIntervalEXT");
        if(reinterpret_cast<uintptr_t>(proc)>3&&reinterpret_cast<uintptr_t>(proc)!=uintptr_t(-1)){
            auto interval=reinterpret_cast<SwapInterval>(proc);
            driver=!off&&!flush;
            if(!interval(driver?1:0))driver=false;
        }
        refresh();
    }
    bool present(HDC dc){
        if(runTime>=nextCheck){refresh();nextCheck=runTime+2.;}
        if(!SwapBuffers(dc)){running=false;return false;}
        if(IsIconic(hwnd))return false;
        if(flush&&FAILED(flush())){flush=nullptr;return false;}
        return (flush||driver)&&hz>=50&&hz<=60;
    }
};
// Absolute frame deadlines prevent timer overshoot accumulating every frame.
class FrameClock {
    HANDLE timer=CreateWaitableTimerExW(nullptr,nullptr,2,TIMER_MODIFY_STATE|SYNCHRONIZE);
    bool fallback=!timer&&timeBeginPeriod(1)==TIMERR_NOERROR;
    double deadline=0;
    std::vector<double> samples;
public:
    ~FrameClock(){
        if(timer)CloseHandle(timer);
        if(fallback)timeEndPeriod(1);
        if(samples.empty())return;
        std::sort(samples.begin(),samples.end());
        double sum=0;int slow=0;
        for(double ms:samples){sum+=ms;slow+=ms>20.;}
        printf("FRAME steady count=%zu fps=%.3f p95=%.3fms p99=%.3fms max=%.3fms over20=%d\n",
            samples.size(),1000.*samples.size()/sum,samples[size_t(.95*(samples.size()-1))],
            samples[size_t(.99*(samples.size()-1))],samples.back(),slow);
    }
    void wait(double start,double freq,double elapsed,bool synced){
        if(secondsLimit>0&&runTime-elapsed>=1.)samples.push_back(elapsed*1000.);
        // No second 60 Hz sleep after an actual refresh. If a driver ignores
        // the request or the compositor returns early, retain the timer cap.
        if(synced){
            LARGE_INTEGER end;QueryPerformanceCounter(&end);
            if((end.QuadPart-start)/freq>=.013){deadline=0;return;}
        }
        const double step=freq/60.;
        if(!deadline||start-deadline>step)deadline=start;
        deadline+=step;
        LARGE_INTEGER now;
        for(;;){
            QueryPerformanceCounter(&now);
            double left=(deadline-now.QuadPart)/freq;
            if(left<=0.)break;
            if(timer&&left>.001){
                LARGE_INTEGER due;
                due.QuadPart=-LONGLONG((left-.00075)*1.e7);
                if(SetWaitableTimer(timer,&due,0,nullptr,nullptr,FALSE)){
                    WaitForSingleObject(timer,20);continue;
                }
            }
            if(left>.002)Sleep(DWORD(left*1000.-1.5));
            else YieldProcessor();
        }
    }
};
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int){
    int argc=0,initialCourse=1;LPWSTR*argv=CommandLineToArgvW(GetCommandLineW(),&argc);bool test=false;
    bool diagnostic=false;bool explicitLaps=false;
    bool familyCheck=false;
    for(int i=1;i<argc;i++)if(std::wstring(argv[i])==L"--self-test"||std::wstring(argv[i])==L"--seconds")diagnostic=true;if(!diagnostic){const wchar_t*root=_wgetenv(L"APPDATA");if(root)loadUserSettings(std::filesystem::path(root)/L"Hidecade/APEX CIRCUIT/settings.conf");}
    if(diagnostic)dualRequested=false;
    for(int i=1;i<argc;i++){
        std::wstring arg=argv[i];if(arg==L"--self-test")test=true;else if(arg==L"--demo")demo=true;else if(arg==L"--settings")setupPage=SetupPage::Settings;else if(arg==L"--bgm-volume"&&i+1<argc)changeBgmVolume(_wtof(argv[++i])/100);else if(arg==L"--window")windowed=true;
        else if(arg==L"--laps"&&i+1<argc){lapChoice=_wtoi(argv[++i])==5?5:3;explicitLaps=true;}
        else if(arg==L"--wheel-setup")wheels.visible=true;
        else if(arg==L"--dual-monitor"||arg==L"--dual-fhd")dualRequested=true;
        else if(arg==L"--single-display")dualRequested=false;
        else if(arg==L"--family")setupPage=SetupPage::Family;
        else if(diagnostic&&arg==L"--family-check"){setupPage=SetupPage::Family;familyCheck=true;}
        else if(arg==L"--players"&&i+1<argc)localPlayers=_wtoi(argv[++i])==2?2:1;
        else if(arg==L"--car"&&i+1<argc)carChoices[0]=int(clamp(_wtoi(argv[++i]),0,carKindCount-1));
        else if(arg==L"--car2"&&i+1<argc)carChoices[1]=int(clamp(_wtoi(argv[++i]),0,carKindCount-1));
        else if(arg==L"--practice"){courseChoice=initialCourse=0;}
        else if(arg==L"--course"&&i+1<argc)courseChoice=initialCourse=int(clamp(_wtoi(argv[++i]),0,maxCourseCount-1));
        else if(arg==L"--preview-setup"&&i+1<argc){std::wstring page=argv[++i];setupRacePreview=page==L"start";setupPage=page==L"course"?SetupPage::Course:SetupPage::Car;}
        else if(arg==L"--preview-landmark"&&i+1<argc){std::wstring name=argv[++i];landmarkPreview=name==L"coaster"?11:name==L"forest-coast"?10:name==L"harbor"?8:name==L"night-overview"?9:name==L"grandstand"?7:name==L"coast"?6:name==L"river"?5:name==L"park"?4:name==L"wheel"?0:name==L"pyramids"?1:name==L"sphinx"?2:3;demo=true;}
        else if(diagnostic&&arg==L"--pause-test"){pauseTest=true;demo=true;}
        else if(diagnostic&&arg==L"--ridge-preview"&&i+1<argc)ridgePreview=std::clamp(_wtoi(argv[++i]),0,31);
        else if(diagnostic&&arg==L"--garage-preview")garagePreview=true;
        else if(diagnostic&&arg==L"--service-preview")servicePreview=true;
        else if(diagnostic&&arg==L"--bridge-preview"&&i+1<argc)courseTex::bridgePreview=std::clamp(_wtoi(argv[++i]),0,1);
        else if(diagnostic&&arg==L"--edge-preview"&&i+1<argc)edgePreview=_wtoi(argv[++i]);
        else if(diagnostic&&arg==L"--shadow-preview"&&i+1<argc){shadowPreview=_wtof(argv[++i]);demo=true;}
        else if(diagnostic&&arg==L"--tree-preview"&&i+1<argc)treePreview=_wtoi(argv[++i]);
        else if(diagnostic&&arg==L"--tower-preview")towerPreview=true;
        else if(diagnostic&&arg==L"--tyre-preview"&&i+1<argc)tyrePreview=_wtoi(argv[++i]);
        else if(arg==L"--seconds"&&i+1<argc)secondsLimit=std::max(0.0,_wtof(argv[++i]));
        else if(arg==L"--volume"&&i+1<argc)volume=clamp(_wtof(argv[++i])/100,0,1);
        else if(arg==L"--aspect"&&i+1<argc)displayAspect=clamp(_wtof(argv[++i]),1.2,3.6);
        else if(arg==L"--capture"&&i+1<argc)capturePath=argv[++i];
        else if(arg==L"--tour-output"&&i+1<argc){tourOutput=argv[++i];demo=true;}
        else if(arg==L"--distance"&&i+1<argc)race.cars[0].s=_wtof(argv[++i]);
        else if(arg==L"--preview-podium"&&i+1<argc)podiumPreview=int(clamp(_wtoi(argv[++i]),1,3));
        else if(arg==L"--preview-contact-sparks"){contactSparkPreview=true;impactPreview=true;}
        else if(arg==L"--preview-impact")impactPreview=true;
        else if(arg==L"--camera"&&i+1<argc)selectCamera(int(clamp(_wtoi(argv[++i]),0,3)));
        else if(arg==L"--preview-brake-smoke")brakeSmokePreview=true;
        else if(arg==L"--preview-oversteer")oversteerPreview=true;
        else if(arg==L"--preview-exhaust")exhaustPreview=true;
        else if(arg==L"--preview-wall")wallPreview=true;
        else if(diagnostic&&arg==L"--preview-scuff")scuffPreview=true;
        else if(arg==L"--preview-tires")tiresPreview=true;
        else if(arg==L"--preview-offroad")offroadPreview=true;
        else if(arg==L"--preview-verge"){raisedVergePreview=true;surfacePreview=1;demo=true;}
        else if(arg==L"--surface-drive")surfaceDrivePreview=true;
        else if(arg==L"--preview-surface"&&i+1<argc){surfacePreview=std::wstring(argv[++i])==L"soil"?0:1;demo=true;}
        else if(arg==L"--preview-car"&&i+1<argc)carPreview=int(clamp(_wtoi(argv[++i]),0,15));
    }LocalFree(argv);
    if(!explicitLaps)lapChoice=defaultRaceLaps(courseChoice);
    wchar_t exe[MAX_PATH];GetModuleFileNameW(nullptr,exe,MAX_PATH);
    std::filesystem::path assetRoot=std::filesystem::path(exe).parent_path()/L"ApexAssets";
    std::string courseError;if(!std::filesystem::exists(assetRoot/"courses")){MessageBoxW(nullptr,L"Copy ApexAssets next to the executable.",L"APEX CIRCUIT",MB_ICONERROR);return 7;}
    familyGP.init(assetRoot,userSettingsPath.empty()?std::filesystem::path{}:userSettingsPath.parent_path()/"FamilyGP.dat");
    if(!Track::loadAuthored(assetRoot/"courses",courseError)){std::fprintf(stderr,"%s\n",courseError.c_str());return 7;}
    if(!pitMotion.load(assetRoot/"pit.motion",courseError))return 18;
    if(!nativePitCrew.load(assetRoot/"pit-native.mesh",courseError))return 18;nativePitTextures.fill(0);if(nativePitCrew.jointCount==66&&!pitSuit.load(assetRoot/"pit-suit.mask",nativePitCrew))return 18;
    if(!nativePodium.load(assetRoot/"podium-native.mesh",courseError))return 18;nativePodiumTextures.fill(0);driverSuitKinds.fill(-1);if(!driverSuit.load(assetRoot/"driver-suit.mask",nativePodium.models))return 18;nativePodium.styleDrivers(driverSuit.mask);personLightingCache.clear();
    if(!podiumMotion.load(assetRoot/"podium.motion",courseError))return 18;
    if(!podiumReactions.load(assetRoot/"podium-reactions.motion",courseError))return 18;
    if(!characterDesign.load(assetRoot/"characters.mesh",courseError))return 18;characterDesignTextures.clear();
    if(!characterDesign.loaded()||!nativePitCrew.loaded()||!nativePodium.loaded())return 18;
    if(!originalCockpit.load(assetRoot/"original-cockpit.mesh",courseError)){std::fprintf(stderr,"%s\n",courseError.c_str());return 14;}
    if(!originalEngineAudio.load(assetRoot/"audio/se/apex/runtime",courseError)){std::fprintf(stderr,"%s\n",courseError.c_str());return 13;}
    if(!originalTireAudio.load(assetRoot/"audio/se/apex/runtime/tire_screech.wav",courseError)){std::fprintf(stderr,"%s\n",courseError.c_str());return 13;}
    if(!originalSpinAudio.load(assetRoot/"audio/se/apex/runtime/screech.wav",courseError)){std::fprintf(stderr,"%s\n",courseError.c_str());return 13;}
    if(!originalImpactAudio.load(assetRoot/"audio/se/apex/runtime/impact.wav",courseError)){std::fprintf(stderr,"%s\n",courseError.c_str());return 13;}
    if(!originalGearAudio.load(assetRoot/"audio/se/apex/runtime/gear_shift.wav",courseError)){std::fprintf(stderr,"%s\n",courseError.c_str());return 13;}
    if(!originalGravelAudio.load(assetRoot/"audio/se/apex/runtime/gravel.wav",courseError)){std::fprintf(stderr,"%s\n",courseError.c_str());return 13;}
    if(!originalGrassAudio.load(assetRoot/"audio/se/apex/runtime/grass.wav",courseError)){std::fprintf(stderr,"%s\n",courseError.c_str());return 13;}
    if(!originalCurbAudio.load(assetRoot/"audio/se/apex/runtime/curb.wav",courseError)){std::fprintf(stderr,"%s\n",courseError.c_str());return 13;}
    if(!raceVoiceAudio.load(assetRoot/"audio/se/apex/runtime",courseError)){std::fprintf(stderr,"%s\n",courseError.c_str());return 13;}
    if(!pitServiceAudio.load(assetRoot/"audio/se/apex/runtime",courseError)){std::fprintf(stderr,"%s\n",courseError.c_str());return 13;}
    if(!podiumAudio.load(assetRoot/"audio/se/apex/runtime",courseError)){std::fprintf(stderr,"%s\n",courseError.c_str());return 13;}
    if(!countdownAudio.load(assetRoot/"audio/se/apex/runtime",courseError)){std::fprintf(stderr,"%s\n",courseError.c_str());return 13;}
    if(!originalScrapeAudio.load(assetRoot/"audio/se/apex/runtime/scrape.wav",courseError)){std::fprintf(stderr,"%s\n",courseError.c_str());return 13;}
    if(!originalPassbyAudio.load(assetRoot/"audio/se/apex/runtime/passby.wav",courseError)){std::fprintf(stderr,"%s\n",courseError.c_str());return 13;}
    if(!test)std::printf("APEX_BGM assets=%s\n",backgroundMusic.load(assetRoot/"audio")?"BGM/SE ready":"optional tracks missing");
    loadTitleLogo(assetRoot/"apex-logo.rgba");loadCourseArtwork(assetRoot);
    if(!loadSkyPhoto(assetRoot/"apex-sky.rgb",courseError)){std::fprintf(stderr,"%s\n",courseError.c_str());return 10;}
    if(!loadCourseScenes(assetRoot/"courses",courseError)){std::fprintf(stderr,"%s\n",courseError.c_str());return 8;}
    for(int kind=0;kind<maxCourseCount;kind++)if(!Track::authored[kind].points.empty())std::printf("APEX_COURSE_LOADED kind=%d samples=%zu length=%.3f\n",kind,Track::authored[kind].points.size(),Track(kind).size);
    for(int kind=0;kind<carKindCount;kind++){
        std::ifstream input(assetRoot/carAssets[kind],std::ios::binary);std::string error;
        if(!modelMesh(kind).read(input,error)){std::fprintf(stderr,"%s: %s\n",carAssets[kind],error.c_str());if(!test)MessageBoxA(nullptr,error.c_str(),"APEX CIRCUIT car asset",MB_OK|MB_ICONERROR);return 6;}
    }
    if(!loadCarDamageMeshes(assetRoot,courseError)){std::fprintf(stderr,"%s\n",courseError.c_str());return 6;}
    if(std::filesystem::exists(assetRoot/"ceremony-car-occupants.mask")){std::string error;if(!carOccupants.load(assetRoot/"ceremony-car-occupants.mask",carMeshes,error)){std::fprintf(stderr,"%s\n",error.c_str());return 6;}}
    std::copy(carChoices.begin(),carChoices.end(),race.carChoices.begin());for(int i=0;i<2;i++)race.cars[i].kind=carChoices[i];
    if(test){
        for(int k:{0,1,6,4}){
            race.track=Track(k);
            const auto& t=race.track;
            if(k==1){
                CourseBoundarySafety audit;
                audit.prepare(t,courseScenes[k],groundSurfaces[k]);
                std::printf("Desert fence skipped=%zu\n",audit.rearStacks);
            }
            int contacts=0,failed=0,faces=0;
            for(double s=0;s<t.size;s+=.5)for(int side:{-1,1}){
                double edge=t.boundaryEdge(s,side);
                if(t.authoredBarrier(s,side).distance>0)++faces;
                if(!t.boundaryHasBarrier(s,side)||t.pitDivider(s,3))continue;
                Car probe{};probe.kind=0;probe.s=s;probe.d=side*(edge+.1);
                probe.heading=side*.25;probe.speed=35;
                race.resolveBoundary(probe,1./120);
                ++contacts;
                if(!probe.wallContact||!(side*probe.d<edge))++failed;
                if(k==1&&s>=Track::fenceStart&&t.fencePanel(int((s-Track::fenceStart)/4))
                    &&edge>Track::fenceOffset-.055+1e-6)++failed;
            }
            std::printf("Barrier %d faces=%d contacts=%d failed=%d\n",k,faces,contacts,failed);
            if(failed)return 48;
        }
        if(!familyTest())return 49;
        if(!wheelio::test()||!controls::selfTest())return 39;
        // Feed two opposite physical controls through the production input path.
        localPlayers=2;race.track=Track(0);race.reset(3,2,false);race.phase=Phase::Racing;
        race.nonContact=true;
        wheelio::Axes neutral{32768,65535,0,0,0,65535};
        for(int driver=0;driver<2;driver++){
            auto& s=wheels.slots[driver];s.update(neutral,0);
            auto a=neutral;a[0]=driver?65535:0;a[driver?5:1]=0;
            s.update(a,0);
        }
        const auto p1=readInput(0),p2=readInput(1);
        if(!p1.wheel||!p2.wheel||p1.steer!=1||p2.steer!=-1||p1.gas!=1||p2.gas!=0||p2.brake!=1)return 40;
        race.manual[0]=race.manual[1]=true;race.shift(0,1);race.shift(1,-1);
        if(race.shiftRequest[0]!=1||race.shiftRequest[1]!=-1)return 41;
        race.manual={};race.shiftRequest={};
        for(int j=0;j<90;j++)race.tick({0,p1.gas,p1.brake,true},1./120,{0,p2.gas,p2.brake,true});
        printf("Wheel simulation: P1 %.2f m/s, P2 %.2f m/s\n",race.cars[0].speed,race.cars[1].speed);
        if(!(race.cars[0].speed>race.cars[1].speed+1))return 42;
        printf("Dual wheel test OK: independent axes, reconnect interlock, swap, calibration, profiles\n");
        for(int k=0;k<carKindCount;k++)if(modelMesh(k).triangles.empty())return 6;
        for(int k:Track::raceCourseIds())if(!courseScenes[k].present)return 8;
        return 0;
    }
    if(initialCourse==3)initialCourse=courseChoice=0;
    initialCourse=courseChoice=Track::resolveCourse(initialCourse);
    race.track=Track(initialCourse);
    for(auto&c:race.cars)c.speed=38;
    auto dpi=reinterpret_cast<BOOL(WINAPI*)(DPI_AWARENESS_CONTEXT)>(GetProcAddress(GetModuleHandleW(L"user32.dll"),"SetProcessDpiAwarenessContext"));
    if(!dpi||!dpi(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2))SetProcessDPIAware();
    WNDCLASSW wc{};wc.style=CS_OWNDC;wc.lpfnWndProc=procedure;wc.hInstance=instance;wc.lpszClassName=L"PolygonApexCircuit";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
    wc.hIcon=LoadIconW(nullptr,IDI_APPLICATION);RegisterClassW(&wc);
    if(windowed)height=int(width/displayAspect);
    DWORD style=windowed?WS_OVERLAPPEDWINDOW:WS_POPUP;RECT rect{0,0,width,height};AdjustWindowRect(&rect,style,FALSE);
    if(!windowed){width=GetSystemMetrics(SM_CXSCREEN);height=GetSystemMetrics(SM_CYSCREEN);rect={0,0,width,height};}
    window=CreateWindowW(wc.lpszClassName,L"APEX CIRCUIT GP",style,windowed?120:0,windowed?80:0,rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,instance,nullptr);
    if(!window)return 2;
    dc=GetDC(window);PIXELFORMATDESCRIPTOR pfd{};pfd.nSize=sizeof(pfd);pfd.nVersion=1;pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;pfd.iPixelType=PFD_TYPE_RGBA;pfd.cColorBits=24;pfd.cDepthBits=24;pfd.cStencilBits=8;
    int pixel=ChoosePixelFormat(dc,&pfd);if(!pixel||!SetPixelFormat(dc,pixel,&pfd))return 3;context=wglCreateContext(dc);if(!context||!wglMakeCurrent(dc,context))return 4;
    if(secondsLimit>0)std::printf("GL %s %s\n",glGetString(GL_RENDERER),glGetString(GL_VERSION)); int countFrames=0; double sampleStart=0;
    GLboolean buffered=GL_FALSE;glGetBooleanv(GL_DOUBLEBUFFER,&buffered);
    if(!buffered)return 3;
    DisplaySync sync;
    sync.init(window);
    glDisable(GL_CULL_FACE);glShadeModel(GL_FLAT);GLint stencilBits=0;glGetIntegerv(GL_STENCIL_BITS,&stencilBits);shadowStencil=stencilBits>0;
    courseTex::load(assetRoot/"courses");courseFX::init();
    if(courseTex::bridgeReady){
        courseTex::visitorLists=glGenLists(12);
        if(courseTex::visitorLists)for(int i=0;i<12;i++){
            glNewList(courseTex::visitorLists+i,GL_COMPILE);
            courseTex::visitorBody(i);glEndList();
        }
    }
    buildCourse();buildCars();buildClouds();preparePitPresentationResources();xinput=LoadLibraryW(L"xinput1_4.dll");if(!xinput)xinput=LoadLibraryW(L"xinput9_1_0.dll");if(xinput){auto proc=GetProcAddress(xinput,"XInputGetState");std::memcpy(&getPad,&proc,sizeof(getPad));auto rumble=GetProcAddress(xinput,"XInputSetState");std::memcpy(&setPad,&rumble,sizeof(setPad));}
    if(setupPage==SetupPage::Family)family::open();
    if(servicePreview)action('I');
    if(diagnostic&&familyCheck&&setupPage==SetupPage::Family){
        if(!familyFlowCheck(capturePath))return 51;
    }
    if(demo){double start=race.cars[0].s;race.reset(lapChoice,localPlayers);race.phase=Phase::Racing;for(int i=0;i<16;i++)race.cars[i].s+=start;}
    std::ofstream tourLog;
    if(!tourOutput.empty()){
        std::filesystem::create_directories(tourOutput);
        tourLog.open(std::filesystem::path(tourOutput)/L"tour.csv");
        tourLog<<"frame,seconds,distance,lateral,speed,secondDistance\n";
    }
    if(podiumPreview){race.phase=Phase::Finished;finishAt=-9;race.drivers[0].finished=true;race.drivers[0].rank=podiumPreview;race.drivers[0].runoutTime=9;for(int i=0;i<16;i++)race.drivers[0].finishOrder[i]=i;std::swap(race.drivers[0].finishOrder[0],race.drivers[0].finishOrder[podiumPreview-1]);race.cars[0].s=race.track.size*lapChoice;for(int i=1;i<16;i++)race.cars[i].s=race.cars[0].s+(i<podiumPreview?100-i*5:-i*5);}
    if(impactPreview){race.reset(lapChoice);race.phase=Phase::Racing;for(int i=0;i<16;i++){race.cars[i].s=500+i*30;race.cars[i].d=0;}race.cars[0].s=100;race.cars[0].speed=58;race.cars[1].s=104;race.cars[1].speed=contactSparkPreview?54:24;if(contactSparkPreview)race.cars[1].d=.7;demo=true;}
    if(brakeSmokePreview||oversteerPreview){race.reset(lapChoice);race.phase=Phase::Racing;for(int i=0;i<16;i++)race.cars[i].s=500+i*30;race.cars[0].s=100;race.cars[0].d=0;race.cars[0].speed=55;demo=true;}
    if(exhaustPreview||wallPreview){race.reset(lapChoice);race.phase=Phase::Racing;for(int i=0;i<16;i++)race.cars[i].s=500+i*30;auto&c=race.cars[0];c.s=100;c.d=wallPreview?7.5:0;c.heading=wallPreview?.4:0;c.speed=wallPreview?45:65;demo=true;}
    if(tiresPreview){race.reset(lapChoice);race.phase=Phase::Racing;for(int i=0;i<16;i++)race.cars[i].s=500+i*30;race.cars[0].s=100;race.cars[0].d=-.8;race.cars[0].speed=35;race.cars[1].s=99.5;race.cars[1].d=.8;race.cars[1].speed=35;race.cars[1].kind=1;demo=true;}
    if(surfacePreview>=0&&!prepareSurfacePreview())return 15;
    if(offroadPreview){race.reset(lapChoice);race.phase=Phase::Racing;for(int i=0;i<16;i++)race.cars[i].s=500+i*30;race.cars[0].s=100;race.cars[0].d=9;race.cars[0].speed=55;demo=true;}
    if(setupRacePreview){race.phase=Phase::Title;setupPage=SetupPage::Title;action(VK_RETURN);for(int player=0;player<localPlayers;player++)action(VK_RETURN);action(VK_RETURN);}
    ShowWindow(window,SW_SHOW);UpdateWindow(window);Sound sound;bool startedAudio=false;
    wheels.init(window,diagnostic);wheels.scan();
    for(int i=0;i<2;i++)normalManual[i]=wheels.slots[i].profile.manual;
    FrameClock pacing;
    LARGE_INTEGER freq,last;QueryPerformanceFrequency(&freq);QueryPerformanceCounter(&last);double accumulator=0;int exitCode=0;
    while(running){
        MSG msg;while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){if(msg.message==WM_QUIT)running=false;TranslateMessage(&msg);DispatchMessageW(&msg);}if(!running)break;
        LARGE_INTEGER now;QueryPerformanceCounter(&now);double elapsed=double(now.QuadPart-last.QuadPart)/freq.QuadPart;last=now;runTime+=elapsed;frameDelta=elapsed;if(secondsLimit>0 && ++countFrames && runTime-sampleStart>=1){std::printf("FPS %.2f\n",countFrames/(runTime-sampleStart));countFrames=0;sampleStart=runTime;}cameraFlash=std::max(0.0,cameraFlash-elapsed);secondCameraFlash=std::max(0.0,secondCameraFlash-elapsed);
        dualBudget.tick(dualDisplayActive&&!paused&&race.phase==Phase::Racing&&runTime>1.,elapsed);
        if(focused&&!paused&&race.phase==Phase::Racing&&runTime>1.&&elapsed<.1){
            // Hysteresis prevents a single slow frame from moving the LOD threshold.
            if(elapsed>.0185)sceneLoad=std::min(1.,sceneLoad+.032);
            else if(elapsed<.0172)sceneLoad=std::max(0.,sceneLoad-.002);
        }
        if(wheels.poll(focused,localPlayers)&&race.phase==Phase::Racing&&!demo&&!paused){
            openPause();wheels.notice="WHEEL DISCONNECTED - CHECK USB";wheels.visible=true;
        }
        if(focused)controls::poll();
        // Diagnostic tour keeps every 120 Hz physics step, but advances one
        // simulated second per rendered frame. Normal play is unchanged.
        accumulator+=tourOutput.empty()?std::min(elapsed,.10):1.0;while(accumulator>=1.0/120){
            if(shadowPreview>=0){
                race.cars[0].s=shadowPreview;race.cars[0].d=0;
            }else simulationStep();
            accumulator-=1.0/120;
        }
        if(setPad)for(int p=0;p<2;p++){if(wheels.slots[p].online)continue;double strength=p<localPlayers&&focused&&!paused&&!demo&&race.phase==Phase::Racing&&!race.driverDone(p)?collisionFeedback[p].level():0;XINPUT_VIBRATION vibration{WORD(strength*50000),WORD(strength*65535)};if(runTime>=retryPad[p]&&p<localPlayers)setPad(DWORD(p),&vibration);}
        if(race.phase==Phase::Finished&&finishAt==-1)finishAt=runTime;
        if(!paused)for(auto&jolt:cameraJolt)jolt*=std::exp(-elapsed*15);
        renderAlpha=accumulator*120;sound.tick();updateWindowsDisplays();
        panoramicTitle=dualDisplayActive&&race.phase==Phase::Title&&setupPage==SetupPage::Title&&!titlePitPreview;
        if(dualDisplayActive)dualFHD.begin();
        render();
        if(paused&&race.phase==Phase::Racing)pauseUI();
        if(wheels.visible)wheelPanel();
        if(pauseTest){
            static int stage=0;static double stopped=0;
            auto click=[&](int x,int y){clickAt(x*pauseSpan()/1280,y*height/720);};
            if(stage==0&&race.clock>.25){stopped=race.clock;action('P');stage++;}
            else if(stage==1){
                if(!paused||race.clock!=stopped||!capture(capturePath+L".menu.bmp"))return 31;
                if(localPlayers==2)click(pauseLeft()+100,388);
                else{action(VK_UP);action(VK_UP);action(VK_RETURN);}
                stage++;
            }else if(stage==2){
                if(!pauseSettings||race.clock!=stopped||!capture(capturePath+L".settings.bmp"))return 32;
                if(localPlayers==2){click(640,630);click(pauseLeft()+100,240);}
                else{action(VK_ESCAPE);action(VK_DOWN);action(VK_DOWN);action(VK_RETURN);}
                stage++;
            }else if(stage==3&&race.clock>stopped){
                action('P');
                if(localPlayers==2)click(pauseLeft()+100,315);
                else{action(VK_DOWN);action(VK_RETURN);}
                if(paused||race.clock>0||race.phase!=Phase::Countdown)return 33;
                stage++;
            }else if(stage==4&&race.phase==Phase::Racing){
                action('P');action(VK_UP);stage++;
            }else if(stage==5){
                if(!paused||pauseFocus!=3||!capture(capturePath+L".return.bmp"))return 35;
                if(localPlayers==2)click(pauseLeft()+100,462);
                else action(VK_RETURN);
                if(paused||race.phase!=Phase::Title||setupPage!=SetupPage::Title)return 36;
                printf("PAUSE TEST OK: freeze settings resume restart return to title\n");stage++;
            }
            if(secondsLimit>0&&runTime>=secondsLimit&&stage!=6)exitCode=34;
        }
        bool done=secondsLimit>0&&runTime>=secondsLimit;
        if(!tourOutput.empty()){
            const auto&car=race.cars[0];
            bool complete=car.s>=race.track.size&&(localPlayers==1||race.cars[1].s>=race.track.size);
            if(car.s>=nextTourCapture||complete){
                wchar_t name[64];swprintf(name,64,L"lap-%03d.bmp",tourFrame);
                if(!capture((std::filesystem::path(tourOutput)/name).wstring()))exitCode=5;
                tourLog<<tourFrame++<<','<<race.clock<<','<<car.s<<','<<car.d<<','<<car.speed<<','<<race.cars[1].s<<'\n';
                nextTourCapture+=100;
            }
            if(complete||race.clock>650||race.phase==Phase::GameOver)done=true;
        }
        if(done&&panoramicTitle&&!capturePath.empty()&&!capture(capturePath+L".panorama.bmp"))exitCode=5;
        if(dualDisplayActive)dualFHD.finish();
        if(done&&secondsLimit>0)printf("APEX final GL error=%x reflections=%d shadows=%d\n",glGetError(),int(environmentMapEnabled),int(fixedCourseShadowsEnabled));
        if(done&&!capture(capturePath))exitCode=5;
        sound.tick();
        bool synced=sync.present(dc);
        if(!running)exitCode=43;
        // Shader compilation and initial GPU uploads may stall the first presentation.
        if(!startedAudio){sound.open();sound.tick();startedAudio=true;}
        if(done)running=false;
        if(running)pacing.wait(double(now.QuadPart),double(freq.QuadPart),elapsed,synced);
    }
    if(dualFHD.target)dualFHD.release();
    for(auto& buffer:courseFX::sceneBuffers)if(buffer.texture)glDeleteTextures(1,&buffer.texture);
    if(courseFX::resolveProgram)courseFX::release(courseFX::resolveProgram);
    courseFX::releaseVehicleShadow();
    if(courseFX::program)courseFX::release(courseFX::program);
    if(courseTex::visitorLists)glDeleteLists(courseTex::visitorLists,12);
    glDeleteTextures(courseTex::Total,courseTex::id);
    for(auto& bg:backgrounds)bg.clear();
    saveUserSettings();toonRenderer.release();clearJapaneseFont();for(auto list:fonts)if(list)glDeleteLists(list,128);
    if(sideFontTexture)glDeleteTextures(1,&sideFontTexture);
    if(regularFontTexture)glDeleteTextures(1,&regularFontTexture);
    if(largeHudFontTexture)glDeleteTextures(1,&largeHudFontTexture);
    if(tunnelFixtureList)glDeleteLists(tunnelFixtureList,1);
    if(courseList)glDeleteLists(courseList,1);
    if(cloudTexture)glDeleteTextures(1,&cloudTexture);
    for(auto list:gateLists)if(list)glDeleteLists(list,1);
    for(auto&model:carLists)for(auto&car:model)for(auto list:car)if(list)glDeleteLists(list,1);
    if(authoredCockpitLists)glDeleteLists(authoredCockpitLists,authoredCockpitPartCount);
    for(auto&model:ceremonyCarLists)for(auto list:model)if(list)glDeleteLists(list,1);for(auto list:ceremonyShadowLists)if(list)glDeleteLists(list,1);
    for(auto&model:shadowLists)for(auto list:model)if(list)glDeleteLists(list,1);
    for(const auto& model:carDamageLists){
        for(const auto& car:model.intact)for(auto list:car)if(list)glDeleteLists(list,1);
        for(const auto& part:model.damaged)for(const auto& side:part)for(auto list:side)if(list)glDeleteLists(list,1);
    }
    wheels.shutdown();
    wglMakeCurrent(nullptr,nullptr);wglDeleteContext(context);ReleaseDC(window,dc);DestroyWindow(window);if(setPad){XINPUT_VIBRATION off{};setPad(0,&off);setPad(1,&off);}if(xinput)FreeLibrary(xinput);if(wc.hIcon)DestroyIcon(wc.hIcon);
    return exitCode;
}
