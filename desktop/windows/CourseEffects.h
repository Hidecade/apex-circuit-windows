#pragma once
// Compatibility-profile effects for the course VBO and the sky dome.
// Keep all texture uploads outside the frame loop.
namespace courseFX {
#define ENTRY(type,name) static auto name=reinterpret_cast<PFNGL##type##PROC>(wglGetProcAddress("gl" #name))
GLuint program=0,resolveProgram=0;
struct SceneBuffer {GLuint texture=0;int w=0,h=0;};
SceneBuffer sceneBuffers[2];
bool resolveSuspended=false;
GLint nightLoc=-1,gradeOnlyLoc=-1;
GLint lampLoc=-1;
PFNGLUNIFORM4FVPROC setLamps=nullptr;
GLint viewLoc=-1,sunLoc=-1,shadowLoc=-1,reflectLoc=-1;
PFNGLUNIFORMMATRIX4FVPROC matrix=nullptr;
GLfloat view[16]{};
GLint selfLoc=-1,selfMatrixLoc=-1;
GLuint vehicleDepth=0,vehicleFbo=0;
GLfloat eyeToLight[16]{};
struct SunMap {
    GLuint depth=0;
    bool attempted=false;
    GLfloat projection[16]{};
    void clear(){if(depth)glDeleteTextures(1,&depth);*this={};}
};
SunMap* sun=nullptr;
void captureCamera(){
    glGetFloatv(GL_MODELVIEW_MATRIX,view);
    sun=nullptr;
}
GLint modeLoc=-1,clockLoc=-1,originLoc=-1,fogLoc=-1;
PFNGLUSEPROGRAMPROC use=nullptr;
PFNGLUNIFORM1IPROC integer=nullptr;
PFNGLUNIFORM1FPROC scalar=nullptr;
PFNGLUNIFORM3FPROC triple=nullptr;
PFNGLACTIVETEXTUREPROC active=nullptr;
PFNGLDELETEPROGRAMPROC release=nullptr;
void init(){
    if(_wgetenv(L"APEX_LEGACY")||!courseTex::id[courseTex::Asphalt])return;
    ENTRY(UNIFORM4FV,Uniform4fv);setLamps=Uniform4fv;if(!setLamps)return;
    ENTRY(UNIFORMMATRIX4FV,UniformMatrix4fv);matrix=UniformMatrix4fv;if(!matrix)return;
    ENTRY(CREATESHADER,CreateShader);ENTRY(SHADERSOURCE,ShaderSource);
    ENTRY(COMPILESHADER,CompileShader);ENTRY(GETSHADERIV,GetShaderiv);
    ENTRY(GETSHADERINFOLOG,GetShaderInfoLog);ENTRY(DELETESHADER,DeleteShader);
    ENTRY(CREATEPROGRAM,CreateProgram);ENTRY(ATTACHSHADER,AttachShader);
    ENTRY(LINKPROGRAM,LinkProgram);ENTRY(GETPROGRAMIV,GetProgramiv);
    ENTRY(GETPROGRAMINFOLOG,GetProgramInfoLog);ENTRY(GETUNIFORMLOCATION,GetUniformLocation);
    ENTRY(USEPROGRAM,UseProgram);ENTRY(UNIFORM1I,Uniform1i);ENTRY(UNIFORM1F,Uniform1f);
    ENTRY(UNIFORM3F,Uniform3f);ENTRY(ACTIVETEXTURE,ActiveTexture);ENTRY(DELETEPROGRAM,DeleteProgram);
    if(!CreateShader||!ShaderSource||!CompileShader||!GetShaderiv||!GetShaderInfoLog||!DeleteShader||
       !CreateProgram||!AttachShader||!LinkProgram||!GetProgramiv||!GetProgramInfoLog||!GetUniformLocation||
       !UseProgram||!Uniform1i||!Uniform1f||!Uniform3f||!ActiveTexture||!DeleteProgram)return;
    use=UseProgram;integer=Uniform1i;scalar=Uniform1f;triple=Uniform3f;active=ActiveTexture;release=DeleteProgram;
    const char* vs=R"GL(#version 130
out vec3 pos,eyePos,norm;
out vec2 uv;
out vec4 paint;
out float finishCode;
void main(){
    gl_Position=ftransform();
    pos=gl_Vertex.xyz;
    eyePos=(gl_ModelViewMatrix*gl_Vertex).xyz;
    norm=gl_NormalMatrix*gl_Normal;
    uv=gl_MultiTexCoord0.xy;
    paint=gl_Color;finishCode=gl_MultiTexCoord0.z;gl_ClipVertex=gl_ModelViewMatrix*gl_Vertex;
}
)GL";
    const char* fs=R"GL(#version 130
in vec3 pos,eyePos,norm;
in vec2 uv;
in vec4 paint;
in float finishCode;
uniform mat4 viewMatrix,sunMatrix;
uniform sampler2DShadow sunDepth,selfDepth;
uniform int selfEnabled;
uniform mat4 eyeToLight;
uniform int hasMap,reflectPaint;
float lightAt(vec3 world,float bias){
    if(hasMap==0)return 1.;
    vec3 q=(sunMatrix*vec4(world,1.)).xyz*.5+.5;
    if(any(lessThan(q,vec3(.001)))||any(greaterThan(q,vec3(.999))))return 1.;
    q.z-=bias;
    // Linear comparison already filters four depth texels at distance.
    if(abs(eyePos.z)>95.)return texture(sunDepth,q);
    vec2 px=vec2(.00017,0.);
    return .25*(texture(sunDepth,q+px.xyy)+texture(sunDepth,q-px.xyy)+texture(sunDepth,q+px.yxy)+texture(sunDepth,q-px.yxy));
}

uniform int mode,fogType;
uniform vec4 lamps[8];
uniform float seconds;
uniform vec3 camera;
uniform sampler2D tex,detail,aux,cloudCover;
float hash2(vec2 v){
    vec3 q=fract(v.xyx*.1031);
    q+=dot(q,q.yzx+33.33);
    return fract(q.z*(q.x+q.y));
}
float gritWeight(vec2 p){
    float px=max(length(dFdx(p)),length(dFdy(p)));
    return 1.-smoothstep(.012,.085,px);
}
float noise2d(vec2 xy){
    vec2 g=floor(xy),t=smoothstep(vec2(0),vec2(1),fract(xy));
    vec2 rows=mix(vec2(hash2(g),hash2(g+vec2(0,1))),vec2(hash2(g+vec2(1,0)),hash2(g+1.)),t.x);
    float pixel=max(length(dFdx(xy)),length(dFdy(xy)));
    return (mix(rows.x,rows.y,t.y)-.5)*(1.-smoothstep(.35,1.2,pixel));
}
vec4 plate(sampler2D image,float x,float y){
    float s=.95*fract(x);
    vec4 a=textureLod(image,vec2(s+.05,y),0.);
    return mix(a,textureLod(image,vec2(s-.90,y),0.),smoothstep(.9,.95,s));
}
// Keep the horizon strip and near waves in the same coastal palette.
vec3 coastalWater(vec3 rgb,float depression){
    float y=dot(rgb,vec3(.2126,.7152,.0722));
    vec3 water=mix(vec3(y),rgb,.51)*vec3(1.,1.035,.94);
    float haze=1.-smoothstep(.0,.14,depression);
    return mix(water,vec3(.69,.754,.79),.055+.16*haze);
}
vec3 horizon(vec3 d){
    float angle=atan(d.x,d.z),e=asin(clamp(d.y,-1.,1.)),az=angle/3.14159265;
    if(mode==14){
        vec3 bay=textureLod(tex,vec2(az+.23,clamp(.782-1.04*d.y,.012,.97)),0.).rgb;
        return bay+vec3(.025,.045,.079)*smoothstep(.025,.18,d.y)*(.53+bay.b);
    }
    if(mode==11){
        float phase=.57-az+.028*sin(angle);
        vec3 sky=mix(vec3(.73,.78,.835),textureLod(tex,vec2(.018+.964*fract(phase+seconds*.00085),clamp(.58-.97*e,.005,.513)),0.).rgb,smoothstep(.065,.17,e));
        vec3 farRay=normalize(5200.*d+camera);
        float a=atan(farRay.x,farRay.z),h=asin(farRay.y);
        float y=.762-1.72*h+.018*sin(3.*a)+.013*sin(a);
        vec3 rock=textureLod(tex,vec2(.018+.964*fract(.57-a/3.14159265+.028*sin(a)),min(.989,y)),0.).rgb;
        float edge=max(1.-smoothstep(.46,.66,rock.g),smoothstep(-.075,.12,rock.r-rock.b));
        rock=mix(rock,vec3(dot(rock,vec3(.2126,.7152,.0722))),.19);
        rock=mix(rock,vec3(.82,.712,.65),.70-.32*smoothstep(-.045,.2,h));
        return mix(sky,rock,smoothstep(.532,.553,y)*mix(edge,1.,smoothstep(.635,.71,y)));
    }
    float a=az+.16,wind=seconds*.00032;
    vec3 sky=mix(vec3(.84,.88,.92),vec3(.24,.60,.91),smoothstep(0.,.39,e));
    sky=mix(sky,vec3(.045,.30,.61),smoothstep(.32,1.19,e));
    vec4 cloud=plate(tex,2.*a+.33+.69*wind,clamp((.245-e)/.213,0.,1.));
    sky+=.46*(cloud.rgb-cloud.a*sky)*smoothstep(.03,.064,e)*(1.-smoothstep(.23,.245,e));
    float v=(.77-e)/.65;
    cloud=plate(tex,a+.29+wind,clamp(v,0.,1.));
    sky+=(cloud.rgb-cloud.a*sky)*smoothstep(0.,.045,min(v,1.-v));
    // Give the island panorama a finite range while keeping the sky at infinity.
    if(mode==10){
        vec3 coast=d+camera/8700.;
        e=asin(clamp(coast.y,-1.,1.));
        a=atan(coast.x,coast.z)/3.14159265+.16;
    }
    if(e<-.007)return coastalWater(plate(aux,a,min(1.,-6.*e)).rgb,-e);
    float grid=smoothstep(.54,.98,d.z);
    float y=(.804-1.19*((e+.007)*(1.+.37*grid)-.007))*684.-428.;
    if(y>0.){
        vec4 land=plate(detail,a,clamp(y,.5,127.5)/128.);
        vec3 rgb=land.rgb/max(.001,land.a);
        rgb*=.94-.17*smoothstep(.38,.88,rgb.r);
        sky=mix(sky,mix(rgb,vec3(.81,.90,1.),.54+.055*grid-.15*smoothstep(0.,.17,e)),land.a);
    }
    return sky;
}
void main(){
    if(mode==20){
        vec3 V=normalize(-eyePos),N=normalize(norm);
        if(dot(N,V)<0.)N=-N;
        vec3 L=normalize(gl_LightSource[0].position.xyz);
        vec3 albedo=paint.rgb;
        if(finishCode>=3.5&&finishCode<9.5)albedo*=texture(tex,uv).rgb;
        mat3 inv=transpose(mat3(viewMatrix));
        vec3 world=inv*(eyePos-viewMatrix[3].xyz);
        // Body panels sit above the track. A smaller bias keeps shadow edges
        // aligned with the road while the car moves through canopy gaps.
        float lit=lightAt(world,.00014);
        if(selfEnabled!=0){
            vec3 q=(eyeToLight*vec4(eyePos,1.)).xyz*.5+.5;
            q.z-=.00065+.00075*(1.-abs(dot(N,L)));
            vec3 dx=vec3(.65/512.,0.,0.),dy=dx.yxz;
            float exposed=.25*(texture(selfDepth,q+dx)+texture(selfDepth,q-dx)
                              +texture(selfDepth,q+dy)+texture(selfDepth,q-dy));
            lit=min(lit,.14+.86*exposed);
        }
        float nl=max(0.,dot(N,L));
        vec3 diffuse=gl_LightSource[0].diffuse.rgb;
        vec3 fill=gl_LightModel.ambient.rgb*mix(vec3(.72,.79,.89),vec3(1.),lit);
        // Hemisphere lighting keeps downward-facing panels grounded. Reuse
        // the current camera and road lamps instead of a second scene pass.
        vec3 worldN=inv*N;
        float upper=smoothstep(-.75,.85,worldN.y);
        fill*=mix(vec3(.69,.64,.60),vec3(1.1,1.13,1.17),upper);
        vec3 col=albedo*(fill+diffuse*nl*lit);
        vec3 reflection=inv*reflect(-V,N);
        float lampGloss=0.;
        if(reflectPaint==3){
            float pool=0.;
            for(int i=0;i<4;i++){
                vec3 delta=lamps[i].xyz-world;
                float d2=max(dot(delta,delta),.01);
                vec3 dir=delta*inversesqrt(d2);
                float energy=lamps[i].w*max(0.,1.-d2/1750.)/(1.+d2*.008);
                float facing=max(0.,dot(dir,worldN));
                float alignment=clamp(dot(reflection,dir),0.,1.);
                pool+=energy*facing;
                lampGloss+=energy*facing*(.27*exp2(-29.*(1.-alignment))+1.7*exp2(-195.*(1.-alignment)));
            }
            col+=albedo*vec3(.37,.24,.12)*min(pool,1.25);
        }
        float material=mod(finishCode,4.);
        // 8 tread, 9 printed sidewall, 10 shoulder, 11 inner sidewall, 12 rim.
        if(finishCode>7.5){
            float nv=clamp(dot(N,V),0.,1.);
            float rim=(1.-nv)*(1.-nv);
            float sky=smoothstep(-.35,.88,reflect(-V,N).y);
            vec3 halfDir=V+L;
            float nh=clamp(dot(N,halfDir)*inversesqrt(max(dot(halfDir,halfDir),1e-6)),0.,1.);
            float day=clamp(dot(diffuse,vec3(.2126,.7152,.0722)),0.,1.);
            float direct=(.32+.68*lit)*day*nl;
            float sheen=(.019+.154*sky+.108*rim)*(.25+.75*day)*(.82+.18*lit);
            float sun=direct*(.23*exp2(-24.*(1.-nh))+.09*exp2(-7.*(1.-nh)));
            vec3 response=vec3(.022,.021,.021)+sheen*vec3(.93,.97,1.04)+sun*vec3(1.,.96,.89);
            float mask=.48*(1.-smoothstep(.21,.58,albedo.r));
            float dist=length(eyePos);
            if(finishCode<8.5){
                mask=1.+(1.-smoothstep(5.,16.,dist))*(.23*noise2d(uv*vec2(9.,52.))+.26*noise2d(uv*vec2(350.,92.)));
            }else if(finishCode>11.5){
                response=vec3(.86,.92,1.)*(.045+.24*sky+.1*rim+.58*direct*exp2(-44.*(1.-nh)));
                mask=(.2+.8*smoothstep(.16,.44,albedo.r))*(.22+.78*day)*(.55+.45*lit);
            }else if(finishCode>10.5){
                float r=length(uv);
                float rib=1.-smoothstep(.002,.012,min(abs(r-.91),abs(r-.67)));
                mask=.48*(1.+(1.-smoothstep(4.,14.,dist))*(.34*rib+.23*noise2d(uv*78.)));
            }else if(finishCode>9.5)mask=mix(1.,.48,smoothstep(0.,1.,uv.y));
            col+=response*mask*(reflectPaint==3?.45:1.);
        }else if(material>.5&&reflectPaint!=0){
            vec3 r=reflection;
            float up=smoothstep(-.10,.20,r.y);
            float horizonBand=1.-smoothstep(.025,.23,abs(r.y-.08));
            float fres=.04+.96*pow(clamp(1.-dot(N,V),0.,1.),5.);
            vec2 coord=vec2(atan(r.x,r.z)/6.2831853,clamp(asin(clamp(r.y,-1.,1.))*.63662,0.,1.));
            vec3 sky=texture(detail,coord).rgb;
            vec3 ground=mix(vec3(.135,.145,.16),reflectPaint==2?vec3(.42,.29,.17):vec3(.18,.23,.15),smoothstep(-.62,-.14,r.y));
            vec3 env=mix(ground,sky*vec3(.94,1.,1.07),up)+vec3(.28,.30,.32)*horizonBand;
            bool metal=material>1.5;
            float gloss=metal?.19+.44*fres:.065+.42*fres+.045*up+.105*horizonBand;
            if(!metal){
                vec3 dye=(col+.055)/(.055+max(col.r,max(col.g,col.b)));
                env*=mix(dye,vec3(1.),.43+.57*fres);
                col*=.99+.16*up;
            }
            if(reflectPaint==3){
                vec2 bayUV=vec2(.23+atan(r.x,r.z)/3.141593,clamp(.782-1.04*r.y,.012,.97));
                vec3 city=textureLod(aux,bayUV,1.).rgb;
                env=mix(vec3(.065,.054,.059),city*1.22+vec3(.026,.051,.086),smoothstep(-.24,.04,r.y));
                env+=vec3(.11,.106,.098)*horizonBand;
                gloss=metal?.32+.48*fres:.12+.48*fres+.09*up;
            }else{
                // Narrow clear-coat sky band over a broader pigmented base.
                env+=vec3(.12,.16,.21)*smoothstep(-.035,.045,r.y)*(1.-smoothstep(.065,.31,r.y));
                gloss=min(.86,gloss+.075*fres+.04*up);
            }
            if(reflectPaint==3&&!metal){
                // Clear lacquer reflects the light colour above the pigmented base.
                // Filter the narrow band across pixels as the surface turns away.
                float grazing=1.-clamp(dot(N,V),0.,1.);
                float coat=.055+.34*grazing*grazing;
                float span=.045+min(.11,.55*fwidth(r.y));
                float strip=1.-smoothstep(.012,span,abs(r.y-.105));
                vec3 incident=env;
                vec3 crest=vec3(.38,.39,.43);
                env+=incident*(.21+.21*up)+crest*(.52*strip+.15*horizonBand);
                gloss=min(.83,gloss+coat*(.48+.35*up)+.081*strip);
            }
            col=mix(col,env*(.80+.20*horizonBand)*(.32+.68*lit),gloss);
            float nh=clamp(dot(N,normalize(V+L)),0.,1.);
            float w=1.+min(2.,95.*fwidth(nh)),a=nh-1.;
            float spec=2.05*exp2(290.*a/w)/w+.38*exp2(69.*a)+.095*exp2(17.*a);
            if(reflectPaint==3&&!metal)spec+=1.18*exp2(465.*a/w)/w+.26*exp2(54.*a);
            float power=dot(diffuse,vec3(.2126,.7152,.0722));
            float shine=1.-exp2(-2.5*spec*lit*power*smoothstep(.36,.78,power)*smoothstep(.01,.4,nl));
            col=mix(col,max(col,vec3(1.,.98,.94)),shine*(metal?.48:1.));
        }
        if(reflectPaint==3){
            float gain=finishCode>7.5?.105:material>1.5?1.:material>.5?1.65:.18;
            col+=vec3(1.,.79,.52)*(1.-exp2(-lampGloss*gain*1.8));
        }
        float z=abs(eyePos.z);
        float fog=fogType==0?1.:fogType==1?clamp((gl_Fog.end-z)*gl_Fog.scale,0.,1.):exp(-gl_Fog.density*gl_Fog.density*z*z);
        gl_FragColor=vec4(mix(gl_Fog.color.rgb,col,fog),1.);
        return;
    }
    if(mode==21||mode==22){
        vec3 ray=normalize(pos-camera);
        vec2 ground=pos.xz;
        vec3 result;
        if(mode==22){
            float chop=noise2d(ground*vec2(.25,1.75)+seconds*vec2(.24,.18));
            float swell=noise2d(ground.yx*vec2(.19,.055)-seconds*.055);
            vec2 bay=vec2(.23+atan(ray.x,ray.z)/3.14159265+.009*chop,.79+min(.19,abs(ray.y)*.53)+.033*swell);
            result=textureLod(tex,bay,0.).rgb*.85+vec3(.005,.017,.039);
            vec2 towers[4]=vec2[4](vec2(-561,516),vec2(-528,541),vec2(-718,728),vec2(-685,752));
            for(int i=0;i<4;i++){
                vec2 delta=ground-towers[i];
                float x=dot(delta,vec2(ray.z,-ray.x))+15.*chop+8.*swell;
                float z=dot(delta,ray.xz);
                result+=vec3(.98,.54,.17)*exp(-.16*abs(x))*smoothstep(-12.,8.,z)*(1.-smoothstep(32.,100.,z*abs(ray.y)))*(.32+1.3*abs(chop));
            }
        }else{
            vec2 p=ground/2.65;
            float fine=texture(tex,p).r-.35;
            float aggregate=texture(tex,vec2(p.x+p.y,p.y-p.x)*.29).r-.35;
            vec3 relief=texture(detail,p).rgb;
            float rock=.61*fine+.29*aggregate+dot(relief.rg-.5,vec2(.36,.19));
            rock+=gritWeight(ground)*(.21*fine+.18*(relief.b-.799));
            float field=noise2d(ground*.25)+.38*fine;
            float wear=noise2d(uv*vec2(.17,5.4)+vec2(field,-field)*.42);
            float polish=clamp(.45+.92*field+.61*wear,0.,1.)*(1.-smoothstep(.5,3.6,abs(uv.y)));
            float light=smoothstep(.08,.51,paint.r);
            vec3 base=mix(vec3(.092,.103,.128),vec3(.258,.238,.222),light);
            base+=(rock+.05*field)*(.51+.47*light)+.042*wear-.012*polish-.033*smoothstep(5.6,7.6,abs(uv.y));
            vec3 n=normalize(cross(dFdx(pos),dFdy(pos)));
            vec3 r=reflect(ray,n),side=normalize(cross(n,r)+vec3(.00001,0.,0.)),vertical=cross(r,side);
            float spec=0.;
            for(int i=0;i<8;i++){
                vec3 toLamp=lamps[i].xyz-pos;
                float range=dot(toLamp,r);
                vec2 miss=vec2(dot(toLamp,side),dot(toLamp,vertical))/(vec2(.73,2.15)+max(0.,range)*vec2(.059,.134));
                float attenuation=1./(1.+dot(miss,miss));
                spec+=lamps[i].w*attenuation*attenuation*clamp(.25*range,0.,1.)*clamp(1.-.009*range,0.,1.);
            }
            float fres=pow(clamp(1.-abs(dot(n,ray)),0.,1.),4.);
            float wash=light*light*(.78+.18*field+.14*wear)*(.049+.14*fres);
            float scatter=clamp(1.+rock*6.1+.29*field+.57*wear,.13,2.65);
            result=base+vec3(1.,.72,.47)*(wash+spec*(.70+.19*polish))*scatter+vec3(.076,.088,.12)*fres*(.36+.42*light+.32*polish);
        }
        float visibility=clamp((gl_Fog.end-abs(eyePos.z))*gl_Fog.scale,0.,1.);
        gl_FragColor=vec4(mix(gl_Fog.color.rgb,result,visibility),paint.a);
        return;
    }
    if(mode>=10&&mode<23){gl_FragColor=vec4(horizon(normalize(pos-camera)),1.);return;}
    vec2 p=pos.xz;
    vec3 c=paint.rgb;
    if(mode==62){
        vec3 ray=normalize(pos-camera);
        bool front=abs(pos.x+25.85)<.001;
        vec3 n=front?vec3(1,0,0):vec3(0,0,1);
        vec3 r=reflect(ray,n);
        vec2 st=vec2(.23+atan(r.x,r.z)/3.141593,clamp(.782-r.y*1.04,.012,.97));
        vec3 bay=texture(tex,st).rgb;
        float grazing=pow(1.-abs(dot(n,ray)),3.);
        float strip=exp(-abs(pos.y-17.58)*3.);
        float light=pow(max(0.,cos((front?pos.z:pos.x)*.37+r.x*4.)),12.);
        vec3 glass=vec3(.082,.165,.245)+bay*.84+vec3(.6,.47,.29)*(strip+.23*light);
        float vis=clamp((gl_Fog.end-abs(eyePos.z))*gl_Fog.scale,0.,1.);
        gl_FragColor=vec4(mix(gl_Fog.color.rgb,glass,vis),.22+.27*grazing+.16*strip);
        return;
    }
    if(mode==40){
        float h=pos.y;
        float side=abs(mod(p.y+45.5,31.)-15.5);
        vec2 st=vec2(abs(dFdx(pos.x))+abs(dFdy(pos.x))>.0001&&side<10.01?pos.x:pos.z,h);
        float grain=texture(tex,st*.27).r-.5;
        float seam=abs(fract((h-8.)*.5+.5)-.5);
        float joint=1.-smoothstep(.004,.012+fwidth(seam),seam);
        float light=exp(-abs(h-15.4)*.49)*(.58+.42*cos((side-11.)*1.5));
        float foot=1.-smoothstep(8.,9.6,h);
        c=c*(.79+.32*grain-.18*joint-.37*foot)+vec3(.34,.31,.26)*light;
    }else if(mode==41){
        vec3 n=normalize(cross(dFdx(pos),dFdy(pos))+vec3(0.,1e-8,0.));
        vec3 view=normalize(camera-pos);
        vec3 enamel=c.r>1.55*c.g?vec3(.76,.082,.055):vec3(.84,.85,.87);
        float lamp=0.;
        for(int i=0;i<8;i++){
            vec3 d=lamps[i].xyz-pos;
            lamp=max(lamp,lamps[i].w*max(0.,1.-dot(d,d)/1225.));
        }
        float grain=texture(tex,uv/2.6).r-.5;
        float rim=pow(clamp(1.-abs(dot(n,view)),0.,1.),3.);
        float seam=abs(fract(uv.x*.25+.5)-.5);
        float bolt=length(vec2(seam*4.,(fract((uv.y-.14)/.32)-.5)*.32));
        float nearWeight=1.-smoothstep(10.,40.,length(eyePos));
        vec3 light=vec3(.25,.27,.34)+vec3(.58,.46,.33)*lamp;
        c=enamel*light*(c.b+.31*grain+.13*noise2d(uv*vec2(4.,.7)))+rim*vec3(.12,.12,.14);
        c*=1.-nearWeight*.36*(1.-smoothstep(.002,.008,seam));
        c=mix(c,vec3(.28,.29,.32),nearWeight*(1.-smoothstep(.014,.027,bolt)));
    }else if(mode>=42&&mode<=79){
        vec3 n=normalize(cross(dFdx(pos),dFdy(pos))+vec3(0.,1e-8,0.));
        vec2 wall=vec2(abs(n.x)>abs(n.z)?pos.z:pos.x,pos.y);
        float h=pos.y,x=wall.x,z=length(eyePos);
        float fade=1.-smoothstep(40.,145.,z);
        if(mode==42||mode==43){
            vec2 st=mode==43?p:wall;
            float dirt=noise2d(st*1.18)+.45*noise2d(st*13.);
            float grit=texture(tex,st/2.6).r;
            float joint=abs(fract(st.x*.32)-.5);
            float seam=(1.-smoothstep(.003,.006+fwidth(joint),joint))*(1.-smoothstep(.07,.15,fwidth(joint)));
            float scar=smoothstep(.19,.5,dirt+.16*noise2d(st*vec2(.45,34.)));
            float lit=smoothstep(.1,.77,c.r+dirt*.14);
            c=mix(c.r>1.55*c.g?vec3(.73,.092,.071):vec3(.87,.858,.825),vec3(.32,.30,.275),.36*scar);
            c*=(.82+.29*grit+.16*dirt-.3*seam)*(vec3(.199,.216,.255)+vec3(.53,.426,.337)*lit);
            if(mode==42){
                float streak=noise2d(uv*vec2(6.,.8)),base=1.-smoothstep(.05,.46,uv.y+.13*dirt);
                c=mix(c,vec3(.24,.217,.19),.46*smoothstep(.24,.46,dirt+.35*streak+.23*base))*(1.-.35*base+.165*streak);
            }
        }else if(mode==45){
            float rib=abs(fract(dot(p,vec2(.801,.598))*.54)-.5);
            float weld=1.-smoothstep(.009,.024+fwidth(h)*.17,abs(fract(h*.17)-.5));
            c=vec3(1.,.51,.158)*(.59+.38*smoothstep(.013,.11,rib)+.17*cos(h*.19)+.16*abs(n.z)-.17*weld);
        }else if(mode==46||mode==54){
            float s=dot(p,vec2(-.598,.801))/(mode==46?7.:10.);
            float gap=abs(fract(s)-.5);
            c=mode==46?vec3(.32,.235,.155)+vec3(1.,.77,.42)*(1.-smoothstep(.025,.06+fwidth(s),gap)):
                vec3(.14,.162,.195)+vec3(.85,.56,.24)*(1.-smoothstep(.01,.029+fwidth(s),gap));
        }else if(mode==47){
            vec2 st=vec2(fract((pos.z+40.)/31.)*1.55,(16.-h)/8.);
            c=texture(tex,st).rgb*1.09+vec3(1.,.9,.75)*.35*exp(-abs(st.y-.13)*15.);
        }else if(mode==48){
            vec3 room=texture(tex,vec2(x*.057,.035+.048*(34.-h))).rgb;
            c=(room*vec3(1.6,1.35,.97)+vec3(.21,.162,.106))*(.32+.68*smoothstep(.015,.04,abs(fract(x*.45)-.5)));
        }else if(mode==49||mode==51){
            float spot=pow(.5+.5*cos((x-1.)*.61),4.)*exp(-abs(h-(mode==49?16.:13.))*.31);
            c=c*(.63+.59*texture(tex,wall/6.).r)+vec3(.62,.48,.3)*spot;
        }else if(mode==50){
            float spot=abs(fract(pos.z*.17)-.5);
            c=vec3(.102,.116,.143)+vec3(.96,.97,1.)*(1.-smoothstep(.018,.03+fwidth(spot),abs(spot-.073)))+.22*exp(-spot*6.);
        }else if(mode==52){
            vec3 leaves=texture(tex,(abs(n.y)>.65?p:wall)/22.).rgb;
            c=c*.24+leaves*vec3(.26,.31,.39)*(.59+1.4*c.g+(leaves.g-.25)*.55)+vec3(.035,.024,.007)*smoothstep(.10,.26,c.g);
            c*=mix(.73,1.04,smoothstep(.03,.17,c.g));
        }else if(mode==53){
            vec2 pane=abs(fract(wall/vec2(2.7,3.5))-.5);
            c=c*(.41+.25*abs(n.z)+.19*smoothstep(.01,.07,min(pane.x,pane.y)))+vec3(.006,.015,.032)*abs(n.z)+vec3(.12,.081,.048)*exp(-abs(h-6.)*.37);
        }else if(mode==55){
            float offset=abs(mod(p.y+45.5,31.)-15.5);
            float side=1.-smoothstep(8.1,10.,offset);
            float entry=smoothstep(44.,47.,p.x)*(1.-smoothstep(51.,53.,p.x));
            float shine=exp(-abs(offset-4.8)*.64)*entry;
            float stripe=1.-smoothstep(.055,.12+fwidth(offset),abs(offset-8.45));
            float grit=texture(tex,p/3.8).r-.5;
            c=(vec3(.14,.155,.18)+side*(.12+.22*entry)+.16*grit+.13*shine);
            c=mix(c,vec3(.91,.68,.17),stripe*.85);
        }else if(mode==56){
            c=vec3(.133,.138,.157)*(.36+texture(tex,wall/4.).r+.32*n.z+.35*noise2d(wall*.53));
        }else if(mode==57){
            float weight=1.-smoothstep(.12,.79,max(fwidth(uv.x),fwidth(uv.y)));
            vec3 room=texture(tex,vec2(x*.065+.025*normalize(pos-camera).x,.035+.28*(1.-uv.y))).rgb;
            float bar=1.-smoothstep(.015,.04+fwidth(uv.x),abs(uv.x-.5));
            c*=mix(vec3(1.16),(.69+room*.98)*(1.-.55*bar-.32*smoothstep(.83,.87,uv.y)),weight);
            c+=vec3(.033,.055,.09)*clamp(1.-c.r*3.,0.,1.)*abs(n.z);
        }else if(mode==58){
            vec2 slab=vec2(abs(n.x)>.5?pos.z-35.:abs(pos.x)-18.,h-8.);
            vec2 form=slab/vec2(1.5,1.8);
            vec2 joint=1.-smoothstep(vec2(.002),.006+fwidth(form),abs(fract(form+.5)-.5));
            float light=exp(-abs(slab.y-7.7)*.34-slab.x*slab.x*.12);
            c=(.71+.42*texture(tex,slab*.43).r+.16*noise2d(slab*vec2(3.2,.44))-.23*max(joint.x,joint.y))*
                (vec3(.245,.242,.254)+vec3(.34,.217,.107)*light+vec3(.09,.062,.035)*abs(n.x));
        }else if(mode==59){
            float bay=abs(fract(pos.x/6.+.5)-.5)*6.;
            float lamp=(1.-smoothstep(.61,.74,bay))*(1.-smoothstep(.22,.34,abs(pos.z-35.)));
            c=vec3(.052,.067,.085)*(.66+.63*texture(tex,wall*.18).r)+smoothstep(.7,.9,abs(n.y))*(1.-smoothstep(17.,17.2,h))*vec3(1.,.68,.36)*(lamp*1.42+.27*exp(-bay*.82));
        }else if(mode==60||mode==61){
            vec2 st=p+vec2(.56,-.82)*h;
            vec3 albedo;
            if(mode==61){
                vec3 crown=texture(tex,st/10.).rgb;
                vec3 leaf=texture(tex,vec2(.79*p.x-.61*p.y,h+.34*p.y)/3.6).rgb;
                albedo=mix(crown*(.48+1.72*leaf.g)+.24*leaf,vec3(.19,.134,.09)*(.58+leaf.g),1.-smoothstep(0.,.034,c.g-c.r));
            }else{
                vec3 lawn=texture(tex,st/29.).rgb;
                albedo=texture(detail,p/4.6).rgb*(.39+1.13*lawn.g)+.17*lawn;
            }
            float pool=0.;
            for(int i=0;i<4;i++){
                vec3 d=lamps[i].xyz-pos;
                float d2=dot(d,d);
                pool=max(pool,lamps[i].w*max(0.,1.-d2/1600.)/(1.+d2*.006));
            }
            c=c*.22+albedo*(vec3(.25,.303,.414)*(.62+c.g)+vec3(.68,.525,.32)*pool*(.68+.32*abs(n.y)));
            if(mode==61&&albedo.g>albedo.r)
                c*=mix(.73,1.04,smoothstep(.03,.17,c.g));
        }
        else if(mode==72){
            vec2 q=uv*vec2(4.,4.5),aa=max(fwidth(q),vec2(.001));
            vec2 wire=abs(fract(q+.5)-.5);
            vec2 cover=(1.-smoothstep(vec2(.012),.018+.62*aa,wire))*(1.-smoothstep(vec2(.4),vec2(1.),aa));
            float line=max(cover.x,cover.y)*(1.-smoothstep(.17,.48,max(aa.x,aa.y)));
            if(line<.38)discard;
            c=mix(vec3(.37,.40,.43),vec3(.115,.145,.165),line);
        }else if(mode==73){
            float seam=abs(fract(uv.x*.25+.5)-.5);
            float phase=uv.y*18.849556-1.570796;
            float bolts=length(vec2(seam*4.,(fract(uv.y*3.)-.5)*.26333));
            c=c*(.79+.24*sin(phase))+vec3(.23,.245,.26)*pow(.5+.5*cos(phase-.55),6.);
            c*=1.-(1.-smoothstep(28.,105.,z))*(.24*(1.-smoothstep(.002,.009,seam))+.35*(1.-smoothstep(.012,.028,bolts)));
            if(uv.y>1.5)c=vec3(.73,.77,.80);
        }else if(mode==74){
            c*=.98+1.2*(texture(tex,p/2.35).r-.35)+.09*noise2d(p*.6);
        }else if(mode==75){
            float seam=abs(fract(x/3.)-.5);
            c*=vec3(.91,.93,.94)*(.92+.22*noise2d(wall*vec2(2.6,.35))+.14*noise2d(wall*7.)*fade-.23*(1.-smoothstep(.003,.020,seam)));
        }else if(mode==76){
            c*=.90+.10*n.y-.42*fade*(1.-smoothstep(.01,.07,abs(fract(x/.9)-.5)));
        }else if(mode==77){
            c*=.78+.15*cos(h*36.)*fade+.08*noise2d(wall);
        }else if(mode==78){
            c*=.92+.15*noise2d(wall*1.6)-.29*(1.-smoothstep(.008,.032,abs(fract(x/2.)-.5)));
        }else if(mode==79){
            vec3 ray=normalize(pos-camera),r=reflect(ray,n);
            vec3 room=texture(tex,wall*vec2(.058,-.14)+ray.xy*.06).rgb;
            vec3 sky=mix(vec3(.13,.22,.17),vec3(.47,.69,.88),smoothstep(-.07,.24,r.y));
            sky+=texture(aux,r.xz*.38+.5).rgb*.24;
            float fres=pow(1.-clamp(abs(dot(ray,n)),0.,1.),4.);
            c=mix(room*.42+c*.44,sky,.34+.54*fres)+vec3(.014,.033,.053);
        }
    }else if(mode==38){

        vec4 village=texture(tex,uv);
        if(uv.x>.5&&uv.y>.5){
            if(village.a<.44)discard;
            village.rgb/=village.a;
        }
        c*=village.rgb;
    }else if(mode==31){
        float wet=smoothstep(81.,100.,p.x+1.9*noise2d(p*.12));
        float ripple=sin(p.x*17.+2.8*sin(p.y*1.25)+4.*noise2d(p*.84));
        float grain=texture(tex,p*.5).a-.5;
        float pixel=max(length(dFdx(p)),length(dFdy(p)));
        c=mix(vec3(.82,.756,.639),vec3(.48,.429,.354),wet);
        c*=1.+.16*noise2d(p*vec2(.45,.084))+.055*ripple*(1.-smoothstep(.04,.23,fwidth(p.x)))+.25*grain*(1.-smoothstep(.032,.15,pixel));
        c=mix(vec3(.32,.41,.16)*(1.+grain*.4),c,smoothstep(66.,70.,p.x+noise2d(p*.7)));
    }else if(mode==32||mode==33){
        bool lake=mode==33;
        vec2 wave=p*(lake?2.1:.86),wind=vec2(wave.y+.29*wave.x,wave.x-.29*wave.y);
        float t=seconds*(lake?.39:.59);
        float chop=noise2d(wind*vec2(.63,3.65)-vec2(.25,t));
        float swell=noise2d(wind*vec2(.18,.84)+t*vec2(.16,-.58));
        float crossWave=noise2d(wave.yx*vec2(.55,2.74)+t*vec2(-.18,.87));
        float roll=noise2d(wind*vec2(.049,.29)+t*vec2(.07,-.27));
        vec2 slope=vec2(chop+.54*swell+.39*crossWave,crossWave-.29*chop)*(lake?.095:.18);
        vec3 ray=normalize(pos-camera),N=normalize(vec3(slope.x+.078*roll,1.,slope.y+.046*swell));
        vec3 R=reflect(ray,N);
        vec3 sun=normalize(transpose(mat3(gl_ModelViewMatrix))*gl_LightSource[0].position.xyz);
        float sparkle=clamp(dot(R,sun),0.,1.);
        float fade=1.-smoothstep(.22,2.4,max(length(dFdx(wave)),length(dFdy(wave))));
        float shallow=lake?smoothstep(.32,.51,length(uv-.5)):1.-smoothstep(105.,210.,pos.x);
        vec3 base=lake?mix(vec3(.045,.204,.207),vec3(.22,.44,.36),shallow):
                       mix(vec3(.085,.205,.247),vec3(.15,.333,.33),shallow);
        vec3 bank=lake?vec3(.105,.235,.163):vec3(.235,.351,.392);
        vec3 sky=mix(bank,horizon(R),smoothstep(.025,.24,R.y));
        c=mix(base*(1.+.32*swell*fade),sky,.21+.47*pow(1.-clamp(dot(N,-ray),0.,1.),4.));
        if(!lake){
            vec3 farRay=ray+camera/8700.;
            float az=atan(farRay.x,farRay.z)/3.14159265+.16;
            float down=max(0.,-farRay.y),ripple=.006*(swell+.36*chop+roll);
            vec3 sea=plate(aux,az+ripple,.046+.9*(1.-exp(-6.*down))+5.*ripple).rgb;
            float nearMix=smoothstep(.015,.32,down+.035*roll);
            vec3 surface=coastalWater(sea,down);
            c=mix(surface,c,nearMix)+vec3(.061,.076,.079)*(roll+swell);
            float grazing=1.-smoothstep(.05,.5,down);
            c=mix(c,sky,(.07+.105*grazing)*smoothstep(.01,.1,down));
        }
        c+=vec3(1.,.86,.64)*(1.5*fade*pow(sparkle,620.)+.17*pow(sparkle,45.));
    }else if(mode==34){
        vec2 st=vec2(pos.x+pos.z,pos.y);
        if(uv.x>1.5)c=vec3(.98,.97,.91);
        else if(uv.x>.5){
            float rim=smoothstep(6.79,8.16,pos.y);
            c=c*(.79+.18*rim+.13*noise2d(st*vec2(2.,.34)))+vec3(.028,.106,.154)*rim;
            c+=.18*exp(-18.*abs(pos.y-8.04))*max(0.,1.-4.*fwidth(pos.y));
        }else{
            float px=fwidth(pos.y);
            float line=(1.-smoothstep(.003,.013+px,abs(fract(pos.y*.8)-.5)))*max(0.,1.-px*5.);
            vec2 cell=vec2(1.4,1.25);
            float holes=length((fract(st/cell)-.5)*cell);
            float tie=(1.-smoothstep(.026,.042+px,holes))*max(0.,1.-px*6.);
            c*=vec3(.99,.96,.91)*(.69+.50*texture(tex,st/3.5).r+.24*noise2d(st*vec2(3.4,.32))-.26*line-.49*tie);
            c*=(.68+.32*smoothstep(-1.,2.,pos.y))*(1.-.4*smoothstep(5.9,6.7,pos.y));
        }
    }else if(mode==35||mode==36){
        vec3 r=reflect(normalize(eyePos),normalize(norm));
        vec3 R=transpose(mat3(gl_ModelViewMatrix))*r;
        float shine=clamp(dot(r,normalize(gl_LightSource[0].position.xyz)),0.,1.);
        if(mode==35){
            vec2 st=vec2(pos.x+pos.z,pos.y);
            vec3 metal=mix(vec3(.25,.265,.244),vec3(.71,.77,.83),smoothstep(-.4,.36,R.y));
            c=mix(c,metal,.72)*(.89+.12*noise2d(st*18.)+.065*noise2d(st*vec2(2.1,.41)));
            c+=vec3(.4,.35,.27)*pow(shine,44.);
        }else{
            c=vec3(.92,.69,.36)*(.31+.66*smoothstep(-.36,.19,R.y))+vec3(1.,.92,.68)*pow(shine,64.);
            if(R.y>0.)c+=vec3(.44,.38,.27)*(horizon(R).r-.53);
        }
    }else if(mode==37){
        vec2 local=p-vec2(-56.59,-39.49);
        float radius=length(local);
        if(uv.x>.5)c=vec3(.25,.135,.076)*(.36+.75*smoothstep(19.,26.,radius)+.23*noise2d(p*2.));
        else{
            float panel=atan(local.x,local.y)*3.1831,phase=fract(panel+.5)-.5;
            float joint=1.-smoothstep(.008,.014+clamp(fwidth(panel),.002,.45),abs(phase));
            c*=.96+.12*sin(phase*6.283+.14*sin(pos.y*1.3))+.085*noise2d(local*1.7+pos.y*vec2(.05,.07))-.34*joint;
            float hem=pos.y-8.2+.44*cos(phase*6.283);
            float trim=1.-smoothstep(.055,.12+fwidth(hem),abs(hem));
            c=mix(c,vec3(.91,.64,.24),.78*max(trim,1.-smoothstep(.06,.14,abs(pos.y+.86))));
            c*=(.68+.32*smoothstep(-2.,1.5,pos.y))*(1.-.36*exp(-abs(hem)*2.4)-.18*exp(-abs(pos.y-9.)*2.));
            c*=.83+.23*dot(local/max(radius,1.),vec2(.8,.6));
        }
    }else if(mode==29){
        vec2 slope=vec2(pos.x+.63*pos.z,pos.y+.34*pos.z-.18*pos.x);
        vec2 fine=vec2(pos.z-.65*pos.x,pos.y-.21*pos.z+.26*pos.x);
        float trees=texture(tex,slope/172.).g,crowns=texture(tex,fine/89.).g;
        vec3 granite=texture(detail,slope/62.).rgb;
        vec4 rock=texture(aux,fine/29.);
        float low=1.-smoothstep(15.,38.,pos.y);
        vec2 ground=mat2(.8,-.6,.6,.8)*p;
        trees=mix(trees,texture(tex,ground/100.).g,low);
        crowns=mix(crowns,texture(tex,p/43.+vec2(.23,.51)).g,low);
        float ridge=mix(noise2d(slope*.016),noise2d(ground*.016),low)+.32*(rock.a-.5);
        float exposure=.66*clamp(uv.x,0.,1.)+.47*ridge+.46*(granite.r-.39)-.38*(trees-.29);
        float shade=clamp(1.74*trees+.93*crowns-.37+.22*ridge,0.,1.);
        float ao=smoothstep(-.39,.22,1.4*(rock.a-.48)+.38*ridge);
        vec3 forest=mix(vec3(.051,.115,.089),vec3(.422,.498,.232),shade)*mix(.53,1.,smoothstep(.13,.78,shade));
        forest*=vec3(.94,1.04,.90)*(.77+.31*ao+.19*crowns);
        vec3 stone=granite*(.70+.61*(rock.r+.26))+vec3(.062,.044,.021);
        stone*=.72+.51*ao+.41*(rock.r-.18);
        float light=clamp(.54+.56*ridge+.36*noise2d(fine*.033),0.,1.);
        vec3 tint=mix(vec3(.69,.79,.93),vec3(1.13,1.09,1.),light);
        vec2 cloudUV=vec2(.45+p.x*.00067+p.y*.00021+seconds*.00032,.52+p.y*.00064);
        float cover=textureLod(cloudCover,cloudUV,5.).a;
        tint*=mix(vec3(1.04,1.03,1.),vec3(.95,.96,.99),cover);
        c*=mix(forest,stone,smoothstep(.39,.61,exposure))*tint;
    }else if(mode==27){
        vec2 bay=vec2((pos.z-330.)/20.,(4.26-pos.y)/6.);
        vec2 st=(vec2(.5)+vec2(511.,171.)*vec2(fract(bay.x),clamp(bay.y,0.,1.)))/vec2(512.,172.);
        c=.88*textureGrad(tex,st,dFdx(bay),dFdy(bay)).rgb;
    }else if(mode==28){
        if(uv.x>1.5){
            vec2 tile=(p-vec2(-46.,330.))/5.;
            vec2 delta=abs(fract(tile+.5)-.5);
            float width=max(.001,fwidth(tile.x)+fwidth(tile.y));
            float seam=(1.-smoothstep(.001,.004+width,min(delta.x,delta.y)))*(1.-smoothstep(.015,.12,width));
            float grain=texture(tex,p/vec2(6.,4.)).r-.46;
            float daylight=smoothstep(-61.,-45.,p.x);
            float stain=noise2d(p*.83)+.35*noise2d(p*7.);
            c=vec3(.53,.55,.56)*(.58+.40*daylight+.31*grain+.10*stain-.14*seam);
        }else if(uv.x>.5){
            float rib=pos.z*.95,pixel=max(.001,fwidth(rib));
            float seam=(1.-smoothstep(.02,.02+pixel,abs(fract(rib+.5)-.5)))*(1.-smoothstep(.12,.6,pixel));
            float support=smoothstep(.016,.15,abs(fract(pos.x*.2)-.5));
            c=(pos.y<(pos.x>0.?15.7:4.35)?vec3(.31,.30,.285):vec3(.79,.81,.82))*
                (.76+.24*support-.18*seam+.055*noise2d(p*.52));
        }else{
            vec3 n=normalize(transpose(mat3(gl_ModelViewMatrix))*norm);
            vec2 wall=abs(n.y)>.82?p:vec2(dot(p,normalize(vec2(-n.z,n.x))),pos.y);
            float mineral=noise2d(wall*vec2(.64,.089));
            float tone=dot(texture(tex,wall/vec2(8.,5.)).rgb,vec3(.2126,.7152,.0722));
            float seam=smoothstep(.014,.039,abs(fract(wall.x*.25+.5)-.5));
            if(uv.y>.5){
                // Fixed world coordinates keep formwork and drips aligned across facets.
                vec2 face=vec2(pos.z,pos.y);
                float runoff=noise2d(face*vec2(3.1,.32));
                float joint=abs(fract(pos.z*.25+.5)-.5);
                float aa=fwidth(pos.z)*.25;
                float groove=(1.-smoothstep(.003,.009+aa,joint))*(1.-smoothstep(.01,.09,aa));
                float foot=1.-smoothstep(.02,.48,pos.y+.1*runoff);
                c=vec3(.745,.748,.737)*(.92+.18*tone+.105*runoff+.072*mineral-.14*groove-.32*foot);
            }else c=max(c,vec3(.29,.30,.30))*(.86+.21*tone+.10*mineral)*(.77+.23*seam);
        }
    }else if(mode==26){
        // APW2 foliage stores luminance detail, not the final colour.
        vec2 pixel=uv*vec2(6144.,2304.);
        float col=mod(pixel.x,1024.);
        int species=clamp(int(pixel.x/1024.),0,5);
        bool bark=pixel.y>=2048.&&col>=512.&&col<768.;
        float dist=length(eyePos);
        float mip=smoothstep(90.,110.,dist)+smoothstep(230.,270.,dist);
        float base=pixel.y<2048.?0.:(col<768.?1.:2.);
        vec4 sampleTree=textureLod(tex,uv,max(0.,mip-base));
        float footprint=max(length(dFdx(pixel)),length(dFdy(pixel)))*.40625*exp2(base);
        vec2 st=pos.xz;
        float shade=.32*noise2d(st*.55+pos.y*vec2(.21,-.52))
                   +.17*noise2d(st.yx*1.65+pos.y*vec2(-1.17,.72));
        if(sampleTree.a<mix(.36,.24,smoothstep(1.,7.,footprint)))discard;
        if(bark){
            c*=sampleTree.rgb*vec3(.595,.51,.4505);
        }else{
            const float means[6]=float[6](182.,177.,190.,171.,168.,175.);
            float g=sampleTree.g*255.;
            if(pixel.y<2048.){
                const float tiles[48]=float[48](
                    184.,170.,162.,165.,181.,170.,161.,166.,177.,160.,152.,150.,176.,159.,147.,155.,
                    190.,179.,175.,174.,190.,179.,172.,172.,176.,156.,134.,144.,172.,152.,135.,148.,
                    171.,148.,127.,133.,169.,147.,128.,139.,177.,172.,168.,171.,176.,170.,168.,167.);
                const float targets[6]=float[6](188.,181.,198.,175.,171.,172.);
                float avg=tiles[species*8+int(col/512.)+2*int(pixel.y/512.)];
                bool dark=species==3||species==4;
                float contrast=dark?.25:(species==1?.26:.08);
                g+=targets[species]-avg+contrast*(avg-g)+(dark?.12*(150.-avg):0.);
            }
            float height=clamp((paint.g-.57)/.23,0.,1.);
            float green=clamp(.298+.27*height+1.06*(g-means[species])/255.+shade,.14,.81);
            float value=.94*(.025+green*(.62-.055*green));
            value*=mix(.44,1.,smoothstep(.20,.63,green+.15*(height-.5)));
            c=value*mix(vec3(.64,1.,.69),vec3(.77,1.,.55),smoothstep(.24,.74,green));
        }
    }else if(mode==25){
        vec3 N=normalize(transpose(mat3(gl_ModelViewMatrix))*norm);
        vec2 axis=vec2(.96494,.2624),delta=p-vec2(30.424,491.342);
        vec2 local=vec2(dot(delta,axis),dot(delta,vec2(-axis.y,axis.x)));
        bool front=abs(dot(N.xz,axis))>.7;
        float s=front?local.y:local.x,y=pos.y,light=front?1.:.79;
        float aa=clamp(.5*fwidth(s),.006,.19);
        if(y<8.1){
            vec2 st=vec2(s,y),stepSize=vec2(2.2,1.85);
            vec2 cell=abs(fract(st/stepSize+.5)-.5)*stepSize;
            float seam=1.-smoothstep(.005,.022+aa,min(cell.x,cell.y));
            float tie=1.-smoothstep(.015,.041+aa,length(cell-.235));
            float grain=texture(tex,st/vec2(7.,4.)).r-.46;
            c=vec3(.73,.714,.688)*(.9+.26*grain+.06*noise2d(st*vec2(3.,.28))-.20*seam-.24*tie);
            vec2 largeVent=abs(st-vec2(-4.6,3.82))-vec2(3.18,1.78);
            vec2 smallVent=abs(st-vec2(6.,5.95))-vec2(1.14,.63);
            float vent=min(max(largeVent.x,largeVent.y),max(smallVent.x,smallVent.y));
            float slat=.16+.16*cos(32.*y)*(1.-smoothstep(.04,.19,fwidth(y)));
            vec3 grille=mix(vec3(.58,.60,.62),vec3(.055,.076,.095)+slat,smoothstep(.025,.08+aa,abs(s+4.6)));
            c=mix(vec3(.79),c,smoothstep(.08,.13+aa,vent));
            c=mix(grille,c,smoothstep(-.04,.01+aa,vent));
            vec2 door=abs(st-vec2(2.15,2.56))-vec2(.9,1.94);
            float edge=max(door.x,door.y);
            c=mix(vec3(.15,.18,.21),c,smoothstep(.04,.11,edge));
            c=mix(vec3(.34,.38,.42),c,smoothstep(-.075,0.,edge));
            c*=light*(.73+.27*smoothstep(-.2,2.3,y));
        }else if(abs(N.y)>.7){
            vec2 grid=abs(fract(local*.5+.5)-.5);
            c=vec3(.31,.319,.33)*(.76+.2*smoothstep(0.,.023,min(grid.x,grid.y)));
            if(y>35.&&y<36.){
                vec2 q=abs(local),gap=mod(q+2.,4.)-2.;
                float lamp=min(length(vec2(q.x-12.55,gap.y)),length(vec2(q.y-14.55,gap.x)));
                c+=vec3(.82,.73,.54)*(1.-smoothstep(.08,.18+aa,lamp));
            }
        }else{
            float seam=smoothstep(.002,.018+aa,abs(fract(s*.4+.5)-.5));
            c=(y>35.?vec3(.79,.068,.076):vec3(.77,.785,.794))*light*(.86+.14*seam);
        }
    }else if(mode==24){
        // Project each pane onto a recessed room and reflect the moving park sky.
        vec3 N=normalize(transpose(mat3(gl_ModelViewMatrix))*norm);
        vec3 ray=normalize(pos-camera);
        vec2 axis=vec2(.96494,.2624);
        bool front=abs(dot(N.xz,axis))>.7,deck=pos.y>30.;
        vec2 tangent=front?vec2(-axis.y,axis.x):axis;
        float s=dot(p-vec2(30.424,491.342),tangent);
        float height=deck?5.6:4.1,level=(pos.y-(deck?30.24:8.04))/height;
        float h=fract(level),width=front?2.:(deck?2.2:1.875);
        float pane=s/width+(front&&!deck?0.:.5);
        float edge=width*abs(fract(pane+.5)-.5);
        float post=1.-smoothstep(.028,.06+clamp(.5*fwidth(s),.006,.19),edge);
        float tint=fract(417.21*sin(13.74*floor(pane)+7.1*floor(level)));
        float facing=clamp(abs(dot(ray,N)),.23,1.);
        vec2 offset=vec2(dot(ray.xz,tangent),ray.y)*(1.18/facing);
        float row=deck?0.:level<1.?2.:floor(level)==2.?1.:0.;
        vec2 roomUV=vec2((s+offset.x)/(deck?17.:13.)+.45+.21*floor(level),
                         (row+clamp(.05+.86*h+.55*offset.y/height,.035,.977))/3.);
        vec3 room=texture(aux,roomUV,.2).rgb;
        if(!deck)room=mix(vec3(dot(room,vec3(.21,.72,.07))),room,.38)*(row>0.?.61:.85);
        vec3 R=reflect(ray,N);
        float treeLine=.066+.026*sin(16.*R.x)+.021*sin(21.*R.z);
        vec3 sky=mix(vec3(.105,.17,.14),horizon(normalize(vec3(R.x,max(.001,R.y),R.z))),
                     smoothstep(treeLine-.02,treeLine+.025,R.y));
        c=vec3(.018,.044,.062)+room*vec3(.40,.49,.56);
        c+=sky*vec3(.42,.49,.54)*(.56+.46*(1.-facing)+.12*tint);
        float light=front?1.:.79;
        c*=light*(deck?.89:.95)*(.99-.32*smoothstep(.68,1.,h));
        c=mix(c,vec3(.045,.065,.079),max(post,1.-smoothstep(.08,.16,height*min(h,1.-h))));
        if(!deck&&pos.y>24.57)c=vec3(.082,.108,.148)*(.86+.13*light-.16*post);
    }else if(mode==23){
        bool cap=uv.x>1.5;
        vec2 q=uv-vec2(3.,0.);
        float r=length(q),tier=fract(3.*uv.y)-.5;
        float px=fwidth(cap?r:3.*uv.y);
        float fine=1.-smoothstep(.045,.46,px);
        vec2 st=p+vec2(.46,1.27)*pos.y;
        float grit=noise2d(st*63.),soil=noise2d(st*4.3);
        float scratch=noise2d(vec2(dot(st,vec2(4.,-2.)),pos.y*41.+dot(st,vec2(3.,6.))));
        vec3 rubber=vec3(.065,.070,.079);
        c=mix(.92*c+.015,rubber,.84*smoothstep(.27,.51,grit+.54*soil+.58*scratch));
        c=c*(.98+.19*grit+.15*soil)+vec3(.031,.024,.014)*(.6+soil);
        vec3 ray=normalize(pos-camera);
        if(cap){
            // Depth along the view ray to the inside wall of the bore.
            float speed=max(.001,length(ray.xz)),b=dot(q,ray.xz)/speed;
            float depth=(sqrt(max(0.,b*b+.2116-r*r))-b)*abs(ray.y)/speed;
            vec3 bore=mix(.31*c+.009,.23*rubber,smoothstep(0.,.29,depth));
            float rings=2.-smoothstep(.002,.013+px,abs(r-.56))-smoothstep(.002,.010+px,abs(r-.81));
            c*=1.-.38*smoothstep(.81,.99,r)-.19*fine*rings;
            c+=.05*smoothstep(.6,.78,r)*(1.-smoothstep(.78,.9,r));
            c=mix(bore,c,smoothstep(.445-.4*px,.49+.4*px,r));
        }else{
            float angle=6.2831853*uv.x;
            vec3 N=normalize(vec3(cos(angle),1.48*tier*fine,-sin(angle)));
            vec3 L=normalize(transpose(mat3(gl_ModelViewMatrix))*gl_LightSource[0].position.xyz);
            c=c*(.60+.46*max(0.,dot(N,L)))+.09*pow(max(0.,dot(reflect(ray,N),L)),18.);
            float groove=.57+.43*smoothstep(.006,.025+.25*px,abs(abs(tier)-.17));
            float roll=.17+.83*smoothstep(0.,.135,.5-abs(tier));
            c*=mix(.84,roll*groove,fine)*(.55+.45*smoothstep(0.,.23,uv.y));
        }
    }else if(mode==2){
        vec3 road=texture(tex,uv).rgb;
        float g=texture(detail,p/2.65).r-.35,w=noise2d(.35*p),dust=noise2d(p*19.);
        float edge=smoothstep(.426,.499,abs(uv.x-.5)+.034*w+.018*dust);
        float trackRubber=noise2d(vec2(uv.x*103.+w*.6,uv.y*11.));
        road*=1.-.095*smoothstep(.24,.99,sin(58.*uv.x+.45*w))+.122*trackRubber;
        float nearGrit=gritWeight(p);
        road*=clamp(1.+1.15*g+.16*w+nearGrit*(.40*dust+.78*g),.56,1.62);
        c*=road+vec3(.24,.16,.08)*edge*(.58+w)*smoothstep(.07,.22,road.r);
    }else if(mode==4){
        vec4 grass=texture(tex,p/6.);
        float fine=grass.r-.5,blade=grass.a-.5;
        float local=noise2d(p*.067)+.41*noise2d(p*.48);
        float dry=smoothstep(.11,.67,local+.52*fine+.18*blade);
        float stripe=sin(dot(p,vec2(.87,.37))*.73+local*.6);
        c=mix(vec3(.274,.348,.163),vec3(.526,.496,.288),clamp(.13+.74*dry+.27*noise2d(p*.022),0.,1.));
        c*=1.+.54*fine+.33*blade+.27*local+.032*stripe;
        float edge=min(distance(p,vec2(-53.9,23.22))-17.65,distance(p,vec2(-56.59,-39.49))-25.8);
        c*=.55+.45*smoothstep(-.6,2.7,edge);
    }else if(mode==5){
        vec2 st=p/2.65;
        vec4 field=texture(tex,st);
        float weight=.84*(1.-smoothstep(.016,.075,max(length(dFdx(st)),length(dFdy(st)))));
        float local=noise2d(p*.24)+.4*noise2d(p*1.8);
        float blade=(field.a-.5)*weight;
        vec3 palette=mix(vec3(.302,.371,.165),vec3(.55,.515,.274),smoothstep(.11,.64,local+.28*blade));
        c=palette*(.58+dot(c,vec3(.21,.72,.07))*mix(1.,field.r*2.,weight)+.19*local+.21*blade);
        float fleck=texture(tex,p*.98).a-.5;
        c*=1.08+.48*blade+.48*fleck+.12*local;
        if(uv.y<.85){
            float chips=noise2d(p*8.4),grit=noise2d(p*31.);
            float edge=uv.y-.11*local-.082*chips-.10*blade;
            vec3 lip=vec3(.276,.269,.256)*(.92+.24*grit+.13*chips);
            vec3 soil=mix(vec3(.32,.246,.158),vec3(.60,.52,.365),clamp(.48+.75*chips+.68*grit+.54*blade,0.,1.));
            float n=min(.15,fwidth(uv.y));
            c=mix(mix(lip,soil,smoothstep(.026-n,.093+n,edge)),c,smoothstep(.115-n,.39+n,edge+.12*(chips+grit)));
        }
    }else if(mode==7||mode==8){
        vec2 st=mode==7?uv:p;
        float pores=texture(tex,st/1.54).r-.906,grain=texture(detail,p/2.1).r-.35;
        float worn=smoothstep(.035,.21,-pores-.45*grain),weather=noise2d(st*vec2(.69,2.65));
        if(mode==8)c=mix(vec3(.85,.843,.802),vec3(.35,.34,.31),.85*worn)*(1.+.62*pores+.54*grain+.075*weather);
        else{
            float edge=uv.y+.018*weather+.04*pores;
            float lip=1.-smoothstep(.018,.112,abs(edge-.045));
            vec3 coat=c.r>1.5*c.g?vec3(.765,.154,.112):vec3(.878,.874,.834);
            c=mix(coat,vec3(.49,.465,.42)+grain,clamp(worn*1.19+lip*(.54+weather)+.12*weather,0.,1.));
            c*=(.97+.68*pores+.57*grain+.13*weather)*(1.-.13*lip)*(.78+.22*smoothstep(-.02,.055,edge));
        }
    }else if(mode==85){
        vec2 wire=vec2(uv.x+uv.y,uv.x-uv.y)*5.;
        vec2 width=fwidth(wire);
        vec2 coverage=1.-smoothstep(vec2(.022),vec2(.045)+width*.26,abs(fract(wire+.5)-.5));
        if(max(coverage.x,coverage.y)<.54||max(width.x,width.y)>.89)discard;
    }else if(mode==84){
        float span=uv.x*32.,h=uv.y;
        float bay=abs(fract(uv.x+.5)-.5);
        float glow=exp(-bay*bay*13.);
        vec2 st=vec2(span,h);
        float grit=texture(tex,st*.31).r-.5;
        float runoff=noise2d(st*vec2(1.7,.18))+.35*noise2d(st*6.);
        vec2 joint=abs(fract(st/vec2(4.,1.25)+.5)-.5);
        float seam=1.-smoothstep(.002,.016,min(joint.x,joint.y));
        vec3 wall=mix(vec3(.52,.49,.435),vec3(.29,.27,.245),smoothstep(4.,6.,h));
        wall*=.85+.38*grit+.18*runoff-.24*seam;
        wall*=.61+.39*smoothstep(.1,1.5,h);
        wall=mix(wall,vec3(.84,.58,.18),1.-smoothstep(.055,.08,abs(h-1.12)));
        c=wall*(vec3(.49,.52,.57)+vec3(.6,.48,.29)*glow);
        c+=vec3(.14,.107,.063)*smoothstep(5.,9.,h)*glow;
    }else if(mode==82||mode==83){
        vec3 baked=texture(tex,uv).rgb;
        vec3 n=normalize(cross(dFdx(pos),dFdy(pos))+vec3(0.,1.e-8,0.));
        float slope=1.-abs(n.y);
        float rock=mode==83?1.:smoothstep(.12,.54,slope);
        vec2 wind=mat2(.86,-.51,.51,.86)*p;
        float pixel=max(length(dFdx(p)),length(dFdy(p)));
        float nearDetail=1.-smoothstep(.018,.16,pixel);
        vec4 dust=texture(detail,wind*.57);
        vec4 pebbles=texture(aux,p*.38);
        float drift=noise2d(wind*vec2(.078,.29));
        float coarse=noise2d(wind*.031);
        float crest=sin(wind.y*21.+6.1*drift+2.4*sin(wind.x*.89)+3.*coarse);
        float sand=.125*drift+.13*coarse+.29*(dust.a-.5)+nearDetail*(.056*crest+.16*(pebbles.a-.5));
        float cliff=0.;
        if(rock>.001){
            float strata=pos.y+.046*wind.x+coarse*1.7;
            vec2 stone=vec2(wind.x+.47*wind.y,strata);
            float ledge=noise2d(vec2(wind.x*.23,strata*1.65));
            float fault=noise2d(stone*vec2(.22,.053)+coarse);
            float shelf=smoothstep(-.29,.32,sin(.93*strata+2.6*fault+ledge));
            cliff=.25*coarse+.38*ledge+.22*(shelf-.5)+.39*fault+.15*drift;
            cliff=clamp(cliff,-.53,.51);
            baked=mix(baked,vec3(dot(baked,vec3(.32,.56,.12))),.32*rock);
        }
        sand+=.14*noise2d(wind*vec2(.21,.054))+.12*(dust.r-.5);
        float mineral=1.-smoothstep(.84,1.03,baked.g/max(.001,baked.r));
        vec3 tint=mix(vec3(1.005,1.01,1.025),vec3(.893,.929,1.015),rock);
        c*=baked*mix(vec3(1.),tint*(1.+mix(sand,cliff,rock)),min(1.,mineral+rock));
    }else if(mode==81){
        bool outside=uv.y>1.5;
        vec2 bay=vec2(uv.x,uv.y-(outside?2.:0.));
        vec2 panel=bay*vec2(6.,2.);
        vec2 aa=max(fwidth(panel),vec2(.0005));
        vec2 edge=abs(fract(panel+.5)-.5);
        vec2 seam=(1.-smoothstep(vec2(.003),.008+aa,edge))*(1.-smoothstep(.08,.44,aa));
        float support=1.-smoothstep(.006,.026+min(.04,aa.x*.16),min(bay.x,1.-bay.x));
        float grain=texture(tex,bay*vec2(2.,1.)).r-.5;
        vec3 metal=outside?vec3(.82,.84,.85):vec3(.42,.47,.52);
        c=metal*(.98+.075*grain-.26*max(seam.x,seam.y)-.38*support);
        if(!outside)c*=.82+.18*smoothstep(0.,.24,min(bay.y,1.-bay.y));
    }else if(mode==80){
        // Painted runoff, with tarmac grain still visible through the coating.
        float grain=texture(tex,p/2.6).r-.5;
        float grit=texture(detail,p/1.4).r-.5;
        float worn=noise2d(p*.66)+.45*noise2d(p*6.5);
        c=mix(.74*c+vec3(.052,.046,.042),vec3(.28,.31,.285),.38*smoothstep(.14,.58,worn));
        c*=1.+.48*grain+.32*grit+.12*worn;
    }else if(mode==9||mode==86){
        vec4 stones=texture(tex,p/1.24);
        c=mix(texture(tex,p/5.6+.37).rgb,stones.rgb,.54)*(.98+.32*(stones.a-.5));
    }else if(mode==3){
        vec3 blade=texture(tex,p/6.7).rgb;
        float field=noise2d(p*.074)+.54*noise2d(p*.21);
        float dry=smoothstep(-.045,.58,field+.38*(blade.r-.5));
        c=mix(c,blade,.62)*mix(vec3(.73,.815,.58),vec3(1.14,1.035,.775),dry)+vec3(.095,.112,.052)*field+.016*sin(dot(p,vec2(.54,.45)));
    }else{
        vec2 tc=p/2.35;
        vec3 grain=texture(tex,tc).rgb-.35;
        float coarse=texture(tex,mat2(.8,-.6,.6,.8)*tc*.34).r-.35;
        vec3 relief=texture(detail,tc).rgb;
        vec2 bump=relief.rg-.5;
        float jitter=0.,streak=0.;
        if(mode!=30){
            jitter=noise2d(uv*vec2(.064,.92));
            streak=noise2d(uv*vec2(.17,8.5)+vec2(0.,jitter*.48));
        }
        float dist=abs(uv.y+.32*jitter),shoulder=smoothstep(4.6,6.72,dist);
        float wear=(1.-smoothstep(.16,1.65,abs(dist-1.06)))*(.58+.56*jitter)*(.94+.57*streak);
        float variation=noise2d(p*.24),sand=shoulder*(.43+.75*jitter+.57*variation);
        float chips=mode==30?0.:shoulder*smoothstep(.29,.45,noise2d(p*32.)+.46*coarse);
        float seam=mode==6?0.:smoothstep(230.,243.,p.y)*(1.-smoothstep(277.,290.,p.y))*smoothstep(-18.,-11.,p.x)*(1.-smoothstep(-9.,-6.,p.x));
        if(mode==30){jitter=0.;streak=0.;wear=0.;chips=0.;sand=0.;}
        variation+=(mode==6?.75:1.)*(.28*streak+.49*jitter)*(1.-seam);
        sand*=1.-seam;wear*=1.-seam;
        c=mix(mix(vec3(.30,.298,.296),c,.28),vec3(.327,.323,.316),seam);
        c+=grain*.96+coarse*.36+variation*.084+.039*streak-.076*wear+vec3(.093,.075,.052)*sand;
        c=mix(c,vec3(.098,.089,.077),chips*.73*(1.-seam));
        float sun=max(0.,dot(reflect(normalize(eyePos),normalize(norm)),normalize(mat3(gl_ModelViewMatrix)*vec3(-.65,1.,-.5))));
        float shine=mode==6?.085*pow(sun,9.)+.23*pow(sun,44.):.072*pow(sun,6.)+.126*pow(sun,52.);
        float grit=gritWeight(p)*(1.-.46*wear);
        c+=grit*(.24*grain+.22*(relief.b-.799)+dot(bump,vec2(.22,.13)));
        c+=shine*(1.-seam)*vec3(1.,.93,.81)*(1.+dot(bump,vec2(.86,.38))+.38*variation+.76*coarse+.13*wear-.35*sand);
        if(mode==30){
            float nearRoad=1.-smoothstep(15.,72.,length(eyePos));
            float trackDust=smoothstep(4.6,6.95,abs(uv.y));
            c+=vec3(.023,.026,.031)+nearRoad*(.26*grain+.16*coarse+.048*variation);
            c+=vec3(.046,.038,.025)*trackDust*(.75+variation);
        }
        if(mode==30)c*=1.-.46*(1.-smoothstep(-47.,-42.,p.x))*smoothstep(328.,332.,p.y)*(1.-smoothstep(448.,452.,p.y));
        if(mode==6)c+=vec3(.077,.079,.086)+.24*grain+.14*coarse-.024*wear+(1.-smoothstep(30.,130.,length(eyePos)))*(.028*streak+.035*variation);
    }
    if(mode==5||mode==9||mode==86||mode==3){
        float footprint=max(length(dFdx(p)),length(dFdy(p)));
        float tufts=noise2d(p*1.35);
        float chips=noise2d(p*6.)*(1.-smoothstep(.06,.22,footprint));
        float weight=(1.-smoothstep(.86,1.6,uv.x))*smoothstep(.75,1.35,uv.y)*(1.-smoothstep(2.01,2.55,uv.y));
        float bank=smoothstep(1.85,2.01,uv.y)*(1.-smoothstep(.04,.92,uv.x));
        if(bank>0.){
            float grit=textureLod(aux,p/3.8,log2(max(1.,footprint*float(textureSize(aux,0).x)/3.8))).r;
            float scatter=.44*tufts+.34*chips+.26*(grit-.5);
            vec3 soil=mix(vec3(.235,.284,.115),vec3(.64,.55,.419),smoothstep(-.34,.34,scatter));
            soil*=.94+.24*(grit-.35)+.18*chips;
            c=mix(c,soil,clamp(bank*(1.+scatter*(1.-bank)),0.,1.));
        }
        if(weight>0.){
            float fine=1.-smoothstep(.015,.085,footprint);
            float mip=log2(max(1.,footprint*float(textureSize(aux,0).x)/3.8));
            vec4 stone=textureLod(aux,p/3.8,mip),turf=textureLod(detail,p/2.65,0.);
            float edge=uv.y-1.66+.46*tufts+.26*chips-.11*(turf.a-stone.a)*fine;
            float width=.19+min(.17,footprint);
            vec3 straw=(mode==5||mode==86?vec3(.405,.429,.197):vec3(.392,.418,.19))*(1.+.36*tufts+.38*chips+.45*fine*(turf.r-.5));
            vec3 dust=stone.rgb*vec3(.91,.88,.78);
            c=mix(c,mix(straw,dust,smoothstep(-width,width,edge)),weight);
        }
    }
    float z=abs(eyePos.z);
    float visibility=fogType==0?1.:fogType==1?clamp((gl_Fog.end-z)*gl_Fog.scale,0.,1.):exp(-gl_Fog.density*gl_Fog.density*z*z);
    if(mode==86||mode==9){
        float luma=dot(c,vec3(.2126,.7152,.0722));
        c=mix(c,vec3(luma),.32)*vec3(.961,1.,1.052);
    }
    if(mode==32)visibility=1.;
    if(mode==83)visibility=.56*visibility+.44*exp(-.00098*z);
    if(mode!=26&&mode!=84){
        float lit=lightAt(pos,.00034);
        vec3 ambient=vec3(.60,.65,.73);
        if(mode==4||mode==5||mode==3)ambient=vec3(.46,.55,.64);
        c*=mix(ambient,vec3(1.),lit);
    }
    gl_FragColor=vec4(mix(gl_Fog.color.rgb,c,visibility),paint.a);
}
)GL";
    auto link=[&](const char* vs,const char* fs)->GLuint{
    GLuint p=CreateProgram();
    for(auto type:{GL_VERTEX_SHADER,GL_FRAGMENT_SHADER}){
        GLuint shader=CreateShader(type);
        auto src=type==GL_VERTEX_SHADER?vs:fs;
        ShaderSource(shader,1,&src,nullptr);CompileShader(shader);
        GLint ok=0;GetShaderiv(shader,GL_COMPILE_STATUS,&ok);
        if(!ok){char msg[2048]{};GetShaderInfoLog(shader,sizeof(msg),nullptr,msg);printf("GLSL: %s\n",msg);DeleteShader(shader);DeleteProgram(p);return 0;}
        AttachShader(p,shader);DeleteShader(shader);
    }
    LinkProgram(p);GLint ok=0;GetProgramiv(p,GL_LINK_STATUS,&ok);
    if(!ok){char msg[2048]{};GetProgramInfoLog(p,sizeof(msg),nullptr,msg);printf("GLSL: %s\n",msg);DeleteProgram(p);return 0;}
    return p;
    };
    GLuint p=link(vs,fs);if(!p)return;
    program=p;use(p);
    integer(GetUniformLocation(p,"sunDepth"),3);
    integer(GetUniformLocation(p,"selfDepth"),4);
    integer(GetUniformLocation(p,"cloudCover"),5);
    selfLoc=GetUniformLocation(p,"selfEnabled");
    selfMatrixLoc=GetUniformLocation(p,"eyeToLight");
    lampLoc=GetUniformLocation(p,"lamps[0]");
    viewLoc=GetUniformLocation(p,"viewMatrix");sunLoc=GetUniformLocation(p,"sunMatrix");
    shadowLoc=GetUniformLocation(p,"hasMap");reflectLoc=GetUniformLocation(p,"reflectPaint");
    modeLoc=GetUniformLocation(p,"mode");clockLoc=GetUniformLocation(p,"seconds");
    originLoc=GetUniformLocation(p,"camera");fogLoc=GetUniformLocation(p,"fogType");
    integer(GetUniformLocation(p,"tex"),0);integer(GetUniformLocation(p,"detail"),1);integer(GetUniformLocation(p,"aux"),2);
    use(0);printf("APEX course shaders ready\n");
    if(_wgetenv(L"APEX_NO_AA"))return;
    // Separate, small program: sampling the scene never invokes the material shader.
    resolveProgram=link(R"GL(#version 130
out vec2 uv;
void main(){uv=gl_MultiTexCoord0.xy;gl_Position=gl_Vertex;}
)GL",R"GL(#version 130
uniform sampler2D scene;
uniform int night,gradeOnly;
in vec2 uv;
// Adjust luminance independently of chroma so saturated paint does not
// clip when contrast increases. Preserve black, white and shadow detail.
vec3 grade(vec3 rgb){
    float y=dot(rgb,vec3(.2126,.7152,.0722));
    float spread=max(rgb.r,max(rgb.g,rgb.b))-min(rgb.r,min(rgb.g,rgb.b));
    float saturation=(night!=0?.91:.855)-.105*smoothstep(.17,.70,spread);
    float mid=night!=0?.34:.405;
    float contrast=night!=0?.19:.47;
    float tone=y+contrast*y*(1.-y)*(y-mid)*smoothstep(.015,.21,y);
    return clamp(vec3(tone)+(rgb-y)*saturation,0.,1.);
}
float luma(vec3 c){return dot(c,vec3(.25,.63,.12));}
void main(){
    vec2 px=1./vec2(textureSize(scene,0));
    vec3 c=textureLod(scene,uv,0.).rgb;
    if(gradeOnly!=0){gl_FragColor=vec4(grade(c),1.);return;}
    vec3 nw=textureLod(scene,uv+px*vec2(-1.,1.),0.).rgb;
    vec3 ne=textureLod(scene,uv+px,0.).rgb;
    vec3 sw=textureLod(scene,uv-px,0.).rgb;
    vec3 se=textureLod(scene,uv+px*vec2(1.,-1.),0.).rgb;
    float a=luma(nw),b=luma(ne),d=luma(sw),e=luma(se),m=luma(c);
    float lo=min(m,min(min(a,b),min(d,e))),hi=max(m,max(max(a,b),max(d,e)));
    if(hi-lo>max(.042,.13*hi)){
        vec2 edge=vec2(a+b-d-e,a+d-b-e);
        float reduce=max(.009,(a+b+d+e)*.03125);
        vec2 stepUV=clamp(edge/(min(abs(edge.x),abs(edge.y))+reduce),vec2(-6.),vec2(6.))*px;
        vec3 inner=.5*(textureLod(scene,uv-stepUV/6.,0.).rgb+textureLod(scene,uv+stepUV/6.,0.).rgb);
        vec3 outer=.5*inner+.25*(textureLod(scene,uv-.5*stepUV,0.).rgb+textureLod(scene,uv+.5*stepUV,0.).rgb);
        float y=luma(outer);
        c=mix(c,(y<lo||y>hi)?inner:outer,.82);
    }
    // Restrict light spill to bright sources. No second scene or temporal history.
    vec3 spill=max(vec3(0.),nw-.79)+max(vec3(0.),ne-.79)+max(vec3(0.),sw-.79)+max(vec3(0.),se-.79);
    if(night!=0){
        vec2 dx=vec2(3.*px.x,0.);
        spill+=max(vec3(0.),textureLod(scene,uv+dx,0.).rgb-.8)+max(vec3(0.),textureLod(scene,uv-dx,0.).rgb-.8);
        c+=spill*.115*(1.-c);
        c*=vec3(1.01,1.025,1.045);
    }else{
        c+=spill*.04*(1.-c);

    }
    gl_FragColor=vec4(grade(c),1.);
}
)GL");
    if(resolveProgram){
        use(resolveProgram);integer(GetUniformLocation(resolveProgram,"scene"),0);
        nightLoc=GetUniformLocation(resolveProgram,"night");
        gradeOnlyLoc=GetUniformLocation(resolveProgram,"gradeOnly");use(0);
        printf("APEX scene AA ready\n");
    }
}
void resolveScene(int player,int x,int y,int w,int h,bool night,double load,bool split,int outputW,int outputH){
    if(!resolveProgram||player<0||player>=2||w<2||h<2||double(w)*h>9000000.)return;
    if(load>.78)resolveSuspended=true;
    if(load<.12)resolveSuspended=false;
    // Large panes and busy frames use one sample per pixel. Keep grading
    // stable when antialiasing changes, including at native UHD resolution.
    // Budget both halves of a split frame together, just as in solo UHD.
    const double framePixels=double(w)*h*(split?2.:1.);
    // On shared-memory 780M keep native daytime pixels ahead of the multi-tap AA pass.
    static const bool integrated780=std::string(reinterpret_cast<const char*>(glGetString(GL_RENDERER))).find("780M")!=std::string::npos;
    const bool gradeOnly=resolveSuspended||framePixels>4200000.||
        (dualRendering&&split&&(dualBudget.level>0||(integrated780&&!night)));
    auto& b=sceneBuffers[player];
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    active(GL_TEXTURE0);
    if(!b.texture)glGenTextures(1,&b.texture);
    glBindTexture(GL_TEXTURE_2D,b.texture);
    if(w!=b.w||h!=b.h){
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        b.w=w;b.h=h;
    }
    glReadBuffer(dualDisplayActive?GL_COLOR_ATTACHMENT0:GL_BACK);glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,x,y,w,h);
    glViewport(x,y,outputW,outputH);
    glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);glDisable(GL_STENCIL_TEST);glDisable(GL_CULL_FACE);
    glDisable(GL_SCISSOR_TEST);glDisable(GL_FOG);glDisable(GL_ALPHA_TEST);glDisable(GL_LIGHTING);
    glDepthMask(GL_FALSE);use(resolveProgram);integer(nightLoc,night);integer(gradeOnlyLoc,gradeOnly);
    glBegin(GL_QUADS);
    glTexCoord2f(0,0);glVertex2f(-1,-1);glTexCoord2f(1,0);glVertex2f(1,-1);
    glTexCoord2f(1,1);glVertex2f(1,1);glTexCoord2f(0,1);glVertex2f(-1,1);
    glEnd();use(0);glPopAttrib();
}

