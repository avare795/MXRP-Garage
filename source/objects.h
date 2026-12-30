// Correspondance des squelettes et objets tenus en main.
static const char* RIG[]={"Pelvis","Spine","Spine1","Spine2","Neck","Head","L Clavicle","L UpperArm","L Forearm","L Hand","L Finger0","L Finger01","L Finger02","L Finger1","L Finger11","L Finger12","L Finger2","L Finger21","L Finger22","L Finger3","L Finger31","L Finger32","L Finger4","L Finger41","L Finger42","R Clavicle","R UpperArm","R Forearm","R Hand","R Finger0","R Finger01","R Finger02","R Finger1","R Finger11","R Finger12","R Finger2","R Finger21","R Finger22","R Finger3","R Finger31","R Finger32","R Finger4","R Finger41","R Finger42","L Thigh","L Calf","L Foot","L Toe0","R Thigh","R Calf","R Foot","R Toe0"};
enum{RIGN=52,LHAND=9,RHAND=28,LTHIGH=44,LFOOT=46};
struct Rig{bool ok=false;array<array<float,3>,RIGN> rest;};
static Rig rig;
static X minRot(const float* a,const float* b){ // plus petite rotation qui amene a sur b (unitaires)
 float v[3]={a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]},c=a[0]*b[0]+a[1]*b[1]+a[2]*b[2];if(c<-.999f)return bikes::ident();float k=1/(1+c);
 return {c+v[0]*v[0]*k,v[0]*v[1]*k-v[2],v[0]*v[2]*k+v[1],v[0]*v[1]*k+v[2],c+v[1]*v[1]*k,v[1]*v[2]*k-v[0],v[0]*v[2]*k-v[1],v[1]*v[2]*k+v[0],c+v[2]*v[2]*k,0,0,0};}
