// Course 0 APW2 models and optional APL1 world-space palm replacements.
struct ParkTrees {
    struct Point {float x,y,z,u,v;};
    using Mesh=std::vector<Point>;
    struct Instance {uint32_t type;float x,y,z,height,c,s;};
    static_assert(sizeof(Point)==20&&sizeof(Instance)==28);
    Mesh models[6][4];
    std::vector<Instance> items;
    std::vector<std::array<Mesh,3>> palms;
    size_t palmCount=0;
    bool ready()const{return id[Wood]&&!items.empty();}
    bool load(const std::filesystem::path& root,auto upload){
        GLint limit=0;glGetIntegerv(GL_MAX_TEXTURE_SIZE,&limit);
        if(limit<6144)return false;
        std::ifstream in(root/"course-0.woodland",std::ios::binary);
        auto read=[](auto& f,auto* dst,size_t n=1){return bool(f.read(reinterpret_cast<char*>(dst),n*sizeof(*dst)));};
        auto mesh=[&](auto& f,Mesh& m){
            uint32_t n;
            if(!read(f,&n)||!n||n>4096||n%3)return false;
            m.resize(n);return read(f,m.data(),n);
        };
        uint32_t h[4];
        if(!read(in,h,4)||h[0]!=0x32575041||h[1]!=6144||h[2]!=2304||!h[3]||h[3]>4096)return false;
        for(auto& family:models)for(auto& m:family)if(!mesh(in,m))return false;
        items.resize(h[3]);
        if(!read(in,items.data(),items.size()))return false;
        for(auto t:items)if(t.type>=6||!(t.height>0&&t.height<60))return false;
        std::vector<unsigned char> rgba(h[1]*h[2]*4);
        if(!read(in,rgba.data(),rgba.size()))return false;
        palms.resize(items.size());
        std::ifstream file(root/"course-0.palms",std::ios::binary);
        if(file){
            uint32_t meta[2];
            if(!read(file,meta,2)||meta[0]!=0x314c5041||meta[1]>items.size())return false;
            palmCount=meta[1];
            for(unsigned i=0;i<palmCount;i++){
                uint32_t k;
                if(!read(file,&k)||k>=items.size()||!palms[k][0].empty())return false;
                for(auto& m:palms[k])if(!mesh(file,m))return false;
            }
        }
        upload(Wood,h[1],h[2],rgba.data());
        GLint width=0;glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&width);
        if(width!=6144){glDeleteTextures(1,&id[Wood]);id[Wood]=0;}
        return ready();
    }
};
inline ParkTrees parkTrees;

