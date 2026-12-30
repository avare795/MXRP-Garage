// Motos d'exposition : capture 360 et affichage, sans ReShade.
#include <GL/gl.h>
#include <cmath>
#include <cstdint>
#include <array>
#include <sstream>
#include <queue>
#include <deque>
#include <set>
#include <unordered_map>
#include "minhook/include/MinHook.h"
#include "jobs.h"
#include "sound.h"
#include "bikes.h"
#include <wincodec.h>
#include "gear.h"
#include "light.h"
namespace expo{static void note(const std::string&);}
#include "people.h"
#include "tv.h"
#include "pc.h"
namespace expo{
static fs::path home;
static bool installed=false,off=false;
static float P[16],M[16],R[16],Q[16];
static atomic<int> slot{-1};static int stage=0,angle=0,waitFrames=0,valid=0;
static bool busy=false,loaded=false,hit=false,rotated=false;
static GLint sceneFbo=0,vp[4];
static unsigned long long frames=0,seen=0;
static void (*notify)(int,int)=nullptr;
struct V{float x,y,z;unsigned char color[4];};
struct Set{vector<V> data;GLuint list=0;bool dirty=true;};
static Set sets[3];
static bool showScan[3]={},showBikes=true;static float light=1,warm=0,shine=1; // ambiance des objets ajoutes
struct Pose{float yaw=0,side=0,front=0,up=0;};static Pose place[3];
// Motos 3D : preparees par un fil de chargement, envoyees a la carte graphique une texture par image
#ifdef CASSE
struct Lent{const char* w;LARGE_INTEGER a;Lent(const char* x):w(x){QueryPerformanceCounter(&a);}~Lent(){LARGE_INTEGER b,f;QueryPerformanceCounter(&b);QueryPerformanceFrequency(&f);double ms=(b.QuadPart-a.QuadPart)*1000./f.QuadPart;if(ms>40)note(string("  duree ")+w+" "+to_string(int(ms)));}};
#define LENT(x) Lent lent_(x)
#else
#define LENT(x) (void)0
#endif
struct Model{GLuint nl[5]={};int at=0;shared_ptr<bikes::Mesh> ready;shared_ptr<bikes::Mesh> up;shared_ptr<people::Stand> sized,sizedNew;size_t step=0;vector<GLuint> tex,newTex;GLuint list=0,wheel[4]={};bool wanted=false;};
static Model models[4];static mutex lock;
static void (*reload)(int)=nullptr;static void (*recrew)()=nullptr;
static vector<V> merged;
static vector<unsigned char> used;

static void note(const string& s){static const auto t0=GetTickCount64();char q[16];snprintf(q,16,"%6.1f  ",(GetTickCount64()-t0)/1000.);ofstream(home/"garage.log",ios::app)<<q+s+"\n";}
static fs::path name(int k,const char* ext=".bin"){return home/("expo"+to_string(k+1)+ext);}
static void read(int k){
 auto& v=sets[k].data;v.clear();sets[k].dirty=true;
 ifstream f(name(k),ios::binary|ios::ate);if(!f)return;
 long long bytes=f.tellg();
 if(bytes<=0||bytes>16000000||bytes%16)return;
 v.resize(size_t(bytes)/16);f.seekg(0);
 if(!f.read((char*)v.data(),bytes)||any_of(v.begin(),v.end(),[](auto&p){return !(fabsf(p.x)<.6f&&fabsf(p.y)<1.6f&&fabsf(p.z)<1.3f);}))v.clear();
}
static void init(){if(loaded)return;loaded=true;for(int k=0;k<3;k++)read(k);}
static void finish(int code){
 int k=slot;
 note("support "+to_string(k+1)+" : code "+to_string(code)+", "+to_string(valid)+" angles valides, "+to_string(merged.size())+" points");
 vector<unsigned char>().swap(used);vector<V>().swap(merged);
 auto cb=notify;notify=nullptr;slot=-1;if(cb)cb(k,code);
}
// 0 etat, 1 capture, 2 vider, 3 retablir, 4 retablissement possible
static int action(int i,int command,void(*cb)(int,int)){
 if(!installed||i<0||i>2)return -1;
 init();error_code ec;
 if(command==0)return !sets[i].data.empty();
 
 if(slot>=0)return -2;
 if(command==2){
  if(!MoveFileExW(name(i).c_str(),name(i,".bak").c_str(),MOVEFILE_REPLACE_EXISTING))return -1;
  sets[i].data.clear();sets[i].dirty=true;return 0;
 }
 if(command==3){
  if(!MoveFileExW(name(i,".bak").c_str(),name(i).c_str(),0))return -1;
  read(i);return sets[i].data.empty()?-1:0;
 }
 static mutex one;{lock_guard<mutex> g(one);if(slot>=0)return -2;angle=0;valid=0;waitFrames=0;notify=cb;used.assign(256*384*600,0);merged.clear();slot=i;}return 1; // memoire prete avant de donner le depart
}
static void camera(float yaw,float pitch,float distance){
 float c=cosf(yaw),s=sinf(yaw),h=cosf(pitch),v=sinf(pitch);
 float r[16]={s,-c*v,-c*h,0,0,h,-v,0,c,s*v,s*h,0,0,-.69f*h,distance+.69f*v,1};
 copy(r,r+16,R);
 float B[16]={};B[15]=1;
 for(int i=0;i<3;i++)for(int j=0;j<3;j++)for(int k=0;k<3;k++)B[i+j*4]+=R[i+k*4]*M[j+k*4];
 for(int i=0;i<3;i++){B[i+12]=R[i+12];for(int j=0;j<3;j++)B[i+12]-=B[i+j*4]*M[12+j];}
 for(int i=0;i<4;i++)for(int j=0;j<4;j++){Q[i+j*4]=0;for(int k=0;k<4;k++)Q[i+j*4]+=P[i+k*4]*B[k+j*4];}
}
static void projection(const float*p){
 GLint mm;glGetIntegerv(GL_MATRIX_MODE,&mm);glMatrixMode(GL_PROJECTION);glLoadMatrixf(p);glMatrixMode(mm);
}
static bool same(const float*a,const float*b){for(int i=0;i<16;i++)if(!(fabsf(a[i]-b[i])<=1e-4f*max(1.f,fabsf(b[i]))))return false;return true;}
template<class T>static T proc(const char* n){return (T)(void*)wglGetProcAddress(n);}
typedef void(APIENTRY*BindF)(GLenum,GLuint);typedef void(APIENTRY*GenF)(GLsizei,GLuint*);typedef void(APIENTRY*DelF)(GLsizei,const GLuint*);
typedef void(APIENTRY*StoreF)(GLenum,GLenum,GLsizei,GLsizei);typedef void(APIENTRY*AttF)(GLenum,GLenum,GLenum,GLuint);
typedef void(APIENTRY*BlitF)(GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLbitfield,GLenum);
typedef void(APIENTRY*AttIvF)(GLenum,GLenum,GLenum,GLint*);typedef void(APIENTRY*RbIvF)(GLenum,GLenum,GLint*);typedef GLenum(APIENTRY*CheckF)(GLenum);
// Format interne d'une image attachee au tampon de lecture courant.
static GLint formatOf(GLenum attachment){
 auto att=proc<AttIvF>("glGetFramebufferAttachmentParameteriv");auto rb=proc<BindF>("glBindRenderbuffer");auto rbi=proc<RbIvF>("glGetRenderbufferParameteriv");
 if(!att||!rb||!rbi)return 0;
 GLint type=0,id=0,f=0,old=0;att(0x8CA8,attachment,0x8CD0,&type);if(!type)return 0;att(0x8CA8,attachment,0x8CD1,&id);
 if(type==0x8D41){glGetIntegerv(0x8CA7,&old);rb(0x8D41,id);rbi(0x8D41,0x8D44,&f);rb(0x8D41,old);}
 else if(type==GL_TEXTURE){glGetIntegerv(0x9104,&old);glBindTexture(0x9100,id);glGetTexLevelParameteriv(0x9100,0,0x1003,&f);glBindTexture(0x9100,old);}
 return f;
}
static bool pixels(int x,int y,int w,int h,vector<float>&d,vector<unsigned char>&c){
 GLint pbo=0,align=4;glGetIntegerv(0x88ED,&pbo);
 auto bindB=proc<BindF>("glBindBuffer");
 if(pbo){if(!bindB)return false;bindB(0x88EB,0);}
 GLenum keys[]={GL_PACK_ROW_LENGTH,GL_PACK_SKIP_ROWS,GL_PACK_SKIP_PIXELS};GLint keep[3];
 for(int i=0;i<3;i++){glGetIntegerv(keys[i],&keep[i]);glPixelStorei(keys[i],0);}
 glGetIntegerv(GL_PACK_ALIGNMENT,&align);glPixelStorei(GL_PACK_ALIGNMENT,4);
 d.assign(size_t(w)*h,1.f);c.assign(size_t(w)*h*4,0);
 for(int i=0;i<16&&glGetError();i++){}
 glReadPixels(x,y,w,h,GL_DEPTH_COMPONENT,GL_FLOAT,d.data());
 glReadPixels(x,y,w,h,GL_RGBA,GL_UNSIGNED_BYTE,c.data());
 GLenum e=glGetError();
 for(int i=0;i<3;i++)glPixelStorei(keys[i],keep[i]);
 glPixelStorei(GL_PACK_ALIGNMENT,align);if(pbo)bindB(0x88EB,pbo);
 if(e&&angle==0)note("lecture ecran : erreur GL "+to_string(e));
 return !e;
}
static bool readFrame(vector<float>&d,vector<unsigned char>&c,int&w,int&h){
 w=vp[2];h=vp[3];if(w<100||h<100||w>7680||h>4320)return false;
 auto bind=proc<BindF>("glBindFramebuffer");
 GLint dr=0,rd=0;glGetIntegerv(0x8CA6,&dr);glGetIntegerv(0x8CAA,&rd);
 if(!bind)return !sceneFbo&&pixels(vp[0],vp[1],w,h,d,c);
 bind(0x8D40,sceneFbo);
 GLint samples=0;if(sceneFbo)glGetIntegerv(0x80A9,&samples);
 bool ok=false;
 if(samples<=0)ok=pixels(vp[0],vp[1],w,h,d,c);
 else{ // anticrenelage actif : copie simple echantillon avant lecture
  auto gen=proc<GenF>("glGenFramebuffers"),genR=proc<GenF>("glGenRenderbuffers");auto del=proc<DelF>("glDeleteFramebuffers"),delR=proc<DelF>("glDeleteRenderbuffers");
  auto bindR=proc<BindF>("glBindRenderbuffer");auto store=proc<StoreF>("glRenderbufferStorage");auto att=proc<AttF>("glFramebufferRenderbuffer");
  auto blit=proc<BlitF>("glBlitFramebuffer");auto check=proc<CheckF>("glCheckFramebufferStatus");
  GLint fc=formatOf(0x8CE0),fd=formatOf(0x8D00);
  if(gen&&genR&&del&&delR&&bindR&&store&&att&&blit&&check&&fc&&fd){
   GLint old=0;GLuint f=0,r[2]={};glGetIntegerv(0x8CA7,&old);gen(1,&f);genR(2,r);
   int W=vp[0]+w,H=vp[1]+h;
   bindR(0x8D41,r[0]);store(0x8D41,fc,W,H);bindR(0x8D41,r[1]);store(0x8D41,fd,W,H);bindR(0x8D41,old);
   bind(0x8CA9,f);att(0x8CA9,0x8CE0,0x8D41,r[0]);att(0x8CA9,0x8D00,0x8D41,r[1]);
   if(check(0x8CA9)==0x8CD5){
    bool sc=glIsEnabled(GL_SCISSOR_TEST);if(sc)glDisable(GL_SCISSOR_TEST);
    blit(0,0,W,H,0,0,W,H,GL_COLOR_BUFFER_BIT,GL_NEAREST);blit(0,0,W,H,0,0,W,H,GL_DEPTH_BUFFER_BIT,GL_NEAREST);
    if(sc)glEnable(GL_SCISSOR_TEST);
    bind(0x8CA8,f);ok=pixels(vp[0],vp[1],w,h,d,c);
   }
   bind(0x8D40,0);del(1,&f);delR(2,r);
  }
  if(!ok&&angle==0)note("anticrenelage x"+to_string(samples)+" : copie impossible, formats "+to_string(fc)+" "+to_string(fd));
 }
 bind(0x8CA9,dr);bind(0x8CA8,rd);return ok;
}
static void collect(){
 int w,h,count=0;vector<float>d;vector<unsigned char>c;
 hit=true;
 if(!readFrame(d,c,w,h))return;
 for(int j=0;j<h;j++)for(int i=0;i<w;i++){
  size_t p=size_t(j)*w+i;float z=P[14]/(2*d[p]-1-P[10]);
  if(!(z>1&&z<5))continue;
  float a=((2*i+1.f)/w-1-P[8])*z/P[0]-R[12],b=((2*j+1.f)/h-1-P[9])*z/P[5]-R[13],e=z-R[14];
  float X=a*R[0]+b*R[1]+e*R[2],Y=a*R[4]+b*R[5]+e*R[6],Z=a*R[8]+b*R[9]+e*R[10];
  if(!(Y>.015f&&Y<1.46f&&fabsf(Z)<1.17f&&fabsf(X)<.46f))continue;
  if(fabsf(Z)<.27f&&Y<.402f)continue;                                  // support
  if(fabsf(X)>.255f&&!(Y>1.02f&&Z<-.22f&&Z>-.72f))continue;           // guidon seulement
  if(Y>1.15f&&Z>-.20f)continue;
  count++;
  int ix=int((X+.5f)*250),iy=int(Y*250),iz=int((Z+1.2f)*250);
  auto& flag=used[ix+256*(iy+384*size_t(iz))];if(flag||merged.size()>=950000)continue;flag=1;
  merged.push_back({X,Y,Z,{c[p*4],c[p*4+1],c[p*4+2],255}});
 }
 if(count>2000)valid++;
}
static void save(){
 if(valid<10||merged.size()<30000){finish(-1);return;}
 auto dest=name(slot),tmp=name(slot,".tmp");
 ofstream o(tmp,ios::binary);o.write((char*)merged.data(),merged.size()*16);o.close();
 if(!o||!MoveFileExW(tmp.c_str(),dest.c_str(),MOVEFILE_REPLACE_EXISTING)){finish(-3);return;}
 sets[slot].data=merged;sets[slot].dirty=true;finish(1);
}
static const char* MUD=R"(
uniform vec4 mud,hub;uniform vec4 wash[8];
float h3(vec3 p){p=fract(p*vec3(.1031,.11369,.13787));p+=dot(p,p.yzx+19.19);return fract((p.x+p.y)*p.z);}
float vn(vec3 p){vec3 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(mix(h3(i),h3(i+vec3(1,0,0)),f.x),mix(h3(i+vec3(0,1,0)),h3(i+vec3(1,1,0)),f.x),f.y),mix(mix(h3(i+vec3(0,0,1)),h3(i+vec3(1,0,1)),f.x),mix(h3(i+vec3(0,1,1)),h3(i+vec3(1,1,1)),f.x),f.y),f.z);}
vec4 soil(vec3 q,vec3 m,out float f){ // boue collee : roues, dessous des garde-boue, bas de moto, projections
 vec3 k=q+vec3(7.3,3.1,9.7);f=vn(k*13.)*.46+vn(k*31.)*.30+vn(k*78.)*.24;float fine=vn(k*165.);
 float rf=length(q.yz-hub.xy),rr=length(q.yz-hub.zw);float tyre=max(smoothstep(.40,.33,rf),smoothstep(.40,.33,rr)),deep=max(smoothstep(.25,.30,rf)*smoothstep(.40,.35,rf),smoothstep(.25,.30,rr)*smoothstep(.40,.35,rr));
 float low=smoothstep(1.02,.28,q.y),spray=max(smoothstep(.72,.36,rr),smoothstep(.62,.36,rf)*step(q.z,hub.y+.55)),under=smoothstep(.0,-.75,m.y);
 float c=.16+.34*low+.20*spray+.30*under*step(.45,q.y)+.10*tyre+.16*deep;c=clamp(c,0.,.92)*mud.x;
 float w=1.;for(int i=0;i<8;i++)if(wash[i].w>0.)w*=smoothstep(wash[i].w-.09,wash[i].w+.05,length((q-wash[i].xyz)*vec3(.9,1.,1.))+(f-.5)*.16);
 c*=w;float th=.80-.62*c;float a=smoothstep(th-.02,th+.07,f)*step(.002,c);
 float dot_=smoothstep(.80-.20*c,.86-.20*c,vn(k*52.))*.95+smoothstep(.86-.22*c,.90-.22*c,fine)*.8;a=max(a,min(1.,dot_)*smoothstep(.03,.18,c));
 float film=(.10+.28*c)*smoothstep(.0,.25,c);a=max(a,film*(.6+.8*vn(k*9.)));
 vec3 col=mix(vec3(.205,.128,.072),vec3(.092,.056,.031),smoothstep(.35,.75,vn(k*7.)))*(.72+.56*fine);return vec4(col,clamp(a,0.,1.));}
)";
static GLuint program(){
 static GLuint id=0;static HGLRC ctx=nullptr;auto now=wglGetCurrentContext();if(ctx==now)return id;ctx=now;id=0;
 auto cs=proc<GLuint(APIENTRY*)(GLenum)>("glCreateShader");auto ss=proc<void(APIENTRY*)(GLuint,GLsizei,const char**,const GLint*)>("glShaderSource");
 auto cc=proc<void(APIENTRY*)(GLuint)>("glCompileShader");auto cp=proc<GLuint(APIENTRY*)()>("glCreateProgram");auto at=proc<void(APIENTRY*)(GLuint,GLuint)>("glAttachShader");
 auto lk=proc<void(APIENTRY*)(GLuint)>("glLinkProgram");auto iv=proc<void(APIENTRY*)(GLuint,GLenum,GLint*)>("glGetProgramiv");auto lg=proc<void(APIENTRY*)(GLuint,GLsizei,GLsizei*,char*)>("glGetProgramInfoLog");
 if(!cs||!ss||!cc||!cp||!at||!lk||!iv)return 0;
 const char* v="#version 120\nuniform mat4 mw;uniform vec2 roll;varying vec3 n,p,j,q0,nl;varying vec2 t;void main(){q0=gl_Vertex.xyz;nl=gl_Normal;j=gl_MultiTexCoord2.xyz;p=(mw*gl_Vertex).xyz;n=mat3(mw)*gl_Normal;t=gl_MultiTexCoord0.xy+roll;gl_FrontColor=gl_Color;gl_Position=gl_ProjectionMatrix*gl_ModelViewMatrix*gl_Vertex;}";
 string fs=string("#version 120\nvarying vec3 n,p,j,q0,nl;varying vec2 t;uniform sampler2D s,nm;uniform float textured;")+LIGHT+MUD+
  "void main(){vec4 c=textured>.5?texture2D(s,t):gl_Color;if(c.a<.4)discard;vec3 e=safe(eye-p,vec3(0.,1.,0.));vec3 N=safe(n,e);if(dot(N,e)<0.)N=-N;"
  "float rf=-1.;if(textured>1.5){vec4 m4=texture2D(nm,t);rf=m4.a;vec3 dp1=dFdx(p),dp2=dFdy(p);vec2 u1=dFdx(t),u2=dFdy(t);vec3 q2=cross(dp2,N),q1=cross(N,dp1);vec3 T=q2*u1.x+q1*u2.x,Bt=q2*u1.y+q1*u2.y;float im=inversesqrt(max(max(dot(T,T),dot(Bt,Bt)),1e-20));vec3 m=m4.rgb*2.-1.;m.xy*=1.1;if(dot(T,T)>1e-16)N=safe(T*im*m.x+Bt*im*m.y+N*max(m.z,.2),N);if(dot(N,e)<-.2)N=-N;}"
  "vec3 a=pow(clamp(c.rgb,.001,.98),vec3(2.2));float hi=max(c.r,max(c.g,c.b)),lo=min(c.r,min(c.g,c.b));float gl=mix(.30,1.,smoothstep(.10,.45,max(hi-lo,hi*.8)));if(rf>=0.)gl=mix(gl,clamp(.15+rf*1.5,0.,1.),.5);"
  "float j_=j.z;float ao=mix(.10,1.,clamp(j.x*j.x*1.25,0.,1.)),top=mix(.42,1.,j.y);gl*=1.-j.z*.93;a*=mix(vec3(1.),vec3(.80),j.z);"
  "if(mud.x>.001){float f1;vec4 md=soil(q0,normalize(nl+vec3(1e-5)),f1);float hb=md.a*(.35+f1)*.0055;vec3 d1=dFdx(p),d2=dFdy(p),r1=cross(d2,N),r2=cross(N,d1);float dt_=dot(d1,r1);vec3 gd=sign(dt_)*(dFdx(hb)*r1+dFdy(hb)*r2);N=safe(abs(dt_)*N-gd,N);a=mix(a,md.rgb,md.a);gl*=1.-.86*md.a;ao=mix(ao,max(ao,.55),md.a);j_=j.z*(1.-md.a);}"
  "float nv=clamp(dot(N,e),.001,1.);"
  "vec3 o=a*lamps(p,N,.05)*ao*top*1.12;float fr=mix(.045+.55*pow(1.-nv,5.),.05*pow(1.-nv,3.),j_);vec3 r=reflect(-e,N);o+=around(p,r,mix(.24,.035,gl))*fr*max(gl,j_)*amb.z*ao*mix(.35,1.,top);gl_FragColor=vec4(finish(o),1.);}";const char* f=fs.c_str();
 GLuint a=cs(0x8B31),b=cs(0x8B30),pr=cp();ss(a,1,&v,nullptr);cc(a);ss(b,1,&f,nullptr);cc(b);at(pr,a);at(pr,b);lk(pr);GLint ok=0;iv(pr,0x8B82,&ok);
 if(!ok){char x[400]={};if(lg)lg(pr,399,nullptr,x);note(string("shader : ")+x);return 0;}
 {auto us=proc<void(APIENTRY*)(GLuint)>("glUseProgram");auto ul=proc<GLint(APIENTRY*)(GLuint,const char*)>("glGetUniformLocation");auto ui=proc<void(APIENTRY*)(GLint,GLint)>("glUniform1i");if(us&&ul&&ui){us(pr);ui(ul(pr,"s"),0);ui(ul(pr,"nm"),1);us(0);}}
 return id=pr;
}
static void packTex(bikes::Tex&);static bool myTurn(){static unsigned long long at=~0ull,t0=0;auto t=GetTickCount64();if(at==frames)return t-t0<(seen<90?40u:5u);at=frames;t0=t;return true;} // envois vers la carte graphique : au plus 5 ms par image (40 pendant la premiere seconde du menu)
namespace mood{static int now=1,force=-1;static float k=0;static void feed(GLuint);static void rain(float);static bool wet();static void tick(float);static void hear();}
static GLuint sendTexture(bikes::Tex& t){
  auto mip=proc<void(APIENTRY*)(GLenum)>("glGenerateMipmap");auto bindB=proc<BindF>("glBindBuffer");
  GLint pbo=0,al=4,old=0;GLenum keys[]={GL_UNPACK_ROW_LENGTH,GL_UNPACK_SKIP_ROWS,GL_UNPACK_SKIP_PIXELS};GLint keep[3];
  glGetIntegerv(0x88EF,&pbo);if(pbo&&bindB)bindB(0x88EC,0);glGetIntegerv(GL_UNPACK_ALIGNMENT,&al);glPixelStorei(GL_UNPACK_ALIGNMENT,4);
  for(int k=0;k<3;k++){glGetIntegerv(keys[k],&keep[k]);glPixelStorei(keys[k],0);}
  glGetIntegerv(GL_TEXTURE_BINDING_2D,&old);GLuint id=0;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,mip?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,0x84FE,8);
  for(int k=0;k<16&&glGetError();k++){}
  static auto put=proc<void(APIENTRY*)(GLenum,GLint,GLenum,GLsizei,GLsizei,GLint,GLsizei,const void*)>("glCompressedTexImage2D");bool done_=false;if(!t.lv.empty()&&put){int w=t.w,h=t.h;done_=true;glTexParameteri(GL_TEXTURE_2D,0x813D,int(t.lv.size())-1);for(size_t k=0;k<t.lv.size();k++){put(GL_TEXTURE_2D,GLint(k),t.opaque?0x83F0:0x83F3,w,h,0,GLsizei(t.lv[k].size()),t.lv[k].data());w=max(1,w/2);h=max(1,h/2);}if(glGetError())note("texture compressee refusee");vector<vector<bikes::u8>>().swap(t.lv);}
  if(!done_)glTexImage2D(GL_TEXTURE_2D,0,t.full?0x8058:0x83F3,t.w,t.h,0,GL_RGBA,GL_UNSIGNED_BYTE,t.px.data());
  if(!done_&&glGetError())glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,t.w,t.h,0,GL_RGBA,GL_UNSIGNED_BYTE,t.px.data());
  if(mip&&!done_)mip(GL_TEXTURE_2D);
  glBindTexture(GL_TEXTURE_2D,old);for(int k=0;k<3;k++)glPixelStorei(keys[k],keep[k]);glPixelStorei(GL_UNPACK_ALIGNMENT,al);if(pbo&&bindB)bindB(0x88EC,pbo);
  vector<unsigned char>().swap(t.px);return id;
}
static const float* seeFrom=nullptr;static void eyeAt(float* e){if(seeFrom){copy(seeFrom,seeFrom+3,e);return;}for(int j=0;j<3;j++){e[j]=0;for(int i=0;i<3;i++)e[j]-=M[j*4+i]*M[12+i];}}
static void blob(float x,float z,float rx,float rz,float yaw,float a){ // ombre de contact douce
 glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(-2,-4);float c=cosf(yaw),s=sinf(yaw);const int R=6,N=28;const float y=.006f;
 for(int r=0;r<R;r++){float u=float(r)/R,w=float(r+1)/R,au=a*(1-u)*(1-u)*(1+2*u),aw=a*(1-w)*(1-w)*(1+2*w);glBegin(GL_TRIANGLE_STRIP);for(int k=0;k<=N;k++){float t=k*6.2831853f/N,px=cosf(t)*rx,pz=sinf(t)*rz,X=c*px+s*pz,Z=-s*px+c*pz;glColor4f(0,0,0,au);glVertex3f(x+X*u,y,z+Z*u);glColor4f(0,0,0,aw);glVertex3f(x+X*w,y,z+Z*w);}glEnd();}
 glDisable(GL_POLYGON_OFFSET_FILL);glDisable(GL_BLEND);glDepthMask(GL_TRUE);
}
// Logos du mur et des tapis
struct Sign{string name="*";bool dirty=true;shared_ptr<bikes::Tex> ready;GLuint tex=0;float ratio=3;bool blank=false;};static Sign signs[2]; // 0 mur, 1 tapis
static void signLoad(int i){auto& s=signs[i];string n=s.name;jobs::Worker([i,n]{auto t=make_shared<bikes::Tex>();bool ok=people::logoImage(n,1024,*t);lock_guard<mutex> l(lock);if(signs[i].name!=n)return;signs[i].ready=ok?t:nullptr;signs[i].blank=!ok;}).detach();}
static void stream(GLuint& id,int& w0,int& h0,int w,int h,const unsigned char* px){ // image BGRA mise a jour sur place
 auto bindB=proc<BindF>("glBindBuffer");GLint pbo=0,al=4;GLenum keys[]={GL_UNPACK_ROW_LENGTH,GL_UNPACK_SKIP_ROWS,GL_UNPACK_SKIP_PIXELS};GLint keep[3];glGetIntegerv(0x88EF,&pbo);if(pbo&&bindB)bindB(0x88EC,0);glGetIntegerv(GL_UNPACK_ALIGNMENT,&al);glPixelStorei(GL_UNPACK_ALIGNMENT,4);for(int i=0;i<3;i++){glGetIntegerv(keys[i],&keep[i]);glPixelStorei(keys[i],0);}
 if(!id||w0!=w||h0!=h){if(id)glDeleteTextures(1,&id);glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);for(GLenum e:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,e,GL_LINEAR);for(GLenum e:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,e,0x812F);w0=w;h0=h;glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,0x80E1,GL_UNSIGNED_BYTE,px);}
 else{glBindTexture(GL_TEXTURE_2D,id);glTexSubImage2D(GL_TEXTURE_2D,0,0,0,w,h,0x80E1,GL_UNSIGNED_BYTE,px);}
 for(int i=0;i<3;i++)glPixelStorei(keys[i],keep[i]);glPixelStorei(GL_UNPACK_ALIGNMENT,al);if(pbo&&bindB)bindB(0x88EC,pbo);
}
static GLuint pcTex[2]={};static bool screens=true;
static void drawPc(float k){ // portable de l'etabli et portable du bureau
 if(!screens)return;pc::need();static int w[2]={},h[2]={};glDisable(GL_BLEND);glColor4f(.88f*k,.88f*k,.88f*k,1);
 for(int i=0;i<2;i++){{lock_guard<mutex> l(pc::m);if(pc::fresh[i]){pc::fresh[i]=false;stream(pcTex[i],w[i],h[i],pc::W,pc::H,pc::img[i].data());}}if(!pcTex[i])continue;glBindTexture(GL_TEXTURE_2D,pcTex[i]);
  float cx=i?4.6f:-1.9f,cy=i?-1.35f:2.82f,z0=i?.77f:.913f,a=i?-1.5707963f:.25f,c=cosf(a),s=sinf(a);glBegin(GL_QUADS);
  auto v=[&](float u,float t){float x=(u-.5f)*.304f,y=.1455f+(.0925f-.1455f)*t-.0060f,z=.2130f+(.0260f-.2130f)*t;glTexCoord2f(u,t);glVertex3f(cx+c*x-s*y,z0+z,cy+s*x+c*y);};v(0,1);v(1,1);v(1,0);v(0,0);glEnd();}
 glEnable(GL_BLEND);
}
static GLuint tvTex=0;static int tvW=0,tvH=0;
static void drawTv(float k){ // meme image sur l'ecran du mur du fond et sur celui du bureau ; sans video, le logo du mur
 tv::need();bool on=!tv::pick.empty()&&!tv::failed&&!tv::list.empty();
 if(on){lock_guard<mutex> l(tv::m);if(tv::fresh&&tv::W>0){tv::fresh=false;stream(tvTex,tvW,tvH,tv::W,tv::H,tv::img.data());}}
 bool video=on&&tvTex;bool art=video||(signs[0].tex&&!signs[0].blank);float r=video?float(tvW)/tvH:signs[0].ratio;glDisable(GL_BLEND);glColor4f(.92f*k,.92f*k,.92f*k,1);
 for(int i=0;i<2;i++){float W=i?1.70f:1.462f,H=i?.955f:.827f;glDisable(GL_TEXTURE_2D);glColor4f(.012f,.013f,.016f,1);glBegin(GL_QUADS);for(auto c:{pair<int,int>{-1,-1},{1,-1},{1,1},{-1,1}}){if(i)glVertex3f(4.911f,1.85f+c.second*H/2,-1.f-c.first*W/2);else glVertex3f(-1.5785f+c.first*W/2,2.40f+c.second*H/2,3.084f);}glEnd();glEnable(GL_TEXTURE_2D);glColor4f(.92f*k,.92f*k,.92f*k,1);if(!art)continue;glBindTexture(GL_TEXTURE_2D,video?tvTex:signs[0].tex);if(!video)glEnable(GL_BLEND);if(!video){W*=.62f;H*=.62f;}if(r>W/H)H=W/r;else W=H*r;W/=2;H/=2;glBegin(GL_QUADS);
  auto v=[&](float u,float t){float a=(u-.5f)*2*W,b=(.5f-t)*2*H;glTexCoord2f(u,t);if(i)glVertex3f(4.910f,1.85f+b,-1.f-a);else glVertex3f(-1.5785f+a,2.40f+b,3.083f);};v(0,1);v(1,1);v(1,0);v(0,0);glEnd();glDisable(GL_BLEND);}
 glEnable(GL_BLEND);
}
// Tapis des stands : moquette bouclee, galon surpique, logo teinte dans les fibres
}extern "C" const unsigned char _binary_tapis_jpg_start[],_binary_tapis_jpg_end[],_binary_fibres_png_start[],_binary_fibres_png_end[];namespace expo{
static GLuint matTex[2]={};static shared_ptr<bikes::Tex> matUp[2];static GLuint matPr=0;static HGLRC matCtx=nullptr;
struct Carpet{string name;bool logo=false;shared_ptr<bikes::Tex> ready;bool gone=false;GLuint tex=0;};static Carpet carpet; // image entiere choisie pour les tapis
static void carpetLoad(){string n=carpet.name;if(n.empty()){lock_guard<mutex> l(lock);carpet.ready=nullptr;carpet.gone=true;return;}jobs::Worker([n]{auto t=make_shared<bikes::Tex>();wstring w;{int z=MultiByteToWideChar(CP_UTF8,0,n.c_str(),int(n.size()),nullptr,0);w.resize(size_t(z));MultiByteToWideChar(CP_UTF8,0,n.c_str(),int(n.size()),&w[0],z);}fs::path f=home/"Tapis"/w;bool ok=false;try{ok=people::picture(nullptr,0,&f,4096,false,*t);}catch(...){}if(!ok)note("tapis illisible : "+n);lock_guard<mutex> l(lock);if(carpet.name!=n)return;if(ok)carpet.ready=t;else carpet.gone=true;}).detach();}
static void drawMats(){
 if(matCtx!=wglGetCurrentContext()){matCtx=wglGetCurrentContext();matTex[0]=matTex[1]=matPr=0;carpet.tex=0;if(!carpet.name.empty())carpetLoad();
  jobs::Worker([]{shared_ptr<bikes::Tex> a=make_shared<bikes::Tex>(),b=make_shared<bikes::Tex>();people::picture(_binary_tapis_jpg_start,_binary_tapis_jpg_end-_binary_tapis_jpg_start,nullptr,4096,false,*a);people::picture(_binary_fibres_png_start,_binary_fibres_png_end-_binary_fibres_png_start,nullptr,4096,false,*b);lock_guard<mutex> l(lock);matUp[0]=a;matUp[1]=b;}).detach();
  auto cs=proc<GLuint(APIENTRY*)(GLenum)>("glCreateShader");auto ss=proc<void(APIENTRY*)(GLuint,GLsizei,const char**,const GLint*)>("glShaderSource");auto cc=proc<void(APIENTRY*)(GLuint)>("glCompileShader");auto cp=proc<GLuint(APIENTRY*)()>("glCreateProgram");auto at=proc<void(APIENTRY*)(GLuint,GLuint)>("glAttachShader");auto lk=proc<void(APIENTRY*)(GLuint)>("glLinkProgram");auto iv=proc<void(APIENTRY*)(GLuint,GLenum,GLint*)>("glGetProgramiv");auto lg=proc<void(APIENTRY*)(GLuint,GLsizei,GLsizei*,char*)>("glGetProgramInfoLog");if(!cs||!ss||!cc||!cp||!at||!lk||!iv)return;
  const char* v="#version 120\nvarying vec3 p,n;varying vec2 t;void main(){p=gl_Vertex.xyz;n=gl_Normal;t=gl_MultiTexCoord0.xy;gl_Position=gl_ProjectionMatrix*gl_ModelViewMatrix*gl_Vertex;}";
  string fs=string("#version 120\nvarying vec3 p,n;varying vec2 t;uniform sampler2D s,fb,lg;uniform vec4 box;")+LIGHT+
   "void main(){vec3 c=texture2D(s,t).rgb;vec2 m=vec2(t.x*1.10,t.y*2.45);vec2 q=(m-box.xy)/box.zw;vec4 f=texture2D(fb,m/.095);vec3 e=safe(eye-p,vec3(0.,1.,0.));"
   "float d=min(min(m.x,1.10-m.x),min(m.y,2.45-m.y)),pile=smoothstep(.034,.042,d);"
   "if(box.z>0.&&q.x>0.&&q.x<1.&&q.y>0.&&q.y<1.){vec4 l=texture2D(lg,vec2(q.x,1.-q.y));c=mix(c,l.rgb*.80,l.a*.95);}"
   "vec3 a=pow(clamp(c,.001,.98),vec3(2.2))*mix(1.,.50+.85*f.a,pile);vec3 N=n;if(n.y>.5){vec2 g=(f.rg*2.-1.)*.75*pile;N=normalize(vec3(g.x,1.,g.y));}"
   "vec3 o=a*lamps(p,N,.20)*1.05;o+=vec3(.05)*a*0.+a*pow(1.-clamp(dot(N,e),0.,1.),3.)*.55*pile;o+=around(p,reflect(-e,N),.30)*.018*(1.-pile)*amb.z;gl_FragColor=vec4(finish(o),1.);}";const char* f=fs.c_str();
  GLuint a=cs(0x8B31),b=cs(0x8B30),pr=cp();ss(a,1,&v,nullptr);cc(a);ss(b,1,&f,nullptr);cc(b);at(pr,a);at(pr,b);lk(pr);GLint ok=0;iv(pr,0x8B82,&ok);if(!ok){char x[400]={};if(lg)lg(pr,399,nullptr,x);note(string("shader tapis : ")+x);return;}matPr=pr;}
 for(int i=0;i<2;i++){shared_ptr<bikes::Tex> t;{lock_guard<mutex> l(lock);t.swap(matUp[i]);}if(t&&t->w){matTex[i]=sendTexture(*t);}}
 {shared_ptr<bikes::Tex> t;bool g=false;{lock_guard<mutex> l(lock);t.swap(carpet.ready);swap(g,carpet.gone);}if((t||g)&&carpet.tex){glDeleteTextures(1,&carpet.tex);carpet.tex=0;}if(t&&t->w)carpet.tex=sendTexture(*t);}
 if(!matPr||!matTex[0]||!matTex[1])return;
 auto use=proc<void(APIENTRY*)(GLuint)>("glUseProgram");auto ul=proc<GLint(APIENTRY*)(GLuint,const char*)>("glGetUniformLocation");auto ui=proc<void(APIENTRY*)(GLint,GLint)>("glUniform1i");auto u3=proc<void(APIENTRY*)(GLint,GLfloat,GLfloat,GLfloat)>("glUniform3f");auto u4=proc<void(APIENTRY*)(GLint,GLfloat,GLfloat,GLfloat,GLfloat)>("glUniform4f");auto unit=proc<void(APIENTRY*)(GLenum)>("glActiveTexture");if(!use||!ul||!ui||!u3||!u4||!unit)return;
 use(matPr);ui(ul(matPr,"s"),0);ui(ul(matPr,"fb"),1);ui(ul(matPr,"lg"),2);u3(ul(matPr,"amb"),light,warm,shine);mood::feed(matPr);float e[3];eyeAt(e);u3(ul(matPr,"eye"),e[0],e[1],e[2]);
 float w=0,h=0;if(signs[1].tex&&!signs[1].blank&&(!carpet.tex||carpet.logo)){w=.78f;h=w/signs[1].ratio;if(h>.29f){h=.29f;w=h*signs[1].ratio;}}u4(ul(matPr,"box"),.55f-w/2,.216f-h/2,w,h);
 unit(0x84C1);glBindTexture(GL_TEXTURE_2D,matTex[1]);unit(0x84C2);glBindTexture(GL_TEXTURE_2D,signs[1].tex);unit(0x84C0);glBindTexture(GL_TEXTURE_2D,carpet.tex?carpet.tex:matTex[0]);
 glDisable(GL_BLEND);glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(-1,-2);const float Y=.0045f;
 for(int i=0;i<4;i++){float x=-3.f*i,x0=x-.55f,x1=x+.55f,z0=-1.25f,z1=1.20f;glBegin(GL_QUADS);
  glNormal3f(0,1,0);glTexCoord2f(0,0);glVertex3f(x0,Y,z0);glTexCoord2f(1,0);glVertex3f(x1,Y,z0);glTexCoord2f(1,1);glVertex3f(x1,Y,z1);glTexCoord2f(0,1);glVertex3f(x0,Y,z1);
  glNormal3f(0,0,-1);glTexCoord2f(0,0);glVertex3f(x0,0,z0);glTexCoord2f(1,0);glVertex3f(x1,0,z0);glVertex3f(x1,Y,z0);glTexCoord2f(0,0);glVertex3f(x0,Y,z0);
  glNormal3f(-1,0,0);glTexCoord2f(0,0);glVertex3f(x0,0,z0);glVertex3f(x0,Y,z0);glTexCoord2f(0,1);glVertex3f(x0,Y,z1);glVertex3f(x0,0,z1);
  glNormal3f(1,0,0);glTexCoord2f(1,0);glVertex3f(x1,0,z0);glVertex3f(x1,Y,z0);glTexCoord2f(1,1);glVertex3f(x1,Y,z1);glVertex3f(x1,0,z1);glEnd();}
 glDisable(GL_POLYGON_OFFSET_FILL);use(0);unit(0x84C2);glBindTexture(GL_TEXTURE_2D,0);unit(0x84C1);glBindTexture(GL_TEXTURE_2D,0);unit(0x84C0);
}
static void drawSigns(){
 for(auto& s:signs){shared_ptr<bikes::Tex> t;{lock_guard<mutex> l(lock);t.swap(s.ready);}if(t){if(s.tex)glDeleteTextures(1,&s.tex);s.ratio=float(t->w)/t->h;s.tex=sendTexture(*t);}}
 float k=min(1.f,light);glEnable(GL_TEXTURE_2D);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);glColorMask(1,1,1,0);
 if(signs[0].tex&&!signs[0].blank){float w=3.0f,h=w/signs[0].ratio;if(h>1.7f){h=1.7f;w=h*signs[0].ratio;}glBindTexture(GL_TEXTURE_2D,signs[0].tex);glColor4f(.93f*k,.93f*k,.93f*k,1);float x=-10.876f,y=1.9f,z=-.15f;
  glBegin(GL_QUADS);glTexCoord2f(0,1);glVertex3f(x,y-h/2,z-w/2);glTexCoord2f(1,1);glVertex3f(x,y-h/2,z+w/2);glTexCoord2f(1,0);glVertex3f(x,y+h/2,z+w/2);glTexCoord2f(0,0);glVertex3f(x,y+h/2,z-w/2);glEnd();}

 glDisable(GL_BLEND);glDisable(GL_TEXTURE_2D);glDepthMask(GL_TRUE);glColorMask(1,1,1,1);
}
#include "plates.h"
#include "etiquettes.h"
static void drawScreens(){float k=min(1.f,light);glEnable(GL_TEXTURE_2D);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glColorMask(1,1,1,0);glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(-1.f,-2.f);drawTv(k);drawPc(k);plates::draw(k);etiq::draw(k);glDisable(GL_POLYGON_OFFSET_FILL);glDisable(GL_BLEND);glDisable(GL_TEXTURE_2D);glColorMask(1,1,1,1);glColor4f(1,1,1,1);}
#include "crew.h"
static void measure(people::Stand& k,const bikes::Mesh& M,int i){ // relief, hauteur, poignees
 k.skin=make_shared<bikes::Skin>(M.skin);float lo=1,g[3]={};int n=0;for(auto& p:M.parts)for(auto& v:p.v){lo=min(lo,v.p[1]);if(fabsf(v.p[0])>.31f&&v.p[1]>.80f&&v.p[1]<1.35f){g[0]+=fabsf(v.p[0]);g[1]+=v.p[1];g[2]+=v.p[2];n++;}}k.low=clamp(lo,-.15f,.25f);if(n>20)k.grip={g[0]/n,g[1]/n,g[2]/n};
  for(int h=0;h<2;h++){float s_=h?1.f:-1.f,end=0;k.hold[h]={s_*.33f,k.grip.y,k.grip.z};k.axis[h]={s_,0,0};int nk=0;people::V3 last,far_;float lx=0; // du bout du guidon vers le centre : la poignee est le tube le plus a l'exterieur
   for(float x=.41f;x>.20f;x-=.012f){float c[3];if(!bikes::tube(M,s_*x,c)){if(nk>=3)break;continue;}people::V3 a{s_*x,c[0],c[1]};if(nk&&(hypotf(a.y-last.y,a.z-last.z)>.016f||fabsf(lx-x)>.03f)){if(nk>=3)break;nk=0;}if(!nk){end=x;far_=a;}last=a;lx=x;nk++;if(end-x>.085f)break;}
   if(nk>=2){k.axis[h]=people::norm(far_-last);float t=min(1.f,.058f/max(.02f,end-lx));k.hold[h]=far_+(last-far_)*t;}
   char q[160];snprintf(q,160,"poignee %d %s : %.3f %.3f %.3f, axe %.2f %.2f %.2f (%d)",i+1,h?"+x":"-x",k.hold[h].x,k.hold[h].y,k.hold[h].z,k.axis[h].x,k.axis[h].y,k.axis[h].z,nk);note(q);}
  { // au sol, les deux roues touchent : la moto bascule un peu par rapport a sa pose sur le support
   float m[2]={9,9};for(auto& p:M.parts)for(auto& v:p.v)for(int w=0;w<2;w++){auto h=w?k.skin->rear:k.skin->front;if(fabsf(v.p[0])<.09f&&fabsf(v.p[2]-h[1])<.10f&&v.p[1]<h[0]-.2f)m[w]=min(m[w],v.p[1]);}
   k.tilt=0;k.flat=k.low;for(int w=0;w<2;w++)k.bot[w]=m[w]<1?m[w]:k.low;if(m[0]<1&&m[1]<1){float zf=k.skin->front[1],zr=k.skin->rear[1];k.tilt=clamp(atan2f(m[1]-m[0],zr-zf),-.12f,.12f);k.flat=m[0]*cosf(k.tilt)-zf*sinf(k.tilt);}
   char q[120];snprintf(q,120,"roues %d : bas avant %.3f arriere %.3f, bascule %.3f",i+1,m[0],m[1],k.tilt);note(q);}
  if(k.skin->chainAx){char q[120];snprintf(q,120,"chaine %d : motif %.1f mm, couronne %.0f mm, accord %.0f %%",i+1,k.skin->chainUnit*1000,k.skin->chainR*1000,k.skin->chainFit*100);note(q);}else note("chaine "+to_string(i+1)+" : fixe");
  float sy=k.skin->top(.14f);k.seat={0,sy>.7f&&sy<1.15f?sy:.95f,.14f};}
