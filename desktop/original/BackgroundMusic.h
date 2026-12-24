#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
namespace apex {
enum class MusicScene {Title,Selection,Race,Finish,GameOver};
constexpr int musicTrackForScene(MusicScene scene){
 switch(scene){case MusicScene::Title:return 2;case MusicScene::Selection:return 1;case MusicScene::Race:return -1;case MusicScene::Finish:return 0;case MusicScene::GameOver:return 1;}
 return 1;
}

struct MusicTrack {
 std::vector<int16_t> pcm;
 bool read(const std::filesystem::path&path){
  std::ifstream in(path,std::ios::binary|std::ios::ate);if(!in)return false;auto size=in.tellg();if(size<44||size>256*1024*1024)return false;
  std::vector<unsigned char>b(static_cast<size_t>(size));in.seekg(0);if(!in.read(reinterpret_cast<char*>(b.data()),b.size()))return false;
  auto tag=[&](size_t i,const char*t){return std::string(reinterpret_cast<char*>(b.data()+i),4)==t;};
  auto u16=[&](size_t i){return unsigned(b[i])|(unsigned(b[i+1])<<8);};
  auto u32=[&](size_t i){return uint32_t(b[i])|(uint32_t(b[i+1])<<8)|(uint32_t(b[i+2])<<16)|(uint32_t(b[i+3])<<24);};
  if(!tag(0,"RIFF")||!tag(8,"WAVE")||uint64_t(u32(4))+8>b.size())return false;
  bool format=false;unsigned rate=0;size_t data=0,length=0,end=size_t(u32(4))+8;
  for(size_t i=12;i+8<=end;){size_t n=u32(i+4);if(n>end-i-8)return false;
   if(tag(i,"fmt ")){if(n<16)return false;format=u16(i+8)==1&&u16(i+10)==2&&(rate=u32(i+12))>=8000&&rate<=96000&&u32(i+16)==rate*4&&u16(i+20)==4&&u16(i+22)==16;}
   if(tag(i,"data")){data=i+8;length=n;}i+=8+n+(n&1);
  }
  if(!format||length<8||length%4)return false;
  std::vector<int16_t> next(length/2);for(size_t i=0;i<next.size();i++)next[i]=int16_t(u16(data+i*2));if(rate!=22050){
   size_t frames=next.size()/2,outFrames=uint64_t(frames)*22050/rate;std::vector<int16_t> converted(outFrames*2);
   for(size_t i=0;i<outFrames;i++){double at=double(i)*rate/22050;size_t a=size_t(at),b=std::min(a+1,frames-1);double t=at-a;
    for(int c=0;c<2;c++)converted[i*2+c]=int16_t(next[a*2+c]*(1-t)+next[b*2+c]*t);}
   next=std::move(converted);
  }pcm=std::move(next);return true;
 }
 size_t frames()const{return pcm.size()/2;}
 std::array<double,2> sample(size_t&cursor)const{
  size_t n=frames();if(!n)return {};cursor%=n;size_t fade=std::min<size_t>(11025,n/4);std::array<double,2> out{};
  for(int c=0;c<2;c++){double v=pcm[cursor*2+c];if(fade&&cursor>=n-fade){double t=double(cursor-(n-fade))/fade;v=v*(1-t)+pcm[(cursor-(n-fade))*2+c]*t;}out[c]=v;}
  if(++cursor>=n)cursor=fade;return out;
 }
};
struct BackgroundMusic {
 std::array<MusicTrack,3> tracks;std::array<size_t,3> cursors{};int current=-1,previous=-1,currentScene=-1;size_t transition=0;bool enabled=true;
 static constexpr size_t fadeFrames=22050,checkpointFrames=22050*10;
 size_t checkpointRemaining=0,cueCursor=0,nextCheckpoint=0;int cue=-1;
 std::array<MusicTrack,9> cues;MusicTrack finalTrack;size_t finalCursor=0;bool finalMode=false;
 int raceMode=0,raceSong=0;size_t raceCursor=0,nextGoal=0,goalCursor=0,goalRemaining=0;int goal=-1;
 static constexpr int raceSongCount=4;
 std::array<MusicTrack,raceSongCount> raceTracks;std::array<MusicTrack,2> goals;
 static const char* songName(int index){return std::array<const char*,raceSongCount>{"BEGINNER 01","BEGINNER 02","INTERMEDIATE","ADVANCED"}[std::clamp(index,0,raceSongCount-1)];}
 void configureRace(int mode,int song){mode=std::clamp(mode,0,1);song=std::clamp(song,0,raceSongCount-1);if(mode==raceMode&&song==raceSong)return;raceMode=mode;raceSong=song;raceCursor=0;if(currentScene==int(MusicScene::Race))currentScene=-1;}
 static int songForCourse(int course){switch(course){case 1:return 1;case 2:return 2;case 4:case 5:return 3;default:return 0;}}
 void configureCourse(int course){configureRace(1,songForCourse(course));}
 void finishGoal(){for(int n=0;n<2;n++){int i=int((nextGoal+n)%2);if(goals[i].frames()){goal=i;goalCursor=0;goalRemaining=goals[i].frames();nextGoal=i+1;return;}}}
 bool loadCues(const std::filesystem::path&root){
  bool organized=std::filesystem::is_directory(root/"checkpoint");auto checkpoints=organized?root/"checkpoint":root;
  bool any=false;for(int i=0;i<8;i++){std::string name="cp_0"+std::to_string(i)+".wav";any=cues[i].read(checkpoints/name)||any;}
  cues[8].read(organized?root/"final-lap/fl.wav":root/"fl.wav");// Continuous songs are loaded once in raceTracks; CP mode needs no second copy.
  return any;
 }
 void finalLap(){
  if(currentScene!=int(MusicScene::Race)||raceMode==1)return;
  // Checkpoint mode keeps the same short CP sequence through the last lap.
  // Do not start the final-lap fanfare or hand off to a continuous song.
  finalCursor=0;finalMode=false;checkpoint();
 }
 void startCue(int index){cue=index;cueCursor=0;current=0;previous=-1;transition=0;checkpointRemaining=cues[index].frames();}

