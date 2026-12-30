// Bruitages de l'atelier et son de la tele : melangeur stereo, chaque son est place dans le garage.
#include <mutex>
#include <map>
#include <deque>
#include <array>
#include <functional>
#include <cmath>
#include <algorithm>
#include <mmsystem.h>
extern "C" const unsigned char _binary_sons_bin_start[],_binary_sons_bin_end[];
namespace sfx{
static atomic<bool> on{true},tvOn{true},dead{false};static atomic<float> vol{.6f},volCrew{1},volTv{1},volAir{1};
struct Clip{const short* d=nullptr;int n=0;};static vector<pair<string,Clip>> bank;
struct Voice{const Clip* c;double at;float l,r,step;};static mutex m;static vector<Voice> voices;
static float ear[3]={},side[3]={1,0,0};static atomic<unsigned long long> alive{0};static bool started=false;
static void (*say)(const string&)=nullptr;
static uint32_t dice(){static uint32_t s=0x9e3779b9u^uint32_t(GetTickCount());s^=s<<13;s^=s>>17;s^=s<<5;return s;}
static float unit(){return (dice()&0xffff)/65536.f;}
static void place(float x,float y,float z,float g,float& l,float& r){float d[3]={x-ear[0],y-ear[1],z-ear[2]},q=sqrtf(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]),p=q>.05f?(d[0]*side[0]+d[1]*side[1]+d[2]*side[2])/q:0;g/=1+powf(q/1.9f,1.5f);p*=.78f;l=g*sqrtf(.5f*(1-p));r=g*sqrtf(.5f*(1+p));}
static void load(){auto p=_binary_sons_bin_start;int n;memcpy(&n,p,4);p+=4;for(int i=0;i<n;i++){string k((const char*)p,strnlen((const char*)p,16));int c;memcpy(&c,p+16,4);p+=20;bank.push_back({k,{(const short*)p,c}});p+=size_t(c)*2;if(p>_binary_sons_bin_end){bank.clear();return;}}}
// Un son a un endroit ; "pas" choisit au hasard parmi pas0, pas1...
static void emit(const char* k,float x,float y,float z,float g){
 if(!on||bank.empty()||GetTickCount64()-alive>400)return;static map<string,int> last;lock_guard<mutex> l(m);vector<int> c;size_t L=strlen(k);for(size_t i=0;i<bank.size();i++){auto& b=bank[i].first;if(b==k||(b.size()==L+1&&b.compare(0,L,k)==0&&isdigit((unsigned char)b[L])))c.push_back(int(i));}
 if(c.empty()||voices.size()>=22)return;int q=c[dice()%c.size()];if(c.size()>1&&last[k]==q)q=c[(find(c.begin(),c.end(),q)-c.begin()+1)%c.size()];last[k]=q;
 Voice v{&bank[size_t(q)].second,0,0,0,.95f+.10f*unit()};place(x,y,z,g*(.85f+.3f*unit()),v.l,v.r);if(v.l+v.r>.004f)voices.push_back(v);}
// Son de la video : le lecteur remplit cette reserve, le melangeur la vide
static mutex tm;static deque<array<float,2>> tape;static atomic<int> tapeRate{44100};
static size_t pushTape(const float* p,size_t n,int ch){lock_guard<mutex> l(tm);for(size_t i=0;i<n;i++)tape.push_back({p[i*ch],p[i*ch+(ch>1?1:0)]});return tape.size();}
static size_t tapeSize(){lock_guard<mutex> l(tm);return tape.size();}static void clearTape(){lock_guard<mutex> l(tm);tape.clear();}
struct Room{vector<float> b[6];int i[6]={};float d[4]={};Room(){int n[]={1557,1617,1491,1422,225,556};for(int k=0;k<6;k++)b[k].assign(size_t(n[k]),0);}
 float run(float x){float o=0;for(int k=0;k<4;k++){float& s=b[k][size_t(i[k])];d[k]=s*.62f+d[k]*.38f;o+=s;s=x+d[k]*.70f;if(++i[k]>=int(b[k].size()))i[k]=0;}for(int k=4;k<6;k++){float& s=b[k][size_t(i[k])];float y=s-o*.5f;s=o+s*.5f;o=y;if(++i[k]>=int(b[k].size()))i[k]=0;}return o;}};