static void upload(int i){ // appele dans le contexte du jeu, une etape par image
 LENT(models[i].up?models[i].step<models[i].up->tex.size()?"texture moto":models[i].at<5?"liste moto":"mesure moto":"moto rien");
 auto& m=models[i];
 {lock_guard<mutex> l(lock);if(m.ready){if(!m.newTex.empty())glDeleteTextures(GLsizei(m.newTex.size()),m.newTex.data());m.newTex.clear();for(auto& l_:m.nl){if(l_)glDeleteLists(l_,1);l_=0;}m.at=0;m.up=m.ready;m.ready=nullptr;m.sized=m.sizedNew;m.sizedNew=nullptr;m.step=0;}}
 if(!m.up||!myTurn())return;
 auto& M=*m.up;
 if(m.step<M.tex.size()){
  m.newTex.push_back(sendTexture(M.tex[m.step]));m.step++;return;
 }
 GLuint pr=program();if(!m.nl[0]){m.nl[0]=glGenLists(1);if(M.turn.size()==M.parts.size())for(int k=1;k<5;k++)m.nl[k]=glGenLists(1);}GLuint list=m.nl[0];auto loc=proc<GLint(APIENTRY*)(GLuint,const char*)>("glGetUniformLocation");auto u1=proc<void(APIENTRY*)(GLint,GLfloat)>("glUniform1f");
 if(!list||!pr||!loc||!u1){m.up=nullptr;note("affichage 3D impossible");return;}
 GLint L=loc(pr,"textured");auto unit=proc<void(APIENTRY*)(GLenum)>("glActiveTexture");auto mt3=proc<void(APIENTRY*)(GLenum,const GLfloat*)>("glMultiTexCoord3fv");
 auto& wl=m.nl;
 while(m.at<5&&!wl[m.at])m.at++; // un morceau par image
 if(m.at<5){int w_=m.at++;glNewList(wl[w_],GL_COMPILE);
 for(auto& p:M.parts){
  u1(L,p.tex>=0?p.nrm>=0&&unit?2.f:1.f:0.f);if(p.nrm>=0&&unit){unit(0x84C1);glBindTexture(GL_TEXTURE_2D,m.newTex[p.nrm]);unit(0x84C0);}if(p.tex>=0)glBindTexture(GL_TEXTURE_2D,m.newTex[p.tex]);glColor4f(p.col[0],p.col[1],p.col[2],1);
  glBegin(GL_TRIANGLES);for(size_t q_=0;q_<p.v.size();q_++){if(wl[1]&&M.turn[size_t(&p-&M.parts[0])][q_/3]!=w_)continue;auto& v=p.v[q_];glNormal3fv(v.n);if(mt3)mt3(0x84C2,v.a);glTexCoord2fv(v.t);glVertex3fv(v.p);}glEnd();
 }
 glEndList();return;}
 if(m.list)glDeleteLists(m.list,1);for(int w_=0;w_<4;w_++){if(m.wheel[w_])glDeleteLists(m.wheel[w_],1);m.wheel[w_]=wl[w_+1];}if(!m.tex.empty())glDeleteTextures(GLsizei(m.tex.size()),m.tex.data());
 if(i<3){auto& k=people::stand[i+1];if(m.sized){auto o=k;k=*m.sized;k.x=o.x;k.z=o.z;k.yaw=o.yaw;k.up=o.up;k.shown=o.shown;m.sized=nullptr;}else measure(k,M,i);}
 m.tex=m.newTex;m.newTex.clear();m.list=list;m.up=nullptr;for(auto& l_:m.nl)l_=0;m.at=0;
 if(i<3)note("support "+to_string(i+1)+" : moto 3D affichee, "+to_string(M.tris)+" triangles, "+to_string(m.tex.size())+" textures");
}
static bool riderMoved(float* x=nullptr,float* z=nullptr);}
namespace expo{namespace replica{static void paint();static bool shownBike();}
static void solid3d(GLuint pr,GLuint list,float x,float y,float z,float yaw,float roll=0,const GLuint* wheel=nullptr,const bikes::Skin* sk=nullptr,const float* spin=nullptr,float pitch=0,float steer=0,const people::Mud* soil=nullptr){ // la matrice de vue est deja en place
 auto use=proc<void(APIENTRY*)(GLuint)>("glUseProgram");use(pr);static GLuint lp=0;static GLint la=-1,le=-1,lm=-1,lr=-1,lu=-1,lh=-1,lw=-1;if(lp!=pr){lp=pr;auto ul=proc<GLint(APIENTRY*)(GLuint,const char*)>("glGetUniformLocation");la=ul(pr,"amb");le=ul(pr,"eye");lm=ul(pr,"mw");lr=ul(pr,"roll");lu=ul(pr,"mud");lh=ul(pr,"hub");lw=ul(pr,"wash");if(lw<0)lw=ul(pr,"wash[0]");}
 {auto u4=proc<void(APIENTRY*)(GLint,GLsizei,const GLfloat*)>("glUniform4fv");float a[4]={soil&&sk?soil->d:0,0,0,0};u4(lu,1,a);if(a[0]>0){float h[4]={sk->front[0],sk->front[1],sk->rear[0],sk->rear[1]};u4(lh,1,h);u4(lw,8,&soil->w[0][0]);}}
 auto u3=proc<void(APIENTRY*)(GLint,GLfloat,GLfloat,GLfloat)>("glUniform3f");u3(la,light,warm,shine);mood::feed(pr);float ey[3];eyeAt(ey);u3(le,ey[0],ey[1],ey[2]);
 glPushMatrix();glLoadIdentity();glTranslatef(x,y,z);glRotatef(yaw,0,1,0);if(roll!=0)glRotatef(roll,0,0,1);if(pitch!=0)glRotatef(pitch,1,0,0);float w[16];glGetFloatv(GL_MODELVIEW_MATRIX,w);glPopMatrix();proc<void(APIENTRY*)(GLint,GLsizei,GLboolean,const GLfloat*)>("glUniformMatrix4fv")(lm,1,GL_FALSE,w);glCallList(list);
 if(wheel)for(int k=0;k<4;k++)if(wheel[k]){ // roue avant, roue arriere, guidon et fourche, chaine
  auto tf=[&]{if(!sk)return;if(k!=1&&k!=3&&steer!=0&&sk->steers){glTranslatef(sk->sp[0],sk->sp[1],sk->sp[2]);glRotatef(steer,sk->sd[0],sk->sd[1],sk->sd[2]);glTranslatef(-sk->sp[0],-sk->sp[1],-sk->sp[2]);}if(k<2&&spin&&spin[k]!=0){auto h=k?sk->rear:sk->front;glTranslatef(0,h[0],h[1]);glRotatef(spin[k],1,0,0);glTranslatef(0,-h[0],-h[1]);}};
  float w2[16];glPushMatrix();glLoadMatrixf(w);tf();glGetFloatv(GL_MODELVIEW_MATRIX,w2);glPopMatrix();proc<void(APIENTRY*)(GLint,GLsizei,GLboolean,const GLfloat*)>("glUniformMatrix4fv")(lm,1,GL_FALSE,w2);float ro=k==3&&sk&&spin&&sk->chainAx?-spin[1]*.0174533f*sk->chainR/sk->chainUnit:0;ro-=floorf(ro);static auto u2=proc<void(APIENTRY*)(GLint,GLfloat,GLfloat)>("glUniform2f");if(ro!=0)u2(lr,sk->chainAx==1?ro:0,sk->chainAx==2?ro:0);
  glPushMatrix();tf();glCallList(wheel[k]);glPopMatrix();if(ro!=0)u2(lr,0,0);}
 use(0);
}
static double spentCpu=0;struct Cost{LARGE_INTEGER a;Cost(){QueryPerformanceCounter(&a);}~Cost(){LARGE_INTEGER b,f;QueryPerformanceCounter(&b);QueryPerformanceFrequency(&f);spentCpu+=double(b.QuadPart-a.QuadPart)*1000/f.QuadPart;}};
static void display(int what){Cost cost_;LENT(what&1?"affichage 1":"affichage 2"); // 1 : motos et equipe, 2 : logos et ombres au sol
 static HGLRC owner=nullptr;auto now=wglGetCurrentContext();
 if(now!=owner){
  bool first=!owner;owner=now;crewgl::lost();plates::lost();etiq::lost();for(int i=0;i<2;i++){signs[i].tex=0;signLoad(i);}tvTex=0;pcTex[0]=pcTex[1]=0;if(!first&&recrew)recrew();
  for(int i=0;i<4;i++){if(i<3){sets[i].list=0;sets[i].dirty=true;}auto&m=models[i];bool had=m.list||m.up;m.list=0;for(auto& w_:m.wheel)w_=0;m.tex.clear();m.newTex.clear();for(auto& l_:m.nl)l_=0;m.at=0;m.up=nullptr;m.step=0;if(had&&m.wanted&&!first&&reload)reload(i);}
 }
 if(what&1)for(int i=0;i<4;i++){
  upload(i);auto& m=models[i];
  if(!m.wanted&&m.list){glDeleteLists(m.list,1);for(auto& w_:m.wheel){if(w_)glDeleteLists(w_,1);w_=0;}if(!m.tex.empty())glDeleteTextures(GLsizei(m.tex.size()),m.tex.data());m.list=0;m.tex.clear();}
  
 }
 auto use=proc<void(APIENTRY*)(GLuint)>("glUseProgram");auto active=proc<void(APIENTRY*)(GLenum)>("glActiveTexture");
 if(!use||!active)return;
 GLint prog=0,unit=0,mm=0,maxT=1;glGetIntegerv(0x8B8D,&prog);glGetIntegerv(0x84E0,&unit);glGetIntegerv(GL_MATRIX_MODE,&mm);
 glPushAttrib(GL_ENABLE_BIT|GL_POINT_BIT|GL_CURRENT_BIT|GL_DEPTH_BUFFER_BIT|GL_COLOR_BUFFER_BIT|GL_TEXTURE_BIT|GL_POLYGON_BIT);
 use(0);glGetIntegerv(0x84E2,&maxT);
 for(int i=0;i<min(maxT,16);i++){active(0x84C0+i);glDisable(GL_TEXTURE_2D);glDisable(0x8513);}
 active(0x84C0);
 for(GLenum k:{GL_LIGHTING,GL_BLEND,GL_ALPHA_TEST,GL_FOG,GL_CULL_FACE,GL_STENCIL_TEST,GL_POINT_SMOOTH,0x8861})glDisable(k);
 glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
 glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDepthFunc(GL_LEQUAL);glColorMask(1,1,1,1);
 glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadMatrixf(P);
 glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadMatrixf(M);
 GLuint pr=program();
 if(what&1){crewgl::tick();mood::tick(people::frameDt);mood::hear();}
 if(what&1)drawScreens();
 if(what&1)replica::paint();
 if(what&2){drawMats();drawSigns();crewgl::ground();}
 if(what&4)drawSigns();
 if((what&2)&&crewgl::shadows&&riderMoved()){float x,z;riderMoved(&x,&z);blob(x,z,.38f,.38f,0,.55f);blob(x,z,.20f,.20f,0,.45f);}
 if((what&2)&&crewgl::shadows){for(int i=0;i<4;i++){if(i&&(!showBikes||!(models[i-1].list||(showScan[i-1]&&replica::shownBike()))))continue;float x=-3.f*i+(i?place[i-1].side:0),z=i?place[i-1].front:0,w=i?place[i-1].yaw*.0174533f:0;if(i&&people::rides(i)){auto& r=people::ride;if(r.z<-7)continue;x=r.x;z=r.z;w=r.yaw;}blob(x,z,.46f,1.12f,w,.34f);blob(x,z,.24f,.92f,w,.34f);}}
 if((what&1)&&models[3].list&&pr)for(int k=1;k<4;k++){glPushMatrix();glTranslatef(-3.f*k,0,0);solid3d(pr,models[3].list,-3.f*k,0,0,0);glPopMatrix();}
 for(int i=0;i<3&&showBikes&&(what&1);i++){
  auto& m=models[i];
  float at=-3.f*(i+1),dist=M[14]+M[2]*at+.68f*M[6];
  bool gone=people::rides(i+1);
#ifdef TOUR
  dist=1;
#endif
  if(dist<-1.2f&&!gone)continue;
  if(gone&&m.list&&pr){auto& r=people::ride;glPushMatrix();glTranslatef(r.x,r.y,r.z);glRotatef(r.yaw*57.29578f,0,1,0);glRotatef(r.roll*57.29578f,0,0,1);glRotatef(r.pitch*57.29578f,1,0,0);solid3d(pr,m.list,r.x,r.y,r.z,r.yaw*57.29578f,r.roll*57.29578f,m.wheel,people::stand[i+1].skin.get(),r.spin,r.pitch*57.29578f,r.steer*57.29578f,&people::mud[i+1]);glPopMatrix();continue;}
  glPushMatrix();glTranslatef(at+place[i].side,place[i].up,place[i].front);glRotatef(place[i].yaw,0,1,0);
  if(m.list&&pr)solid3d(pr,m.list,at+place[i].side,place[i].up,place[i].front,place[i].yaw,0,m.wheel,people::stand[i+1].skin.get(),people::parked[i+1],0,0,&people::mud[i+1]);
  glPopMatrix();
 }
 if(what&1){float ea[3],si[3]={M[0],M[4],M[8]};eyeAt(ea);sfx::listen(ea,si);}
 if(what&1){for(int i=0;i<3;i++){auto& k=people::stand[i+1];auto& m=models[i];if(!m.list&&showScan[i]&&!k.skin)for(int j=1;j<4;j++)if(people::stand[j].skin&&j!=i+1)k.skin=people::stand[j].skin;bool scan=!m.list&&showScan[i]&&replica::shownBike();k.shown=showBikes&&(m.list||scan)&&!people::rides(i+1);k.x=-3.f*(i+1)+place[i].side;k.z=place[i].front;k.yaw=place[i].yaw*.0174533f;k.up=place[i].up;}crewgl::draw();}
 if(what&8)mood::rain(people::frameDt);
 glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(mm);
 glPopAttrib();active(unit);use(prog);
}
// Reconnaissance du decor : ses objets partagent projection et vue ; plusieurs comptes d'indices connus d'affilee suffisent,
// quel que soit l'endroit que regarde la camera. stage : 0 recherche, 3 scene en capture, 4 termine pour cette image.
static bool riding=false;static unsigned long long lastSeen=0;static int hits=0;static int kinds[4];
static bool known(int c){static const int k[]={
#include "counts.inc"
};return c>=100&&binary_search(begin(k),end(k),c);}
static void journal(){ // position de camera, seulement quand elle change
 static float last[6]={};static int n=0;float e[6];
 for(int j=0;j<3;j++){e[j]=0;for(int i=0;i<3;i++)e[j]-=M[j*4+i]*M[12+i];e[3+j]=M[j*4+2];}
 float d=0;for(int i=0;i<6;i++)d=max(d,fabsf(e[i]-last[i]));if(d<.25f||n>=150)return;n++;copy(e,e+6,last);char t[160];
 snprintf(t,160,"camera %.2f %.2f %.2f vers %.2f %.2f %.2f, tampon %d, objets %d",e[0],e[1],e[2],e[3],e[4],e[5],sceneFbo,hits);note(t);
}
static bool armed=false;
static atomic<bool> framed{false};
// Le jeu ne dessine pas ce qui sort de l'ecran : une copie n'est complete que si toute la moto est dans l'image
static bool inFrame(){for(int k=0;k<8;k++){float v[4]={k&1?.42f:-.42f,k&2?1.33f:.06f,k&4?1.12f:-1.12f,1},e[4],c[4];for(int i=0;i<4;i++){e[i]=0;for(int j=0;j<4;j++)e[i]+=M[i+j*4]*v[j];}for(int i=0;i<4;i++){c[i]=0;for(int j=0;j<4;j++)c[i]+=P[i+j*4]*e[j];}if(c[3]<=.05f||fabsf(c[0])>c[3]*.99f||fabsf(c[1])>c[3]*.99f)return false;}return true;}
#ifdef TRACE
static ofstream tr;
static void trace(int c,const char* w){static unsigned long long f=0;if(seen==150&&!f)f=frames+1;if(!f||frames!=f)return;if(!tr.is_open())tr.open(home/"trace.txt");GLint pr=0,fb=0,t=0;glGetIntegerv(0x8B8D,&pr);glGetIntegerv(0x8CA6,&fb);glGetIntegerv(GL_TEXTURE_BINDING_2D,&t);float a[16],b[16];glGetFloatv(GL_MODELVIEW_MATRIX,a);glGetFloatv(GL_PROJECTION_MATRIX,b);GLint df=0;glGetIntegerv(GL_DEPTH_FUNC,&df);GLboolean dm=0,cm[4];glGetBooleanv(GL_DEPTH_WRITEMASK,&dm);glGetBooleanv(GL_COLOR_WRITEMASK,cm);
 tr<<frames<<" "<<w<<" n"<<c<<" p"<<pr<<" fb"<<fb<<" t"<<t<<" M"<<same(a,M)<<" P"<<same(b,P)<<" bl"<<int(glIsEnabled(GL_BLEND))<<" li"<<int(glIsEnabled(GL_LIGHTING))<<" d"<<int(glIsEnabled(GL_DEPTH_TEST))<<df<<int(dm)<<int(cm[0])<<" cu"<<int(glIsEnabled(GL_CULL_FACE))<<" po"<<int(glIsEnabled(GL_POLYGON_OFFSET_FILL))<<" st"<<stage<<armed<<"\n";tr.flush();}
#else
#define trace(a,b)
#endif

// Le jeu dessine le decor en plusieurs fois, dans un ordre variable. Motos et equipe : des que le premier morceau est fini.
// Logos et ombres : des que le sol (maillage au nombre d'indices reserve) est dessine. Un changement de tampon termine l'image.
static const int FLOOR=1734;static int ground=0;static unsigned long long floorAt=0;static bool lateDone=false; // 0 sol pas encore vu, 1 a couvrir, 2 fini
static bool inMap(){GLint pr=0;glGetIntegerv(0x8B8D,&pr);if(pr)return false;float a[16];glGetFloatv(GL_MODELVIEW_MATRIX,a);if(!same(a,M))return false;glGetFloatv(GL_PROJECTION_MATRIX,a);return same(a,P);}
#ifdef TOUR
#include "tour.h"
#define VUE tour::Swap vue_;
#else
#define VUE
#endif
#include "dxt.h"
static void packTex(bikes::Tex& t){dxt::pack(t);}
#include "grade.h"
#include "hd.h"
#include "mood.h"
static void crisp(int count){ // textures du decor : filtrage maximal
 static vector<GLuint> seenT;static auto at=proc<void(APIENTRY*)(GLenum)>("glActiveTexture");GLint t=0,ac=0;glGetIntegerv(0x84E0,&ac);if(at&&ac!=0x84C0)at(0x84C0);struct Back{GLint a;~Back(){if(at&&a!=0x84C0)at(a);}} back{ac};glGetIntegerv(GL_TEXTURE_BINDING_2D,&t);{static int z=0;if(!t&&z++<2)note("decor sans texture, unite "+to_string(ac-0x84C0));}if(t)hd::look(GLuint(t));if(!t||find(seenT.begin(),seenT.end(),GLuint(t))!=seenT.end())return;seenT.push_back(t);GLint w=0,h=0,f=0;glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&w);glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_HEIGHT,&h);glGetTexLevelParameteriv(GL_TEXTURE_2D,0,0x1003,&f);GLfloat an=0;glGetTexParameterfv(GL_TEXTURE_2D,0x84FE,&an);
 glTexParameterf(GL_TEXTURE_2D,0x84FE,16);glTexParameterf(GL_TEXTURE_2D,0x8501,-.6f);if(seenT.size()<20)note("texture du decor n"+to_string(count)+" : "+to_string(w)+"x"+to_string(h)+" format "+to_string(f)+" filtre "+to_string(int(an)));}
