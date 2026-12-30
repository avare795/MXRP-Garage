// Prises de vue rapprochees (version d'essai seulement) : la scene du jeu est redessinee depuis une autre place, puis enregistree.
#ifndef WAIT_S
#define WAIT_S 25
#endif
#ifndef HOLD
#define HOLD 40
#endif
namespace tour{
struct View{string name;char kind;float e[3],t[3],fov,pad=.5f;bool done=false;};static vector<View> views;static int cur=-1,held=0;static float Pt[16];static bool ready=false,loaded=false,copied=false;static int who=-1;static vector<unsigned char> px;
static void aim(){auto& v=views[size_t(cur)];float e[3],t[3];copy(v.e,v.e+3,e);copy(v.t,v.t+3,t);
 if(v.kind=='r'){auto a=people::bikeAt({e[0],e[1],e[2]}),b=people::bikeAt({t[0],t[1],t[2]});e[0]=a.x;e[1]=a.y;e[2]=a.z;t[0]=b.x;t[1]=b.y;t[2]=b.z;}
 if(v.kind=='w'&&who>=0){auto& p=people::crew[who];float c=cosf(p.yaw),n=sinf(p.yaw);for(float* q:{e,t}){float x=q[0],z=q[2];q[0]=p.x+c*x+n*z;q[2]=p.z-n*x+c*z;}}
 float f[3]={t[0]-e[0],t[1]-e[1],t[2]-e[2]};float l=sqrtf(f[0]*f[0]+f[1]*f[1]+f[2]*f[2]);for(float& q:f)q/=l;float h=max(.001f,hypotf(f[0],f[2]));float r[3]={f[2]/h,0,-f[0]/h},u[3]={f[1]*r[2]-f[2]*r[1],f[2]*r[0]-f[0]*r[2],f[0]*r[1]-f[1]*r[0]};
 float V[16]={r[0],u[0],f[0],0,r[1],u[1],f[1],0,r[2],u[2],f[2],0,0,0,0,1};for(int i=0;i<3;i++){float* q=i==0?r:i==1?u:f;V[12+i]=-(q[0]*e[0]+q[1]*e[1]+q[2]*e[2]);}
 float inv[16]={M[0],M[4],M[8],0,M[1],M[5],M[9],0,M[2],M[6],M[10],0,0,0,0,1};for(int i=0;i<3;i++)inv[12+i]=-(M[i*4]*M[12]+M[i*4+1]*M[13]+M[i*4+2]*M[14]);
 float K[16];copy(P,P+16,K);float n=1/tanf(v.fov*.00872665f),s=n/fabsf(P[5]);K[0]*=s;K[5]*=s;
 auto mul=[](const float*a,const float*b,float*o){float r_[16];for(int c=0;c<4;c++)for(int l_=0;l_<4;l_++){r_[c*4+l_]=0;for(int k=0;k<4;k++)r_[c*4+l_]+=a[k*4+l_]*b[c*4+k];}copy(r_,r_+16,o);};mul(K,V,Pt);mul(Pt,inv,Pt);}
// le jeu ne dessine pas les morceaux du decor hors de sa propre vue : attendre que sa camera voie la zone
static bool seenByGame(const View& v){float f[3]={v.t[0]-v.e[0],v.t[1]-v.e[1],v.t[2]-v.e[2]};float d=sqrtf(f[0]*f[0]+f[1]*f[1]+f[2]*f[2]),h=max(.01f,hypotf(f[0],f[2])),hy=d*tanf(v.fov*.00872665f)*v.pad,hx=hy*1.5f;float r[3]={f[2]/h,0,-f[0]/h};
 for(int k=0;k<5;k++){float a=k==4?0:(k&1?1.f:-1.f)*hx,b=k==4?0:(k&2?1.f:-1.f)*hy;float p[4]={v.t[0]+r[0]*a,v.t[1]+b,v.t[2]+r[2]*a,1},e[4],c[4];for(int i=0;i<4;i++){e[i]=0;for(int j=0;j<4;j++)e[i]+=M[i+j*4]*p[j];}for(int i=0;i<4;i++){c[i]=0;for(int j=0;j<4;j++)c[i]+=P[i+j*4]*e[j];}if(c[3]<.2f||fabsf(c[0])>c[3]||fabsf(c[1])>c[3])return false;}return true;}
static bool on(){return cur>=0;}
struct Swap{bool k=false;Swap(){if(!on()||!ready||slot>=0||!(armed||stage==4||stage<3))return;float a[16];glGetFloatv(GL_PROJECTION_MATRIX,a);if(!same(a,P))return;k=true;projection(Pt);}~Swap(){if(k)projection(P);}};
struct Own{bool k=false;float s[16];Own(){if(on()&&ready){k=true;seeFrom=views[size_t(cur)].e;copy(P,P+16,s);copy(Pt,Pt+16,P);}}~Own(){if(k){copy(s,s+16,P);seeFrom=nullptr;}}};
#ifdef FILM
#ifndef FILM_WAIT
#define FILM_WAIT 120
#endif
static int shots=0;static bool extra=false;static void next(){ // film : une image tous les 1/30 s de scene, camera fixe qui suit la moto
 if(!loaded){loaded=true;fs::create_directories(home/"Captures");views.resize(1);views[0].kind='k';views[0].fov=52;}
 ready=false;cur=-1;auto& r=people::ride;auto& v=views[0];static int fr=0,after=0,on_=0;if(!people::filmOn){if(!people::ready(1)||!people::ready(2)||++fr<FILM_WAIT)return;people::filmOn=true;}
 static int rides=0,was=0;if(r.st==people::R_WAIT&&was&&!after){after=1;rides++;}was=r.st;if(r.st==people::R_WAIT&&rides==0){r.on=true;r.now=true;r.dur=1;r.next=0;}else r.next=99;
 bool out=(r.st==people::R_SIDE&&r.t>.05f)||r.st==people::R_OFF||r.st==people::R_MOUNT||(r.st==people::R_OUT&&r.s<11.5f),in=(r.st==people::R_IN&&r.x>-12.4f)||r.st==people::R_DOWN||r.st==people::R_BACK||(after&&after++<70);
 if(!out&&!in){people::filmDt=r.st==people::R_LAPS||r.st==people::R_OUT||r.st==people::R_IN?.05f:.1f;if(after>=70){static bool q=false;static const void* old=nullptr;if(!q&&!old&&people::more){old=people::stand[1].skin.get();if(people::more()){extra=true;return;}old=(void*)1;}if(!q&&old&&old!=(void*)1){static int wt=0;if(people::stand[1].skin.get()==old||!people::ready(1)){wt=0;return;}if(++wt<200)return;wt=0;old=nullptr;after=0;rides=0;was=0;return;}if(!q){q=true;note("film fini "+to_string(shots));if(HWND w=WindowFromDC(wglGetCurrentDC()))PostMessageW(GetAncestor(w,GA_ROOT),WM_CLOSE,0,0);}}return;}
 people::filmDt=1/30.f;{static int odd=0;if(extra&&(++odd&1))return;}float bx=-3.f*r.bay;static float tx=0,tz=0,ty=0;static int mode=0;const int m=(out?1:2)+(r.st==people::R_SIDE||r.st==people::R_OFF||r.st==people::R_MOUNT||(r.st==people::R_OUT&&r.s<.5f)||(r.st==people::R_BACK&&r.t>people::BACK_T-1.2f)||after?4:0);(void)on_;v.e[0]=2.4f;v.e[1]=1.45f;v.e[2]=-3.0f;const bool near_=r.st==people::R_SIDE||r.st==people::R_OFF||r.st==people::R_MOUNT||(r.st==people::R_OUT&&r.s<.5f)||(r.st==people::R_BACK&&r.t>people::BACK_T-1.2f)||after;if(near_){v.e[0]=bx+2.45f;v.e[1]=1.30f;v.e[2]=1.25f;}for(int i=0;i<people::crewCount;i++){auto& p=people::crew[i];if(p.placed)p.hide=i!=r.who&&!after&&hypotf(p.x-v.e[0],p.z-v.e[2])<(near_?2.3f:4.2f);}float gx=r.x,gz=r.z;if(after){gx=bx;gz=0;}if(m!=mode){mode=m;tx=gx;tz=gz;}{const float lag=people::skipF>1?.8f:.12f;tx+=(gx-tx)*lag;tz+=(gz-tz)*lag;}{float dx=v.e[0]-tx,dz=tz-v.e[2],di=hypotf(dx,dz),an=min(atan2f(dz,dx),.21f);v.fov=clamp(2*atanf(1.32f/di)*57.3f,15.f,33.f);v.t[0]=v.e[0]-cosf(an)*di;v.t[2]=v.e[2]+sinf(an)*di;v.t[1]=.86f;}if(near_){v.t[0]=tx;v.t[1]=.80f;v.t[2]=tz+.05f;v.fov=46;}(void)ty;(void)on_;cur=0;held=99;aim();ready=true;char q[20];snprintf(q,20,"f%04d",shots);v.name=q;v.done=false;}
#else
static void next(){ // fin d'image
 if(!loaded){loaded=true;ifstream f(home/"vues.txt");string l;while(getline(f,l)){istringstream i(l);View v;string k;if(i>>v.name>>k>>v.e[0]>>v.e[1]>>v.e[2]>>v.t[0]>>v.t[1]>>v.t[2]>>v.fov){v.kind=k[0];i>>v.pad;if(!i)v.pad=.5f;views.push_back(v);}}fs::create_directories(home/"Captures");note("vues : "+to_string(views.size()));}
 static double born=0;double now=GetTickCount64()/1000.;if(!seen||frames-lastSeen>2){ready=false;return;}if(!born)born=now;if(now-born<WAIT_S)return;auto& r=people::ride;static int was=-1;bool left=false;for(auto& v:views)left|=!v.done&&v.kind!='g'&&v.kind!='f'||v.name=="dehors"&&!v.done;if(left&&was<0){was=r.doorMode;r.doorMode=1;}if(!left&&was>=0){r.doorMode=was;was=-1;}
 auto air=[](const View& v){return v.name.find("soir")!=string::npos?2:v.name.find("nuit")!=string::npos?3:v.name.find("pluie")!=string::npos?4:1;};for(auto& v:views)if(!v.done){mood::force=air(v);break;}
 auto ok=[&](View& v){if(mood::now!=air(v)||(mood::now>1&&mood::k<1))return false;switch(v.kind){case 'n':return people::mud[1].d>0&&people::ride.st==0&&people::mud[1].n==0;case 'k':return people::mud[1].d>0&&people::ride.st==0&&people::mud[1].n>=4;case 'g':return copied&&seenByGame(v);case 'f':return seenByGame(v);case 'r':return r.st==people::R_OUT&&r.s>1.6f&&r.s<14;case 'b':return r.st==people::R_IN&&r.x>-11.3f&&r.x<-9.3f;case 'w':{who=-1;for(int i=0;i<people::crewCount;i++){auto& p=people::crew[i];if(p.placed&&people::working(p)&&p.cur.bay&&p.jt>1.5f)who=i;}return who>=0;}}return true;};
 if(cur>=0){auto& v=views[size_t(cur)];int w=who;bool k=ok(v);if(v.kind=='w')who=w>=0?w:who;if(!k&&v.kind!='w'){cur=-1;ready=false;}else{aim();ready=true;held++;return;}}
#ifdef FERME
 {bool all=!views.empty();for(auto& v:views)all&=v.done;static int n=0;if(all&&++n==60)if(HWND w=WindowFromDC(wglGetCurrentDC()))PostMessageW(GetAncestor(w,GA_ROOT),WM_CLOSE,0,0);}
#endif
 for(size_t i=0;i<views.size();i++)if(!views[i].done&&ok(views[i])){cur=int(i);held=0;aim();ready=true;break;}
 if(r.st==people::R_WAIT)for(auto& v:views)if(!v.done&&(v.kind=='r'||v.kind=='b'||(people::mud[1].d<=0&&(v.kind=='n'||v.kind=='k')))){r.on=true;r.now=true;r.dur=12;}}
#endif
static void shot(int W,int H){ // l'image corrigee est redessinee dans une image a part, puis relue
#ifdef FILM
 if(W>1280){H=H*1280/W;W=1280;}
#endif
 if(!on()||!ready||held<HOLD)return;auto bind=proc<BindF>("glBindFramebuffer");static auto gen=proc<GenF>("glGenFramebuffers");static auto att=proc<void(APIENTRY*)(GLenum,GLenum,GLenum,GLuint,GLint)>("glFramebufferTexture2D");static GLuint f=0,t=0;static int w=0,h=0;if(!bind||!gen||!att)return;GLint d=0,rd=0,k=0,rb=0,db=0;glGetIntegerv(0x8CA6,&d);glGetIntegerv(0x8CAA,&rd);glGetIntegerv(GL_TEXTURE_BINDING_2D,&k);
 if(!f)gen(1,&f);if(!t||w!=W||h!=H){if(!t)glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);glTexImage2D(GL_TEXTURE_2D,0,0x8058,W,H,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);glTexParameteri(GL_TEXTURE_2D,0x2801,GL_LINEAR);w=W;h=H;glBindTexture(GL_TEXTURE_2D,GLuint(k));}
 (void)rb;(void)db;bind(0x8D40,f);att(0x8D40,0x8CE0,GL_TEXTURE_2D,t,0);glDrawBuffer(0x8CE0);glReadBuffer(0x8CE0);glViewport(0,0,W,H);
 glBegin(GL_TRIANGLE_STRIP);glVertex2f(-1,-1);glVertex2f(1,-1);glVertex2f(-1,1);glVertex2f(1,1);glEnd();
 px.resize(size_t(W)*H*3);GLint vp_[4];(void)vp_;glReadPixels(0,0,W,H,GL_RGB,GL_UNSIGNED_BYTE,px.data());bind(0x8CA9,GLuint(d));bind(0x8CA8,GLuint(rd));if(!d)glDrawBuffer(GL_BACK);
 auto& v=views[size_t(cur)];{ofstream o(home/"Captures"/(v.name+".ppm"),ios::binary);o<<"P6 "<<W<<" "<<H<<" 255\n";for(int y=H-1;y>=0;y--)o.write((const char*)&px[size_t(y)*W*3],W*3);}v.done=true;cur=-1;ready=false;
#ifdef FILM
 shots++;
#else
 note("vue "+v.name);
#endif
 }
}