// Moteur de la moto qui sort : explosions d'un monocylindre passees dans un echappement
struct Motor{atomic<bool> on{false};atomic<float> x{0},y{0},z{0},rpm{0};};static Motor motor;
struct Synth{double ph=0;float env=0,lvl=0,rp=1500,a1=0,a2=0,b1=0,b2=0,c1=0,l=0,r=0,n=0;uint32_t s=7;
 float run(float rpm,bool on){lvl+=((on?1.f:0.f)-lvl)*.00006f;if(lvl<.0005f)return 0;rp+=(rpm-rp)*.00009f;ph+=rp/120./44100.;if(ph>=1){ph-=1;s=s*1664525+1013904223;env=.85f+.30f*((s>>16&255)/255.f);}s=s*1664525+1013904223;float w=((s>>16&0xffff)/32768.f-1);n+=(w-n)*.35f;env*=.9962f-.0000004f*rp;float e=env*env*(.75f+.55f*n);
  auto bp=[](float x,float f,float q,float& u,float& v){float g=6.2831853f*f/44100;float h=x-u*q-v;u+=g*h;v+=g*u;return u;};float o=bp(e,95+rp*.006f,.35f,a1,a2)*1.0f+bp(e,310+rp*.02f,.55f,b1,b2)*.55f;c1+=(o-c1)*.30f;return c1*lvl*.55f;}};
// Chaine : un maillon apres l'autre se pose sur la couronne, amorti par la graisse et le patin en plastique ; la chaine garde
// la meme suite de maillons, comme une vraie, et le brin du bas ondule de temps en temps. Le pneu roule doucement dessous
struct Links{atomic<bool> on{false};atomic<float> x{0},y{0},z{0},v{0};};static Links links;
struct Rattle{static constexpr float SR_=44100.f;
 // resonance amortie : on la frappe, elle s'eteint toute seule
 struct Mode{float a=0,b=0,y1=0,y2=0,g=0;void set(float f,float ms,float gain){float r=expf(-6.9078f/(ms*.001f*SR_));a=2*r*cosf(6.2831853f*f/SR_);b=-r*r;g=gain*sinf(6.2831853f*f/SR_);}float run(float x){float y=x*g+a*y1+b*y2;y2=y1;y1=y;return y;}};
 Mode guide[3],link[4],tyre[2];float wear[114]={},tooth[50]={};bool ok=false,was=false;uint32_t d=4711;
 double pos=0,next=1,side=-1,wheel=0;float sg=0;float sp=0,lvl=0,l=0,r=0,push=0,pushTo=0,soft=0,pl=0,pg=0,lp=0,lp2=0,hp=0,n1=0,n2=0,n3=0,wob=0,wait=2;int left=0;float gap=0,size=0;
 float rnd(){d=d*1664525+1013904223;return (d>>16&0xffff)/65536.f;}
 void init(){ok=true;guide[0].set(390,20,.30f);guide[1].set(760,16,.42f);guide[2].set(1240,12,.50f); // patin en plastique et bras oscillant : le corps du son
  link[0].set(1870,13,.62f);link[1].set(2740,11,.60f);link[2].set(4150,8,.42f);link[3].set(5900,6,.22f); // maillon en acier plein de graisse : tres court
  tyre[0].set(120,30,.5f);tyre[1].set(235,22,.4f);
  for(auto& w:wear)w=.80f+.30f*rnd();for(int k=0;k<4;k++)wear[int(rnd()*113)]=1.22f;for(auto& t:tooth)t=.88f+.24f*rnd();}
 void tap(float g,float bright){pushTo+=g;pl=bright;}
 float run(float want,bool on){if(!ok)init();sp+=((on?want:0.f)-sp)*.00010f;lvl+=((on||sp>.004f?1.f:0.f)-lvl)*.0004f;if(lvl<.0005f)return 0;
  float a=min(1.f,sp/.34f);bool go=sp>.03f;if(go!=was&&on){was=go;left=go?3:2;gap=0;size=go?.55f:.38f;} // le brin se tend au depart, se detend a l'arret
  if(!on)was=false;
  pos+=sp/.0159/SR_;wheel+=sp/(6.2832f*.125f)/SR_;
  if(pos>=next){int k=int(next);float g=wear[k%114]*tooth[k%50];next=k+1+(rnd()-.5f)*.16f;if(next<=pos)next=pos+.5;tap(g*(.12f+.30f*a),.55f+.25f*rnd());side=k+.34+.10*rnd();sg=g*(.05f+.13f*a);}
  if(side>0&&pos>=side){side=-1;tap(sg,.95f);} // un maillon sur une dent, toujours dans le meme ordre
  if(left>0){gap-=1/SR_;if(gap<=0){tap(size*(.8f+.4f*rnd()),.9f);size*=.52f;gap=.035f+.045f*rnd();left--;}}
  else{wait-=a/SR_;if(wait<=0){wait=2.4f+4.5f*rnd();left=2+int(rnd()*3);gap=0;size=.20f+.16f*rnd();}} // le brin du bas ondule et retouche le patin
  push=pushTo;pushTo*=.9885f;soft+=(push-soft)*.07f; // contact amorti par la graisse : une poussee arrondie, pas un clic
  float w=rnd()*2-1;n1+=(w-n1)*.30f;n2+=(n1-n2)*.10f;n3+=(w-n3)*.018f;wob+=((.75f+.25f*sinf(float(wheel)*6.2832f))-wob)*.001f;
  float x=soft*(.05f+1.5f*(.55f*w+n1-n2)),o=0;for(auto& m:guide)o+=m.run(x);for(auto& m:link)o+=m.run(x*pl);
  o=o*wob+(n1-n2)*(.05f*a+.20f*min(1.f,soft))*wob; // glissement gras de la chaine sur le patin
  float t=n3*a*.22f;o+=(tyre[0].run(t)+tyre[1].run(t))*.55f; // le pneu a crampons qui roule sur le beton
  lp+=(o-lp)*.58f;lp2+=(lp-lp2)*.75f;hp+=(lp2-hp)*.018f;float y=(lp2-hp)*GAIN_*1.15f;y=y/(1+5.f*fabsf(y));return y*lvl;}
 static constexpr float GAIN_=.16f;};
