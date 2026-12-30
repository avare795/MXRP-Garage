// Heure du jour et meteo. La lumiere de chaque ambiance est calculee d'avance (moods.dat) : pour chaque partie du decor,
// une petite image dit de combien multiplier le decor de plein jour ; la vue dehors, elle, est remplacee.
static void crisp(int count);static bool inMap();
namespace mood{using bikes::u8;
enum{AUTO,JOUR,SOIR,NUIT,PLUIE};static int want=AUTO;static const char* CODE[]={"","","soir","nuit","pluie"};
struct Img{int m;string name;uint64_t at;uint32_t n;shared_ptr<bikes::Tex> px;GLuint tex=0;};static vector<Img> all;static bool have=false;static fs::path file;static mutex mx_;
static int next_=JOUR,loading=0;static atomic<int> got{0};static void* owner=nullptr;
static void open(const fs::path& p){file=p;ifstream f(p,ios::binary);char m[4]={};if(!f.read(m,4)||memcmp(m,"MXMO",4))return;int n=0;f.read((char*)&n,4);if(n<1||n>200)return;for(int i=0;i<n;i++){Img g;char nm[24]={};f.read((char*)&g.m,4);f.read(nm,24);g.name=nm;f.read((char*)&g.at,8);f.read((char*)&g.n,4);all.push_back(g);}have=bool(f);if(!have)all.clear();note("ambiances : "+to_string(all.size())+" images");}
static int clockMood(){ // lever et coucher du soleil, heure legale en Europe de l'ouest
 SYSTEMTIME t;GetLocalTime(&t);static const float up[12]={8.6f,8.0f,7.1f,7.1f,6.3f,5.9f,6.1f,6.7f,7.4f,8.0f,7.5f,8.4f},dn[12]={17.3f,18.0f,18.8f,20.4f,21.1f,21.6f,21.6f,20.9f,19.9f,19.0f,17.3f,16.9f};
 int a=clamp(int(t.wMonth)-1,0,11);float h=t.wHour+t.wMinute/60.f,u=up[a],d=dn[a];if(h>u-.4f&&h<u+.6f)return SOIR;if(h>d-1.1f&&h<d+.35f)return SOIR;return h>=u+.6f&&h<=d-1.1f?JOUR:NUIT;}
static int target(){
#ifdef MOOD
 return MOOD;
#endif
 static unsigned long long at=0;static int c=JOUR;if(force>=0)return force;if(want!=AUTO)return want;if(!at||frames>at){at=frames+600;c=clockMood();}return c;}
static void start(int m){next_=m;got=0;loading=0;for(auto& g:all)if(g.m==m)loading++;jobs::Worker([m]{static mutex one;lock_guard<mutex> o(one);try{ifstream f(file,ios::binary);vector<u8> b;for(size_t i=0;i<all.size();i++){auto& g=all[i];if(g.m!=m)continue;if(next_!=m)return;b.resize(g.n);f.seekg(streamoff(g.at));f.read((char*)b.data(),g.n);auto t=make_shared<bikes::Tex>();if(!f||!people::picture(b.data(),b.size(),nullptr,4096,false,*t)){note("ambiance illisible : "+g.name);got++;continue;}t->full=true;lock_guard<mutex> l(mx_);g.px=t;}}catch(...){note("ambiance : lecture impossible");}}).detach();}
static void tick(float dt){ // une fois par image, dans le contexte du jeu
 LENT("ambiance");
 if(!have)return;auto c=(void*)wglGetCurrentContext();if(owner!=c){owner=c;for(auto& g:all)g.tex=0;now=next_=JOUR;k=0;}int t=target();
 if(now!=t){if(k>0)k=max(0.f,k-dt/1.1f);if(k<=0){for(auto& g:all)if(g.m==now&&g.tex&&now!=next_){glDeleteTextures(1,&g.tex);g.tex=0;}
   if(t==JOUR){now=next_=JOUR;}else{if(next_!=t){static int patience=0;if(hd::on&&hd::known&&patience<900){bool busy_=false;int out=0;for(auto& i:hd::items){busy_|=i->st==1||i->st==2;out+=i->st>=3;}static int still=0;still=busy_||!out?0:still+1;if(still<60){patience++;return;}}patience=900;for(auto& g:all)if(g.tex&&g.m!=t){glDeleteTextures(1,&g.tex);g.tex=0;}start(t);}
    int sent=0;for(auto& g:all)if(g.m==t&&g.tex)sent++;if(sent+got>=loading&&loading){now=t;note("ambiance "+to_string(t)+" en place");}}}}
 else if(now!=JOUR&&k<1)k=min(1.f,k+dt/1.6f);
 for(auto& g:all){static unsigned long long last=0;if(frames<last+3)break;shared_ptr<bikes::Tex> p;{lock_guard<mutex> l(mx_);if(g.px)p.swap(g.px);}if(p)last=frames;if(p){if(g.m==next_&&!g.tex){if(g.name=="dehors")note("ambiance "+to_string(g.m)+" : envoi");g.tex=sendTexture(*p);GLint old=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&old);glBindTexture(GL_TEXTURE_2D,g.tex);glTexParameteri(GL_TEXTURE_2D,0x84FE,16);glBindTexture(GL_TEXTURE_2D,GLuint(old));}break;}}}