static void fire(){int w=(armed?1:0)|(ground==1?2:0);if(!w)return;trace(w,"FIRE");{
#ifdef TOUR
 tour::Own own_;
#endif
 display(w);}if(!sceneFbo)grade::patches();if(armed)stage=4;armed=false;if(ground==1)ground=2;}
// Releve de la moto affichee par le jeu (un passage toutes les quelques secondes)
static bikes::Marks relay;static vector<GLuint> relayTex;static set<pair<int,GLuint>> still;static atomic<size_t> bikeSign{0}; // empreinte des pieces immobiles de la moto du jeu (0 : pas sure)
static void signature(){ // seules les pieces qui n'ont pas bouge d'un cheveu entre deux releves comptent : le pilote respire toujours un peu
 struct P1{int n;GLuint t;float m[12];bool operator<(const P1& o)const{int c=n-o.n;if(c)return c<0;if(t!=o.t)return t<o.t;return memcmp(m,o.m,48)<0;}bool operator==(const P1& o)const{if(n!=o.n||t!=o.t)return false;for(int i=0;i<12;i++)if(fabsf(m[i]-o.m[i])>2e-6f)return false;return true;}};
 static vector<P1> last;static size_t before=0;vector<P1> now;if(!framed||relay.size()!=relayTex.size()){last.clear();before=0;still.clear();return;}
 for(size_t i=0;i<relay.size();i++){P1 q;q.n=relay[i].first;q.t=relayTex[i];for(int j=0;j<12;j++)q.m[j]=relay[i].second[j];if(fabsf(q.m[9])<.45f&&fabsf(q.m[11])<1.3f)now.push_back(q);}
 size_t h=0;int n=0;vector<pair<int,GLuint>> k;for(auto& a:now)for(auto& b:last)if(a==b){k.push_back({a.n,a.t});break;}
 sort(k.begin(),k.end());k.erase(unique(k.begin(),k.end()),k.end());for(auto& a:k){h=h*1000003+size_t(a.first)*7919+a.second;n++;}last.swap(now);still.clear();if(n<4){before=0;return;}still.insert(k.begin(),k.end());if(h==before)bikeSign=h;before=h;}
