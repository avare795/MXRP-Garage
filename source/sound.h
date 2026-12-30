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
// Chaine : des maillons enregistres un a un se posent sur les dents sans jamais se repeter, un frottement leger suit la roue,
// quelques cliquetis quand un brin se detend, et le patin claque doucement au depart, a l'arret et de temps en temps
struct Links{atomic<bool> on{false};atomic<float> x{0},y{0},z{0},v{0};};static Links links;
struct Rattle{struct V{const Clip* c;double at;float g,step;};vector<V> v;const Clip *mai[16]={},*cli[8]={},*pat[4]={},*fro=nullptr;int nm=0,nc=0,np=0,lastM=-1,lastC=-1,step=0;double link=.5,turn=0,rub=0;float sp=0,slow=0,lvl=0,l=0,r=0,wait=1.2f,slap=2.f,lp=0,hush=0;uint32_t d=4711;bool ok=false,was=false;
 float rnd(){d=d*1664525+1013904223;return (d>>16&0xffff)/65536.f;}
 void find_(){ok=true;for(auto& b:bank){auto k=b.first.substr(0,3);if(b.first.size()==4&&k=="mai"&&nm<16)mai[nm++]=&b.second;else if(b.first.size()==4&&k=="cli"&&nc<8)cli[nc++]=&b.second;else if(b.first.size()==4&&k=="pat"&&np<4)pat[np++]=&b.second;else if(b.first=="fro")fro=&b.second;}}
 void hit(const Clip** b,int n,int& last,float g,float pitch){if(!n||v.size()>36)return;int q=int(rnd()*n)%n;if(q==last)q=(q+1)%n;last=q;v.push_back({b[q],0,g,pitch});}
 float run(float want,bool on){if(!ok)find_();sp+=((on?want:0.f)-sp)*.00012f;slow+=(sp-slow)*.00003f;lvl+=((on||sp>.004f?1.f:0.f)-lvl)*.0005f;if(lvl<.0005f&&v.empty())return 0;
  bool go=sp>.035f;int k=-1;if(go!=was&&on){was=go;hit(pat,np,k,.55f,.95f+.1f*rnd());hit(cli,nc,lastC,.55f,.92f+.12f*rnd());}if(!on)was=false;
  float a=min(1.f,sp/.30f);turn+=sp/(6.2832f*.125f)/SR_;link-=sp/.0159f/SR_*2.9f;if(link<=0){link+=.45+1.1*rnd();step=(step+1)%3;float w=float(turn-floor(turn)),u=rnd()+rnd()+rnd()-1.5f,g=expf(u*1.25f)*(step==0?.36f:step==1?.21f:.15f)*(.80f+.20f*sinf(w*6.2832f))*(.22f+.78f*a);hit(mai,nm,lastM,min(g,.95f),.92f+.16f*rnd());} // trois petits chocs par maillon : galet, flasque, sortie
  wait-=a/SR_;if(wait<=0){wait=.5f+1.6f*rnd();hit(cli,nc,lastC,(.18f+.30f*rnd())*(.4f+.6f*a),.90f+.18f*rnd());}
  slap-=a/SR_;if(slap<=0){slap=1.3f+3.2f*rnd();hit(pat,np,k,.18f+.28f*rnd(),.92f+.16f*rnd());}
  float o=0;for(size_t i=0;i<v.size();){auto& q=v[i];int n=int(q.at);if(n+1>=q.c->n){v[i]=v.back();v.pop_back();continue;}float w=float(q.at-n);o+=(q.c->d[n]*(1-w)+q.c->d[n+1]*w)/32768.f*q.g;q.at+=q.step;i++;}
  if(fro&&sp>.002f){int n=int(rub);float w=float(turn-floor(turn)),e=.35f+.65f*powf(.5f+.5f*sinf(w*6.2832f+.8f),3.f);hush+=(a*a*e-hush)*.002f;o+=fro->d[n]/32768.f*hush*.060f;rub+=.75f+.35f*a;if(rub>=fro->n-1)rub-=fro->n-1;}
  lp+=(o-lp)*.88f;return lp*lvl*1.6f;}
 static constexpr float SR_=44100.f;};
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