static bool unit(float* v){float l=sqrtf(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);if(l<1e-5f)return false;for(int i=0;i<3;i++)v[i]/=l;return true;}
// Les pilotes des mods ont leur propre squelette (debout le long de -z, face a +y) : chaque os est aligne sur le notre.
static void retarget(Fig& f,const vector<X>& bind){
 if(!rig.ok)throw Err{"equipe.dat absent ou incomplet"};
 f.rider=true;size_t B=f.bone.size();f.map.assign(B,-1);f.fix.assign(B,X{1,0,0,0,0,-1,0,1,0,0,0,0});f.at.resize(B);map<string,int> ix;for(size_t i=0;i<B;i++){ix[low(f.bone[i])]=int(i);f.at[i]={bind[i][9],bind[i][10],bind[i][11]};}
 auto at=[&](const string& n){auto i=ix.find(low("riderRIG_"+n));return i==ix.end()?-1:i->second;};
 X G=f.fix[0];
 {int p=at("Pelvis"),h=at("Head"),l=at("LeftHip"),r=at("RightHip"),a=at("LeftAnkle"),t=at("LeftToe");if(p<0||h<0||l<0||r<0||a<0||t<0)throw Err{"squelette inattendu"};
  float U[3],R[3],W[3];for(int i=0;i<3;i++){U[i]=roundf((f.at[h][i]-f.at[p][i])*1.6f);R[i]=f.at[r][i]-f.at[l][i];}unit(U);unit(R);W[0]=R[1]*U[2]-R[2]*U[1];W[1]=R[2]*U[0]-R[0]*U[2];W[2]=R[0]*U[1]-R[1]*U[0];
  float s=0;for(int i=0;i<3;i++)s+=W[i]*(f.at[t][i]-f.at[a][i]);if(s<0)for(auto& x:W)x=-x;G={R[0],R[1],R[2],U[0],U[1],U[2],W[0],W[1],W[2],0,0,0};f.hip=0;for(int i=0;i<3;i++)f.hip+=U[i]*f.at[p][i];for(auto& x:f.fix)x=G;}
 auto link=[&](const string& n,const string& child,int r,int rc){int b=at(n);if(b<0)return;f.map[b]=r;int c=child.empty()?-1:at(child);if(c<0||rc<0)return;
  float a[3],q[3],g[3];for(int i=0;i<3;i++){a[i]=f.at[c][i]-f.at[b][i];q[i]=rig.rest[rc][i]-rig.rest[r][i];}bikes::apply(G,a,g,true);if(unit(g)&&unit(q))f.fix[b]=mul(minRot(g,q),G);};
 link("Root","",0,-1);link("Pelvis","",0,-1);link("Spine1","",1,-1);link("Spine2","",2,-1);link("Spine3","",3,-1);link("Spine4","",3,-1);link("Neck1","",4,-1);link("Neck2","",4,-1);link("Head","",5,-1);
 for(int s=0;s<2;s++){string S=s?"Right":"Left";int o=s?19:0,l=s?4:0;
  link(S+"Collar",S+"Shoulder",6+o,7+o);link(S+"Shoulder",S+"Elbow",7+o,8+o);link(S+"Elbow",S+"Wrist",8+o,9+o);link(S+"Wrist",S+"Middle1",9+o,16+o);
  const char* F[]={"Thumb","Index","Middle","Ring","Pink"};for(int k=0;k<5;k++)for(int j=0;j<3;j++)link(S+F[k]+to_string(j+1),j<2?S+F[k]+to_string(j+2):"",10+3*k+j+o,j<2?11+3*k+j+o:-1);
  for(int j=0;j<5;j++){int b=at(S+(const char*[]){"Thumb3","Index3","Middle3","Ring3","Pink3"}[j]),p=b>0?f.par[b]:-1;if(p>0)f.fix[b]=f.fix[p];}
  link(S+"Hip",S+"Knee",44+l,45+l);link(S+"Knee",S+"Ankle",45+l,46+l);link(S+"Ankle","",46+l,-1);link(S+"Toe","",47+l,-1);}
}
struct Shape{ // petits solides dans le repere de la main : u en travers de la paume, v vers les doigts, n vers l'interieur
 Fig& f;int bone;X F;
 Part& part(const float* c,int prop){for(auto& p:f.parts)if(p.prop==prop&&p.tex<0&&p.col[0]==c[0]&&p.col[1]==c[1]&&p.col[2]==c[2])return p;f.parts.push_back({});auto& p=f.parts.back();p.prop=prop;copy(c,c+3,p.col);return p;}
 uint32_t vert(const float* p,const float* n){Vtx v={};bikes::apply(F,p,v.p);bikes::apply(F,n,v.n,true);v.b[0]=float(bone);v.w[0]=1;f.v.push_back(v);return uint32_t(f.v.size()-1);}
 void box(const array<float,3>& o,const array<float,3>& d,const float* col,int prop){auto& P=part(col,prop);
  for(int a=0;a<3;a++)for(int s=-1;s<=1;s+=2){int b=(a+1)%3,c=(a+2)%3;float n[3]={};n[a]=float(s);uint32_t i[4];for(int k=0;k<4;k++){float p[3];p[a]=o[a]+s*d[a]/2;p[b]=o[b]+(k==0||k==3?-1:1)*d[b]/2;p[c]=o[c]+(k<2?-1:1)*d[c]/2;i[k]=vert(p,n);}for(int k:{0,1,2,0,2,3})P.ix.push_back(i[k]);}}
 void tube(const array<float,3>& a,const array<float,3>& b,float r0,float r1,const float* col,int prop,int N=18){ // cylindre ou cone ferme
  auto& P=part(col,prop);float ax[3]={b[0]-a[0],b[1]-a[1],b[2]-a[2]};unit(ax);float u[3]={0,0,0};u[fabsf(ax[0])<.7f?0:1]=1;float d=u[0]*ax[0]+u[1]*ax[1]+u[2]*ax[2];for(int i=0;i<3;i++)u[i]-=ax[i]*d;unit(u);float v[3]={ax[1]*u[2]-ax[2]*u[1],ax[2]*u[0]-ax[0]*u[2],ax[0]*u[1]-ax[1]*u[0]};
  uint32_t s=0;for(int k=0;k<=N;k++){float t=k*6.2831853f/N,c=cosf(t),z=sinf(t),n[3],p[3],q[3],m[3]={-ax[0],-ax[1],-ax[2]};for(int i=0;i<3;i++){n[i]=u[i]*c+v[i]*z;p[i]=a[i]+n[i]*r0;q[i]=b[i]+n[i]*r1;}uint32_t g=vert(p,n);vert(q,n);vert(p,m);vert(q,ax);if(!k)s=g;else for(uint32_t w:{g-4,g-3,g,g,g-3,g+1})P.ix.push_back(w);}
  for(int k=1;k+1<N;k++)for(int e=2;e<4;e++){P.ix.push_back(s+e);P.ix.push_back(s+4*k+e);P.ix.push_back(s+4*(k+1)+e);}}
 void ring(const array<float,3>& o,float R,float r,const float* col,int prop,int N=20,int M=8,float from=0,float to=6.2831853f){auto& P=part(col,prop); // tore dans le plan u,v
  for(int i=0;i<=N;i++)for(int j=0;j<=M;j++){float a=from+(to-from)*i/N,b=j*6.2831853f/M,n[3]={cosf(a)*cosf(b),sinf(a)*cosf(b),sinf(b)},p[3]={o[0]+cosf(a)*R+n[0]*r,o[1]+sinf(a)*R+n[1]*r,o[2]+n[2]*r};uint32_t g=vert(p,n);if(i&&j)for(uint32_t w:{g-M-2,g-M-1,g-1,g-1,g-M-1,g})P.ix.push_back(w);}}
};
enum Prop{NOTHING,WRENCH,CLIPBOARD,DRIVER,PHONE,CUP,CLOTH};
static const float DAX[3]={.74f,.67f,0},DTIP[3]={.0888f,.0924f,.030f},PTIP[3]={.052f,.082f,.058f},PAX[3]={.02f,.80f,.60f}; // tournevis et stylo dans le repere de la main
static void objects(Fig& f){
 auto who=[&](int r){for(size_t i=0;i<f.map.size();i++)if(f.map[i]==r)return int(i);return -1;};for(int i=0;i<RIGN;i++)f.where[i]=who(i);
 for(int side=0;side<2;side++){int o=side?19:0,w=who(9+o),i=who(13+o),p=who(22+o),t=who(11+o);if(w<0||i<0||p<0||t<0)continue;
  auto &W=f.at[w],&I=f.at[i],&K=f.at[p],&T=f.at[t];float a[3],b[3],c[3],m[3];for(int k=0;k<3;k++){a[k]=I[k]-K[k];m[k]=(I[k]+K[k])/2;b[k]=m[k]-W[k];}unit(a);float d=a[0]*b[0]+a[1]*b[1]+a[2]*b[2];for(int k=0;k<3;k++)b[k]-=a[k]*d;unit(b);
  c[0]=a[1]*b[2]-a[2]*b[1];c[1]=a[2]*b[0]-a[0]*b[2];c[2]=a[0]*b[1]-a[1]*b[0];float g=0;for(int k=0;k<3;k++)g+=c[k]*(T[k]-m[k]);if(g<0)for(auto& k:c)k=-k;
  Shape S{f,w,X{a[0],b[0],c[0],a[1],b[1],c[1],a[2],b[2],c[2],m[0],m[1],m[2]}};
  f.grip[side]=S.F;for(int k=0;k<3;k++)f.grip[side][9+k]-=W[k];if(side){float x=a[1]*b[2]-a[2]*b[1],y=a[2]*b[0]-a[0]*b[2],z=a[0]*b[1]-a[1]*b[0];f.chir=x*c[0]+y*c[1]+z*c[2]>0?1.f:-1.f;}
  const float st[3]={.72f,.74f,.77f},rd[3]={.72f,.05f,.05f},bk[3]={.05f,.05f,.055f},sc[3]={.30f,.52f,.80f},wh[3]={.92f,.92f,.90f},br[3]={.30f,.17f,.09f};
  if(side){
   S.box({.045f,.012f,.030f},{.17f,.015f,.006f},st,WRENCH);S.ring({-.052f,.012f,.030f},.0125f,.0048f,st,WRENCH);S.ring({.142f,.012f,.030f},.0135f,.0052f,st,WRENCH,14,8,.75f,5.53f);
   auto on=[&](float t){return array<float,3>{DTIP[0]+DAX[0]*t,DTIP[1]+DAX[1]*t,DTIP[2]};};S.tube(on(-.185f),on(-.085f),.0150f,.0130f,rd,DRIVER);S.tube(on(-.085f),on(-.078f),.0130f,.008f,bk,DRIVER);S.tube(on(-.078f),on(0),.0034f,.0030f,st,DRIVER,10);
   {array<float,3> q{PTIP[0]-PAX[0]*.135f,PTIP[1]-PAX[1]*.135f,PTIP[2]-PAX[2]*.135f},k{PTIP[0]-PAX[0]*.012f,PTIP[1]-PAX[1]*.012f,PTIP[2]-PAX[2]*.012f};S.tube(q,k,.0042f,.0042f,sc,CLIPBOARD,10);S.tube(k,{PTIP[0],PTIP[1],PTIP[2]},.0040f,.0010f,bk,CLIPBOARD,10);}
   {const float cl[3]={.80f,.16f,.12f};auto& P=S.part(cl,CLOTH);const int N=14;auto hh=[&](float u,float v){return .028f+.0045f*sinf(u*95+v*40)+.0035f*sinf(v*120-u*33)-.0f;};auto pt=[&](int i,int j,float* o){float u=(float(i)/N-.5f)*.19f,v=.045f+(float(j)/N-.5f)*.20f;float e=max(0.f,hypotf(u,v-.045f)-.055f);o[0]=u*(1-.35f*e*8)+.006f*sinf(v*70);o[1]=v+.007f*sinf(u*80);o[2]=hh(u,v)-e*.28f;};
    uint32_t b0=0;for(int i=0;i<=N;i++)for(int j=0;j<=N;j++){float p[3],x[3],y[3];pt(i,j,p);pt(min(i+1,N),j,x);pt(i,min(j+1,N),y);float a1[3],b1[3];if(i==N)pt(i-1,j,x);if(j==N)pt(i,j-1,y);for(int k=0;k<3;k++){a1[k]=(x[k]-p[k])*(i==N?-1:1);b1[k]=(y[k]-p[k])*(j==N?-1:1);}float n[3]={a1[1]*b1[2]-a1[2]*b1[1],a1[2]*b1[0]-a1[0]*b1[2],a1[0]*b1[1]-a1[1]*b1[0]};unit(n);uint32_t g=S.vert(p,n);if(!i&&!j)b0=g;(void)b0;if(i&&j)for(uint32_t w:{g-N-2,g-N-1,g-1,g-1,g-N-1,g})P.ix.push_back(w);}}
   S.box({.010f,.030f,.028f},{.072f,.148f,.0085f},bk,PHONE);S.box({.010f,.030f,.0327f},{.066f,.140f,.0012f},sc,PHONE);
   S.tube({-.035f,.022f,.046f},{.062f,.022f,.046f},.030f,.039f,wh,CUP,24);S.tube({.062f,.022f,.046f},{.072f,.022f,.046f},.041f,.040f,bk,CUP,24);S.tube({-.012f,.022f,.046f},{.036f,.022f,.046f},.0335f,.0378f,br,CUP,24);
  }else{S.box({.0f,.075f,.038f},{.225f,.31f,.005f},br,CLIPBOARD);S.box({.0f,.068f,.0418f},{.205f,.28f,.0022f},wh,CLIPBOARD);S.box({.0f,.212f,.045f},{.09f,.022f,.009f},st,CLIPBOARD);for(int k=0;k<9;k++)S.box({k%3==2?-.03f:.0f,.17f-k*.026f,.0431f},{k%3==2?.11f:.17f,.0035f,.0004f},bk,CLIPBOARD);}
 }
}