static bool watching=false;static unsigned long long lastWatch=0;static size_t lastSum=0;static void (*learned)(const string&)=nullptr;static void (*calm)()=nullptr;
static void watch(int count){
 if(count<180)return;GLint pr=0;glGetIntegerv(0x8B8D,&pr);if(!pr)return;float a[16];glGetFloatv(GL_PROJECTION_MATRIX,a);if(!same(a,P))return;glGetFloatv(GL_MODELVIEW_MATRIX,a);
 bikes::X m;for(int i=0;i<3;i++){for(int j=0;j<3;j++)m[i*3+j]=a[j*4+i];m[9+i]=a[12+i];}static bikes::X iv;if(relay.empty()){bikes::X v;for(int i=0;i<3;i++){for(int j=0;j<3;j++)v[i*3+j]=M[j*4+i];v[9+i]=M[12+i];}iv=bikes::inv(v);}if(relay.size()<1500){relay.push_back({count,bikes::mul(iv,m)});GLint t=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&t);relayTex.push_back(GLuint(t));} // repere du garage
}
static void study(){ // fin d'image : comparer en arriere-plan
 watching=false;signature();relayTex.clear();static atomic<bool> busyStudy{false};if(relay.size()<4||busyStudy){relay.clear();return;}
 size_t s=0,n=0;for(auto& r:relay)s+=size_t(r.first)*r.first;{lock_guard<mutex> l(bikes::geoLock);n=bikes::idents.size();}s=s*131+n;if(s==lastSum){relay.clear();return;}lastSum=s;busyStudy=true;
 jobs::Worker([m=move(relay)]()mutable{try{string id=bikes::learn(m);if(!id.empty()){bikes::saveGeo(home/"geometrie.txt");note("geometrie relevee : "+id);if(learned)learned(id);}}catch(...){}busyStudy=false;}).detach();relay.clear();
}
static bool draw(int count){
 LENT("dessin");
 trace(count,"d");
 if(off||busy||riding)return false;
 if(!grade::done&&grade::mode){busy=true;grade::watch(count);busy=false;}
 if(watching&&slot<0&&(armed||stage==4)){busy=true;watch(count);busy=false;}
 if(armed||(stage==4&&ground<2&&slot<0)){
  busy=true;GLint fb=0;if(inMap()){if(known(count))crisp(count);if(count==FLOOR){floorAt=frames;if(!ground)ground=1;}else if(armed&&known(count)&&hits<4&&find(kinds,kinds+hits,count)==kinds+hits)kinds[hits++]=count;if(ground==1&&count!=FLOOR&&stage==4)fire();}
  else{glGetIntegerv(0x8CA6,&fb);if(fb==sceneFbo)fire();else if(stage==4&&!armed&&!ground&&!lateDone&&frames-floorAt>1){lateDone=true;if(auto bind=proc<BindF>("glBindFramebuffer")){GLint rd=0;glGetIntegerv(0x8CAA,&rd);bind(0x8D40,sceneFbo);display(4);bind(0x8CA9,fb);bind(0x8CA8,rd);}}}
  busy=false;return false;}
 if(stage==4)return false;
 if(stage<3&&!known(count))return false;
 busy=true;bool skip=false;
 float p[16],m[16];
 if(stage<3){
  glGetFloatv(GL_PROJECTION_MATRIX,p);
  if(fabsf(p[11]-1)<.001f&&p[0]>.1f){
   glGetFloatv(GL_MODELVIEW_MATRIX,m);GLint pr=0;glGetIntegerv(0x8B8D,&pr);
   if(!pr&&!glIsEnabled(GL_BLEND)){
    if(!hits||!same(p,P)||!same(m,M)){copy(p,p+16,P);copy(m,m+16,M);hits=0;}
    if(find(kinds,kinds+hits,count)==kinds+hits)kinds[hits++]=count;
    if(hits>=(seen&&frames-lastSeen<90?2:4)){
     GLint v[4];glGetIntegerv(GL_VIEWPORT,v);
     if(v[2]<500||v[3]<300){hits=0;busy=false;return false;} // rendu des reflets, pas la vue du joueur
     copy(v,v+4,vp);sceneFbo=0;glGetIntegerv(0x8CA6,&sceneFbo);lastSeen=frames;journal();if(slot<0)framed=inFrame();
     init();if(!seen++)note("garage detecte, "+to_string(vp[2])+"x"+to_string(vp[3])+", tampon "+to_string(sceneFbo));
     if(slot<0){armed=true;ground=find(kinds,kinds+hits,FLOOR)!=kinds+hits;}
     else{
      float yaw=(angle%12)*.523598776f,el=angle<12?.075f:angle<16?.67f:-.27f;
      if(angle>=12)yaw=(angle-12)*1.57079633f;
      camera(yaw,el,2.95f);projection(Q);rotated=true;stage=3;
     }
    }
   }
  }
 }else{ // capture : camera tournee jusqu'a la fin de la scene, puis lecture
  glGetFloatv(GL_PROJECTION_MATRIX,p);
  if(same(p,P))projection(Q);
  else if(!same(p,Q)){rotated=false;stage=4;collect();}
  if(stage==3){
   glGetFloatv(GL_MODELVIEW_MATRIX,m);GLint pr=0;glGetIntegerv(0x8B8D,&pr);
   if(same(m,M))skip=pr!=0; // corps du pilote : objet dynamique dans le repere du decor
   else{float a[3]={m[12]-M[12],m[13]-M[13],m[14]-M[14]};skip=fabsf(a[0]*M[0]+a[1]*M[1]+a[2]*M[2])>.42f;if(count>=180&&!still.empty()){GLint t=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&t);skip|=!still.count({count,GLuint(t)});}}
  }
 }
 busy=false;return skip;
}
#include "dress.h"
#include "replica.h"
static bool riderMoved(float* x,float* z){auto& r=rack;if(!r.on||!r.has)return false;if(x)*x=r.px+r.d[0];if(z)*z=r.pz+r.d[1];return true;}
static void hookExtensions();
static void pace(){ // images par seconde, dans le menu et en piste, et part du garage : quelques lignes dans garage.log
 static double t0=0;static int n=0,said[2]={};static int mode=-1;int m=riding?1:frames-lastSeen<3?0:-1;double t=GetTickCount64()/1000.;if(m!=mode||m<0){mode=m;t0=t;n=0;spentCpu=0;return;}n++;if(t-t0<20)return;if(said[m]++<12){char q[120];snprintf(q,120,"%s : %.0f images par seconde, garage %.2f ms par image",m?"en piste":"menu",n/(t-t0),spentCpu/max(1,n));note(q);}t0=t;n=0;spentCpu=0;}