// Shear the course along sunlight and cache its nearest surface in a depth texture.
void bake(SunMap& map,int first,int count,Vec light,auto drawLeaves){
    if(!program||map.attempted||!fixedCourseShadowsEnabled||race.track.kind==4||!count||light.y<.08)return;
    map.attempted=true;
    ENTRY(GENFRAMEBUFFERS,GenFramebuffers);ENTRY(BINDFRAMEBUFFER,BindFramebuffer);
    ENTRY(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D);ENTRY(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus);
    ENTRY(DELETEFRAMEBUFFERS,DeleteFramebuffers);
    if(!GenFramebuffers||!BindFramebuffer||!FramebufferTexture2D||!CheckFramebufferStatus||!DeleteFramebuffers)return;
    double loX=1e9,hiX=-1e9,loZ=1e9,hiZ=-1e9;
    const double sx=light.x/light.y,sz=light.z/light.y;
    for(const auto& point:race.track.points){
        Vec p=point.p;
        double x=p.x-p.y*sx,z=p.z-p.y*sz;
        loX=std::min(loX,x);hiX=std::max(hiX,x);loZ=std::min(loZ,z);hiZ=std::max(hiZ,z);
    }
    double dx=hiX-loX+120,dz=hiZ-loZ+120;
    auto& m=map.projection;
    m[0]=2/dx;m[4]=-2*sx/dx;m[12]=-(hiX+loX)/dx;
    m[9]=2/dz;m[5]=-2*sz/dz;m[13]=-(hiZ+loZ)/dz;
    m[6]=-1./400;m[15]=1;
    GLint previous=0;glGetIntegerv(GL_FRAMEBUFFER_BINDING,&previous);
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    constexpr int size=3072;
    glGenTextures(1,&map.depth);glBindTexture(GL_TEXTURE_2D,map.depth);
    glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,size,size,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    GLuint fbo=0;GenFramebuffers(1,&fbo);BindFramebuffer(GL_FRAMEBUFFER,fbo);
    FramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,map.depth,0);
    glDrawBuffer(GL_NONE);glReadBuffer(GL_NONE);
    bool ok=CheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
    if(ok){
        glViewport(0,0,size,size);glDisable(GL_SCISSOR_TEST);glDisable(GL_CULL_FACE);glDisable(GL_TEXTURE_2D);
        glDisable(GL_ALPHA_TEST);glDisable(GL_STENCIL_TEST);glDisable(GL_LIGHTING);
        glDepthMask(GL_TRUE);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);glClearDepth(1);glClear(GL_DEPTH_BUFFER_BIT);
        glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(1.6f,3);
        glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadMatrixf(m);
        glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
        if(race.track.kind!=1&&race.track.kind!=6)glDrawArrays(GL_TRIANGLES,first,count);
        glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
        drawLeaves();
        glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);
    }
    BindFramebuffer(GL_FRAMEBUFFER,previous);DeleteFramebuffers(1,&fbo);glPopAttrib();
    if(!ok){glDeleteTextures(1,&map.depth);map.depth=0;}
    if(secondsLimit>0)printf("APEX shadow map=%d gl=%x\n",ok?size:0,glGetError());
}
// Render only the current driver's posed geometry. Reuse the target across
// frames and split-screen views. The incoming modelview is rigid car-to-eye.
bool vehicleShadow(Vec sunDir,double radius,auto drawMesh){
    ENTRY(GENFRAMEBUFFERS,GenFramebuffers);ENTRY(BINDFRAMEBUFFER,BindFramebuffer);
    ENTRY(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D);ENTRY(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus);
    static bool failed=false;
    if(failed||!GenFramebuffers||!BindFramebuffer||!FramebufferTexture2D||!CheckFramebufferStatus)return false;
    GLint previous=0;glGetIntegerv(GL_FRAMEBUFFER_BINDING,&previous);
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    constexpr int size=512;
    if(!vehicleFbo){
        glGenTextures(1,&vehicleDepth);glBindTexture(GL_TEXTURE_2D,vehicleDepth);
        glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,size,size,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
        for(auto key:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,key,GL_LINEAR);
        for(auto key:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,key,GL_CLAMP_TO_EDGE);
        GenFramebuffers(1,&vehicleFbo);BindFramebuffer(GL_FRAMEBUFFER,vehicleFbo);
        FramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,vehicleDepth,0);
        glDrawBuffer(GL_NONE);glReadBuffer(GL_NONE);
        failed=CheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE;
    }else BindFramebuffer(GL_FRAMEBUFFER,vehicleFbo);
    if(!failed){
        glViewport(0,0,size,size);glDisable(GL_SCISSOR_TEST);glDisable(GL_CULL_FACE);
        glDisable(GL_STENCIL_TEST);glDisable(GL_ALPHA_TEST);glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);
        glDepthMask(GL_TRUE);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);glClearDepth(1);glClear(GL_DEPTH_BUFFER_BIT);
        glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(1.3f,3);
        GLfloat mv[16],inverse[16]{};
        glGetFloatv(GL_MODELVIEW_MATRIX,mv);
        for(int i=0;i<3;i++)for(int j=0;j<3;j++){
            inverse[j*4+i]=mv[i*4+j];
            inverse[12+i]-=mv[i*4+j]*mv[12+j];
        }
        inverse[15]=1;
        glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();
        glOrtho(-radius,radius,-radius,radius,-radius,radius);
        gluLookAt(0,0,0,-sunDir.x,-sunDir.y,-sunDir.z,0,0,1);
        glPushMatrix();glMultMatrixf(inverse);glGetFloatv(GL_PROJECTION_MATRIX,eyeToLight);glPopMatrix();
        glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
        drawMesh();
        glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);
    }
    BindFramebuffer(GL_FRAMEBUFFER,previous);glPopAttrib();
    return !failed;
}
void releaseVehicleShadow(){
    ENTRY(DELETEFRAMEBUFFERS,DeleteFramebuffers);
    if(vehicleFbo&&DeleteFramebuffers)DeleteFramebuffers(1,&vehicleFbo);
    if(vehicleDepth)glDeleteTextures(1,&vehicleDepth);
    vehicleDepth=vehicleFbo=0;
}
#undef ENTRY
// Choose a separate light set for each split-screen camera.
void selectLights(Vec eye){
    std::array<float,32> packed{};
    std::array<double,8> ranges;ranges.fill(155.);
    for(const auto& lamp:nightScenery.lamps){
        auto [x,y,z]=lamp.position;
        double distance=length(Vec{x,y,z}-eye);
        if(distance>=ranges.back())continue;
        int k=7;
        for(;k>0&&ranges[k-1]>distance;--k){
            ranges[k]=ranges[k-1];
            std::copy_n(packed.data()+4*k-4,4,packed.data()+4*k);
        }
        ranges[k]=distance;
        packed[4*k]=x;packed[4*k+1]=y;packed[4*k+2]=z;
    }
    for(int k=0;k<8;++k)packed[4*k+3]=float(softStep((ranges.back()-ranges[k])/28.));
    use(program);setLamps(lampLoc,8,packed.data());use(0);
}
void setShadow(){
    bool enabled=sun&&sun->depth&&fixedCourseShadowsEnabled;
    integer(shadowLoc,enabled);
    if(enabled){
        matrix(sunLoc,1,GL_FALSE,sun->projection);
        active(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,sun->depth);active(GL_TEXTURE0);
    }
}
void body(bool self){
    use(program);integer(modeLoc,20);matrix(viewLoc,1,GL_FALSE,view);
    if(race.track.kind==4){active(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,courseTex::id[courseTex::Bay]);active(GL_TEXTURE0);}
    integer(reflectLoc,!environmentMapEnabled?0:race.track.kind==4?3:race.track.kind==1?2:1);
    integer(fogLoc,glIsEnabled(GL_FOG)?(race.track.kind==1?2:1):0);
    setShadow();
    integer(selfLoc,self);
    if(self){
        matrix(selfMatrixLoc,1,GL_FALSE,eyeToLight);
        active(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,vehicleDepth);
    }
    active(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,cloudTexture);active(GL_TEXTURE0);
}

void begin(int mode,int first,int second=0,int third=0,Vec origin={}){
    use(program);setShadow();integer(modeLoc,mode);scalar(clockLoc,float(parkRideTime));
    triple(originLoc,origin.x,origin.y,origin.z);
    if(mode==29){active(GL_TEXTURE5);glBindTexture(GL_TEXTURE_2D,courseTex::id[courseTex::Clouds]);}
    integer(fogLoc,glIsEnabled(GL_FOG)?(race.track.kind==1?2:1):0);
    for(int i=2;i>=0;--i){
        active(GL_TEXTURE0+i);
        glBindTexture(GL_TEXTURE_2D,courseTex::id[i==2?third:i==1?second:first]);
    }
}
void end(){use(0);}
}
