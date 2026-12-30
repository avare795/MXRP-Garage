// Affichage des personnages (peau calculee par la carte graphique).
namespace crewgl{
using people::crew;using people::Person;using people::Vtx;using bikes::X;
static bool dead=false,shadows=true,showCrew=true;static double clockAt=0;
typedef void(APIENTRY*BufD)(GLenum,ptrdiff_t,const void*,GLenum);typedef void(APIENTRY*VAP)(GLuint,GLint,GLenum,GLboolean,GLsizei,const void*);
typedef void(APIENTRY*U1)(GLint,GLfloat);typedef void(APIENTRY*U3)(GLint,GLfloat,GLfloat,GLfloat);typedef void(APIENTRY*U4v)(GLint,GLsizei,const GLfloat*);typedef void(APIENTRY*U)(GLuint);
struct Fn{GenF genB,genV;DelF delB,delV;BindF bindB;U bindV,enable,use;BufD data;VAP attr;U1 u1;U3 u3;U4v u4;bool ok=false;GLuint pr=0;GLint lB=-1,lT=-1,lC=-1,lD=-1,lA=-1,lE=-1,lV=-1,lG=-1,lQ=-1;void(APIENTRY*unit)(GLenum)=nullptr;};
static Fn g;
static bool prepare(){
 static HGLRC ctx=nullptr;auto now=wglGetCurrentContext();if(ctx==now)return g.ok;ctx=now;g=Fn();
 g.genB=proc<GenF>("glGenBuffers");g.delB=proc<DelF>("glDeleteBuffers");g.genV=proc<GenF>("glGenVertexArrays");g.delV=proc<DelF>("glDeleteVertexArrays");g.bindB=proc<BindF>("glBindBuffer");g.bindV=proc<U>("glBindVertexArray");
 g.enable=proc<U>("glEnableVertexAttribArray");g.use=proc<U>("glUseProgram");g.data=proc<BufD>("glBufferData");g.attr=proc<VAP>("glVertexAttribPointer");g.u1=proc<U1>("glUniform1f");g.u3=proc<U3>("glUniform3f");g.u4=proc<U4v>("glUniform4fv");
 auto cs=proc<GLuint(APIENTRY*)(GLenum)>("glCreateShader");auto ss=proc<void(APIENTRY*)(GLuint,GLsizei,const char**,const GLint*)>("glShaderSource");auto cc=proc<U>("glCompileShader");auto cp=proc<GLuint(APIENTRY*)()>("glCreateProgram");
 auto at=proc<BindF>("glAttachShader");auto lk=proc<U>("glLinkProgram");auto iv=proc<void(APIENTRY*)(GLuint,GLenum,GLint*)>("glGetProgramiv");auto lg=proc<void(APIENTRY*)(GLuint,GLsizei,GLsizei*,char*)>("glGetProgramInfoLog");
 auto ba=proc<void(APIENTRY*)(GLuint,GLuint,const char*)>("glBindAttribLocation");auto ul=proc<GLint(APIENTRY*)(GLuint,const char*)>("glGetUniformLocation");
 if(!g.genB||!g.delB||!g.genV||!g.delV||!g.bindB||!g.bindV||!g.enable||!g.use||!g.data||!g.attr||!g.u1||!g.u3||!g.u4||!cs||!ss||!cc||!cp||!at||!lk||!iv||!ba||!ul){note("personnages : fonctions OpenGL absentes");return false;}
 string v="#version 120\nattribute vec3 aP,aN;attribute vec2 aT;attribute vec4 aB,aW;uniform vec4 B[300];varying vec3 n,p;varying vec2 t;"
  "uniform float dual;void main(){if(dual>.5){int k0=int(aB[0]+.5)*3;vec4 r=vec4(0.),d=vec4(0.);float sc=0.;vec4 f=B[k0];for(int i=0;i<4;i++){int k=int(aB[i]+.5)*3;float w=dot(f,B[k])<0.?-aW[i]:aW[i];r+=B[k]*w;d+=B[k+1]*w;sc+=B[k+2].x*aW[i];}float l=1./max(length(r),1e-6);r*=l;d*=l;vec3 q=aP*sc/max(dot(aW,vec4(1.)),1e-4);p=q+2.*cross(r.xyz,cross(r.xyz,q)+r.w*q)+2.*(r.w*d.xyz-d.w*r.xyz+cross(r.xyz,d.xyz));n=aN+2.*cross(r.xyz,cross(r.xyz,aN)+r.w*aN);t=aT;gl_Position=gl_ProjectionMatrix*gl_ModelViewMatrix*vec4(p,1.);return;}"
  "vec4 a=vec4(0.),b=vec4(0.),c=vec4(0.);for(int i=0;i<4;i++){int k=int(aB[i]+.5)*3;a+=B[k]*aW[i];b+=B[k+1]*aW[i];c+=B[k+2]*aW[i];}"
  "vec4 q=vec4(aP,1.);p=vec3(dot(a,q),dot(b,q),dot(c,q));n=vec3(dot(a.xyz,aN),dot(b.xyz,aN),dot(c.xyz,aN));t=aT;gl_Position=gl_ProjectionMatrix*gl_ModelViewMatrix*vec4(p,1.);}";
 string f=string("#version 120\nvarying vec3 n,p;varying vec2 t;uniform sampler2D s,nm,mk;uniform vec4 kind;uniform vec3 col;uniform vec4 t1,t2,t3;")+LIGHT+
  "void main(){vec4 c=kind.x>.5?texture2D(s,t):vec4(col,1.);if(kind.w>.5&&kind.w<1.5){if(t.x<0.||t.x>1.||t.y<0.||t.y>1.||c.a<.02)discard;}else if(c.a<.42)discard;"
  "if(kind.z>.5){vec3 m=texture2D(mk,t).rgb;float l=dot(c.rgb,vec3(.3,.59,.11));vec3 a=clamp(t1.rgb*l*t1.a,0.,1.),b=clamp(t2.rgb*l*t2.a,0.,1.);c.rgb=mix(c.rgb,mix(a,vec3(l*t1.a),.04),m.r*step(.001,t1.a));c.rgb=mix(c.rgb,mix(b,vec3(l*t2.a),.04),m.g*step(.001,t2.a));c.rgb*=mix(vec3(1.),t3.rgb,m.b*t3.a);}"
  "vec3 e=safe(eye-p,vec3(0.,1.,0.));vec3 N=safe(n,e);if(dot(N,e)<0.&&kind.y<.5)N=-N;"
  "if(kind.y>.5){vec3 dp1=dFdx(p),dp2=dFdy(p);vec2 u1=dFdx(t),u2=dFdy(t);vec3 q2=cross(dp2,N),q1=cross(N,dp1);vec3 T=q2*u1.x+q1*u2.x,Bt=q2*u1.y+q1*u2.y;float im=inversesqrt(max(max(dot(T,T),dot(Bt,Bt)),1e-20));vec3 m=texture2D(nm,t).rgb*2.-1.;m.xy*=.9;if(dot(T,T)>1e-16)N=safe(T*im*m.x-Bt*im*m.y+N*m.z,N);if(dot(N,e)<-.2)N=-N;}"
  "float skin=kind.w>1.5?1.:0.,hero=kind.x>.5?1.:0.;float nv=clamp(dot(N,e),.001,1.);"
  "if(skin<.5&&hero>.5&&kind.w<.2){vec2 w=t*620.;float fd=1.-smoothstep(.25,.7,max(length(dFdx(w)),length(dFdy(w)))/6.2832*2.);c.rgb*=1.+fd*.05*(1.-smoothstep(.06,.16,c.r-c.b)*step(c.b,c.g))*(sin(w.x*6.2832)*sin(w.y*6.2832));}"
  "vec3 a=pow(clamp(c.rgb,.001,.98),vec3(2.2));vec3 hard=lamps(p,N,.02),soft_=lamps(p,N,.45);vec3 li=mix(hard,mix(hard,soft_,vec3(.95,.55,.38)),skin);li*=mix(.70,1.10,clamp(.5+.55*N.y,0.,1.));"
  "vec3 o=a*li*mix(1.06,1.10,skin);o+=a*pow(1.-nv,3.)*mix(.30,.10,skin)*hard;" // velours du tissu
  "float lum=dot(c.rgb,vec3(.3,.59,.11));float fr=mix(mix(.026,.016,skin)+mix(.16,.20,skin)*pow(1.-nv,5.),.008,skin*(1.-smoothstep(.10,.34,lum)));if(hero<.5)fr=.03+.35*pow(1.-nv,5.);"
  "vec3 r=reflect(-e,N);o+=around(p,r,mix(.42,.40,skin))*fr*mix(.45,.85,skin)*amb.z*(hero>.5?1.:2.);gl_FragColor=vec4(finish(o),kind.w>.5&&kind.w<1.5?c.a:1.);}";
 const char *vv=v.c_str(),*ff=f.c_str();
 GLuint a=cs(0x8B31),b=cs(0x8B30),pr=cp();ss(a,1,&vv,nullptr);cc(a);ss(b,1,&ff,nullptr);cc(b);at(pr,a);at(pr,b);const char* names[]={"aP","aN","aT","aB","aW"};for(int i=0;i<5;i++)ba(pr,i,names[i]);lk(pr);GLint ok=0;iv(pr,0x8B82,&ok);
 if(!ok){char x[600]={};if(lg)lg(pr,599,nullptr,x);note(string("shader personnages : ")+x);return false;}
 g.pr=pr;g.lB=ul(pr,"B");g.lT=ul(pr,"kind");g.lC=ul(pr,"col");g.lD=ul(pr,"t1");g.lE=ul(pr,"t2");g.lG=ul(pr,"t3");g.lA=ul(pr,"amb");g.lV=ul(pr,"eye");g.lQ=ul(pr,"dual");auto ui=proc<void(APIENTRY*)(GLint,GLint)>("glUniform1i");g.unit=proc<void(APIENTRY*)(GLenum)>("glActiveTexture");if(!ui||!g.unit)return false;g.use(pr);ui(ul(pr,"s"),0);ui(ul(pr,"nm"),1);ui(ul(pr,"mk"),2);g.use(0);return g.ok=true;
}
static void release(Person& p){if(p.vao)g.delV(1,&p.vao);GLuint b[2]={p.vbo,p.ebo};if(p.vbo)g.delB(2,b);if(!p.tex.empty())glDeleteTextures(GLsizei(p.tex.size()),p.tex.data());p.vao=p.vbo=p.ebo=0;p.tex.clear();p.draws.clear();p.fig=nullptr;}
static void upload(Person& p){
 LENT("personne");
 {lock_guard<mutex> l(lock);if(p.ready){if(!p.newTex.empty())glDeleteTextures(GLsizei(p.newTex.size()),p.newTex.data());p.newTex.clear();p.up=p.ready;p.ready=nullptr;p.step=0;}}
 if(!p.up)return;auto& f=*p.up;
 while(p.step<f.tex.size()){if(!myTurn())return;p.newTex.push_back(sendTexture(f.tex[p.step++]));}
 if(!myTurn())return;
 release(p);vector<uint32_t> ix;for(auto& q:f.parts){p.draws.push_back({int(ix.size()),q.ix.size()});ix.insert(ix.end(),q.ix.begin(),q.ix.end());}
 GLint ov=0,ob=0;glGetIntegerv(0x85B5,&ov);glGetIntegerv(0x8894,&ob);
 g.genV(1,&p.vao);g.bindV(p.vao);GLuint b[2];g.genB(2,b);p.vbo=b[0];p.ebo=b[1];g.bindB(0x8892,p.vbo);g.data(0x8892,ptrdiff_t(f.v.size()*sizeof(Vtx)),f.v.data(),0x88E4);g.bindB(0x8893,p.ebo);g.data(0x8893,ptrdiff_t(ix.size()*4),ix.data(),0x88E4);
 const int sz[]={3,3,2,4,4},of[]={0,12,24,32,48};for(int i=0;i<5;i++){g.enable(i);g.attr(i,sz[i],GL_FLOAT,0,sizeof(Vtx),(void*)(intptr_t)of[i]);}
 g.bindV(ov);g.bindB(0x8892,ob);
 if(&p>=crew&&&p<crew+8)note("personnage "+to_string(&p-crew+1)+" affiche : "+to_string(ix.size()/3)+" triangles, "+to_string(f.bone.size())+" os, "+to_string(f.tex.size())+" textures");
 p.tex=p.newTex;p.newTex.clear();p.fig=p.up;p.up=nullptr;vector<Vtx>().swap(f.v);for(auto& q:f.parts)vector<uint32_t>().swap(q.ix);
}
static Person kit,rackP[3];static vector<Person*> everyone(){vector<Person*> v;for(auto& p:crew)v.push_back(&p);v.push_back(&kit);for(auto& p:rackP)v.push_back(&p);return v;}
static void lost(){for(auto q:everyone()){auto& p=*q;p.vao=p.vbo=p.ebo=0;p.tex.clear();p.newTex.clear();p.draws.clear();p.fig=nullptr;p.up=nullptr;p.step=0;}}
static void ground(){int n=people::crewCount;if(shadows&&showCrew)for(int i=0;i<n;i++)if(crew[i].vao&&crew[i].last.ok){blob(crew[i].last.p[0],crew[i].last.p[2],.38f,.38f,0,.55f);blob(crew[i].last.p[0],crew[i].last.p[2],.20f,.20f,0,.45f);}}
// Matrices et etat fixe deja poses par display()
static void tick(){ // avant les motos : la moto et son pilote avancent ensemble
 static double at=0;LARGE_INTEGER q,fr;QueryPerformanceCounter(&q);QueryPerformanceFrequency(&fr);double now=double(q.QuadPart)/fr.QuadPart;float dt=at>0?float(min(.1,now-at)):0;at=now;dt*=people::tempo;
#ifdef FILM
 if(people::filmOn)dt=people::filmDt;else people::ride.next=99;
#endif
#ifdef FILM_PAS
 if(people::filmOn&&showCrew&&people::rig.ok){int n=people::filmDt>.04f?10:(people::ride.st==people::R_OUT||(people::ride.st==people::R_IN))?FILM_PAS*3:FILM_PAS;people::skipF=n;for(int k=1;k<n;k++){people::rideTick(dt);people::frameDt=dt;static vector<people::X> tmp;for(int i=0;i<people::crewCount;i++)if(people::crew[i].vao){people::update(people::crew[i],dt);if(people::crew[i].fig&&i==people::ride.who)people::posed(people::crew[i],tmp);}}}
#endif
#ifdef OUVERT
 people::ride.doorMode=1;people::ride.door=1;people::ride.door2=people::ride.want2=1;
#endif
#ifdef RIDETEST
 {static bool z=false;if(!z&&people::ready(1)){z=true;people::ride.next=1;people::ride.dur=12;}dt=.04f;if(people::ride.st)for(int s=0;s<16;s++){people::rideTick(dt);people::frameDt=dt;for(int i=0;i<people::crewCount;i++)if(crew[i].vao)people::update(crew[i],dt);}static int k=0;if(++k%4==0)note("sortie "+to_string(people::ride.st)+" t "+to_string(people::ride.t));}
#endif
 people::rideTick(showCrew&&people::rig.ok?dt:0);}
static void draw(){
 if(dead||!prepare()||!people::rig.ok)return;
 LARGE_INTEGER q,fr;QueryPerformanceCounter(&q);QueryPerformanceFrequency(&fr);double now=double(q.QuadPart)/fr.QuadPart;float dt=clockAt>0?float(min(.1,now-clockAt)):0;clockAt=now;dt*=people::tempo;
#ifdef FILM
 if(people::filmOn)dt=people::filmDt;
#endif
#ifdef TESTJOB
 if(clockAt>0){dt=.1f;static int fr=0;if(++fr%50==0)note("image "+to_string(fr));}bool wait=false;for(int b:people::bays)wait|=!people::ready(b)&&!models[b-1].list;if(wait||people::bays.empty())return;
#endif
 people::frameDt=dt;
 int n=showCrew?people::crewCount:0;for(int i=0;i<8;i++){auto& p=crew[i];if(i>=n){if(p.vao)release(p);p.placed=false;continue;}upload(p);if(!p.hide)people::update(p,dt);}
 {static double last=0;double t=GetTickCount64()/1000.;bool k=kit.vao||kit.up;if(!k){lock_guard<mutex> l(lock);k=kit.ready!=nullptr;}if(!k&&t-last>8){last=t;jobs::Worker([]{auto f=people::kitModel();if(!f)return;for(auto& x:f->tex)packTex(x);lock_guard<mutex> l(lock);kit.ready=f;}).detach();}}
 upload(kit);for(auto& p:rackP)upload(p);
 GLint ov=0;glGetIntegerv(0x85B5,&ov);g.use(g.pr);g.u3(g.lA,light,warm,shine);mood::feed(g.pr);{float e[3];eyeAt(e);g.u3(g.lV,e[0],e[1],e[2]);}static vector<X> pose;static vector<float> u;
 for(int i=0;i<=n+3;i++){
  auto& p=i<n?crew[i]:i==n?kit:rackP[i-n-1];if(!p.vao||!p.fig||(i<n&&p.hide))continue;if(i<n){people::posed(p,pose);
#ifdef POSE
   {float a=3.1416f+.6f-p.yaw,c=cosf(a),d=sinf(a),tx=-.75f-i*1.05f,tz=-2.9f;for(auto& m:pose){X o=m;for(int k=0;k<3;k++){o[k]=c*m[k]+d*m[6+k];o[6+k]=-d*m[k]+c*m[6+k];}float x=m[9]-p.x,z=m[11]-p.z;o[9]=tx+c*x+d*z;o[11]=tz-d*x+c*z;m=o;}}
#endif
  }else if(i==n)people::kitPose(pose);else pose.assign(1,bikes::ident());u.resize(pose.size()*12);
  bool dual=i<n;if(dual)for(size_t b=0;b<pose.size()&&dual;b++){auto& m=pose[b];float s2=sqrtf(m[0]*m[0]+m[3]*m[3]+m[6]*m[6]),det=m[0]*(m[4]*m[8]-m[5]*m[7])-m[1]*(m[3]*m[8]-m[5]*m[6])+m[2]*(m[3]*m[7]-m[4]*m[6]);if(!(s2>.2f)||fabsf(det-s2*s2*s2)>.03f*s2*s2*s2){dual=false;break;}
   float k=1/s2,a=m[0]*k,e=m[4]*k,z=m[8]*k,tr=a+e+z,x4[4];if(tr>0){float S=sqrtf(tr+1)*2;x4[3]=S/4;x4[0]=(m[7]-m[5])*k/S;x4[1]=(m[2]-m[6])*k/S;x4[2]=(m[3]-m[1])*k/S;}else if(a>e&&a>z){float S=sqrtf(1+a-e-z)*2;x4[3]=(m[7]-m[5])*k/S;x4[0]=S/4;x4[1]=(m[1]+m[3])*k/S;x4[2]=(m[2]+m[6])*k/S;}else if(e>z){float S=sqrtf(1+e-a-z)*2;x4[3]=(m[2]-m[6])*k/S;x4[0]=(m[1]+m[3])*k/S;x4[1]=S/4;x4[2]=(m[5]+m[7])*k/S;}else{float S=sqrtf(1+z-a-e)*2;x4[3]=(m[3]-m[1])*k/S;x4[0]=(m[2]+m[6])*k/S;x4[1]=(m[5]+m[7])*k/S;x4[2]=S/4;}
   float X=m[9],Y=m[10],Z=m[11],*o=&u[b*12];copy(x4,x4+4,o);o[4]=.5f*(X*x4[3]+Y*x4[2]-Z*x4[1]);o[5]=.5f*(-X*x4[2]+Y*x4[3]+Z*x4[0]);o[6]=.5f*(X*x4[1]-Y*x4[0]+Z*x4[3]);o[7]=-.5f*(X*x4[0]+Y*x4[1]+Z*x4[2]);o[8]=s2;o[9]=o[10]=o[11]=0;}
  g.u1(g.lQ,dual?1.f:0.f);if(!dual)for(size_t b=0;b<pose.size();b++)for(int r=0;r<3;r++){for(int c=0;c<3;c++)u[b*12+r*4+c]=pose[b][r*3+c];u[b*12+r*4+3]=pose[b][9+r];}
  g.u4(g.lB,GLsizei(pose.size()*3),u.data());g.bindV(p.vao);
  g.u4(g.lD,1,p.fig->tint);g.u4(g.lE,1,p.fig->tint+4);g.u4(g.lG,1,p.fig->gain);
  for(size_t k=0;k<p.draws.size();k++){auto& q=p.fig->parts[k];if(!p.draws[k].second||(q.prop&&q.prop!=p.hand))continue;auto ok=[&](int t){return t>=0&&t<int(p.tex.size());};
   if(q.mode==1&&!ok(q.tex))continue;float kd[4]={ok(q.tex)?1.f:0.f,ok(q.nrm)?1.f:0.f,ok(q.mask)?1.f:0.f,&p==&kit&&!q.mode?.3f:float(q.mode)};g.u4(g.lT,1,kd);
   if(kd[2]>0){g.unit(0x84C2);glBindTexture(GL_TEXTURE_2D,p.tex[q.mask]);}if(kd[1]>0){g.unit(0x84C1);glBindTexture(GL_TEXTURE_2D,p.tex[q.nrm]);}g.unit(0x84C0);if(kd[0]>0)glBindTexture(GL_TEXTURE_2D,p.tex[q.tex]);else g.u3(g.lC,q.col[0],q.col[1],q.col[2]);
   if(q.mode==1){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glColorMask(1,1,1,0);}
   glDrawElements(GL_TRIANGLES,GLsizei(p.draws[k].second),GL_UNSIGNED_INT,(void*)(intptr_t)(size_t(p.draws[k].first)*4));if(q.mode==1){glDisable(GL_BLEND);glColorMask(1,1,1,1);}}
 }
 g.bindV(ov);g.use(0);
}
}