static void present(){
 if(off||busy||!wglGetCurrentContext())return;
 busy=true;frames++;
 pace();Cost cost_;
 hookExtensions();
 if(riding&&slot<0){dressFrame();replica::end();stage=0;hits=0;ground=0;lateDone=false;hit=rotated=armed=false;busy=false;return;}
 if(stage==3){collect();if(rotated)projection(P);}
 if(slot>=0){
  if(hit&&++angle==20)save();
  else if(!hit&&++waitFrames>240)finish(-1);
 }
 if(seen&&stage<3&&frames-lastSeen==1){static int k=0;if(k++<40)note("decor non reconnu, objets "+to_string(hits)+(riding?" (en piste)":""));}
   {static float le[3]={};static double since=0;float e[3];if(seen&&!riding&&frames-lastSeen<2){eyeAt(e);if(hypotf(hypotf(e[0]-le[0],e[1]-le[1]),e[2]-le[2])>.05f){copy(e,e+3,le);since=GetTickCount64()/1000.;}static double next=0;double t=GetTickCount64()/1000.;if(calm&&slot<0&&t-since>4&&t>next){next=t+3;calm();}}}
   if(watching)study();else if(seen&&!riding&&slot<0&&frames-lastWatch>150){lastWatch=frames;watching=true;}
 dressFrame();replica::end();grade::last();grade::frame();
#ifdef TOUR
 tour::next();
#endif
 stage=0;hits=0;ground=0;lateDone=false;hit=rotated=armed=false;busy=false;
}
typedef void(APIENTRY*DE)(GLenum,GLsizei,GLenum,const void*);
typedef void(APIENTRY*DR)(GLenum,GLuint,GLuint,GLsizei,GLenum,const void*);
typedef void(APIENTRY*DB)(GLenum,GLsizei,GLenum,const void*,GLint);
typedef void(APIENTRY*DRB)(GLenum,GLuint,GLuint,GLsizei,GLenum,const void*,GLint);
typedef void(APIENTRY*DA)(GLenum,GLint,GLsizei);
static DE oE;static DR oR,oRX;static DB oB;static DRB oRB;static DA oA;static BOOL(WINAPI*oS)(HDC);
// Une erreur chez nous ne doit jamais fermer le jeu : on la note, et au bout de quelques-unes le garage s'efface
static void oops(const char* w,const char* why){static int n=0;busy=false;if(n<20)note(string("ERREUR ")+w+" : "+why);if(++n>=6&&!off){off=true;note("trop d'erreurs : le garage se met en pause jusqu'au prochain lancement");}}
template<class F>static bool guard_(const char* w,F f){try{return f();}catch(bikes::Err& e){oops(w,e.what);}catch(std::exception& e){oops(w,e.what());}catch(...){oops(w,"inconnue");}return false;}
// En piste, ou des que le decor n'est plus a l'ecran : le dessin du jeu passe directement, sans aucune verification
static bool away(int n){return riding||off||(seen&&frames-lastSeen>3&&slot<0&&!known(n));}
static bool draw_(int n){return guard_("dessin",[&]{return draw(n);});}static bool dress_(int n){return guard_("tenue",[&]{return dressDraw(n);});}
template<class F>static void before_(int n,F f){guard_("replique",[&]{replica::before(n,f);return true;});}
static void (*after)()=nullptr;static void present_(){guard_("image",[]{present();if(after)after();return true;});}
static void APIENTRY hE(GLenum a,GLsizei n,GLenum t,const void*p){if(away(n)){oE(a,n,t,p);return;}if(draw_(n))return;if(!busy){busy=true;before_(n,[&]{oE(a,n,t,p);});busy=false;}bool q=dress_(n);{bool w_=mood::here(n);VUE mood::run(w_,[&]{oE(a,n,t,p);});}if(q)dressBack();}
static void APIENTRY hR(GLenum a,GLuint s,GLuint e,GLsizei n,GLenum t,const void*p){if(away(n)){oR(a,s,e,n,t,p);return;}if(draw_(n))return;if(!busy){busy=true;before_(n,[&]{oR(a,s,e,n,t,p);});busy=false;}bool q=dress_(n);{bool w_=mood::here(n);VUE mood::run(w_,[&]{oR(a,s,e,n,t,p);});}if(q)dressBack();}
static void APIENTRY hRX(GLenum a,GLuint s,GLuint e,GLsizei n,GLenum t,const void*p){if(away(n)){oRX(a,s,e,n,t,p);return;}if(draw_(n))return;if(!busy){busy=true;before_(n,[&]{oRX(a,s,e,n,t,p);});busy=false;}bool q=dress_(n);{bool w_=mood::here(n);VUE mood::run(w_,[&]{oRX(a,s,e,n,t,p);});}if(q)dressBack();}
static void APIENTRY hB(GLenum a,GLsizei n,GLenum t,const void*p,GLint b){if(away(n)){oB(a,n,t,p,b);return;}if(draw_(n))return;if(!busy){busy=true;before_(n,[&]{oB(a,n,t,p,b);});busy=false;}bool q=dress_(n);{bool w_=mood::here(n);VUE mood::run(w_,[&]{oB(a,n,t,p,b);});}if(q)dressBack();}
static void APIENTRY hRB(GLenum a,GLuint s,GLuint e,GLsizei n,GLenum t,const void*p,GLint b){if(away(n)){oRB(a,s,e,n,t,p,b);return;}if(draw_(n))return;if(!busy){busy=true;before_(n,[&]{oRB(a,s,e,n,t,p,b);});busy=false;}bool q=dress_(n);{bool w_=mood::here(n);VUE mood::run(w_,[&]{oRB(a,s,e,n,t,p,b);});}if(q)dressBack();}
static void APIENTRY hA(GLenum a,GLint f,GLsizei n){if(riding||off||(seen&&frames-lastSeen>3&&slot<0)){oA(a,f,n);return;}if(draw_(-n))return;if(grade::post(n,[&]{oA(a,f,n);}))return;bool q=dress_(n);{VUE oA(a,f,n);}if(q)dressBack();}
static BindF oF,oFX;
static void weather(){ // la pluie se dessine par-dessus la vue de dehors, quand toute la scene est faite
 static unsigned long long at=0;if(at==frames||!mood::wet())return;at=frames;
#ifdef TOUR
 tour::Own own_;
#endif
 display(8);}