// Dehors : pluie (souffle filtre et gouttes) ou grillons la nuit, entendus par la porte
struct Outside{atomic<float> rain{0},night{0},door{0};};static Outside outside;
struct Weather{uint32_t d=991;float r=0,g=0,o=0,a=0,b=0,c=0,lp=0,l=0,rr=0,sw=0,drop=0,dw=0,ph=0;double t=0;struct D{float e,w,p;};D q[10]={};
 float rnd(){d=d*1664525+1013904223;return (d>>16&0xffff)/65536.f;}
 float run(){r+=(outside.rain-r)*.00005f;g+=(outside.night-g)*.00005f;o+=(outside.door-o)*.00004f;if(r<.001f&&g<.001f)return 0;t+=1/44100.;float s=0;
  if(r>.001f){float n=rnd()*2-1;a+=(n-a)*.55f;b+=(a-b)*.035f;c+=(rnd()*2-1-c)*.02f;sw+=(c-sw)*.0001f;s+=((a-b)*.42f+b*.9f)*(.85f+.4f*sinf(float(t)*.37f)*sinf(float(t)*.83f+1)*.3f);if(rnd()<.0011f){auto& z=q[int(rnd()*9.9f)];z.e=.25f+.75f*rnd()*rnd();z.w=6.2832f*(900+2600*rnd())/44100;z.p=0;}for(auto& z:q)if(z.e>.002f){z.p+=z.w;s+=sinf(z.p)*z.e*.8f;z.e*=.9965f;}s*=r;}
  if(g>.001f){float x=float(fmod(t,1.13)),y=float(fmod(t+.4,1.71)),e=0,e2=0;if(x<.42f)e=max(0.f,sinf(x*6.2832f*16.7f));if(y<.36f)e2=max(0.f,sinf(y*6.2832f*14.f));float w=float(t*4310-floor(t*4310)),w2=float(t*3890-floor(t*3890));s+=(sinf(6.2832f*w)*e*e*.26f+sinf(6.2832f*w2)*e2*e2*.17f)*g;}
  lp+=(s-lp)*(.10f+.65f*o);return lp*(.42f+.58f*o);}};
