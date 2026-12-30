// Vie de l'equipe : taches par role, trajets, demi-tours, discussions.
enum Role{ENGINE,WHEELS,CHIEF,BENCH,VISITOR,NROLE};
struct Seg{const char* clip;float dur=-1;}; // dur < 0 : geste joue une fois en entier
struct Step{float x=0,z=0,yaw=0;vector<Seg> segs;int prop=-1;bool keep=false; // prop : objet en main, -1 garder
 int job=J_NONE,need=-1,take=0,bay=0,side=0,k=0;V3 at,in,look;float phi=0;bool gaze=false;float py=0,pz=0;};
static float tempo=1;static bool talk=true;
enum Mode{ACT,WALK,TURN,RIDING};
struct Pose3{bool ok=false;float p[3]={};array<Q,RIGN> q;};
struct Person{float bend[2][3]={},bendW[2]={};
 int act=0,tool=0;bool skip=false;float size=1,pace=1;int role=ENGINE,bay=0;Look look;string info;atomic<int> gen{0};
 shared_ptr<Fig> ready,up,fig;size_t step=0;vector<GLuint> tex,newTex;GLuint vao=0,vbo=0,ebo=0;vector<pair<int,size_t>> draws;
 bool placed=false,hide=true;float x=0,z=0,yaw=0; // point au sol
 int mode=ACT;Step cur;size_t seg=0;const Clip* clip=nullptr;float t=0,held=0;int hand=0;
 vector<array<float,2>> path;vector<float> len;float s=0,wait=0,blocked=0,speed=0,phase=0,yield=0;int wash=0;bool flee=false;
 float turn=0,ends=0;bool toWalk=false; // demi-tour : angle vise, angle du geste
 int mate=-1,words=0;bool saying=false;
 Pose3 last,from;float blend=1,fade=.35f;
 deque<Step> queue;float jt=0,w[2]={},gazeW=0,wipeX=-1;Goal goal[2];V3 gazeAt,raw[2],off[2],keepP[2],keepA[2],keepB[2];V3 reach;float sink=0,stepT[2]={},rest_[2]={};V3 stepA[2];bool wasOn[2]={},still=false;float offL[2]={};V3 foot[2],footWas[2],footOff[2];bool plant[2]={},footOk=false;int tries=0;array<Q,RIGN> shownQ;bool shownOk=false;float shownX=0,shownZ=0,swivel[2]={},lean=0;
};
static Person crew[8];static float frameDt=0,filmDt=.1f;static bool filmOn=false;static int skipF=1;static bool (*more)()=nullptr;static int crewCount=0;static vector<int> bays;static int shown=-1;
static float rnd(){static uint32_t s=2463534242u^uint32_t(GetTickCount());s^=s<<13;s^=s>>17;s^=s<<5;return (s&0xffffff)/16777216.f;}
static const char* any(initializer_list<const char*> l){return *(l.begin()+int(rnd()*l.size())%int(l.size()));}
static const float PI=3.14159265f;
static float wrap(float a){while(a>PI)a-=2*PI;while(a<-PI)a+=2*PI;return a;}
struct Ride{bool on=true,now=false,mess=true;int last=-1;int doorMode=0,st=0,who=-1,bay=1;float t=0,next=45,dur=60,door=0,want=0,clock=0,stuck=0,v=0,s=0,w=0,door2=0,want2=0; // w : 0 debout a cote, 1 assis
 float x=0,y=0,z=0,yaw=0,roll=0,pitch=0,low=-.03f,side=1,tilt=0,off=.55f,back=.09f,acc=0,vv=0,spin[2]={},steer=0,fx=0,fz=0,sx=0,sz=0,sup=0,face=1.25f,crouch=0,effort=0,bot[2]={},hub[4]={},base=1.47f,u=0,yy=0,lean=.07f,twist=.1f,look=0,nod=0,gy=0;V3 hold[2],axis[2],grip{.37f,1.05f,-.36f},seat{0,.95f,.12f},bar{0,1.07f,-.38f},foot[2];float footW=0;V3 grab{.08f,.85f,.46f},H[4];bool near_=false,far_=false,rear_=false;vector<float> arc;vector<V3> path;vector<float> len;float gx=0,gz=0;};
static const float BACK_T=7.4f,SWING=.54f;static float parked[4][2]={};struct Mud{float d=0,done=0,alone=0;int n=0;float w[8][4]={};};
#ifdef SALE
static Mud mud[4]={{},{1,0,0,3,{{-.16f,.38f,-.72f,.60f},{-.16f,.80f,-.2f,.42f},{-.16f,.8f,.3f,.25f}}},{1},{1}};
#else
static Mud mud[4];
#endif
 // boue : quantite, zones deja essuyees
static Ride ride;enum{R_WAIT,R_BOX,R_SIDE,R_OFF,R_MOUNT,R_OUT,R_LAPS,R_IN,R_DOWN,R_BACK,R_CLOSE};
static const V3 BOX{.245f,1.355f,-5.835f};static bool rides(int b){return ride.st>=R_OFF&&ride.st<=R_BACK&&ride.bay==b;}
static const vector<V3>& way(int bay,bool out); // trajet prevu (aller ou retour) de cette moto
static float seg_(float x,float z,V3 a,V3 b){float ex=b.x-a.x,ez=b.z-a.z,u=clamp(((x-a.x)*ex+(z-a.z)*ez)/max(1e-6f,ex*ex+ez*ez),0.f,1.f);return hypotf(x-a.x-ex*u,z-a.z-ez*u);}
static float bay_(float x,float z){float b=-3.f*ride.bay,dx=max(b-1.15f-x,x-b-1.75f),dz=max(-1.75f-z,z-1.75f);return 1.f+(dx>0&&dz>0?hypotf(dx,dz):max(dx,dz));} // place necessaire autour du support pour descendre ou remonter la moto
static float back_(float x,float z){float b=-3.f*ride.bay;return 1.f+max(max(b-1.50f-x,x-b-1.75f),z+1.f);} // devant le support : la moto y recule en tournant
static float near__(float x,float z,float ahead){ // distance a la moto poussee, au mecano et a l'endroit ou ils vont passer ; <1 : trop pres
 auto& r=ride;if(r.st<R_OFF||r.st>R_BACK||r.st==R_LAPS)return 99;float d=99;
 bool end_=r.st==R_DOWN||r.st==R_BACK||(r.st==R_IN&&r.len.size()&&r.len.back()-r.s<3.2f);if(r.st==R_OFF||end_)d=min(d,bay_(x,z));if(end_)d=min(d,back_(x,z));
 V3 F{r.fx-sinf(r.yaw)*.25f,0,r.fz-cosf(r.yaw)*.25f},R{r.fx+sinf(r.yaw)*(r.base+.3f),0,r.fz+cosf(r.yaw)*(r.base+.3f)};d=min(d,seg_(x,z,F,R)+.05f);if(r.who>=0)d=min(d,hypotf(x-crew[r.who].x,z-crew[r.who].z)+.18f);
 if((r.st==R_MOUNT||r.st==R_OUT||r.st==R_IN)&&r.path.size()>1)for(size_t i=1;i<r.path.size();i++){if(r.len[i]<r.s||r.len[i-1]>r.s+ahead)continue;d=min(d,seg_(x,z,r.path[i-1],r.path[i])-.14f);}
 return d;}
static bool lane(float x,float z,float m=1.f){ // endroits a liberer pour laisser passer la moto
 auto& r=ride;if(r.st<R_SIDE||r.st>R_BACK||r.bay<1)return false;bool out=r.st<=R_OUT,back=r.st>=R_IN||(r.st==R_LAPS&&r.dur-r.clock<14);if(!out&&!back)return false;
 if(r.st!=R_OUT&&!(r.st==R_LAPS&&r.dur-r.clock>10)&&bay_(x,z)<m)return true;if(r.st>=R_DOWN)return back_(x,z)<m;auto& p=way(r.bay,out);bool on=r.st==R_OUT||r.st==R_IN;for(size_t i=1;i<p.size();i++){if(p[i].x<-12||p[i].z<-6.6f)continue;if(on&&hypotf(p[i].x-r.fx,p[i].z-r.fz)>.4f&&r.len.size()>i&&r.path.size()==p.size()&&r.len[i]<r.s-r.base-.6f)continue;if(seg_(x,z,p[i-1],p[i])-.14f<m)return true;}
 return back&&back_(x,z)<m;}