// Both levels live in the background VBO. Only the visible ranges change per view.
struct TreeDraw {
    struct Range {GLint first;GLsizei count;};
    struct Tree {Vec centre;double radius;Range crown[2],bark;};
    std::vector<Tree> group;
    using Multi=void(APIENTRY*)(GLenum,const GLint*,const GLsizei*,GLsizei);
    Multi multi=nullptr;
    int tier=0;
    void build(auto& data){
        multi=reinterpret_cast<Multi>(wglGetProcAddress("glMultiDrawArrays"));
        tier=race.party?std::min(2,int(race.players)-1):0;
        double spacing=tier==0?10:tier==1?12:16;
        for(size_t i=0;i<parkTrees.items.size();i++){
            auto t=parkTrees.items[i];
            if(tier&&(i+1)%(tier==1?4:2)==0)continue;
            // The APW2 park export stores the foreground row first.
            if(parkTrees.items.size()==688&&i>=396&&std::any_of(group.begin(),group.end(),[&](const Tree& a){
                double x=t.x-a.centre.x,z=t.z-a.centre.z;return x*x+z*z<=spacing*spacing;
            }))continue;
            Tree tree{{t.x,t.y+.5*t.height,t.z},0,{},{}};
            auto& palm=parkTrees.palms[i];
            bool custom=id[PalmLeaf]&&id[PalmTrunk]&&!palm[0].empty();
            // Use the full crown for both LODs so distant palms retain their colour.
            Vec hub{};
            int roots=0;
            if(custom)for(const auto& v:palm[1])if(v.u<.01f){
                hub=hub+Vec{v.x,v.y,v.z};++roots;
            }
            if(roots)hub=hub*(1./roots);
            auto append=[&](const auto& mesh,bool trunk){
                Range span{GLint(data.size()),GLsizei(mesh.size())};
                for(auto p:mesh){
                    float light=trunk?.68f+.18f*p.v:.93f-.18f*p.u;
                    if(!custom){
                        light=.57f+.23f*p.y;
                        float x=p.x,z=p.z;
                        p.x=t.x+t.height*(t.c*x-t.s*z);p.z=t.z+t.height*(t.s*x+t.c*z);p.y=t.y+t.height*p.y;
                    }
                    tree.radius=std::max(tree.radius,double(length(Vec{p.x,p.y,p.z}-tree.centre)));
                    float red=light*(custom?.92f:.91f),blue=.86f*light;
                    if(custom&&!trunk&&roots){
                        // Warm sun-facing blades, neutral dark undersides and crown centre.
                        double x=p.x-hub.x,z=p.z-hub.z;
                        double facing=(-.65*x-.5*z)/std::sqrt(.64+x*x+z*z);
                        float sun=float(clamp(.49+.30*facing+.27*(p.y-hub.y)+.19*p.u,0.,1.));
                        float gain=(.56f+.43f*sun)*(.72f+.28f*std::min(1.f,p.u*3.f));
                        red=gain*(1.06f+.24f*sun);
                        light=gain*.88f;
                        blue=gain*(1.10f-.16f*sun);
                    }
                    data.push_back({{p.u,p.v},{red,light,blue,1},{0,1,0},{p.x,p.y,p.z}});
                }
                return span;
            };
            if(custom)tree.bark=append(palm[0],true);
            for(int k=0;k<2;k++)tree.crown[k]=append(custom?palm[k+1]:parkTrees.models[t.type][k+2],false);
            group.push_back(tree);
        }
    }
    struct List {
        std::vector<GLint> first;
        std::vector<GLsizei> count;
        void add(Range r){first.push_back(r.first);count.push_back(r.count);}
    } lists[3];
    // Include trees outside the camera frustum in the cached sunlight pass.
    void castShadows(){
        if(group.empty())return;
        for(auto& l:lists){l.first.clear();l.count.clear();}
        for(const auto& t:group){
            lists[t.bark.count?1:0].add(t.crown[0]);
            if(t.bark.count)lists[2].add(t.bark);
        }
        submit([](bool){});
    }
    void render(Vec eye,auto woodlandShader){
        if(group.empty())return;
        GLfloat m[16],p[16];glGetFloatv(GL_MODELVIEW_MATRIX,m);glGetFloatv(GL_PROJECTION_MATRIX,p);
        double limit=tier==0?500:tier==1?200:100;
        for(auto& l:lists){l.first.clear();l.count.clear();}
        for(auto& t:group){
            auto v=t.centre;
            auto row=[&](int j){return m[j]*v.x+m[4+j]*v.y+m[8+j]*v.z+m[12+j];};
            double depth=-row(2),r=t.radius;
            if(depth < -r)continue;
            if(p[11]==-1&&p[8]==0&&p[9]==0&&
                (std::abs(p[0]*row(0))>depth+r*(1+std::abs(p[0]))||
                 std::abs(p[5]*row(1))>depth+r*(1+std::abs(p[5]))))continue;
            Vec d=v-eye;
            if(t.bark.count)lists[2].add(t.bark);
            lists[t.bark.count?1:0].add(t.crown[d.x*d.x+d.y*d.y+d.z*d.z>limit*limit]);
        }
        submit(woodlandShader);
    }
    void submit(auto woodlandShader){
        glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT);
        glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glDisable(GL_LIGHTING);glEnable(GL_TEXTURE_2D);
        glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.25f);
        for(int k=0;k<3;k++){
            auto& l=lists[k];
            if(l.first.empty())continue;
            if(k==2)glDisable(GL_ALPHA_TEST);
            glBindTexture(GL_TEXTURE_2D,id[Wood+k]);
            if(k==0)woodlandShader(true);
            if(multi)multi(GL_TRIANGLES,l.first.data(),l.count.data(),GLsizei(l.first.size()));
            else for(size_t i=0;i<l.first.size();i++)glDrawArrays(GL_TRIANGLES,l.first[i],l.count[i]);
            if(k==0)woodlandShader(false);
        }
        glPopAttrib();
    }
};