static float ease(){return k*k*(3-2*k);}
// Lumiere du jour qui entre par la porte vitree, et soleil rasant, pour les motos et l'equipe
static void feed(GLuint pr){struct L{GLint j,s,n;};static map<GLuint,L> at;static void* o=nullptr;if(o!=(void*)wglGetCurrentContext()){o=(void*)wglGetCurrentContext();at.clear();}auto i=at.find(pr);if(i==at.end()){auto ul=proc<GLint(APIENTRY*)(GLuint,const char*)>("glGetUniformLocation");i=at.emplace(pr,L{ul(pr,"jour"),ul(pr,"soleil"),ul(pr,"neon")}).first;}
 static const float J[5][3]={{.86f,.94f,1.05f},{.86f,.94f,1.05f},{.95f,.60f,.38f},{.030f,.034f,.045f},{.40f,.44f,.50f}},S[3]={1.7f,1.0f,.50f};float e=ease();
#ifdef E0
 e=0;
#endif
 auto u3=proc<void(APIENTRY*)(GLint,GLfloat,GLfloat,GLfloat)>("glUniform3f");float v[3];for(int q=0;q<3;q++)v[q]=J[1][q]+(J[now][q]-J[1][q])*e;u3(i->second.j,v[0],v[1],v[2]);static const float NE[5]={1,1,.86f,.80f,.95f};static auto u1=proc<void(APIENTRY*)(GLint,GLfloat)>("glUniform1f");u1(i->second.n,1+(NE[now]-1)*e);float s=now==SOIR?e:0;u3(i->second.s,S[0]*s,S[1]*s,S[2]*s);}
static bool here1(int count){ // morceau du decor ? reconnu a sa texture : marche meme quand la camera bouge
 if(off||busy||riding||slot>=0||count<3)return false;GLint v=0;glGetIntegerv(0x8B8D,&v);if(v)return false;
 if(frames-lastSeen>2)return false;if(seen&&(known(count)||now!=JOUR)){busy=true;if(inMap())crisp(count);busy=false;}
 if(!have||now==JOUR||k<=0)return false;static auto at=proc<void(APIENTRY*)(GLenum)>("glActiveTexture");GLint ac=0;glGetIntegerv(0x84E0,&ac);if(!at)return false;if(ac!=0x84C0)at(0x84C0);glGetIntegerv(GL_TEXTURE_BINDING_2D,&v);if(ac!=0x84C0)at(ac);auto i=hd::tex.find(GLuint(v));if(i==hd::tex.end()||!i->second.it)return false;
 GLint fb=0;glGetIntegerv(0x8CA6,&fb);GLboolean cm[4];glGetBooleanv(GL_COLOR_WRITEMASK,cm);return fb==sceneFbo&&cm[0]&&glIsEnabled(GL_DEPTH_TEST)&&!glIsEnabled(GL_BLEND);}