 bool load(const std::filesystem::path&root){
  bool organized=std::filesystem::is_directory(root/"bgm/menu");auto menu=organized?root/"bgm/menu":root;auto race=organized?root/"bgm/race":root;auto se=organized?root/"se":root;auto goalRoot=organized?se/"goal":root;
  bool all=true;const char*names[]={"replay.wav","select.wav","title.wav"};for(int i=0;i<3;i++)all=tracks[i].read(menu/names[i])&&all;
  loadCues(se);const char*songs[]={"beginner_00.wav","beginner_01.wav","intermediate.wav","advanced.wav"};for(int i=0;i<raceSongCount;i++)all=raceTracks[i].read(race/songs[i])&&all;
  for(int i=0;i<2;i++)all=goals[i].read(goalRoot/("goal_0"+std::to_string(i)+".wav"))&&all;
  return all;
 }
 void select(int track){
  if(track<0){current=previous=-1;transition=0;return;}
  track=std::clamp(track,0,2);if(track==current)return;
  previous=current;current=track;cursors[current]=0;transition=0;
 }
 void selectScene(MusicScene scene){
  if(currentScene==int(scene))return;
  checkpointRemaining=0;cue=-1;nextCheckpoint=0;finalMode=false;finalCursor=0;goal=-1;goalRemaining=0;select(scene==MusicScene::Race&&raceMode==1?0:musicTrackForScene(scene));currentScene=int(scene);if(scene==MusicScene::Race)raceCursor=0;if(scene==MusicScene::Finish)finishGoal();
 }
 void checkpoint(){
  if(currentScene!=int(MusicScene::Race)||raceMode==1)return;
  if(finalMode||(cue==8&&checkpointRemaining))return; // Finish the final-lap fanfare first.
  for(int n=0;n<8;n++){int index=int((nextCheckpoint+n)%8);if(cues[index].frames()){nextCheckpoint=index+1;startCue(index);return;}}
  current=0;previous=-1;cursors[0]=0;transition=0;checkpointRemaining=checkpointFrames;
 }