// ---- Trajets : grille de 10 cm puis lissage ----
static const int GW=122,GH=92;static const float GX=-11.f,GZ=-6.f;
static bool solid(float x,float z){
 const float r=.23f;auto in=[&](float x0,float x1,float z0,float z1){return x>x0-r&&x<x1+r&&z>z0-r&&z<z1+r;};
 if(x<-10.6f||x>.6f||z<-5.6f||z>2.36f)return true;
 if(in(-1.05f,3,-1.7f,3))return true;                                     // moto principale et son pilote
 for(int k=1;k<4;k++){float c=-3.f*k;if(in(c-.29f,c+.29f,-1.15f,1.15f))return true;} // motos exposees
 for(int k=0;k<3;k++){float c=-1.5f-3*k;if(in(c-.36f,c+.42f,1.5f,2.0f))return true;} // servantes
 return in(-10.4f,-6.2f,-6,-5.36f)||in(-6.15f,-5.2f,-6,-5.3f);              // pneus, compresseur
}
#ifdef SIM
static vector<vector<array<float,2>>> forced;
#endif
static vector<array<float,2>> route(int me,float x0,float z0,float x1,float z1){
#ifdef SIM
 for(auto& f:forced)if(hypotf(f.back()[0]-x1,f.back()[1]-z1)<.05f){vector<array<float,2>> l=f;l.insert(l.begin(),{x0,z0});for(int k=0;k<4;k++){vector<array<float,2>> m={l[0]};for(size_t i=0;i+1<l.size();i++){auto&a=l[i];auto&b=l[i+1];if(i)m.push_back({a[0]*.75f+b[0]*.25f,a[1]*.75f+b[1]*.25f});if(i+2<l.size())m.push_back({b[0]*.75f+a[0]*.25f,b[1]*.75f+a[1]*.25f});}m.push_back(l.back());l=m;}return l;}
#endif
 static vector<char> base;if(base.empty()){base.resize(GW*GH);for(int j=0;j<GH;j++)for(int i=0;i<GW;i++)base[j*GW+i]=solid(GX+(i+.5f)*.1f,GZ+(j+.5f)*.1f);}
 auto g=base;auto cell=[](float v,float o,int n){return clamp(int((v-o)*10),0,n-1);};
 int si=cell(x0,GX,GW),sj=cell(z0,GZ,GH),ti=cell(x1,GX,GW),tj=cell(z1,GZ,GH);
 vector<float> extra(GW*GH,0);
 for(int k=0;k<crewCount;k++)if(k!=me&&crew[k].placed&&crew[k].mode!=WALK)for(int j=-7;j<=7;j++)for(int i=-7;i<=7;i++){int a=cell(crew[k].x,GX,GW)+i,b=cell(crew[k].z,GZ,GH)+j;float d=hypotf(float(i),float(j));if(a<0||b<0||a>=GW||b>=GH)continue;if(d<4.2f)g[b*GW+a]=1;else if(d<7)extra[b*GW+a]+=3;}
 if(ride.st>=R_SIDE&&me!=ride.who)for(int j=1;j<GH+1;j+=3)for(int i=1;i<GW+1;i+=3){float x=GX+(i+.5f)*.1f,z=GZ+(j+.5f)*.1f,d=near__(x,z,3.5f),e=d<1.f?14*(1.4f-d):lane(x,z)?1.2f:0;if(e>0)for(int b=-1;b<2;b++)for(int a=-1;a<2;a++)if(i+a<GW&&j+b<GH)extra[(j+b)*GW+i+a]+=e;}
 for(int j=0;j<GH;j++)for(int i=0;i<GW;i++){if(hypotf(float(i-si),float(j-sj))<3.6f||hypotf(float(i-ti),float(j-tj))<3.6f)g[j*GW+i]=0;}
 vector<float> D(GW*GH,1e9f);vector<int> P(GW*GH,-1);priority_queue<pair<float,int>,vector<pair<float,int>>,greater<pair<float,int>>> q;int s=sj*GW+si,e=tj*GW+ti;D[s]=0;q.push({0,s});
 while(!q.empty()){auto [d,c]=q.top();q.pop();if(c==e)break;int i=c%GW,j=c/GW;
  for(int b=-1;b<=1;b++)for(int a=-1;a<=1;a++){if(!a&&!b)continue;int u=i+a,v=j+b;if(u<0||v<0||u>=GW||v>=GH||g[v*GW+u])continue;if(a&&b&&(g[j*GW+u]||g[v*GW+i]))continue;
   float edgec=0;for(int w=-1;w<=1;w++)for(int h=-1;h<=1;h++){int m=clamp(u+w*2,0,GW-1),n=clamp(v+h*2,0,GH-1);edgec+=g[n*GW+m]?.12f:0;}
   float c2=D[c]+(a&&b?1.414f:1.f)*(1+edgec+extra[v*GW+u]);if(c2<D[v*GW+u]){D[v*GW+u]=c2;P[v*GW+u]=c;q.push({c2+hypotf(float(u-ti),float(v-tj)),v*GW+u});}}}
 vector<array<float,2>> r;if(P[e]<0&&e!=s)return {{x0,z0},{x1,z1}};
 for(int c=e;c>=0;c=P[c])r.push_back({GX+(c%GW+.5f)*.1f,GZ+(c/GW+.5f)*.1f});reverse(r.begin(),r.end());r.front()={x0,z0};r.back()={x1,z1};
 auto free=[&](const array<float,2>&a,const array<float,2>&b){int n=int(hypotf(b[0]-a[0],b[1]-a[1])*20)+1;for(int k=0;k<=n;k++){float w=float(k)/n;if(g[cell(a[1]+(b[1]-a[1])*w,GZ,GH)*GW+cell(a[0]+(b[0]-a[0])*w,GX,GW)])return false;}return true;};
 vector<array<float,2>> l={r[0]};for(size_t i=0;i+1<r.size();){size_t j=r.size()-1;while(j>i+1&&!free(r[i],r[j]))j--;l.push_back(r[j]);i=j;}
 for(int k=0;k<4;k++){vector<array<float,2>> m={l[0]};for(size_t i=0;i+1<l.size();i++){auto&a=l[i];auto&b=l[i+1];float w=min(.25f,.45f/max(.01f,hypotf(b[0]-a[0],b[1]-a[1])));if(i)m.push_back({a[0]+(b[0]-a[0])*w,a[1]+(b[1]-a[1])*w});if(i+2<l.size())m.push_back({b[0]+(a[0]-b[0])*w,b[1]+(a[1]-b[1])*w});}m.push_back(l.back());l=m;}
 return l;
}
// ---- Taches ----
static int self(const Person& p){return int(&p-crew);}
static bool aisle(const Person& p){return p.placed&&p.mode==ACT&&p.z<-1.7f&&!p.cur.keep;}
static bool busyWheel(){return wheel.by>=0;}
enum Task{T_LOWNUT,T_FRONT,T_REAR,T_SCREWS,T_WIPE,T_WIPEWHEEL,T_TYRE,T_SEAT,T_ENGINE,T_ENGINE2,T_VISE,T_BENCHWIPE,T_LAPTOP,T_WHEEL,T_NOTE,T_LOOK,T_THINK,T_PHONE,T_TEXT,T_DRINK,T_SHOW,T_WAIT};
}extern "C" const unsigned char _binary_porte_bin_start[],_binary_porte_jpg_start[],_binary_porte_jpg_end[],_binary_moteur_bin_start[],_binary_moteur_jpg_start[],_binary_moteur_jpg_end[];namespace people{
static const V3 PARTS[2]={{-3.1f,1.191f,2.835f},{-8.75f,1.191f,2.835f}},VISE{-7.0f,1.150f,2.636f};
static float bench(){return .913f;}
static void face(Step& t,V3 at,V3 f,float d,float lat){f.y=0;f=norm(f);V3 r{f.z,0,-f.x};if(rig.rest[26][0]<rig.rest[7][0])r=r*-1;t.x=at.x-f.x*d-r.x*lat;t.z=at.z-f.z*d-r.z*lat;t.yaw=atan2f(f.x,f.z);}
static int askSide=-1,askWheel=-1;
static bool task(Person& p,int kind,Step& t){ // prepare une tache ; faux si elle n'est pas possible maintenant
 t=Step();int b=p.bay>0&&ready(p.bay)?p.bay:0;if(!b){vector<int> v;for(int k:bays)if(ready(k))v.push_back(k);if(!v.empty())b=v[size_t(rnd()*v.size())%v.size()];}
 float r=rnd(),q=rnd();int sd=rnd()<.5f;if(askSide>=0)sd=askSide;if(askWheel>=0)q=askWheel?.9f:.1f;
#ifdef TESTJOB
 if(getenv("SIDE"))sd=atoi(getenv("SIDE"));
#endif
 float s=sd?1.f:-1.f;V3 in=b?toWorld(b,{-s,0,0},true):V3{};
 bool bike=kind<=T_SEAT||kind==T_NOTE||kind==T_LOOK||kind==T_THINK;if(bike&&!b)return false;t.bay=b;t.side=sd;
 auto spot=[&](float y,float z,float lo,float hi,int rad=1){float x=stand[b].skin->at(sd,y,z,rad);if(x<lo||x>hi)return false;t.at=toWorld(b,{s*x,y,z});t.in=in;t.py=y;t.pz=z;return true;};
 auto find=[&](float y0,float y1,float z0,float z1,float lo,float hi){for(int k=0;k<14;k++)if(spot(y0+(y1-y0)*rnd(),z0+(z1-z0)*rnd(),lo,hi))return true;return false;};
 // Distance et decalage mesures sur chaque geste : la main y tombe d'elle-meme a l'endroit voulu, sans plier le bras a l'envers
 auto place=[&](const char* clip,V3 dir){bool w=t.need==WRENCH,c=t.need==CLOTH;float d=.50f,l=.12f;string k=clip;if(k=="screw"){d=w?.58f:c?.52f:.64f;l=w?-.24f:-.07f;}else if(k=="bolt2"){d=w?.70f:c?.62f:.80f;l=w?-.07f:.10f;}else if(k=="bolt"){d=w?.47f:c?.45f:.55f;l=w?.06f:.20f;}face(t,t.at,dir,d,l);};
 auto crouch=[&](float d,float dur){face(t,t.at,in,d,.10f);t.segs={{"crin"},{"crwork",dur},{"crout"}};};
 auto stand_=[&](float){float h=t.at.y;const char* k=h<.86f?"bolt":h<1.0f?"screw":"bolt2";place(k,in);t.segs={{k,10+r*10}};};
 t.gaze=true;
 switch(kind){
 case T_LOWNUT:if(!find(.40f,.60f,-.16f,.22f,.09f,.27f))return false;t.job=J_NUT;t.need=WRENCH;t.phi=.95f;crouch(.53f,14+r*12);break;
 case T_FRONT:case T_REAR:{auto& k=*stand[b].skin;const float* a=kind==T_FRONT?k.front:k.rear;if(!spot(a[0],a[1],.03f,.24f))return false;t.job=J_NUT;t.need=WRENCH;t.phi=.95f;crouch(.55f,14+r*12);break;}
 case T_SCREWS:if(!find(.66f,.95f,-.38f,.55f,.06f,.26f))return false;t.job=J_SCREW;t.need=DRIVER;stand_(.50f);break;
 case T_WIPE:if(!find(.70f,.95f,-.40f,.50f,.05f,.27f))return false;t.job=J_WIPE;t.need=CLOTH;stand_(.44f);break;
 case T_WIPEWHEEL:{auto& k=*stand[b].skin;const float* a=q<.5f?k.front:k.rear;if(!spot(a[0]+.16f,a[1],.015f,.24f,3))return false;t.job=J_WIPE;t.need=CLOTH;crouch(.45f,12+r*8);break;}
 case T_TYRE:{auto& k=*stand[b].skin;const float* a=q<.5f?k.front:k.rear;float e=a[1]<0?-1.f:1.f;if(!spot(a[0]+.06f,a[1]+e*.265f,.015f,.12f,2))return false;t.job=J_PALM;t.need=NOTHING;crouch(.43f,8+r*5);break;}
 case T_SEAT:{float z=.10f+.25f*r,y=stand[b].skin->top(z);if(y<.75f||y>1.2f)return false;t.at=toWorld(b,{s*.05f,y,z});t.in={0,-1,0};t.job=J_PALM;t.prop=NOTHING;face(t,t.at,in,.50f,.26f);t.segs={{"wait",9+q*8}};t.look=toWorld(b,{0,.8f,-.25f});return true;}
 case T_ENGINE:case T_ENGINE2:{V3 a=PARTS[p.bay?p.bay>=3:r<.5f];static const float BO[4][3]={{.012f,.110f,-.086f},{.097f,.098f,-.109f},{-.146f,.182f,-.075f},{.145f,.181f,-.024f}};auto& b_=BO[int(q*3.99f)];t.at={a.x+b_[0],.9135f+b_[1],a.z+b_[2]};t.in={0,0,1};t.job=kind==T_ENGINE?J_NUT:J_SCREW;t.need=kind==T_ENGINE?WRENCH:DRIVER;t.phi=.30f;{const char* k_="bolt2";place(k_,{0,0,1});t.segs={{k_,11+r*12}};}break;}
 case T_VISE:t.at=VISE;t.in={0,0,1};t.job=J_SCREW;t.need=DRIVER;place("bolt2",{0,0,1});t.segs={{"bolt2",10+r*10}};break;
 case T_BENCHWIPE:t.at={(const float[]){-4.45f,-5.95f,-9.2f}[int(q*2.99f)],bench(),2.72f};t.in={0,-1,0};t.job=J_WIPE;t.need=CLOTH;face(t,t.at,{0,0,1},.46f,.10f);t.segs={{"table",8+r*7}};break;
 case T_LAPTOP:t.at={-1.9f,bench()+.028f,2.80f};t.in={0,-1,0};t.job=J_TYPE;t.need=NOTHING;face(t,t.at,{0,0,1},.50f,0);t.look={-1.93f,1.05f,2.94f};t.segs={{"table",12+r*14}};return true;
 case T_WHEEL:{if(busyWheel())return false;for(int i=0;i<crewCount;i++)if(i!=self(p)&&(crew[i].cur.job==J_LIFT||crew[i].cur.job==J_PUT||!crew[i].queue.empty()))return false;
  auto make=[&](int h,int job){Step u;u.job=job;u.k=h;V3 c=homeAt(h);u.at=c;face(u,c,{0,0,h?-1.f:1.f},.50f,0);u.need=NOTHING;u.gaze=true;u.look=c;u.segs={{"crin"},{"crwork",job==J_LIFT?1.6f:.8f},{"crout"}};return u;};
  t=make(wheel.home,J_LIFT);p.queue.clear();p.queue.push_back(make(1-wheel.home,J_PUT));return true;}
 case T_NOTE:{float x=(rnd()-.5f)*1.0f;V3 c=toWorld(b,{0,.6f,0});t.x=c.x+x;t.z=-2.05f-r*.35f;t.yaw=atan2f(-x,-t.z);t.job=J_NOTE;t.prop=CLIPBOARD;t.look=c;t.segs={{"read"},{"note",9+q*9},{"read"}};return true;}
 case T_LOOK:{V3 c=toWorld(b,{0,.65f,-.2f});float x=(rnd()-.5f)*1.5f;t.x=c.x+x;t.z=-2.1f-r*1.3f;t.yaw=atan2f(-x,c.z-t.z);t.look=c;t.segs={{any({"think","idle3","wait"})}};return true;}
 case T_THINK:{V3 a=toWorld(b,{s*.15f,.6f,.35f-.7f*q});t.at=a;face(t,a,in,.80f,0);t.look=a;t.segs={{any({"think","idle4","idle6"})}};return true;}
 default:{float x=-1.6f-rnd()*8.f,z=-2.5f-rnd()*1.7f;t.gaze=false;t.x=x;t.z=z;t.yaw=(rnd()-.5f)*1.1f;t.prop=NOTHING;
  if(p.role==BENCH){t.z=2.05f;t.x=-1.8f-rnd()*7;t.yaw=PI;}
  if(kind==T_PHONE){t.prop=PHONE;t.segs={{"phone",10+r*12}};}else if(kind==T_TEXT){t.prop=PHONE;t.segs={{"text",9+r*9}};}else if(kind==T_DRINK){t.prop=CUP;t.segs={{"drink"},{"idle1",6},{"drink"}};}else if(kind==T_SHOW)t.segs={{"show"},{"idle2",5}};else t.segs={{"wait"}};return true;}
 }
 t.look=t.at;return true;
}
static int pick(initializer_list<pair<int,float>> l){float s=0;for(auto& x:l)s+=x.second;float r=rnd()*s;for(auto& x:l){r-=x.second;if(r<=0)return x.first;}return l.begin()->first;}
static Step drawer(Person& p,int take);
static Step plan(Person& p){
 Step t;
#ifdef TESTJOB
 {const char* e=getenv("JOB");vector<int> v;stringstream ss(e?e:"");string w;while(getline(ss,w,','))v.push_back(atoi(w.c_str()));if(!v.empty()&&v[size_t(self(p))%v.size()]>=90)return drawer(p,rnd()<.5f?WRENCH:DRIVER);if(!v.empty()&&task(p,v[size_t(self(p))%v.size()],t))return t;}
#endif
 for(int k=0;k<12;k++){int c;
  switch(p.role){
  case ENGINE:c=pick({{T_LOWNUT,.42f},{T_SCREWS,.20f},{T_WIPE,.10f},{T_ENGINE,.10f},{T_VISE,.07f},{T_THINK,.11f}});break;
  case WHEELS:c=pick({{T_FRONT,.21f},{T_REAR,.21f},{T_WHEEL,.18f},{T_TYRE,.13f},{T_WIPEWHEEL,.12f},{T_LOWNUT,.07f},{T_THINK,.08f}});break;
  case CHIEF:c=pick({{T_NOTE,.52f},{T_LOOK,.14f},{T_PHONE,.12f},{T_LAPTOP,.12f},{T_SHOW,.10f}});break;
  case BENCH:c=pick({{T_ENGINE,.24f},{T_ENGINE2,.14f},{T_VISE,.18f},{T_LAPTOP,.22f},{T_BENCHWIPE,.12f},{T_DRINK,.10f}});break;
  default:c=pick({{T_LOOK,.30f},{T_SEAT,.18f},{T_TEXT,.13f},{T_PHONE,.09f},{T_DRINK,.14f},{T_SHOW,.08f},{T_WAIT,.08f}});}
  if(!task(p,c,t))continue;
  if(p.tool){int h=p.tool-1;if(t.need>=0&&t.need!=h)continue;if(t.job==J_NOTE&&h!=CLIPBOARD)t.job=J_NONE;t.prop=h;t.need=-1;}
  return t;}
 if(!task(p,T_WAIT,t))t.segs={{"idle1"}};if(p.role<=WHEELS){t.prop=-1;}if(p.tool)t.prop=p.tool-1;return t;
}
static Step drawer(Person& p,int take){ // la servante la plus proche : ouvrir, prendre ou ranger, refermer
 int k=0;float best=1e9;for(int i=0;i<3;i++){float d=fabsf(CARTX[i]-p.x)+(lane(CARTX[i],.985f)?30.f:0.f);for(int j=0;j<crewCount;j++)if(j!=self(p)&&crew[j].placed&&crew[j].cur.job==J_DRAWER&&crew[j].cur.k==i)d+=20;else if(j!=self(p)&&crew[j].placed&&min(hypotf(crew[j].cur.x-CARTX[i],crew[j].cur.z-.985f),hypotf(crew[j].x-CARTX[i],crew[j].z-.985f))<.85f)d+=8;if(d<best){best=d;k=i;}}
 Step t;t.job=J_DRAWER;t.k=k;t.take=take;t.at={CARTX[k],.842f,1.49f};t.in={0,0,1};t.x=CARTX[k];t.z=.985f;t.yaw=0;t.look={CARTX[k],.84f,1.40f};t.gaze=true;t.segs={{"table",4.7f}};return t;
}
static Step stage(){Step t;t.x=-1.55f;t.z=-1.42f;t.yaw=1.68f;t.segs={{"idle1"},{"idle2"}};t.keep=true;return t;} // devant la camera du menu
static bool refuge(Person& p,float reach,float& bx,float& bz){ // la place libre la plus proche hors du passage
 int me=self(p);float best=1e9;for(float x=-10.4f;x<=.5f;x+=.16f)for(float z=-5.4f;z<=2.2f;z+=.16f){float l=hypotf(x-p.x,z-p.z);if(l>reach||l>=best||solid(x,z)||near__(x,z,6)<1.12f||lane(x,z,1.08f))continue;bool ok=true;for(int i=0;i<crewCount&&ok;i++)if(i!=me&&crew[i].placed&&min(hypotf(crew[i].x-x,crew[i].z-z),hypotf(crew[i].cur.x-x,crew[i].cur.z-z))<.62f)ok=false;if(reach<9)for(int k=1;k<8&&ok;k++)if(solid(p.x+(x-p.x)*k/8,p.z+(z-p.z)*k/8)&&!solid(p.x,p.z))ok=false;if(!ok)continue;best=l;bx=x;bz=z;}return best<1e8f;}
static Step pause_(float x,float z){Step t;t.x=x;t.z=z;t.yaw=atan2f(ride.x-x,ride.z-z);t.segs={{any({"idle1","idle2"}),2.5f+rnd()*1.5f}};t.prop=-1;t.keep=true;return t;}
static Step choose(Person& p){
 int me=self(p);if(shown==me)return stage();
#ifdef PORTRAIT
 {Step t;t.x=-.75f-me*1.02f;t.z=-2.9f;t.yaw=PI;t.segs={{"idle1",99}};return t;}
#endif
 if(p.act==2&&p.placed){Step t=p.cur;t.segs={{any({"idle1","idle2","wait","idle3"})}};return t;}
 auto clear=[&](const Step& t,float d){if(lane(t.x,t.z,1.12f)||(t.bay&&ride.st&&t.bay==ride.bay))return false;for(int i=0;i<crewCount;i++)if(i!=me&&crew[i].placed&&hypotf(crew[i].cur.x-t.x,crew[i].cur.z-t.z)<d)return false;return true;};
 if(p.wash&&(mud[p.wash].d<=0||ride.st)){p.wash=0;p.queue.clear();}
 if(p.wash&&p.queue.empty()&&ready(p.wash)){ // nettoyer toute la moto : un cote puis l'autre
  int keep=p.bay,s0=p.x>-3.f*p.wash?1:0;p.bay=p.wash;for(int a=0;a<2;a++)for(int k=0;k<4;k++){askSide=a?1-s0:s0;askWheel=k==0?0:k==3?1:-1;Step t;for(int u=0;u<6;u++){if(!task(p,k==0||k==3?T_WIPEWHEEL:T_WIPE,t))continue;bool far_=true;for(auto& o:p.queue)if(o.side==t.side&&fabsf(o.pz-t.pz)<.22f&&k!=0&&k!=3)far_=false;if(!far_&&u<5)continue;for(auto& g:t.segs)if(g.dur>0)g.dur=8+rnd()*2;p.queue.push_back(t);break;}}
  askSide=askWheel=-1;p.bay=keep;if(p.queue.empty())p.wash=0;}
 float want=p.role==CHIEF||p.role==VISITOR?.42f:.10f;
 if(p.queue.empty()&&talk&&p.act!=1&&rnd()<want)for(int k=0;k<crewCount;k++){int i=int(rnd()*crewCount)%crewCount;auto& o=crew[i];if(i==me||!aisle(o)||o.mate>=0)continue;
  float a=o.yaw+(rnd()<.5f?.6f:-.6f);Step t;t.x=o.x+sinf(a)*1.02f;t.z=o.z+cosf(a)*1.02f;if(t.z>-1.7f||t.z<-4.9f||t.x>-.7f||t.x<-10.2f)continue;t.yaw=wrap(a+PI);t.segs={{"talk1"}};bool ok=!lane(t.x,t.z,1.12f);for(int j=0;j<crewCount;j++)if(j!=me&&j!=i&&crew[j].placed&&hypotf(crew[j].cur.x-t.x,crew[j].cur.z-t.z)<.8f)ok=false;if(!ok)continue;p.mate=i;p.words=0;return t;}
 auto trade=[&](Step t){ // changer d'outil passe par le tiroir
  if(t.need<0)return t;bool tool=p.hand==WRENCH||p.hand==DRIVER||p.hand==CLOTH;if(!p.placed||t.need==(tool?p.hand:NOTHING)){t.prop=t.need;return t;}
  p.queue.push_front(t);p.queue.front().prop=t.need;return drawer(p,t.need);};
 if(!p.queue.empty()){Step t=p.queue.front();p.queue.pop_front();return trade(t);}
 Step t;for(int k=0;k<20;k++){p.queue.clear();t=plan(p);if(p.act==1&&k<14&&!t.job)continue;if(p.act==3&&t.job<J_DRAWER)for(auto& g:t.segs)if(g.dur>5)g.dur=5;if(clear(t,.92f))return trade(t);}
 for(int k=0;k<30&&!clear(t,.92f);k++){p.queue.clear();task(p,T_WAIT,t);if(p.role<=WHEELS)t.prop=-1;} // tout est pris : patienter dans l'allee
 if(p.placed&&lane(t.x,t.z)){float x,z;if(refuge(p,20,x,z)){p.queue.clear();return pause_(x,z);}}
 return trade(t);
}
// ---- Animation ----
static Q qyaw(float a){return {0,sinf(a/2),0,cosf(a/2)};}
static void sample(const Clip& c,float t,float yaw,float x,float z,float forward,Pose3& o){
 float f=clamp(t*c.fps,0.f,float(c.frames-1));int a=min(int(f),c.frames-2);float w=f-a;auto A=&c.q[size_t(a)*RIGN*4],B=A+RIGN*4;Q y=qyaw(yaw);
 for(int i=0;i<RIGN;i++){Q u{float(A[i*4]),float(A[i*4+1]),float(A[i*4+2]),float(A[i*4+3])},v{float(B[i*4]),float(B[i*4+1]),float(B[i*4+2]),float(B[i*4+3])};o.q[i]=qmul(y,nlerp(u,v,w));}
 float p[3];for(int i=0;i<3;i++)p[i]=c.p[size_t(a)*3+i]*(1-w)+c.p[size_t(a+1)*3+i]*w;p[2]-=forward;
 o.p[0]=x+cosf(yaw)*p[0]+sinf(yaw)*p[2];o.p[1]=p[1];o.p[2]=z-sinf(yaw)*p[0]+cosf(yaw)*p[2];o.ok=true;
}
static float ease(float t){return t*t*(3-2*t);}
static void seated(Person& p,Pose3& o);static Step choose(Person& p);
static void current(Person& p,Pose3& o){
 if(p.mode==RIDING){seated(p,o);return;}
 static const Clip* walk=&clips.at("walk");
 if(p.mode==WALK){ // les pas suivent la distance parcourue ; a l'arret, attente
  if(p.still){sample(clips.at("idle1"),fmodf(p.held,clips.at("idle1").len()),p.yaw,p.x,p.z,0,o);return;}
  float w=p.phase-floorf(p.phase);sample(*walk,w*walk->len(),p.yaw,p.x,p.z,w*walk->end(2),o);return;}
 if(p.mode==TURN){float w=p.t/p.clip->len();sample(*p.clip,p.t,p.yaw+(p.turn-p.ends)*ease(min(1.f,w)),p.x,p.z,0,o);return;}
 if(p.clip)sample(*p.clip,p.t,p.yaw,p.x,p.z,0,o);
}
static void crossfade(Person& p,float s=.35f){if(p.last.ok){p.from=p.last;p.blend=0;p.fade=s;}}
static void settle(Person& p){ // deplacement du geste reporte sur le point au sol
 if(!p.clip)return;float x=p.clip->end(0),z=p.clip->end(2);p.x+=cosf(p.yaw)*x+sinf(p.yaw)*z;p.z+=-sinf(p.yaw)*x+cosf(p.yaw)*z;}
static void play(Person& p,const char* n,float s=.4f){crossfade(p,s);auto i=clips.find(n);if(i==clips.end())i=clips.find("idle1");p.clip=&i->second;p.t=p.held=0;p.mode=ACT;}
static void freeWheel(Person& p){if(wheel.by==self(p))wheel.by=-1;p.queue.clear();}
static void begin(Person& p){p.seg=0;p.jt=0;p.wipeX=-1;if(p.cur.prop>=0)p.hand=p.cur.prop;play(p,p.cur.segs[0].clip,.45f);}
static bool spin(Person& p,float to,bool walk){ // demi-tour sur place si l'angle est grand
 float a=wrap(to-p.yaw),d=fabsf(a)*57.29578f;if(d<(walk?55:38))return false;crossfade(p,.3f);string n=string(a<0?"tl":"tr")+(d<75?"60":d<135?"90":"180");auto i=clips.find(n);if(i==clips.end())return false;
 p.clip=&i->second;p.ends=(a<0?-1:1)*(d<75?60:d<135?90:180)/57.29578f;p.turn=a;p.t=0;p.mode=TURN;p.toWalk=walk;return true;}
static float headingAt(const Person& p,float s){size_t i=1;while(i+1<p.path.size()&&p.len[i]<s)i++;auto&a=p.path[i-1];auto&b=p.path[i];return atan2f(b[0]-a[0],b[1]-a[1]);}
static void setPath(Person& p){p.path=route(self(p),p.x,p.z,p.cur.x,p.cur.z);p.len={0};for(size_t i=1;i<p.path.size();i++)p.len.push_back(p.len.back()+hypotf(p.path[i][0]-p.path[i-1][0],p.path[i][1]-p.path[i-1][1]));p.s=p.speed=p.blocked=0;}
static void walkNow(Person& p){crossfade(p,.35f);p.still=false;p.mode=WALK;p.phase=.02f;p.held=0;}
static void leave(Person& p){
 int old=p.mate;if(p.mode==ACT)p.mate=-1;(void)old;p.cur=choose(p);if((p.hand==PHONE&&p.cur.prop!=PHONE)||(p.hand==CUP&&p.cur.job))p.hand=NOTHING;if(p.hand==CLIPBOARD&&p.cur.job&&p.cur.job!=J_NOTE)p.hand=NOTHING;
 if(p.mate<0&&!p.cur.keep){ // place prise : patienter un peu plutot que de se coller a quelqu'un
  int me=self(p);auto taken=[&](float x,float z){for(int i=0;i<crewCount;i++){auto& o=crew[i];if(i==me||!o.placed)continue;if(hypotf(o.x-x,o.z-z)<.66f&&o.mode!=WALK)return true;if(o.mode==WALK&&hypotf(o.cur.x-x,o.cur.z-z)<.66f)return true;}return false;};
  if(taken(p.cur.x,p.cur.z)){if(p.tries++<5){Step t;t.x=p.x;t.z=p.z;t.yaw=p.yaw;t.segs={{any({"idle1","idle2","idle3"}),2.5f+rnd()*1.5f}};t.prop=-1;if(!taken(p.x,p.z)){p.queue.push_front(p.cur);p.cur=t;}}else{p.tries=0;if(wheel.by!=me){p.queue.clear();p.cur=choose(p);}}}else p.tries=0;}
 if(hypotf(p.cur.x-p.x,p.cur.z-p.z)<.12f){if(!spin(p,p.cur.yaw,false))begin(p);return;}
 setPath(p);if(!spin(p,headingAt(p,.25f),true))walkNow(p);
}
static void arrive(Person& p){p.flee=false;if(!spin(p,p.cur.yaw,false)){p.yaw=p.cur.yaw;begin(p);}}
static bool converse(Person& p){ // chacun son tour : l'un parle, l'autre ecoute
 if(p.mate<0)return false;auto& o=crew[p.mate];int me=self(p);if(p.mate>=crewCount||!o.placed||o.mode!=ACT||p.words>=6||o.words>=6){if(o.mate==me&&o.words<6)o.words=6;p.mate=-1;p.words=0;return false;}
 if(o.mate!=me){if(o.mate>=0||!aisle(o)){p.mate=-1;return false;}o.mate=me;o.words=0;o.saying=false;p.saying=true; // l'autre se tourne vers lui
  float a=atan2f(p.x-o.x,p.z-o.z);o.cur.segs={{"lis1"}};o.cur.yaw=a;o.cur.x=o.x;o.cur.z=o.z;o.seg=0;if(!spin(o,a,false)){o.yaw=a;play(o,"lis1");}}
 p.words++;p.saying=p.words==1?p.saying:!o.saying;play(p,p.saying?any({"talk1","talk2","talk3","show","talk1"}):any({"lis1","lis2","lis3","laugh","lis1"}));return true;
}
static void show(int i){ // la personne en cours de reglage vient devant la camera
 if(shown==i)return;int was=shown;shown=i;if(was>=0&&was<8)crew[was].skip=true;if(i<0||i>7||!rig.ok||!crew[i].placed)return;
 auto& p=crew[i];freeWheel(p);if(p.mode==ACT)settle(p);p.mate=-1;p.cur=stage();setPath(p);if(!spin(p,headingAt(p,.25f),true))walkNow(p);
}
static bool working(const Person& p);
// Bruits du travail en cours, cales sur les gestes
static void (*noise)(const char*,float,float,float,float)=nullptr;
static void sounds(Person& p,float dt,float jt0,int mode0,size_t seg0,float phase0,const Clip* clip0,float t0){
 if(!noise)return;auto at=[&](const char* k,V3 a,float g){noise(k,a.x,a.y,a.z,g);};V3 ft{p.x,.03f,p.z};
 if(p.mode==WALK&&!p.still){if(floorf(phase0*2+.36f)!=floorf(p.phase*2+.36f))at("pas",ft,.55f);return;}
 if(p.mode==TURN){for(float k:{.32f,.72f})if(p.clip==clip0&&t0<p.clip->len()*k&&p.t>=p.clip->len()*k)at("pas",ft,.35f);return;}
 if(p.mode==RIDING&&ride.who==self(p)){if(p.z>-6.3f&&p.x>-11.3f&&floorf(phase0*2+.36f)!=floorf(p.phase*2+.36f))at("pas",ft,.55f);return;}
 if(p.mode!=ACT)return;(void)dt;if(p.clip!=clip0||mode0!=ACT||seg0!=p.seg){if(p.clip&&p.seg<p.cur.segs.size()&&p.words<6){string c=p.cur.segs[p.seg].clip;V3 h{p.x,1.3f,p.z};if(c=="phone"&&p.seg==0&&p.mate<0)at("telephone",h,.5f);}}
 if(p.clip==clip0&&p.seg<p.cur.segs.size()&&string(p.cur.segs[p.seg].clip)=="drink"&&t0<1.9f&&p.t>=1.9f)at("boit",{p.x,1.5f,p.z},.6f);
 if(!working(p)||!(p.jt>jt0))return;float t=p.jt;auto beat=[&](float T,float o){return floorf((jt0-o)/T)!=floorf((t-o)/T);};auto hit=[&](float a){return jt0<a&&t>=a;};const Step& c=p.cur;
 switch(c.job){
 case J_NUT:if(p.hand==WRENCH&&fmodf(t+3,11.f)<9.2f){if(beat(1.55f,.90f))at("cliquet",c.at,1);if(beat(3.1f,.15f))at("serre",c.at,.7f);}break;
 case J_SCREW:if(p.hand==DRIVER&&fmodf(t+2,10.f)<8.4f&&beat(1.05f,.02f))at("vis",c.at,.8f);break;
 case J_WIPE:if(p.hand==CLOTH&&beat(1.0833f,.2f))at("chiffon",c.at,.8f);break;
 case J_PALM:if(c.need==NOTHING&&beat(2.992f,1.5f))at("pneu",c.at,.35f);break;
 case J_DRAWER:if(hit(.86f))at("tiroir+",c.at,1);if(hit(2.15f)||hit(2.40f))at("outil",c.at,.9f);if(hit(3.22f))at("tiroir-",c.at,1);break;
 case J_TYPE:if(beat(5.2f,.1f))at("clavier",c.at,.8f);break;
 case J_NOTE:if(p.seg==1){if(fmodf(t,7.f)<5.2f&&beat(1.7f,.2f))at("crayon",{p.x,1.2f,p.z},.7f);if(beat(7.f,5.7f))at("page",{p.x,1.2f,p.z},.7f);}break;}
}
static void advance(Person& p,float dt);
static void update(Person& p,float dt){
 float jt0=p.jt,ph=p.phase,t0=p.t;int m0=p.mode,by=wheel.by;size_t s0=p.seg;auto c0=p.clip;bool was=p.placed;advance(p,dt);
 if(was)sounds(p,dt,jt0,m0,s0,ph,c0,t0);if(noise&&by!=wheel.by&&(by==self(p)||wheel.by==self(p)))noise(wheel.by==self(p)?"roue+":"roue-",p.x,.4f,p.z,1);}
static bool working(const Person& p);
static void washTick(float dt){ // la boue s'en va la ou le chiffon passe ; quelqu'un vient s'en occuper apres le retour
 for(int b=1;b<4;b++){auto& m=mud[b];if(m.d<=0)continue;
#ifdef SALE
  (void)dt;m.alone=0;continue;
#endif
  if(!ready(b)&&!ride.st){m=Mud();continue;}int by=-1;for(int i=0;i<crewCount;i++)if(crew[i].placed&&crew[i].wash==b)by=i;
  for(int i=0;i<crewCount;i++){auto& p=crew[i];if(!p.placed||p.cur.job!=J_WIPE||p.cur.bay!=b||p.hand!=CLOTH||!working(p))continue;float x=(p.cur.side?1.f:-1.f)*.16f;int k=-1;for(int j=0;j<m.n;j++)if(fabsf(m.w[j][0]-x)<.01f&&fabsf(m.w[j][1]-p.cur.py)<.02f&&fabsf(m.w[j][2]-p.cur.pz)<.02f)k=j;if(k<0&&m.n<8){k=m.n++;m.w[k][0]=x;m.w[k][1]=p.cur.py;m.w[k][2]=p.cur.pz;m.w[k][3]=.04f;}if(k>=0)m.w[k][3]=min(.66f,m.w[k][3]+dt*.085f);m.done+=dt;}
  if(ride.st)continue;if(by<0||m.done>66){if(by<0)m.alone+=dt;if(m.done>66||m.alone>90)m.d-=dt/14;}if(m.d<=0){m=Mud();continue;}
  if(by<0&&m.alone>2){int w=-1;for(int pass=0;pass<3&&w<0;pass++)for(int k=0;k<crewCount;k++){int i=(k+int(rnd()*crewCount))%crewCount;auto& p=crew[i];if(p.placed&&p.fig&&p.mode==ACT&&p.role!=VISITOR&&(pass||p.role!=CHIEF)&&wheel.by!=i&&p.cur.job!=J_LIFT&&p.cur.job!=J_PUT&&shown!=i&&p.act!=2&&(p.tool==0||p.tool-1==CLOTH)&&(pass>1||i!=ride.last)&&p.mate<0&&!p.wash){w=i;break;}}
   if(w>=0){crew[w].wash=b;crew[w].skip=true;}}}
}
#include "ride.h"
static bool aside(Person& p){ // s'ecarter tout de suite
 float bx,bz;p.flee=false;if(!refuge(p,4,bx,bz)){if(!refuge(p,20,bx,bz))return false;if(!p.cur.keep)p.queue.push_front(p.cur);p.cur=pause_(bx,bz);p.yield=0;p.flee=true;setPath(p);walkNow(p);return true;}Step t=pause_(bx,bz);if(!p.cur.keep)p.queue.push_front(p.cur);p.cur=t;p.yield=0;p.flee=true;p.path={{p.x,p.z},{bx,bz}};p.len={0,hypotf(bx-p.x,bz-p.z)};p.s=p.speed=p.blocked=0;walkNow(p);return true;}
static void advance(Person& p,float dt){
 int me=self(p);
 if(!p.placed){p.footOk=p.shownOk=false;p.mate=-1;p.last.ok=false;p.blend=1;p.w[0]=p.w[1]=0;p.queue.clear();p.cur=choose(p);p.placed=true;p.mate=-1;p.x=p.cur.x;p.z=p.cur.z;p.yaw=p.cur.yaw;begin(p);if(p.clip->len()>4&&p.cur.segs.size()==1)p.t=rnd()*p.clip->len()*.5f;return;}
 p.blend=min(1.f,p.blend+dt/p.fade);if(p.mode==RIDING)return;
 if(p.mode==TURN){p.t+=dt*1.15f;if(p.t>=p.clip->len()){settle(p);p.yaw=wrap(p.yaw+p.turn);if(p.toWalk){p.path=route(me,p.x,p.z,p.cur.x,p.cur.z);setPath(p);walkNow(p);}else{p.yaw=p.cur.yaw;begin(p);}}return;}
 if(p.mode==ACT){
  p.t+=dt;p.held+=dt;float L=p.clip->len();auto& g=p.cur.segs[min(p.seg,p.cur.segs.size()-1)];bool done=p.t>=L,loop=g.dur>0&&p.mate<0;
  if(p.cur.job&&(p.seg>0||p.cur.segs.size()==1))p.jt+=dt;
  if(p.cur.job==J_DRAWER&&p.jt>2.35f&&p.hand!=p.cur.take)p.hand=p.cur.take;
  if(p.cur.job==J_LIFT&&p.seg==2&&wheel.by<0)wheel.by=me;if(p.cur.job==J_PUT&&wheel.by==me&&p.seg>=1){wheel.by=-1;wheel.home=p.cur.k;}
  if(p.skip&&(ride.st&&ride.who==me))p.skip=false;
  if(p.skip&&p.mate<0&&wheel.by!=me){p.skip=false;p.queue.clear();if(string(g.clip).rfind("cr",0)==0&&p.cur.segs.size()>2){if(p.seg+1<p.cur.segs.size()&&p.seg>0){settle(p);p.seg=p.cur.segs.size()-1;play(p,p.cur.segs[p.seg].clip,.5f);return;}}else{settle(p);leave(p);return;}}
  if(loop&&p.held>=g.dur)done=true;else if(loop&&done){settle(p);float h=p.held;play(p,g.clip,.3f);p.held=h;return;}
  if(!done)return;settle(p);if(p.mate>=0&&converse(p))return;
  if(++p.seg<p.cur.segs.size()&&p.words<6){play(p,p.cur.segs[p.seg].clip,.45f);return;}
  p.words=0;leave(p);return;
 }
 // marche
 float total=p.len.back(),left=total-p.s,v=.98f*(shown==me?1.45f:p.pace);if(left<.45f)v*=max(.35f,left/.45f);
 bool stop=false;for(int i=0;i<crewCount;i++){auto& o=crew[i];if(i==me||!o.placed)continue;float ox=o.x-p.x,oz=o.z-p.z,l=hypotf(ox,oz),ahead=ox*sinf(p.yaw)+oz*cosf(p.yaw);bool moving=o.mode==WALK&&o.speed>.1f;if(moving?i<me&&l<.85f&&ahead>.35f*l:l<.46f&&ahead>.75f*l)if(!(l>left+.35f))stop=true;}
 if(p.wait<0){p.wait=min(0.f,p.wait+dt);stop=false;}
 if(ride.st>=R_OFF&&ride.st<=R_BACK&&me!=ride.who&&shown!=me){ // laisser passer la moto : ne jamais entrer dans son passage, en sortir si on y est
  auto near_2=[&](float x,float z){if(!p.flee)return near__(x,z,2.9f);auto& r=ride;return seg_(x,z,V3{r.fx,0,r.fz},V3{r.fx+sinf(r.yaw)*r.base,0,r.fz+cosf(r.yaw)*r.base})+.25f;};float d0=near_2(p.x,p.z);if(d0<1.6f){float q=min(total,p.s+.22f);size_t i=1;while(i+1<p.path.size()&&p.len[i]<q)i++;float w=p.len[i]>p.len[i-1]?(q-p.len[i-1])/(p.len[i]-p.len[i-1]):1;float d1=near_2(p.path[i-1][0]+(p.path[i][0]-p.path[i-1][0])*w,p.path[i-1][1]+(p.path[i][1]-p.path[i-1][1])*w);
   if(d1<1.02f&&d1<d0+.004f){p.speed+=clamp(-p.speed,-3.2f*dt,0.f);p.held+=dt;p.yield+=dt;if(p.speed<.03f){if(!p.still){crossfade(p,.35f);p.still=true;p.held=0;}if(!p.flee&&d0<.97f&&p.yield>.25f){if(aside(p))return;p.yield=-1.2f;}if(p.yield>2.2f){p.yield=1;setPath(p);p.still=true;}}
    if(p.speed<.03f)return;v=0;stop=false;goto go_;}}}
 p.yield=max(0.f,p.yield-dt); // apres une longue attente, passer quand meme
 if(stop){p.blocked+=dt;p.wait+=dt;p.held+=dt;v=0;if(p.wait>3.5f){p.wait=-2.5f;p.blocked=0;}else if(p.blocked>1.4f)setPath(p);}else{p.blocked=0;if(p.wait>0)p.wait=max(0.f,p.wait-dt*.5f);}
 go_:
 p.speed+=clamp(v-p.speed,-3.2f*dt,2.4f*dt);{bool st=p.speed<.03f&&p.blocked>.2f;if(st!=p.still){crossfade(p,.35f);p.still=st;if(st)p.held=0;}}
 float ds=p.speed*dt;p.s=min(total,p.s+ds);p.phase+=ds/1.21f;
 size_t i=1;while(i+1<p.path.size()&&p.len[i]<p.s)i++;float w=p.len[i]>p.len[i-1]?(p.s-p.len[i-1])/(p.len[i]-p.len[i-1]):1;p.x=p.path[i-1][0]+(p.path[i][0]-p.path[i-1][0])*w;p.z=p.path[i-1][1]+(p.path[i][1]-p.path[i-1][1])*w;
 float e=wrap(headingAt(p,min(total,p.s+.18f))-p.yaw);p.yaw=wrap(p.yaw+e*min(1.f,dt*7));
 if(p.s>=total-.005f)arrive(p);
}
#ifdef SIM
static vector<X> lastD;
#endif
static bool working(const Person& p){size_t n=p.cur.segs.size();if(p.mode!=ACT||p.mate>=0||!p.cur.job||!p.clip)return false;if(n==1)return true;return p.seg==0?p.t>p.clip->len()*(p.cur.job==J_PUT?0.f:.62f):p.seg<n-1||p.cur.job==J_LIFT;}
static V3 homeLerp(const Person& p,V3 carry,V3& ax){ // roue entre le sol et les bras
 V3 h=homeAt(p.cur.k),f{sinf(p.yaw),0,cosf(p.yaw)};float w=1;if(p.mode==ACT&&p.cur.job==J_LIFT)w=p.seg<2?0:bell(p.t/p.clip->len(),.18f,.80f);else if(p.mode==ACT&&p.cur.job==J_PUT)w=p.seg>0?0:1-bell(p.t/p.clip->len(),.12f,.80f);
 if(p.mode!=ACT&&p.last.ok){f=turn(p.last.q[0],V3{0,0,1});f.y=0;f=norm(f);}ax=norm(mix3(homeAxis(p.cur.k),f,w));return mix3(h,carry,w);}
static void goals(Person& p,const Fig& f,const vector<X>& D,const Pose3& now,Goal* g){
 V3 F{sinf(p.yaw),0,cosf(p.yaw)},R{F.z,0,-F.x};if(rig.rest[26][0]<rig.rest[7][0])R=R*-1;const V3 U{0,1,0};const Step& c=p.cur;float t=p.jt;g[0]=g[1]=Goal();bool work=working(p);
 bool carry=wheel.by==self(p)||(work&&(c.job==J_LIFT||(c.job==J_PUT&&p.seg==0)));
 if(carry&&!(c.job==J_PUT&&p.mode==ACT&&p.seg>=2)){
  if(p.mode!=ACT){F=turn(now.q[0],V3{0,0,1});F.y=0;F=norm(F);R={F.z,0,-F.x};if(rig.rest[26][0]<rig.rest[7][0])R=R*-1;}
  V3 ax,C=homeLerp(p,V3{now.p[0],now.p[1]+.10f,now.p[2]}+F*.40f,ax);if(wheel.by==self(p)){wheel.c=C;wheel.axis=ax;}
  for(int s=0;s<2;s++){V3 r=s?R:R*-1;g[s].on=true;g[s].axes=2;g[s].loc={0,-.005f,.016f};V3 e=norm(r*.96f+U*.26f);g[s].p=C+e*(WR+.004f);g[s].la={0,0,1};g[s].wa=e*-1;g[s].lb={0,1,0};g[s].wb=F*.9f+U*.3f;}
  return;}
 if(ride.st&&ride.who==self(p)){auto& q=ride;bool sr=rig.rest[26][0]>rig.rest[7][0];(void)sr;
  if((q.st==R_BOX||q.st==R_CLOSE)&&there(p,.02f,-5.32f)&&p.jt>=0&&q.t>.25f&&q.t<1.5f){Goal& r=g[1];r.on=true;r.axes=2;r.loc={0,.075f,.020f};r.p=BOX+V3{0,q.want>.5f?0.f:-.075f,.012f+.03f*(1-bell(q.t,.6f,.9f))};r.la={0,0,1};r.wa={0,-.35f,-.94f};r.lb={0,1,0};r.wb={0,.90f,-.43f};return;}
  if(p.mode==RIDING){ // une main sur la poignee du cote du mecano, l'autre au milieu du guidon (ou sur la selle pres du support)
   V3 fw=bikeAt({0,0,-1},true),pr{F.z,0,-F.x};if(rig.rest[26][0]<rig.rest[7][0])pr=pr*-1;
   for(int s=0;s<2;s++){bool outer=dot(s?pr:pr*-1,bikeAt({q.side,0,0},true))>0;Goal& r=g[s];r.on=true;r.axes=2;r.loc={0,.028f,.026f};r.la={0,0,1};r.lb={0,1,0};
    V3 sd=bikeAt({q.side,0,0},true); // vers le mecano
    if(outer?!q.near_:!(q.rear_||q.far_))r.on=false;
    else if(!outer&&q.rear_){r.p=bikeAt(q.grab);r.loc={0,.020f,.022f};r.wa=norm(bikeAt({-q.side*.35f,.94f,0},true));r.wb=norm(bikeAt({-q.side,-.10f,.10f},true));} // sous le garde-boue arriere, paume vers le haut
    else{int h=(q.side>0)==outer;V3 ax=norm(bikeAt(barAt(q.axis[h],true),true));r.p=bikeAt(barAt(q.hold[h]));r.loc={0,-.010f,.027f};auto across=[&](V3 a){return norm(a-ax*dot(a,ax));};
     r.wa=across(V3{0,-1,0}+fw*(outer?.45f:.30f));r.wb=across(fw+V3{0,.15f,0})+(outer?sd*-.08f:sd*-.32f);}}}
  return;}
 if(!work)return;Goal &r=g[1],&l=g[0];
 switch(c.job){
 case J_NUT:if(p.hand==WRENCH){ // l'oeil de la cle reste sur l'ecrou, la main fait le va-et-vient
   float T=1.55f,ph=fmodf(t,T)/T,k=ph<.58f?ph/.58f:1-(ph-.58f)/.42f,lift=ph<.58f?0:sinf((ph-.58f)/.42f*PI)*.013f,rest=fmodf(t+3,11.f)>9.4f?.05f:0;k=ease(k);float a=c.phi+.36f*(.5f-k)*2;
   V3 e2=fabsf(c.in.y)>.5f?F*-1:U,h=R*cosf(a)+e2*sinf(a);r.on=true;r.axes=2;r.loc={.142f,.012f,.030f};r.p=c.at-c.in*(.007f+lift+rest);r.la={0,0,1};r.wa=c.in;r.lb={-1,0,0};r.wb=h;}
  break;
 case J_SCREW:if(p.hand==DRIVER){float T=1.05f,ph=fmodf(t,T)/T,k=ph<.55f?ease(ph/.55f):1-ease((ph-.55f)/.45f),lift=ph<.55f?0:sinf((ph-.55f)/.45f*PI)*.004f,rest=fmodf(t+2,10.f)>8.6f?.05f:0;
   r.on=true;r.axes=1;r.loc={DTIP[0],DTIP[1],DTIP[2]};r.la={DAX[0],DAX[1],DAX[2]};r.wa=norm(c.in+(fabsf(c.in.y)>.5f?F*.25f:U*-.12f));r.p=c.at-c.in*(.002f+lift+rest);r.roll=(k-.5f)*1.1f;}
  break;
 case J_WIPE:if(p.hand==CLOTH){float a=sinf(t*2.9f),b=sinf(t*1.27f+.6f);r.on=true;r.axes=1;r.loc={0,.045f,.030f};r.la={0,0,1};r.wa=c.in;
   if(c.in.y<-.5f)r.p=c.at+V3{a*.13f,0,b*.09f};
   else{float s=c.side?1.f:-1.f,y=c.py+b*.055f,z=c.pz+a*.095f,x=ready(c.bay)?stand[c.bay].skin->at(c.side,y,z,2):-1;if(x<.02f||x>.32f)x=p.wipeX;if(p.wipeX<0)p.wipeX=x;if(x>=0)p.wipeX+=clamp(x-p.wipeX,-.25f*frameDt,.25f*frameDt);r.p=toWorld(c.bay,{s*max(.02f,p.wipeX),y,z});}}
  break;
 case J_PALM:r.on=true;r.axes=1;r.loc={0,.030f,.014f};r.la={0,0,1};r.wa=c.in;r.p=c.at+V3{0,-.004f+.004f*sinf(t*1.4f),0};if(c.need==NOTHING)r.p=r.p-c.in*(.022f*max(0.f,sinf(t*2.1f)));break;
 case J_DRAWER:{int k=c.k;float o=bell(t,.9f,1.7f)*(1-bell(t,3.2f,4.0f));pulled[k]=true;slide[k]=.225f*o;V3 h{CARTX[k],.842f,1.487f-slide[k]};
   if(t<4.15f){l.on=true;l.axes=1;l.loc={0,.050f,.024f};l.p=h-R*.13f+V3{0,.004f,-.004f};l.la={0,0,1};l.wa=norm(F+U*-.35f);}
   if(t>1.35f&&t<3.15f){float d=bell(t,1.5f,2.3f)*(1-bell(t,2.5f,3.1f));r.on=true;r.axes=1;r.loc={0,.050f,.030f};r.p=V3{CARTX[k],.835f+.10f*(1-d),1.40f}+R*.10f;r.la={0,0,1};r.wa=norm(U*-1+F*.25f);}}
  break;
 case J_TYPE:for(int s=0;s<2;s++){float q=t*(s?6.1f:5.3f)+s*2;bool on=fmodf(t+s*.7f,5.2f)<4.0f;V3 e=s?R:R*-1;g[s].on=true;g[s].axes=2;g[s].loc={0,.055f,.034f};g[s].p=c.at+e*(.058f+.012f*sinf(q*.37f))+V3{0,on?.006f*max(0.f,sinf(q*2.2f)):.004f,.004f};g[s].la={0,0,1};g[s].wa={0,-1,0};g[s].lb={0,1,0};g[s].wb=norm(F+e*-.22f);}break;
 case J_NOTE:if(p.hand==CLIPBOARD&&p.seg==1){int h=f.where[LHAND];if(h<0)break;const X& L=D[h];const X& G=f.grip[0];auto P=[&](V3 a){return posX(L)+dirX(L,gripPt(G,a));};V3 N=dirX(L,colX(G,2)),V=dirX(L,colX(G,1));
   float line=fmodf(t*.55f,6.f),u=line-floorf(line);r.on=fmodf(t,7.f)<5.6f&&P({0,.068f,.03f}).y>.98f;r.axes=1;r.loc={PTIP[0],PTIP[1],PTIP[2]};r.p=P({(u-.5f)*.15f*(rig.rest[26][0]>0?-1:1),.15f-floorf(line)*.026f+.004f*sinf(t*17),.0445f+.002f*max(0.f,sinf(t*9))});r.la={PAX[0],PAX[1],PAX[2]};r.wa=norm(N*-.80f+V*.25f+R*-.35f);}
  break;
 }
 auto steady=[&](Goal& q,bool right){if(!q.on||q.axes!=1)return;q.axes=2;if(q.la.z>.9f){q.lb={0,1,0};q.wb=fabsf(q.wa.y)>.6f?F+(right?R*-.25f:R*.25f):U+F*.15f+(right?R*-.35f:R*.35f);}else{q.lb={0,0,1};q.wb=fabsf(q.wa.y)>.6f?R*-1+F*.35f:R*-.75f+U*-.65f;}};
 steady(r,true);
 if((c.job==J_NUT||c.job==J_SCREW||c.job==J_WIPE)&&r.on&&c.segs.size()==1){ // l'autre main se pose a cote, sur la moto ou l'etabli
  V3 a;bool ok=false,down=c.in.y<-.5f;if(down&&c.at.y>1){float ex=fabsf(c.at.x-PARTS[0].x)<1?PARTS[0].x:PARTS[1].x;a={ex-.135f,1.140f,2.785f};l.wa=norm(U*-1+F*.12f);ok=true;}else if(down){a=c.at+R*-.34f;l.wa=c.in;ok=true;}else if(ready(c.bay)&&c.bay&&c.in.y>-.5f&&c.at.z<1.5f){float s=c.side?1.f:-1.f;V3 e=toWorld(c.bay,{0,0,1},true);float d=dot(e,R)>0?-1.f:1.f;for(float o:{.27f,.22f,.32f})for(float y:{.03f,.09f,-.04f}){if(ok)break;float x=stand[c.bay].skin->at(c.side,c.py+y,c.pz+d*o,2);if(x>.04f&&x<.30f){a=toWorld(c.bay,{s*x,c.py+y,c.pz+d*o});l.wa=c.in;ok=true;}}}
  else if(c.at.z>2){float ex=fabsf(c.at.x-PARTS[0].x)<.45f?PARTS[0].x:fabsf(c.at.x-PARTS[1].x)<.45f?PARTS[1].x:0;if(ex){a={ex-.088f,.9135f+.262f,PARTS[0].z-.105f};l.wa=norm(V3{.95f,0,.22f});}else{a={c.at.x,bench(),2.585f};a=a+R*-.26f;l.wa={0,-1,0};}ok=true;}
  if(ok&&c.at.z>2&&c.job!=J_WIPE&&c.segs[0].clip==string("bolt2"))ok=false; // trop loin pour s'appuyer : la main garde le geste enregistre
  if(ok){l.on=true;l.axes=1;l.loc={0,.030f,.016f};l.la={0,0,1};l.p=a;}}
 steady(l,false);if(l.on&&c.at.z>2&&l.wa.x>.8f&&c.job!=J_WIPE)l.wb=F+U*.45f; // main gauche a plat contre le flanc du moteur, doigts vers l'avant
 if(p.mode==ACT&&c.job>=J_NUT&&c.job<=J_PALM)for(int q=0;q<2;q++)g[q].firm=g[q].on&&g[q].axes==2;
}
static void posed(Person& p,vector<X>& out){ // matrices os * inverse(liaison)
 auto& f=*p.fig;Pose3 now;current(p,now);if(!now.ok)now=p.last;
 if(p.blend<1&&p.from.ok){float t=ease(p.blend);for(int i=0;i<RIGN;i++)now.q[i]=nlerp(p.from.q[i],now.q[i],t);for(int i=0;i<3;i++)now.p[i]=p.from.p[i]+(now.p[i]-p.from.p[i])*t;}
 p.last=now;if(p.sink>1e-4f)now.p[1]-=p.sink;size_t B=f.map.size();static thread_local vector<X> D;D.resize(B);out.resize(f.pal.size());int root=0;while(root<int(B)&&f.map[root]<0)root++;
 float k=1;if(f.rider)k=f.hip/rig.rest[0][1];
 auto std3=[](const Q& q){float x=q.x,y=q.y,z=q.z,w=q.w;return X{1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w),2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w),2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y),0,0,0};};
 float s=p.size;
 auto fk=[&]{for(size_t i=0;i<B;i++){int m=f.map[i],a=f.par[i];
  if(m>=0)D[i]=mul(std3(now.q[m]),f.fix[i]);else if(a>=0&&int(i)>root)D[i]=D[a];else D[i]=mul(std3(now.q[0]),f.fix[i]);
  if(int(i)<=root||a<0||a<root){for(int j=0;j<3;j++)D[i][9+j]=now.p[j];D[i][10]=now.p[1]*k;if(int(i)!=root&&int(i)>root){float d[3],e[3];for(int j=0;j<3;j++)d[j]=f.at[i][j]-f.at[root][j];bikes::apply(D[root],d,e,true);for(int j=0;j<3;j++)D[i][9+j]=D[root][9+j]+e[j];}}
  else{float d[3],e[3];for(int j=0;j<3;j++)d[j]=f.at[i][j]-f.at[a][j];bikes::apply(D[a],d,e,true);for(int j=0;j<3;j++)D[i][9+j]=D[a][9+j]+e[j];}}};
 fk();
 { // mains au contact, buste penche si besoin, regard
  Goal g[2];goals(p,f,D,now,g);auto local=[&](V3 a){return V3{p.x+(a.x-p.x)/s,a.y/s,p.z+(a.z-p.z)/s};};bool any=false,held=wheel.by==self(p);
  V3 bf=turn(now.q[0],V3{0,0,1});bf.y=0;bf=norm(bf);V3 br{bf.z,0,-bf.x},bo{now.p[0],0,now.p[2]};auto in=[&](V3 a){return V3{dot(a,br),a.y,dot(a,bf)};};auto outw=[&](V3 a){return br*a.x+bf*a.z+V3{0,a.y,0};};
  for(int h=0;h<2;h++){
   if(g[h].on){ // le point suivi peut changer d'un coup : l'ecart s'efface en douceur
    if(p.w[h]>.05f&&!held){V3 was=p.wasOn[h]?bo+outw(p.raw[h]):p.goal[h].p-p.off[h];V3 j=was-g[h].p;if(len(j)>.02f)p.off[h]=p.off[h]+j;}else p.off[h]=V3{};
    p.raw[h]=in(g[h].p-bo);p.off[h]=p.off[h]*expf((p.mode==RIDING?-2.9f:-5.5f)*frameDt);p.goal[h]=g[h];p.goal[h].p=g[h].p+p.off[h];if(p.mode==RIDING){float l=len(p.off[h]);p.offL[h]=max(p.offL[h],l);if(l<.02f)p.offL[h]=l;float k=p.offL[h]>.06f?l/p.offL[h]:0;p.goal[h].p.y+=min(.11f,p.offL[h]*.3f)*4*k*(1-k);}p.keepP[h]=in(p.goal[h].p-bo);p.keepA[h]=in(g[h].wa);p.keepB[h]=in(g[h].wb);}
   else if(p.w[h]>0){p.goal[h].p=bo+outw(p.keepP[h]);p.goal[h].wa=outw(p.keepA[h]);p.goal[h].wb=outw(p.keepB[h]);p.off[h]=V3{};p.raw[h]=in(p.goal[h].p-bo);} // main relachee : elle suit le corps
   p.wasOn[h]=g[h].on;p.w[h]=clamp(p.w[h]+(g[h].on?(p.mode==RIDING?1.5f:2.2f):(p.mode==RIDING?-1.8f:-3.f))*frameDt,0.f,1.f);any|=p.w[h]>0;}
  bool look=false;if(p.mate>=0&&p.mode==ACT&&p.mate<crewCount&&crew[p.mate].last.ok){auto& o=crew[p.mate].last;V3 a{o.p[0],o.p[1]+.62f,o.p[2]};p.gazeAt=p.gazeW<.02f?a:mix3(p.gazeAt,a,min(1.f,frameDt*4));look=true;}
  else if(p.mode==ACT&&p.cur.gaze&&!p.cur.keep&&(p.cur.segs.size()==1||p.seg==1)&&!(p.cur.job==J_NOTE&&fmodf(p.jt,7.f)<5.6f)){V3 a=p.cur.look;p.gazeAt=p.gazeW<.02f?a:mix3(p.gazeAt,a,min(1.f,frameDt*4));look=true;}
  p.gazeW=clamp(p.gazeW+(look?1:-1)*frameDt*1.6f,0.f,1.f);
  if(any&&f.where[1]>=0){
   float used=0;Q sum_{0,0,0,1};for(int it=0;it<3;it++){Q dq{0,0,0,1};bool move=false;for(int h=0;h<2;h++){if(p.w[h]<=0||(!h&&p.mode==ACT&&p.cur.at.z>2&&p.w[1]>0&&p.cur.job>=J_NUT&&p.cur.job<=J_WIPE))continue;int o=h?26:7;int a=f.where[o],b=f.where[o+1],c=f.where[o+2];if(a<0||b<0||c<0)continue;V3 S=posX(D[a]),P=posX(D[f.where[1]]);float reach=(len(posX(D[b])-S)+len(posX(D[c])-posX(D[b])))*.90f+.07f;V3 T=local(p.goal[h].p)-S;float need=len(T)-reach;if(need<=0)continue;V3 arm_=S-P,ax=cross(arm_,T);if(len(ax)<1e-4f)continue;float an=min(.55f-used,need/max(.2f,len(arm_)))*ease(p.w[h]);if(an<=0)continue;used+=an;dq=qmul(spinq(ax,an),dq);move=true;}
    if(!move)break;sum_=qmul(dq,sum_);Q half=part(dq,p.mode==RIDING?0.f:.45f);now.q[1]=qmul(half,now.q[1]);for(int i=2;i<44;i++)now.q[i]=qmul(dq,now.q[i]);fk();}
   if(p.mode==RIDING){ // le buste se redresse et se penche sans a-coup
    Q s_=sum_;if(s_.w<0)s_={-s_.x,-s_.y,-s_.z,-s_.w};V3 R_=V3{s_.x,s_.y,s_.z}*2.f;R_=in(R_);V3 d_=R_-p.reach;p.reach=p.reach+d_*min(1.f,frameDt*(len(R_)>len(p.reach)?6.f:2.6f));V3 w_=outw(p.reach);float an=len(w_);Q want=an>1e-4f?spinq(w_,an):Q{0,0,0,1},fix_=qmul(want,Q{-sum_.x,-sum_.y,-sum_.z,sum_.w});for(int i=2;i<44;i++)now.q[i]=qmul(fix_,now.q[i]);sum_=want;used=an;fk();}
   else p.reach=V3{};
   if(p.mode==RIDING&&used>.01f){Q b=part(sum_,-.55f);if(f.where[4]>=0)now.q[4]=qmul(part(b,.5f),now.q[4]);now.q[5]=qmul(b,now.q[5]);fk();} // le regard reste devant
   }
  { // la tete reste a distance de la moto : le buste recule
   float need=0;V3 dir{};int hb=f.where[5];if(hb>=0&&p.mode==ACT&&p.cur.bay&&ready(p.cur.bay)&&p.cur.job){V3 H=posX(D[hb])+turn(now.q[5],V3{0,.08f,.04f});H={p.x+(H.x-p.x)*s,H.y*s,p.z+(H.z-p.z)*s};int b=p.cur.bay;V3 o=toWorld(b,{0,0,0}),ex=toWorld(b,{1,0,0},true),ez=toWorld(b,{0,0,1},true),d=H-o;float lx=dot(d,ex),lz=dot(d,ez);int sd=p.cur.side;float sg=sd?1.f:-1.f,far_=-1;for(float dy:{-.12f,0.f,.10f})for(float dz:{-.11f,0.f,.11f})far_=max(far_,stand[b].skin->at(sd,H.y+dy,lz+dz,2));if(far_>0){need=clamp(far_+.265f-lx*sg,0.f,.50f);dir=ex*sg;}}
   p.lean+=clamp(need-p.lean,-.5f*frameDt,.9f*frameDt);if(p.lean>.004f&&f.where[1]>=0){if(need<=0)dir=V3{-sinf(p.yaw),0,-cosf(p.yaw)};V3 P=posX(D[f.where[1]]),H=posX(D[hb>=0?hb:f.where[1]]),u=H-P;float l=max(.25f,len(u));V3 ax=cross(u,dir);if(len(ax)>1e-3f){Q dq=spinq(norm(ax),min(.75f,p.lean/l));now.q[1]=qmul(part(dq,.45f),now.q[1]);for(int i=2;i<44;i++)now.q[i]=qmul(dq,now.q[i]);if(f.where[5]>=0){Q back=part(dq,-.6f);now.q[5]=qmul(back,now.q[5]);}fk();any=true;}}}
  if(f.where[1]>=0){
   for(int h=0;h<2;h++)if(p.w[h]>0){Goal q=p.goal[h];q.p=local(q.p);arm(f,D,now.q,h,q,ease(p.w[h]),p.swivel[h],frameDt);}
  }
  for(int h=0;h<2;h++){ // doigts refermes sur ce que la main tient
   int o=h?19:0,w=f.where[9+o];if(w<0)continue;const float *a=nullptr;static const float WR_[3]={1.15f,1.30f,.70f},DR[3]={.95f,1.10f,.60f},CL[3]={.40f,.55f,.30f},PA[3]={.16f,.22f,.14f},TY[3]={.42f,.55f,.25f},WH_[3]={.55f,.50f,.30f},BO[3]={.75f,.85f,.45f};
   if(held)a=WH_;else if(p.mode==RIDING&&p.w[h]>.2f)a=DR;else if(h&&p.hand==WRENCH)a=WR_;else if(h&&p.hand==DRIVER)a=DR;else if(!h&&p.hand==CLIPBOARD)a=nullptr;else if(h&&p.hand==CLOTH)a=CL;else if(p.w[h]>.3f)a=p.cur.job==J_TYPE?TY:p.cur.job==J_DRAWER?BO:PA;
   if(a)for(int k=0;k<3;k++)p.bend[h][k]+=(a[k]-p.bend[h][k])*min(1.f,frameDt*6);p.bendW[h]=clamp(p.bendW[h]+(a?3.f:-3.f)*frameDt,0.f,1.f);if(p.bendW[h]<=0)continue;
   V3 ax=norm(dirX(f.fix[w],colX(f.grip[h],0))),dv=dirX(f.fix[w],colX(f.grip[h],1)),nn=dirX(f.fix[w],colX(f.grip[h],2));if(dot(cross(ax,dv),nn)<0)ax=ax*-1;
   for(int q=0;q<4;q++){float sum=0;for(int k=0;k<3;k++){sum+=p.bend[h][k]*(1+.06f*(q-1.5f));int i=13+o+3*q+k;now.q[i]=nlerp(now.q[i],qmul(now.q[9+o],spinq(ax,sum)),ease(p.bendW[h]));}}any=true;}

  if(p.gazeW>0&&f.where[5]>=0){V3 H=posX(D[f.where[5]])+V3{0,.08f,0},d=norm(local(p.gazeAt)-H),z=turn(now.q[5],V3{0,0,1});Q r=rotq(z,d);if(r.w<0)r={-r.x,-r.y,-r.z,-r.w};float an=2*acosf(min(1.f,r.w)),lim=.62f;r=part(r,(an>lim?lim/an:1.f)*ease(p.gazeW)*.9f);now.q[4]=qmul(part(r,.45f),now.q[4]);now.q[5]=qmul(r,now.q[5]);any=true;}
  if(any)fk();
  { // pieds : un appui reste ou il est pose
   if(p.footOk&&hypotf(p.x-p.shownX,p.z-p.shownZ)>.5f)p.footOk=p.shownOk=false;p.shownX=p.x;p.shownZ=p.z;bool step=false;float sink_=0;
   for(int h=0;h<2;h++){int U=h?48:44,b=f.where[U+2];if(b<0)continue;V3 F=posX(D[b]);float dt=max(frameDt,.001f);if(!p.footOk){p.footWas[h]=F;p.footOff[h]=V3{};p.plant[h]=false;}
    V3 v=(F-p.footWas[h])*(1/dt);p.footWas[h]=F;float base=f.at[b][1],hv=hypotf(v.x,v.z);bool low_=F.y<base+.035f&&fabsf(v.y)<.35f;V3 pos=F+p.footOff[h];float gap=p.plant[h]?hypotf(p.foot[h].x-F.x,p.foot[h].z-F.z):0;
    p.rest_[h]=max(0.f,p.rest_[h]-dt);if(!p.plant[h]&&low_&&hv<.35f&&p.rest_[h]<=0){p.plant[h]=true;p.foot[h]=pos;gap=hypotf(pos.x-F.x,pos.z-F.z);}
    if(p.plant[h]&&(!low_||gap>(p.mode==RIDING&&ride.vv<.05f?.40f:.13f)||hv>1.1f)){p.plant[h]=false;if(low_)p.rest_[h]=.30f;p.footOff[h]=p.foot[h]-F;p.footOff[h].y=0;}
    if(p.plant[h]){p.footOff[h]=p.foot[h]-F;p.footOff[h].y=0;pos=F+p.footOff[h];if(gap>.05f)p.foot[h]=p.foot[h]+(F-p.foot[h])*min(1.f,dt*.35f);}
    else{p.footOff[h]=p.footOff[h]*expf(-7*dt);pos=F+p.footOff[h];}
    if(p.mode==RIDING||p.stepT[h]>0){ // a l'arret, un petit pas remet le pied sous le corps
     if(p.stepT[h]<=0&&p.stepT[1-h]<=0&&p.plant[h]&&ride.vv<.05f&&p.mode==RIDING&&gap>.055f&&ride.clock>.3f){p.stepT[h]=1;p.stepA[h]=p.footOff[h];}
     if(p.stepT[h]>0){p.stepT[h]=max(0.f,p.stepT[h]-dt/(len(p.stepA[h])>.12f?.36f:.46f));float k=1-p.stepT[h];p.footOff[h]=p.stepA[h]*(1-ease(k));pos=F+p.footOff[h];p.foot[h]=pos;p.plant[h]=true;pos.y+=.050f*sinf(k*PI);p.footOff[h].y=0;}}
    pos.y+=p.sink;if(p.mode==RIDING&&f.where[U+1]>=0){V3 S=posX(D[f.where[U]]);float L=(len(posX(D[f.where[U+1]])-S)+len(F-posX(D[f.where[U+1]])))*.992f,r=hypotf(pos.x-S.x,pos.z-S.z);if(r<L)sink_=max(sink_,(S.y+p.sink-pos.y)-sqrtf(L*L-r*r));}
    if(len(p.footOff[h])>.0015f||p.sink>5e-4f||p.stepT[h]>0){leg(f,D,now.q,U,pos,1);step=true;}}
   bool lifts=p.mode==RIDING&&ride.who==self(p);p.sink+=(max(clamp(sink_,0.f,.07f),lifts?ride.crouch:0.f)-p.sink)*min(1.f,frameDt*9);if(p.sink<2e-4f)p.sink=0;
   p.footOk=true;if(step)fk();}
  { // aucune articulation ne tourne plus vite qu'un vrai corps
   if(p.shownOk){bool cut=false;for(int i=0;i<RIGN;i++){Q a=p.shownQ[i],b=now.q[i];float d=fabsf(a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w),an=2*acosf(min(1.f,d)),lim=(i>=29&&i<44)||(i>=10&&i<25)?22.f:i==28||i==9||i>=44?16.f:12.f;
#ifdef RIDETEST
 lim*=40;
#endif
 lim*=max(frameDt,.001f);if(an>lim){now.q[i]=nlerp(a,b,lim/an);cut=true;}}if(cut)fk();}
   p.shownQ=now.q;p.shownOk=true;}
#ifdef FILM
  if(ride.st>=R_OFF&&ride.who==self(p)){static ofstream o("film.csv");auto P=[&](int r){V3 v=f.where[r]>=0?posX(D[f.where[r]]):V3{};o<<v.x<<","<<v.y<<","<<v.z<<",";};o<<ride.st<<","<<ride.t<<","<<ride.s<<","<<ride.v<<","<<ride.x<<","<<ride.z<<","<<ride.yaw<<","<<ride.roll<<",";for(int r:{0,1,3,5,7,8,9,26,27,28,44,45,46,48,49,50})P(r);for(int h=0;h<2;h++){V3 g=p.goal[h].p;o<<g.x<<","<<g.y<<","<<g.z<<","<<p.w[h]<<",";}o<<"\n";o.flush();}
#endif
 }