static bool here(int n){try{return here1(n);}catch(...){busy=false;return false;}}
template<class F>static void run(bool on,F f){ // dessin d'un morceau du decor
 f();if(!on)return;
 static auto at=proc<void(APIENTRY*)(GLenum)>("glActiveTexture");static auto bc=proc<void(APIENTRY*)(GLfloat,GLfloat,GLfloat,GLfloat)>("glBlendColor");static auto dbs=proc<void(APIENTRY*)(GLsizei,const GLenum*)>("glDrawBuffers");if(!at||!bc)return;
 GLint ac=0,t=0;glGetIntegerv(0x84E0,&ac);if(ac!=0x84C0)at(0x84C0);glGetIntegerv(GL_TEXTURE_BINDING_2D,&t);auto i=hd::tex.find(GLuint(t));if(i==hd::tex.end()||!i->second.it){if(ac!=0x84C0)at(ac);return;}const string& n=i->second.it->name;GLuint g=0;for(auto& a:all)if(a.m==now&&a.name==n)g=a.tex;if(!g){if(ac!=0x84C0)at(ac);return;}
 glPushAttrib(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_ENABLE_BIT|GL_TEXTURE_BIT);GLint db[8]={},nb=0;if(sceneFbo&&dbs){for(int q=0;q<8;q++){glGetIntegerv(0x8825+q,&db[q]);if(db[q])nb=q+1;}if(nb>1)glDrawBuffer(GLenum(db[0]?db[0]:0x8CE0));}
 glDepthMask(GL_FALSE);glDepthFunc(GL_LEQUAL);glEnable(GL_BLEND);glDisable(GL_ALPHA_TEST);glBindTexture(GL_TEXTURE_2D,g);
 if(n=="dehors"){bc(0,0,0,ease());glBlendFunc(0x8003,0x8004);f();}
 else{ // multiplie l'image par la texture d'ambiance, sans changer de chaine de calcul : la profondeur reste la meme au bit pres
  float c[4]={.5f,.5f,.5f,ease()};glDisable(GL_LIGHTING);glDisable(GL_FOG);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,0x8570);glTexEnvi(GL_TEXTURE_ENV,0x8571,0x8575);glTexEnvi(GL_TEXTURE_ENV,0x8580,0x1702);glTexEnvi(GL_TEXTURE_ENV,0x8581,0x8576);glTexEnvi(GL_TEXTURE_ENV,0x8582,0x8576);glTexEnvi(GL_TEXTURE_ENV,0x8590,GL_SRC_COLOR);glTexEnvi(GL_TEXTURE_ENV,0x8591,GL_SRC_COLOR);glTexEnvi(GL_TEXTURE_ENV,0x8592,GL_SRC_ALPHA);glTexEnvi(GL_TEXTURE_ENV,0x8573,1);glTexEnvi(GL_TEXTURE_ENV,0x8572,GL_REPLACE);glTexEnvi(GL_TEXTURE_ENV,0x8588,0x1702);glTexEnvfv(GL_TEXTURE_ENV,GL_TEXTURE_ENV_COLOR,c);glBlendFunc(GL_DST_COLOR,GL_SRC_COLOR);f();}
 glBindTexture(GL_TEXTURE_2D,GLuint(t));if(nb>1){GLenum q[8];for(int j=0;j<8;j++)q[j]=GLenum(db[j]);dbs(nb,q);}glPopAttrib();if(ac!=0x84C0)at(ac);}
// Pluie : filets devant la porte et sur le cote, eclats au sol
static bool wet(){return have&&now==PLUIE&&k>0;}
static void rain(float dt){static float T=0;T+=dt;float e[3];eyeAt(e);float a=ease();glDepthMask(GL_FALSE);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glBegin(GL_QUADS);
 auto fr=[](float v){return v-floorf(v);};for(int i=0;i<900;i++){float h1=fr(i*.61803f),h2=fr(i*.754877f+.13f),h3=fr(i*.569840f+.41f);bool west=i%4==0;float x=west?-11.4f-h1*h1*7:-15.f+h1*22,z=west?-9.f+h2*9:-6.25f-h2*h2*11,v=7.5f+h3*2,y=6.2f-fr(T*v/6.4f+h3*7+h1*3)*6.4f,l=.20f+.16f*h3,dx=e[0]-x,dz=e[2]-z,d=hypotf(dx,dz)+.01f,w=.0016f+.0004f*d,rx=dz/d*w,rz=-dx/d*w,s=.035f;if(y<-.02f)continue;
  glColor4f(.80f,.85f,.92f,0);glVertex3f(x-rx,y+l,z-rz);glVertex3f(x+rx,y+l,z+rz);glColor4f(.86f,.90f,.96f,.48f*a);glVertex3f(x+rx-s,max(-.02f,y),z+rz);glVertex3f(x-rx-s,max(-.02f,y),z-rz);}
 for(int i=0;i<260;i++){float q=T*2.6f+i*.377f,c=floorf(q),u=q-c,h1=fr(i*.61803f+c*.7237f),h2=fr(i*.754877f+c*.3171f);bool west=i%4==0;float x=west?-11.5f-h1*5:-14.f+h1*20,z=west?-8.f+h2*8:-6.3f-h2*h2*9,r=.015f+.055f*u,g=(1-u)*.42f*a,y=-.012f;const int N=8;for(int j=0;j<N;j++){float p0=j*6.28318f/N,p1=(j+1)*6.28318f/N,r2=r*.74f;glColor4f(.88f,.92f,.98f,g);glVertex3f(x+cosf(p0)*r,y,z+sinf(p0)*r);glVertex3f(x+cosf(p1)*r,y,z+sinf(p1)*r);glColor4f(.88f,.92f,.98f,0);glVertex3f(x+cosf(p1)*r2,y,z+sinf(p1)*r2);glVertex3f(x+cosf(p0)*r2,y,z+sinf(p0)*r2);}}
 glEnd();glDisable(GL_BLEND);glDepthMask(GL_TRUE);glColor4f(1,1,1,1);}
static void hear(){float e=ease();sfx::outside.rain=now==PLUIE?e:0;sfx::outside.night=now==NUIT?e:now==SOIR?.35f*e:0;sfx::outside.door=people::ride.door;}
}