 static constexpr int soundtrackCount=18;
 bool soundtrackActive=false,soundtrackPaused=false;int soundtrackIndex=0;size_t soundtrackCursor=0;
 static const char* soundtrackName(int i){static const char* names[]={"FIRST LAP / TITLE","TURBO DRIFT / SELECT","TURBO BOOST / RESULTS","PIT-LANE LAUNCH / BEGINNER 1","BEGINNER 2","COASTAL SPEED / INTERMEDIATE","PULSING BEAT / ADVANCED","CHECKPOINT 01","CHECKPOINT 02","CHECKPOINT 03","CHECKPOINT 04","CHECKPOINT 05","CHECKPOINT 06","CHECKPOINT 07","CHECKPOINT 08","FINAL LAP","GOAL 01","GOAL 02"};return names[std::clamp(i,0,soundtrackCount-1)];}
 const MusicTrack& soundtrackTrack(int i)const{ i=std::clamp(i,0,soundtrackCount-1);if(i<3)return tracks[2-i];if(i<7)return raceTracks[i-3];if(i<15)return cues[i-7];if(i==15)return cues[8];return goals[i-16]; }
 void openSoundtrack(){
  soundtrackActive=true;
  soundtrackPaused=false;
  soundtrackIndex=0;
  soundtrackCursor=0;
  if(!soundtrackTrack(soundtrackIndex).frames())stepSoundtrack(1);
 }
 void closeSoundtrack(){soundtrackActive=false;soundtrackPaused=false;soundtrackCursor=0;currentScene=-1;}
 std::vector<int> soundtrackItems()const{std::vector<int> out;for(int i=0;i<soundtrackCount;i++)if(soundtrackTrack(i).frames())out.push_back(i);return out;}
 void chooseSoundtrack(int i){i=(i%soundtrackCount+soundtrackCount)%soundtrackCount;if(!soundtrackTrack(i).frames())return;soundtrackIndex=i;soundtrackCursor=0;soundtrackPaused=false;}
 void stepSoundtrack(int direction){for(int n=1;n<=soundtrackCount;n++){int i=(soundtrackIndex+n*direction+soundtrackCount*soundtrackCount)%soundtrackCount;if(soundtrackTrack(i).frames()){chooseSoundtrack(i);return;}}}
 void seekSoundtrack(double position){
  const size_t frames=soundtrackTrack(soundtrackIndex).frames();
  if(soundtrackActive&&frames)
   soundtrackCursor=std::min(size_t(std::clamp(position,0.,1.)*frames),frames-1);
 }
 std::array<double,2> sampleSoundtrack(bool audible){
  if(!audible||!enabled||soundtrackPaused||!soundtrackActive)return {};
  const auto&track=soundtrackTrack(soundtrackIndex);
  if(!track.frames())return {};
  const size_t offset=soundtrackCursor*2;
  const std::array<double,2> sample{double(track.pcm[offset]),double(track.pcm[offset+1])};
  if(++soundtrackCursor==track.frames())stepSoundtrack(1);
  return sample;
 }
 std::array<double,2> sampleBase(bool audible){
  if(!audible||!enabled)return {};
  if(raceMode==1&&currentScene==int(MusicScene::Race))return raceTracks[raceSong].sample(raceCursor);
  if(current<0)return {};
  if(cue>=0){auto&pcm=cues[cue].pcm;std::array<double,2> out{double(pcm[cueCursor*2]),double(pcm[cueCursor*2+1])};
   if(cue==8&&finalMode){size_t fade=std::min(fadeFrames,cues[8].frames());
    if(checkpointRemaining<=fade){double t=double(fade-checkpointRemaining)/fade;auto incoming=finalTrack.sample(finalCursor);
     for(int c=0;c<2;c++)out[c]=out[c]*(1-t)+incoming[c]*t;}
   }
   ++cueCursor;if(--checkpointRemaining==0){cue=-1;current=finalMode?0:-1;previous=-1;}return out;
  }
  if(finalMode)return finalTrack.sample(finalCursor);
  auto next=tracks[current].sample(cursors[current]);
  if(transition<fadeFrames){auto old=previous<0?std::array<double,2>{}:tracks[previous].sample(cursors[previous]);double t=double(transition)/fadeFrames;for(int c=0;c<2;c++)next[c]=old[c]*(1-t)+next[c]*t;if(++transition==fadeFrames)previous=-1;}
  if(checkpointRemaining){
   // Ten seconds total, including the final one-second fade to silence.
   double gain=std::min(1.0,double(checkpointRemaining)/fadeFrames);
   for(auto&v:next)v*=gain;
   if(--checkpointRemaining==0){current=previous=-1;transition=0;}
  }
  return next;
 }
 std::array<double,2> sample(bool audible){
  if(!audible||!enabled)return {};
  auto out=sampleBase(true);
  if(goal>=0&&goalRemaining){
   double restore=std::min(1.,double(goalRemaining)/(fadeFrames*.5)),gain=std::min(1.,double(goalRemaining)/(fadeFrames*.1));
   for(int c=0;c<2;c++)out[c]=out[c]*(1-.75*restore)+goals[goal].pcm[goalCursor*2+c]*gain;
   ++goalCursor;if(--goalRemaining==0)goal=-1;
  }
  return out;
 }

};
}