#ifdef SIM
 lastD=D;
#endif
 for(size_t i=0;i<f.pal.size();i++){int b=f.pal[i];X m=D[b];float e[3];bikes::apply(m,f.at[b].data(),e,true);for(int j=0;j<3;j++)m[9+j]-=e[j];
  if(s!=1){for(int j=0;j<9;j++)m[j]*=s;m[9]=p.x+(m[9]-p.x)*s;m[10]*=s;m[11]=p.z+(m[11]-p.z)*s;}out[i]=m;}
}
// ---- Objets mobiles : tiroirs, roue, pieces sur l'etabli ----
enum{K_STILL,K_DRAWER,K_HOLE=4,K_WHEEL=7,K_DOOR,K_BACK=K_DOOR+5,K_N=K_BACK+2};
static shared_ptr<Fig> kitModel(){
 auto f=make_shared<Fig>();for(int i=0;i<K_N;i++){f->bone.push_back("k");f->par.push_back(-1);f->map.push_back(-1);f->fix.push_back(bikes::ident());f->at.push_back({0,0,0});}
 const float red[3]={.60f,.035f,.045f},dark[3]={.105f,.11f,.12f},alu[3]={.62f,.63f,.65f},st[3]={.70f,.72f,.75f},hole[3]={.012f,.012f,.014f},rub[3]={.035f,.035f,.038f},foam[3]={.05f,.05f,.055f},wood[3]={.42f,.27f,.15f},gold[3]={.72f,.50f,.18f};
 X I=bikes::ident();
 for(int k=0;k<3;k++){Shape S{*f,K_DRAWER+k,I};float x=CARTX[k];const float* c=k==1?dark:red;S.box({x,.8225f,1.514f},{.65f,.067f,.022f},c,0);S.box({x,.842f,1.498f},{.61f,.014f,.014f},alu,0);S.box({x,.792f,1.735f},{.62f,.005f,.42f},foam,0);for(int s=-1;s<=1;s+=2)S.box({x+s*.312f,.815f,1.735f},{.005f,.045f,.42f},c,0);
  for(int i=0;i<6;i++)S.box({x-.26f+i*.045f,.800f,1.62f},{.013f,.007f,.15f-.012f*i},st,0);for(int i=0;i<4;i++){S.tube({x+.06f+i*.055f,.806f,1.55f},{x+.06f+i*.055f,.806f,1.64f},.012f,.011f,i%2?dark:red,0,10);S.tube({x+.06f+i*.055f,.806f,1.64f},{x+.06f+i*.055f,.806f,1.72f},.0035f,.0035f,st,0,8);}
  Shape H{*f,K_HOLE+k,I};H.box({x,.8225f,1.4975f},{.652f,.072f,.0125f},hole,0);}
 {Shape S{*f,K_WHEEL,I};S.ring({0,0,0},.283f,.050f,rub,0,48,10);for(int i=0;i<40;i++){float a=i*6.2831853f/40;Shape T{*f,K_WHEEL,X{-sinf(a),cosf(a),0,cosf(a),sinf(a),0,0,0,1,cosf(a)*.329f,sinf(a)*.329f,0}};for(int s=-1;s<=1;s+=2)T.box({0,i%2?-.012f:0,s*(i%2?.034f:.015f)},{.024f,.016f,.018f},rub,0);}
  S.ring({0,0,0},.235f,.014f,dark,0,40,8);S.tube({0,0,-.055f},{0,0,.055f},.024f,.024f,red,0,16);S.tube({0,0,-.062f},{0,0,.062f},.011f,.011f,alu,0,12);S.ring({0,0,.060f},.095f,.0045f,st,0,28,6);for(int i=0;i<6;i++){float a=i*1.0472f;S.tube({cosf(a)*.022f,sinf(a)*.022f,.058f},{cosf(a)*.094f,sinf(a)*.094f,.060f},.004f,.004f,st,0,6);}
  for(int i=0;i<32;i++){float a=i*6.2831853f/32,b=a+(i%4<2?.55f:-.55f),z=i%2?.045f:-.045f;S.tube({cosf(b)*.024f,sinf(b)*.024f,z},{cosf(a)*.228f,sinf(a)*.228f,0},.0016f,.0016f,st,0,5);}}
 { // porte sectionnelle : cinq panneaux
  auto q=_binary_porte_bin_start;int nv,ni;memcpy(&nv,q,4);memcpy(&ni,q+4,4);auto fv=(const float*)(q+8);auto fi=(const uint32_t*)(q+8+size_t(nv)*36);bikes::Tex t;
  if(picture(_binary_porte_jpg_start,_binary_porte_jpg_end-_binary_porte_jpg_start,nullptr,2048,false,t)){t.full=true;f->tex.push_back(move(t));Part P;P.tex=int(f->tex.size())-1;uint32_t b=uint32_t(f->v.size());for(int k=0;k<nv;k++){Vtx v={};copy(fv+k*9,fv+k*9+8,v.p);v.b[0]=float(K_DOOR+int(fv[k*9+8]));v.w[0]=1;f->v.push_back(v);}for(int k=0;k<ni;k++)P.ix.push_back(fi[k]+b);f->parts.push_back(move(P));}}
 { // moteur ouvert : modele a part, pose sur son berceau
  auto q=_binary_moteur_bin_start;int nv,ni;memcpy(&nv,q,4);memcpy(&ni,q+4,4);auto fv=(const float*)(q+8);auto fi=(const uint32_t*)(q+8+size_t(nv)*32);bikes::Tex t;
  if(picture(_binary_moteur_jpg_start,_binary_moteur_jpg_end-_binary_moteur_jpg_start,nullptr,2048,false,t)){t.full=true;f->tex.push_back(move(t));Part P;P.tex=int(f->tex.size())-1;for(auto& c:PARTS){uint32_t b=uint32_t(f->v.size());for(int k=0;k<nv;k++){Vtx v={};copy(fv+k*8,fv+k*8+8,v.p);v.p[0]+=c.x;v.p[1]+=.9135f;v.p[2]+=c.z;v.b[0]=float(K_STILL);v.w[0]=1;f->v.push_back(v);}for(int k=0;k<ni;k++)P.ix.push_back(fi[k]+b);}f->parts.push_back(move(P));}}
 {Shape S{*f,K_STILL,X{1,0,0,0,1,0,0,0,1,VISE.x,VISE.y,2.652f}};S.ring({0,0,0},.078f,.007f,alu,0,36,6);S.tube({0,0,-.004f},{0,0,.004f},.072f,.072f,alu,0,30);for(int i=0;i<24;i++){float a=i*.261799f;Shape T{*f,K_STILL,X{-sinf(a),cosf(a),0,cosf(a),sinf(a),0,0,0,1,VISE.x+cosf(a)*.087f,VISE.y+sinf(a)*.087f,2.652f}};T.box({0,0,0},{.011f,.014f,.006f},alu,0);}
  S.tube({0,0,-.013f},{0,0,-.003f},.013f,.013f,st,0,6);for(int i=0;i<5;i++){float a=i*1.2566f+.3f;S.tube({cosf(a)*.045f,sinf(a)*.045f,-.010f},{cosf(a)*.045f,sinf(a)*.045f,-.003f},.008f,.008f,st,0,6);}}
 for(int i=0;i<K_N;i++)f->pal.push_back(i);return f;
}
static void kitPose(vector<X>& o){
 o.assign(K_N,bikes::ident());for(int k=0;k<3;k++){if(!pulled[k])slide[k]=max(0.f,slide[k]-frameDt*.5f);pulled[k]=false;bool open=slide[k]>.002f;o[K_DRAWER+k][11]=-slide[k];if(!open){o[K_DRAWER+k][10]=-9;o[K_HOLE+k][10]=-9;}}
 {const float H=3.1f,ph=H/5,Rr=.20f,Y=-5.98f,arc=Rr*PI/2;float l=ride.door*(H+.12f);auto pt=[&](float s,float& y,float& z,float& a){if(s<=H-.02f){y=s;z=Y;a=0;}else if(s<H-.02f+arc){float u=(s-H+.02f)/Rr;y=H-.02f+Rr*sinf(u);z=Y+Rr*(1-cosf(u));a=u;}else{y=H-.02f+Rr;z=Y+Rr+(s-H+.02f-arc);a=PI/2;}};
  for(int k=0;k<5;k++){float y0,z0,a0,y1,z1,a1;pt(k*ph+l,y0,z0,a0);pt((k+1)*ph+l,y1,z1,a1);float a=atan2f(z1-z0,y1-y0),c=cosf(a),s=sinf(a);o[K_DOOR+k]={1,0,0,0,c,-s,0,s,c,0,y0-c*(k*ph)+s*Y,z0-s*(k*ph)-c*Y};}}
 {float th=1.62f*ease(ride.door2),c=cosf(th),s=sinf(th);const float hx=-11.012f,h0=-5.21f,h1=-3.51f;auto leaf=[&](int k,float hz,float s){o[K_BACK+k]={c,0,-s,0,1,0,s,0,c,hx-(c*hx-s*hz),0,hz-(s*hx+c*hz)};};leaf(0,h0,s);leaf(1,h1,-s);}
 if(wheel.by<0){wheel.c=homeAt(wheel.home);wheel.axis=homeAxis(wheel.home);}V3 z=norm(wheel.axis),x=norm(cross({0,1,0},z)),y=cross(z,x);o[K_WHEEL]={x.x,y.x,z.x,x.y,y.y,z.y,x.z,y.z,z.z,wheel.c.x,wheel.c.y,wheel.c.z};
}
