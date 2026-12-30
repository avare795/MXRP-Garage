// Repliques exactes : la moto et le pilote du jeu sont redessines par la carte graphique avec leurs propres pieces.
// Rien n'est lu dans les fichiers ni enregistre sur le disque : la replique vit tant que le jeu garde ces pieces chargees.
namespace replica{
typedef void(APIENTRY*GetUF)(GLuint,GLint,GLfloat*);typedef void(APIENTRY*GetUI)(GLuint,GLint,GLint*);typedef void(APIENTRY*ActU)(GLuint,GLuint,GLsizei,GLsizei*,GLint*,GLenum*,char*);
typedef void(APIENTRY*UF)(GLint,GLsizei,const GLfloat*);typedef void(APIENTRY*UIv)(GLint,GLsizei,const GLint*);typedef void(APIENTRY*UM)(GLint,GLsizei,GLboolean,const GLfloat*);
struct Uni{string name;GLint loc;GLenum type;int n,comp;vector<GLint> at;};
struct Prog{vector<Uni> u;bool ok=false;};static map<GLuint,Prog> progs;
struct Part{GLuint list=0,prog=0;int count=0;float w[16];GLuint t2[8]={},tc[4]={};vector<vector<float>> val;GLboolean blend=0,alpha=0,cull=0,dmask=1,light=0;GLint bs=1,bd=0,af=0x207;float ar=0,col[4],ma[4],md[4],ms[4],me[4],sh=0;bool skin=false;};
struct Copy{vector<Part> parts;size_t sign=0;vector<set<GLuint>> dummy;};
static Copy bike,rider;static bool wantBike=false,wantRider=false;static string state,stateR;static bool manne[3]={};static atomic<int> again{0};
struct Track{float w[12]={};int still=0,seen=0;unsigned long long last=0;GLuint tex=0;bool skin=false;};static map<pair<int,int>,Track> tracks;static map<int,int> nth;
static int why[5]={};static bool part_=false;static int recording=0; // 1 moto, 2 pilote, pendant une image
static Copy fresh;static HGLRC ctx=nullptr;static float spot[3]={};static size_t lastB=0,lastR=0;static int sameB=0,sameR=0,failB=0,failR=0;
static int comps(GLenum t){switch(t){case GL_FLOAT:return 1;case 0x8B50:return 2;case 0x8B51:return 3;case 0x8B52:return 4;case 0x8B5A:return 104;case 0x8B5B:return 109;case 0x8B5C:return 116;case 0x8B66:return 212;case 0x8B68:return 312;case GL_INT:case 0x8B56:return -1;case 0x8B53:return -2;case 0x8B54:return -3;case 0x8B55:return -4;default:return 0;}}
static Prog& program_(GLuint id){auto& p=progs[id];if(p.ok)return p;p.ok=true;auto iv=proc<void(APIENTRY*)(GLuint,GLenum,GLint*)>("glGetProgramiv");auto au=proc<ActU>("glGetActiveUniform");auto ul=proc<GLint(APIENTRY*)(GLuint,const char*)>("glGetUniformLocation");if(!iv||!au||!ul)return p;
 GLint n=0;iv(id,0x8B86,&n);for(int i=0;i<n&&i<400;i++){char s[200]={};GLsizei l=0;GLint z=0;GLenum t=0;au(id,GLuint(i),199,&l,&z,&t,s);string k=s;if(k.rfind("gl_",0)==0)continue;Uni u;u.type=t;u.comp=comps(t);if(!u.comp)continue;u.n=z;u.loc=ul(id,s);if(u.loc<0)continue;auto b=k.rfind("[0]");if(b!=string::npos)k=k.substr(0,b);u.name=k;for(int j=0;j<z;j++)u.at.push_back(j?ul(id,(k+"["+to_string(j)+"]").c_str()):u.loc);p.u.push_back(u);}return p;}
static int cells(const Uni& u){int c=u.comp;return c<0?-c:c>300?12:c>200?12:c>100?c-100:c;}
static vector<vector<float>> grab(GLuint id){auto& p=program_(id);static auto gf=proc<GetUF>("glGetUniformfv");vector<vector<float>> r;if(!gf)return r;for(auto& u:p.u){int c=cells(u);vector<float> v(size_t(c)*u.n,0.f);for(int j=0;j<u.n;j++)if(u.at[j]>=0){float q[16]={};gf(id,u.at[j],q);copy(q,q+c,v.begin()+j*c);}r.push_back(move(v));}return r;}
static void put(GLuint id,const vector<vector<float>>& v,const vector<char>* only=nullptr){auto& p=program_(id);static UF f1=proc<UF>("glUniform1fv"),f2=proc<UF>("glUniform2fv"),f3=proc<UF>("glUniform3fv"),f4=proc<UF>("glUniform4fv");static UIv i1=proc<UIv>("glUniform1iv"),i2=proc<UIv>("glUniform2iv"),i3=proc<UIv>("glUniform3iv"),i4=proc<UIv>("glUniform4iv");static UM m2=proc<UM>("glUniformMatrix2fv"),m3=proc<UM>("glUniformMatrix3fv"),m4=proc<UM>("glUniformMatrix4fv"),m24=proc<UM>("glUniformMatrix3x4fv"),m43=proc<UM>("glUniformMatrix4x3fv");
 for(size_t k=0;k<p.u.size()&&k<v.size();k++){if(only&&!(*only)[k])continue;auto& u=p.u[k];auto d=v[k].data();if(u.comp<0){vector<GLint> q(v[k].size());for(size_t i=0;i<q.size();i++)q[i]=GLint(lroundf(d[i]));(u.comp==-1?i1:u.comp==-2?i2:u.comp==-3?i3:i4)(u.loc,u.n,q.data());continue;}
  switch(u.comp){case 1:f1(u.loc,u.n,d);break;case 2:f2(u.loc,u.n,d);break;case 3:f3(u.loc,u.n,d);break;case 4:f4(u.loc,u.n,d);break;case 104:m2(u.loc,u.n,0,d);break;case 109:m3(u.loc,u.n,0,d);break;case 116:m4(u.loc,u.n,0,d);break;case 212:if(m24)m24(u.loc,u.n,0,d);break;case 312:if(m43)m43(u.loc,u.n,0,d);break;}}}
static void drop(Copy& c){for(auto& p:c.parts)if(p.list)glDeleteLists(p.list,1);c.parts.clear();c.sign=0;}
#ifdef TOUR
#define COPIED tour::copied=!bike.parts.empty();
#else
#define COPIED
#endif
static void lost(){bike.parts.clear();rider.parts.clear();bike.sign=rider.sign=0;progs.clear();tracks.clear();}
static bool alive(Copy& c){for(auto& p:c.parts)for(int i=0;i<8;i++)if(p.t2[i]&&!glIsTexture(p.t2[i]))return false;return !c.parts.empty();}
// Matrice de l'objet dans le repere du garage
static void local(const float* a,float* w){for(int i=0;i<3;i++){for(int j=0;j<3;j++){w[i*3+j]=0;for(int q=0;q<3;q++)w[i*3+j]+=M[i*4+q]*a[j*4+q];}w[9+i]=0;for(int q=0;q<3;q++)w[9+i]+=M[i*4+q]*(a[12+q]-M[12+q]);}}
static float heldH[2]={},heldT=0;static float HOME[2]={1.02f,-.60f},turnH=0;static float anchor[2]={99,99};static int calm=0; // place et direction du pilote, mesurees quand sa tete ne bouge presque plus
template<class F> static void before(int count,F&& real){ // appele juste avant chaque dessin du jeu
 if(off||riding||slot>=0||count<3||!(armed||stage==4)||(!wantBike&&!wantRider&&!recording))return;
 GLint pr=0;glGetIntegerv(0x8B8D,&pr);if(!pr){why[0]++;return;}float a[16];glGetFloatv(GL_PROJECTION_MATRIX,a);if(!same(a,P)){why[1]++;return;}GLint fb=0;glGetIntegerv(0x8CA6,&fb);if(fb!=sceneFbo){why[2]++;return;}why[3]++;glGetFloatv(GL_MODELVIEW_MATRIX,a);
 Track z;z.skin=same(a,M);if(z.skin){z.w[0]=z.w[4]=z.w[8]=1;}else local(a,z.w);int k=nth[count]++;auto& t=tracks[{count,k}];GLint tx=0,un=0;auto act=proc<void(APIENTRY*)(GLenum)>("glActiveTexture");glGetIntegerv(0x84E0,&un);if(un!=0x84C0)act(0x84C0);glGetIntegerv(GL_TEXTURE_BINDING_2D,&tx);if(un!=0x84C0)act(GLenum(un));
 float e=0;for(int i=0;i<12;i++)e=max(e,fabsf(t.w[i]-z.w[i]));if(t.last+1!=frames)t.still=0;t.still=e<3e-5f&&t.skin==z.skin?t.still+1:0;copy(z.w,z.w+12,t.w);t.skin=z.skin;t.last=frames;t.tex=GLuint(tx);t.seen++;
 bool near_=fabsf(z.w[9])<.50f&&fabsf(z.w[11])<1.35f&&z.w[10]>-.2f&&z.w[10]<1.6f,isBike=!z.skin&&near_&&t.still>=20,isRider=z.skin||(!isBike&&t.seen>25&&t.still<20&&hypotf(z.w[9]-HOME[0],z.w[11]-HOME[1])<.75f&&z.w[10]>-.1f&&z.w[10]<2.2f);
 if(!(recording==1&&isBike)&&!(recording==2&&isRider))return;
 Part p;p.skin=z.skin;p.prog=GLuint(pr);p.count=count;for(int i=0;i<16;i++)p.w[i]=0;p.w[15]=1;for(int i=0;i<3;i++){for(int j=0;j<3;j++)p.w[j*4+i]=z.w[i*3+j];p.w[12+i]=z.w[9+i];}
 for(int i=0;i<8;i++){act(0x84C0+i);GLint q=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&q);p.t2[i]=GLuint(q);if(i<4){glGetIntegerv(0x8514,&q);p.tc[i]=GLuint(q);}}act(GLenum(un));
 p.blend=glIsEnabled(GL_BLEND);p.alpha=glIsEnabled(GL_ALPHA_TEST);p.cull=glIsEnabled(GL_CULL_FACE);p.light=glIsEnabled(GL_LIGHTING);glGetBooleanv(GL_DEPTH_WRITEMASK,&p.dmask);glGetIntegerv(GL_BLEND_SRC,&p.bs);glGetIntegerv(GL_BLEND_DST,&p.bd);glGetIntegerv(GL_ALPHA_TEST_FUNC,&p.af);glGetFloatv(GL_ALPHA_TEST_REF,&p.ar);glGetFloatv(GL_CURRENT_COLOR,p.col);glGetMaterialfv(GL_FRONT,GL_AMBIENT,p.ma);glGetMaterialfv(GL_FRONT,GL_DIFFUSE,p.md);glGetMaterialfv(GL_FRONT,GL_SPECULAR,p.ms);glGetMaterialfv(GL_FRONT,GL_EMISSION,p.me);glGetMaterialfv(GL_FRONT,GL_SHININESS,&p.sh);
 p.val=grab(p.prog);p.list=glGenLists(1);if(!p.list)return;glNewList(p.list,GL_COMPILE);real();glEndList();if(glGetError()==0x0505){glDeleteLists(p.list,1);return;}fresh.parts.push_back(move(p));
}
static void end(){ // fin d'image : decider s'il faut (re)faire une replique
 COPIED
 auto now=wglGetCurrentContext();if(ctx&&ctx!=now)lost();ctx=now;nth.clear();if(frames-lastSeen>2||riding){recording=0;for(auto& p:fresh.parts)glDeleteLists(p.list,1);fresh.parts.clear();return;}
 if(recording){auto& c=recording==1?bike:rider;size_t need=recording==1?(framed?4:12):3;if(fresh.parts.size()>=need){size_t s=recording==1?lastB:lastR;drop(c);c.parts=move(fresh.parts);c.sign=s;note(string("replique ")+(recording==1?"de la moto : ":"du pilote : ")+to_string(c.parts.size())+" pieces");(recording==1?state:stateR)=recording==1?"réplique exacte de ta moto":"réplique exacte de ton pilote";}else{for(auto& p:fresh.parts)glDeleteLists(p.list,1);(recording==1?failB:failR)++;}fresh=Copy();recording=0;return;}
 if(int a=again.exchange(0)){if(a==1){drop(bike);failB=0;state="";}else{drop(rider);failR=0;stateR="";}}
 size_t hb=0,hr=0;int nb=0,nr=0;bool head=false,home_=false;
 {const Track* h=nullptr;for(auto& x:tracks){auto& t=x.second;if(t.last+1==frames&&!t.skin&&t.seen>25&&t.w[10]>1.35f&&t.w[10]<2.1f&&hypotf(t.w[9],t.w[11])>.55f&&hypotf(t.w[9],t.w[11])<2.6f&&t.still<300&&(!h||x.first.first>=180))h=&t;}
  if(h){if(hypotf(h->w[9]-anchor[0],h->w[11]-anchor[1])>.16f){anchor[0]=h->w[9];anchor[1]=h->w[11];calm=0;}else calm++;if(calm>=90){if(hypotf(HOME[0]-anchor[0],HOME[1]-anchor[1])>.16f){char q[120];snprintf(q,120,"pilote a sa place : %.2f %.2f, tourne %.2f",anchor[0],anchor[1],atan2f(h->w[2],h->w[8]));if(rider.parts.empty())note(q);sameR=0;}HOME[0]=anchor[0];HOME[1]=anchor[1];turnH=atan2f(h->w[2],h->w[8]);}}else calm=0;}
 for(auto i=tracks.begin();i!=tracks.end();){auto& t=i->second;if(frames-t.last>400){i=tracks.erase(i);continue;}if(t.last+1==frames){bool near_=fabsf(t.w[9])<.50f&&fabsf(t.w[11])<1.35f;size_t v=size_t(i->first.first)*7919+t.tex*31+size_t(i->first.second);
   if(!t.skin&&near_&&t.still>=20){hb+=v*v;nb++;}else if(t.skin||t.seen>25){float d=hypotf(t.w[9]-HOME[0],t.w[11]-HOME[1]);if(t.skin||d<.75f){hr+=v*v;nr++;}if(!t.skin&&t.w[10]>1.35f&&t.w[10]<2.1f){head=true;if(d<.22f)home_=true;}}}++i;}
 sameB=hb==lastB?sameB+1:0;lastB=hb;sameR=hr==lastR?sameR+1:0;lastR=hr;
 {static int n=0,k=0;if((wantBike&&bike.parts.empty())||(wantRider&&rider.parts.empty())){if(++k%600==0&&n++<12){string q="replique, attente : moto "+to_string(nb)+" pieces stables depuis "+to_string(sameB)+", pilote "+to_string(nr)+(head?" tete":"")+(home_?" a sa place":"")+" depuis "+to_string(sameR)+(framed?", cadree":", hors cadre")+", dessins";for(int& w:why){q+=" "+to_string(w);}note(q);int m=0;for(auto& t:tracks)if(t.second.last+1==frames&&m++<14&&n<3){char z[120];snprintf(z,120,"  n%d %.2f %.2f %.2f fixe %d %s",t.first.first,t.second.w[9],t.second.w[10],t.second.w[11],t.second.still,t.second.skin?"peau":"");note(z);}}for(int& w:why)w=0;}}
 if(wantBike&&nb>=(framed?4:12)&&sameB>30&&failB<6&&((framed&&(hb!=bike.sign||part_))||(!framed&&sameB>240&&(bike.parts.empty()||(hb!=bike.sign&&part_))))){part_=!framed;recording=1;return;}
 // pilote : a sa place, debout, tout entier dans l'image
 if(wantRider&&nr>=3&&head&&home_&&calm>=90&&sameR>40&&hr!=rider.sign&&failR<6){float v[2][4]={{HOME[0],.02f,HOME[1],1},{HOME[0],1.9f,HOME[1],1}};bool in=true;for(auto& q:v){float e[4],c[4];for(int i=0;i<4;i++){e[i]=0;for(int j=0;j<4;j++)e[i]+=M[i+j*4]*q[j];}for(int i=0;i<4;i++){c[i]=0;for(int j=0;j<4;j++)c[i]+=P[i+j*4]*e[j];}if(c[3]<.1f||fabsf(c[0])>c[3]*.92f||fabsf(c[1])>c[3]*.98f)in=false;}if(in){recording=2;heldH[0]=HOME[0];heldH[1]=HOME[1];heldT=turnH;}}
}
static void mulm(const float* a,const float* b,float* o){float r[16];for(int c=0;c<4;c++)for(int l=0;l<4;l++){r[c*4+l]=0;for(int k=0;k<4;k++)r[c*4+l]+=a[k*4+l]*b[c*4+k];}copy(r,r+16,o);}
static bool draw(Copy& c,const float* T){ // T : du repere du garage vers la nouvelle place ; la vue et la lumiere d'origine sont gardees
 if(!alive(c)){if(!c.parts.empty())drop(c);return false;}auto use=proc<void(APIENTRY*)(GLuint)>("glUseProgram");auto act=proc<void(APIENTRY*)(GLenum)>("glActiveTexture");
 float inv[16]={M[0],M[4],M[8],0,M[1],M[5],M[9],0,M[2],M[6],M[10],0,0,0,0,1};for(int i=0;i<3;i++)inv[12+i]=-(M[i*4]*M[12]+M[i*4+1]*M[13]+M[i*4+2]*M[14]);float Pn[16];mulm(P,M,Pn);mulm(Pn,T,Pn);mulm(Pn,inv,Pn);
 glPushAttrib(GL_ALL_ATTRIB_BITS);GLint cu[8]={};for(int i=0;i<4;i++){act(0x84C0+i);glGetIntegerv(0x8514,&cu[i]);}glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadMatrixf(Pn);glMatrixMode(GL_MODELVIEW);glPushMatrix();glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);
 bool mirror=T[0]*(T[5]*T[10]-T[6]*T[9])-T[4]*(T[1]*T[10]-T[2]*T[9])+T[8]*(T[1]*T[6]-T[2]*T[5])<0;(void)mirror;
 map<GLuint,vector<vector<float>>> keep;map<GLuint,vector<char>> vary;for(auto& p:c.parts){auto& v=vary[p.prog];if(v.empty())v.assign(p.val.size(),0);for(auto& q:c.parts)if(q.prog==p.prog&&&q!=&p){for(size_t i=0;i<v.size()&&i<q.val.size();i++)if(!v[i]&&q.val[i]!=p.val[i])v[i]=1;break;}}
 for(auto& p:c.parts)if(p.skin){auto& v=vary[p.prog];auto& g=program_(p.prog);for(size_t i=0;i<v.size();i++)if(g.u[i].n>8)v[i]=1;}
 for(int pass=0;pass<2;pass++)for(auto& p:c.parts){if((p.blend?1:0)!=pass)continue;use(p.prog);if(!keep.count(p.prog))keep[p.prog]=grab(p.prog);put(p.prog,p.val,&vary[p.prog]);
  for(int i=0;i<8;i++){act(0x84C0+i);glBindTexture(GL_TEXTURE_2D,p.t2[i]);if(i<4&&p.tc[i])glBindTexture(0x8513,p.tc[i]);}act(0x84C0);
  auto sw=[](GLenum k,bool on){on?glEnable(k):glDisable(k);};sw(GL_BLEND,p.blend);sw(GL_ALPHA_TEST,p.alpha);sw(GL_CULL_FACE,p.cull);sw(GL_LIGHTING,p.light);glDepthMask(p.dmask);glBlendFunc(p.bs,p.bd);glAlphaFunc(p.af,p.ar);glColor4fv(p.col);glMaterialfv(GL_FRONT_AND_BACK,GL_AMBIENT,p.ma);glMaterialfv(GL_FRONT_AND_BACK,GL_DIFFUSE,p.md);glMaterialfv(GL_FRONT_AND_BACK,GL_SPECULAR,p.ms);glMaterialfv(GL_FRONT_AND_BACK,GL_EMISSION,p.me);glMaterialf(GL_FRONT_AND_BACK,GL_SHININESS,p.sh);
  float mv[16];mulm(M,p.w,mv);glLoadMatrixf(mv);glCallList(p.list);}
 for(auto& k:keep){use(k.first);put(k.first,k.second,&vary[k.first]);}for(int i=0;i<4;i++){act(0x84C0+i);glBindTexture(0x8513,GLuint(cu[i]));}
 glMatrixMode(GL_MODELVIEW);glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);glPopAttrib();use(0);return true;
}
static bool shownBike(){return !bike.parts.empty();}

static void paint(){
 wantBike=showBikes&&(showScan[0]||showScan[1]||showScan[2]);wantRider=manne[0]||manne[1]||manne[2];auto turnT=[](float x,float y,float z,float yaw,float s,float ox,float oz,float* T){float c=cosf(yaw)*s,n=sinf(yaw)*s;float q[16]={c,0,-n,0,0,s,0,0,n,0,c,0,0,0,0,1};q[12]=x-(c*ox+n*oz);q[13]=y;q[14]=z-(-n*ox+c*oz);copy(q,q+16,T);};
 if(wantBike&&!bike.parts.empty())for(int i=0;i<3;i++)if(showScan[i]){float T[16];turnT(-3.f*(i+1)+place[i].side,place[i].up,place[i].front,place[i].yaw*.0174533f,1,0,0,T);if(!draw(bike,T))break;}
 if(wantRider&&!rider.parts.empty()){const float cx[3]={-.415f,.361f,1.136f};for(int i=0;i<3;i++)if(manne[i]){float T[16];turnT(cx[i],.573f,2.92f,-.25f-heldT,.80f,heldH[0],heldH[1],T);if(!draw(rider,T))break;}}
}
}
