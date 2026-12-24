// Capture the actual procedural course geometry using a temporary GL context.
#pragma once
#include "CourseScene.h"
#include <map>
namespace apex_scene_capture {
inline bool enabled=false;inline apex::CourseScene scene;inline std::map<std::string,uint32_t> groups;inline std::map<std::string,int> counters;
inline uint32_t object=0;inline bool include=false;inline GLenum primitive=0;inline double matrix[16];inline float rgba[4]={1,1,1,1},lineWidth=1;inline std::vector<apex::SceneVertex> vertices;
inline void group(const std::string&base,bool unique=false){
    if(!enabled)return;include=base!="ROAD"&&base!="GATE_TEMPLATE";
    if(!include)return;std::string name=base;if(unique)name+="_"+std::to_string(++counters[base]);
    auto found=groups.find(name);if(found==groups.end()){object=uint32_t(scene.names.size());groups[name]=object;scene.names.push_back(name);}else object=found->second;
}
inline void start(int kind){scene={};scene.kind=kind;groups.clear();counters.clear();enabled=true;group("Ground");}
inline void begin(GLenum mode){if(enabled){primitive=mode;vertices.clear();::glGetDoublev(GL_MODELVIEW_MATRIX,matrix);}::glBegin(mode);}
inline void vertex(double x,double y,double z){if(enabled&&include)vertices.push_back({float(matrix[0]*x+matrix[4]*y+matrix[8]*z+matrix[12]),float(matrix[1]*x+matrix[5]*y+matrix[9]*z+matrix[13]),float(matrix[2]*x+matrix[6]*y+matrix[10]*z+matrix[14]),rgba[0],rgba[1],rgba[2],rgba[3]});::glVertex3d(x,y,z);}
inline void color3(float r,float g,float b){rgba[0]=r;rgba[1]=g;rgba[2]=b;rgba[3]=1;::glColor3f(r,g,b);}
inline void color4(float r,float g,float b,float a){rgba[0]=r;rgba[1]=g;rgba[2]=b;rgba[3]=a;::glColor4f(r,g,b,a);}
inline void width(float w){lineWidth=w;::glLineWidth(w);}
inline void triangle(size_t a,size_t b,size_t c){scene.triangles.push_back({object,{vertices[a],vertices[b],vertices[c]}});}
inline void line(size_t a,size_t b){
    auto u=vertices[a],v=vertices[b];double dx=v.x-u.x,dz=v.z-u.z,length=std::hypot(dx,dz);if(length<1e-8)return;float x=float(-dz/length*lineWidth*.075),z=float(dx/length*lineWidth*.075);auto p=u,q=u,r=v,s=v;p.x+=x;p.z+=z;q.x-=x;q.z-=z;r.x-=x;r.z-=z;s.x+=x;s.z+=z;scene.triangles.push_back({object,{p,q,r}});scene.triangles.push_back({object,{p,r,s}});
}
inline void end(){::glEnd();if(!enabled||!include)return;size_t n=vertices.size();
    if(primitive==GL_TRIANGLES)for(size_t i=0;i+2<n;i+=3)triangle(i,i+1,i+2);
    else if(primitive==GL_QUADS)for(size_t i=0;i+3<n;i+=4){triangle(i,i+1,i+2);triangle(i,i+2,i+3);}
    else if(primitive==GL_TRIANGLE_FAN||primitive==GL_POLYGON)for(size_t i=1;i+1<n;i++)triangle(0,i,i+1);
    else if(primitive==GL_TRIANGLE_STRIP)for(size_t i=0;i+2<n;i++)triangle(i%2?i+1:i,i%2?i:i+1,i+2);
    else if(primitive==GL_LINE_STRIP||primitive==GL_LINE_LOOP){for(size_t i=1;i<n;i++)line(i-1,i);if(primitive==GL_LINE_LOOP&&n>1)line(n-1,0);}
    else if(primitive==GL_LINES)for(size_t i=0;i+1<n;i+=2)line(i,i+1);
}
inline void newList(GLuint list,GLenum mode){::glNewList(list,enabled?GL_COMPILE_AND_EXECUTE:mode);}
}
#define glBegin apex_scene_capture::begin
#define glEnd apex_scene_capture::end
#define glVertex3d apex_scene_capture::vertex
#define glColor3f apex_scene_capture::color3
#define glColor4f apex_scene_capture::color4
#define glLineWidth apex_scene_capture::width
#define glNewList apex_scene_capture::newList