static void leaving1(GLenum t,GLuint f){if(!off&&!busy&&!riding&&slot<0&&t!=0x8CA8&&sceneFbo&&GLint(f)!=sceneFbo&&stage==4&&ground==2&&!armed){GLint b=0;glGetIntegerv(0x8CA6,&b);if(b==sceneFbo){busy=true;weather();busy=false;}}struct Last{GLenum t;GLuint f;~Last(){if(!off&&!busy&&!riding&&slot<0&&t!=0x8CA8&&sceneFbo&&GLint(f)!=sceneFbo&&stage==4&&!grade::done&&grade::mode&&frames>=grade::due){busy=true;GLint b=0;glGetIntegerv(0x8CA6,&b);if(b==sceneFbo)grade::patches();busy=false;}}} last_{t,f};if(!off&&!busy&&!riding&&slot<0&&t!=0x8CA8&&GLint(f)!=sceneFbo&&(armed||ground==1)){busy=true;GLint b=0;glGetIntegerv(0x8CA6,&b);if(b==sceneFbo)fire();busy=false;}}
static void leaving(GLenum t,GLuint f){if(riding||off||(seen&&frames-lastSeen>3))return;guard_("fin de scene",[&]{leaving1(t,f);return true;});}
static void APIENTRY hF(GLenum t,GLuint f){leaving(t,f);oF(t,f);}
static void APIENTRY hFX(GLenum t,GLuint f){leaving(t,f);oFX(t,f);}
static BOOL WINAPI hS(HDC dc){present_();return oS(dc);}
template<class F>static bool hook(void* target,F detour,F* orig,const char* what){
 if(!target||(uintptr_t)target<=3||(intptr_t)target==-1)return false;
 auto e=MH_CreateHook(target,(void*)detour,(void**)orig);
 if(e==MH_OK)e=MH_EnableHook(target);
 if(e!=MH_OK&&e!=MH_ERROR_ALREADY_CREATED)note(string(what)+" : "+MH_StatusToString(e));
 return e==MH_OK;
}
static void hookExtensions(){
 static bool done=false;if(done)return;done=true;
 hook(proc<void*>("glBindFramebuffer"),hF,&oF,"glBindFramebuffer");{auto x=proc<void*>("glBindFramebufferEXT");if(x&&x!=proc<void*>("glBindFramebuffer"))hook(x,hFX,&oFX,"glBindFramebufferEXT");}
 hook(proc<void*>("glDrawRangeElements"),hR,&oR,"glDrawRangeElements");
 hook(proc<void*>("glDrawRangeElementsEXT"),hRX,&oRX,"glDrawRangeElementsEXT");
 hook(proc<void*>("glDrawElementsBaseVertex"),hB,&oB,"glDrawElementsBaseVertex");
 hook(proc<void*>("glDrawRangeElementsBaseVertex"),hRB,&oRB,"glDrawRangeElementsBaseVertex");
}
static void install(const fs::path& d){
 home=d;off=false;if(installed)return;
 {ofstream(home/"garage.log")<<"MXRP Garage 7.0\n";}
 if(GetModuleHandleW(L"Garage360.addon64")){note("ancien module ReShade Garage360 present : a retirer");return;}
 HMODULE self;GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN|GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,(LPCWSTR)&install,&self);
 auto gl=GetModuleHandleW(L"opengl32.dll");auto gdi=GetModuleHandleW(L"gdi32.dll");
 if(!gl||!gdi||MH_Initialize()!=MH_OK){note("initialisation impossible");return;}
 bool a=hook((void*)GetProcAddress(gl,"glDrawElements"),hE,&oE,"glDrawElements");
 hook((void*)GetProcAddress(gl,"glDrawArrays"),hA,&oA,"glDrawArrays");
 bool b=hook((void*)GetProcAddress(gdi,"SwapBuffers"),hS,&oS,"SwapBuffers");
 installed=a&&b;note(installed?"pret":"echec des crochets OpenGL");
}
}