static bool here(){if(GetTickCount64()-alive>400)return false;DWORD p=0;HWND w=GetForegroundWindow();GetWindowThreadProcessId(w,&p);return p==GetCurrentProcessId();}
static void run(){
 const int SR=44100,N=1024,B=5;WAVEFORMATEX f={};f.wFormatTag=WAVE_FORMAT_PCM;f.nChannels=2;f.nSamplesPerSec=SR;f.wBitsPerSample=16;f.nBlockAlign=4;f.nAvgBytesPerSec=SR*4;HWAVEOUT h=nullptr;
 if(waveOutOpen(&h,WAVE_MAPPER,&f,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){if(say)say("sons : pas de sortie audio");return;}
 static short pcm[B][N*2];WAVEHDR hd[B]={};for(int i=0;i<B;i++){hd[i].lpData=(LPSTR)pcm[i];hd[i].dwBufferLength=N*4;waveOutPrepareHeader(h,&hd[i],sizeof hd[i]);hd[i].dwFlags|=WHDR_DONE;}
 static Synth synth;static Rattle clicks;static Weather sky;static Room room;float master=0,tl=0,tr=0,la=0,lb=0;double air=0,tp=0;float ga=0,ta=0,va=1;const Clip* wind=nullptr;for(auto& b:bank)if(b.first=="air")wind=&b.second;if(say)say("sons : "+to_string(bank.size())+" bruitages");array<float,2> cur{},nxt{};
 while(!dead){bool did=false;bool act=here();
  if(!act&&master<.0005f){{lock_guard<mutex> l(m);voices.clear();}Sleep(40);continue;}
  for(int i=0;i<B&&!dead;i++){if(!(hd[i].dwFlags&WHDR_DONE))continue;did=true;static float out[N][2];float gl=0,gr=0,a,b;
   place(-1.58f,2.40f,3.08f,1.15f,a,b);gl=a;gr=b;place(4.91f,1.85f,-1.f,1.15f,a,b);gl=max(gl,a);gr=max(gr,b);
   {lock_guard<mutex> l(m);for(int n=0;n<N;n++){float x=0,y=0;va+=(volCrew-va)*.0004f;for(auto& v:voices){int k=int(v.at);if(k+1>=v.c->n)continue;float w=float(v.at-k),s=(v.c->d[k]*(1-w)+v.c->d[k+1]*w)/32768.f;x+=s*v.l;y+=s*v.r;v.at+=v.step;}out[n][0]=x*va;out[n][1]=y*va;}
    voices.erase(remove_if(voices.begin(),voices.end(),[](const Voice& v){return int(v.at)+1>=v.c->n;}),voices.end());}
   {float a2,b2;place(motor.x,motor.y,motor.z,1.5f,a2,b2);for(int n=0;n<N;n++){synth.l+=(a2-synth.l)*.001f;synth.r+=(b2-synth.r)*.001f;float s=synth.run(motor.rpm,motor.on&&on);out[n][0]+=s*synth.l*va;out[n][1]+=s*synth.r*va;}
    place(links.x,links.y,links.z,links.z<-6.2f?.5f:1.f,a2,b2);for(int n=0;n<N;n++){clicks.l+=(a2-clicks.l)*.001f;clicks.r+=(b2-clicks.r)*.001f;float s=clicks.run(links.v,links.on&&on);out[n][0]+=s*clicks.l*va;out[n][1]+=s*clicks.r*va;}}
   {float a2,b2;place(-2.7f,1.5f,-6.4f,1.f,a2,b2);for(int n=0;n<N;n++){sky.l+=(a2-sky.l)*.001f;sky.rr+=(b2-sky.rr)*.001f;float s=sky.run()*.16f*(on?float(volAir):0.f);out[n][0]+=s*(.12f+.88f*sky.l);out[n][1]+=s*(.12f+.88f*sky.rr);}}
   {lock_guard<mutex> l(tm);double st=double(tapeRate)/SR;for(int n=0;n<N;n++){tp+=st;while(tp>=1){tp-=1;cur=nxt;if(!tape.empty()){nxt=tape.front();tape.pop_front();}else nxt={0,0};}ta+=((tvOn?float(volTv):0.f)-ta)*.0004f;float w=float(tp),s=((cur[0]+cur[1])*(1-w)+(nxt[0]+nxt[1])*w)*.5f;la+=(s-la)*.42f;lb+=(la-lb)*.42f;tl+=(gl-tl)*.001f;tr+=(gr-tr)*.001f;out[n][0]+=lb*tl*ta*.40f;out[n][1]+=lb*tr*ta*.40f;}}
   for(int n=0;n<N;n++){master+=((act?float(vol):0.f)-master)*.00028f;ga+=((on?.030f*volAir:0.f)-ga)*.0002f;float e=room.run((out[n][0]+out[n][1])*.09f)*.35f,w=0;if(wind&&wind->n>2){w=wind->d[int(air)]/32768.f*ga;if(++air>=wind->n)air=0;}
    for(int c=0;c<2;c++){float s=(out[n][c]*5.6f+e*.9f+w)*master;s=s/(1+fabsf(s)*.35f);pcm[i][n*2+c]=short(clamp(s,-1.f,1.f)*32000);}}
   waveOutWrite(h,&hd[i],sizeof hd[i]);}
  if(!did)Sleep(6);}
 waveOutReset(h);for(int i=0;i<B;i++)waveOutUnprepareHeader(h,&hd[i],sizeof hd[i]);waveOutClose(h);
}
static void listen(const float* e,const float* r){{lock_guard<mutex> l(m);copy(e,e+3,ear);copy(r,r+3,side);}alive=GetTickCount64();if(!started){started=true;load();jobs::Worker(run).detach();}}
}
