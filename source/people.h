// Personnages du garage : squelette, animations, tenues, deplacements et roles.
namespace people{
using bikes::X;using bikes::D;using bikes::Err;using bikes::low;using bikes::mul;
struct Q{float x,y,z,w;};
static Q nlerp(Q a,Q b,float t){float d=a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w,s=d<0?-1.f:1.f;Q r{a.x+(b.x*s-a.x)*t,a.y+(b.y*s-a.y)*t,a.z+(b.z*s-a.z)*t,a.w+(b.w*s-a.w)*t};float l=sqrtf(r.x*r.x+r.y*r.y+r.z*r.z+r.w*r.w);if(l<1e-6f)return a;r.x/=l;r.y/=l;r.z/=l;r.w/=l;return r;}
static X inverse(const X&m){X r;for(int i=0;i<3;i++)for(int j=0;j<3;j++)r[i*3+j]=m[j*3+i];for(int i=0;i<3;i++)r[9+i]=-(r[i*3]*m[9]+r[i*3+1]*m[10]+r[i*3+2]*m[11]);return r;}
struct Vtx{float p[3],n[3],t[2],b[4],w[4];};
struct Part{int tex=-1,nrm=-1,mask=-1;float col[3]={1,1,1};int prop=0,mode=0,gear=0;vector<uint32_t> ix;}; // gear : 1 casque, 2 bottes // mode : 0 normal, 1 logo, 2 peau et cheveux
struct Fig{bool rider=false;X grip[2]={};array<int,52> where{};float chir=1;float gain[4]={1,1,1,0};float hip=0;vector<string> bone;vector<int> par;vector<X> rest,inv;vector<X> fix;vector<int> map;vector<array<float,3>> at;float tint[8]={0,0,0,0,0,0,0,0};vector<int> pal;vector<Vtx> v;vector<Part> parts;vector<bikes::Tex> tex;};
struct Look{int rider=0,jacket=0,place=0;string who="Marc",top,bottom,logo="*"; // couleurs vides : d'origine ; logo : "" aucun, "*" MXRP, sinon fichier
 string suit,spaint,gloves,helmet,hpaint,goggles,boots,bpaint;};
struct Over{D d;bikes::Rec r;};
static void overlay(map<string,Over>& o,const string& id){if(id.empty())return;auto d=gear::openPaint(id);if(!d||!d->magic("PNT\0"))return;for(auto& r:bikes::records(*d,104,d->n,false))o[low(r.name)]={d,r};}
struct Loader{
 Fig& f;map<string,Over>& over;map<string,int> texIx;vector<X> bind;int gear=0;
 int texture(const bikes::File& F,int id,const string& tag){
  if(id<1||id>int(F.base.size()))return -1;auto& r=F.base[id-1];string k=tag+to_string(id);auto i=texIx.find(k);if(i!=texIx.end())return i->second;
  bikes::Tex t;bool ok=false;auto o=over.find(low(r.name));if(o!=over.end())ok=bikes::decode(*o->second.d,o->second.r,t);if(!ok)ok=bikes::decode(*F.d,r,t);
  if(!ok)return texIx[k]=-1;f.tex.push_back(move(t));return texIx[k]=int(f.tex.size())-1;}
 Part& part(int tex,const float* c,int prop=0){for(auto& p:f.parts)if(!p.mode&&p.gear==gear&&p.nrm<0&&p.tex==tex&&p.prop==prop&&(tex>=0||(p.col[0]==c[0]&&p.col[1]==c[1]&&p.col[2]==c[2])))return p;f.parts.push_back({});auto& p=f.parts.back();p.tex=tex;p.prop=prop;p.gear=gear;copy(c,c+3,p.col);return p;}
 void body(const bikes::File& F,size_t o){
  auto& d=*F.d;int nm=d.at<int>(o+24);if(nm<0||nm>500)throw Err{"tenue invalide"};vector<bikes::Mat> mats;
  for(int i=0;i<nm;i++){size_t p=o+28+56*i;bikes::Mat m;m.tex=d.at<int>(p+44);for(int k=0;k<3;k++)m.col[k]=d.at<float>(p+4+4*k);mats.push_back(m);}
  size_t p=o+28+56*size_t(nm);int n=d.at<int>(p);p+=4;if(n<0||n>3000000)throw Err{"tenue invalide"};auto V=d.ptr(p,size_t(n)*72);size_t N=n;p+=N*72;
  int nf=d.at<int>(p);p+=4;if(nf<0||nf>6000000)throw Err{"tenue invalide"};auto Fc=d.ptr(p,size_t(nf)*12);p+=size_t(nf)*12;int nn=d.at<int>(p);p+=4;if(nn<1||nn>1000)throw Err{"squelette invalide"};
  struct Job{int node;size_t sub;int ns;size_t skin;int vn;};vector<Job> jobs;
  for(int k=0;k<nn;k++){
   auto q=(const char*)d.ptr(p,240);string name(q,strnlen(q,100));int fl=d.at<int>(p+100);float M[16];memcpy(M,q+104,64);
   X m={M[0],M[1],M[2],M[4],M[5],M[6],M[8],M[9],M[10],M[3],M[7],M[11]};int par=d.at<int>(p+232),nc=d.at<int>(p+236);if(par<0||par>k||nc<0||nc>5000)throw Err{"squelette invalide"};
   size_t z=p+240+4*size_t(nc);int ns=d.at<int>(z);z+=4;if(ns<0||ns>5000)throw Err{"squelette invalide"};Job j{k,z,ns,0,0};z+=24*size_t(ns);j.vn=d.at<int>(z);z+=8;
   if(fl&0x2000){if(j.vn<0||j.vn>n)throw Err{"peau invalide"};j.skin=z;z+=124*size_t(j.vn);}
   if(fl&0x10000){int a=d.at<int>(z);z+=4;for(int i=0;i<a;i++)z+=4+size_t(d.at<int>(z))*(40*size_t(j.vn)+4);}
   f.bone.push_back(name);f.par.push_back(par-1);f.rest.push_back(m);bind.push_back(par?mul(bind[par-1],m):m);f.inv.push_back(inverse(bind.back()));
   if(ns)jobs.push_back(j);p=z+24;}
  for(auto& j:jobs){int lo=n;for(int i=0;i<j.ns;i++)lo=min(lo,d.at<int>(j.sub+24*i+16));
   for(int i=0;i<j.ns;i++){int mt=d.at<int>(j.sub+24*i+4),a=d.at<int>(j.sub+24*i+8),c=d.at<int>(j.sub+24*i+12);
    if(mt<0||mt>=nm||a<0||c<0||a>nf-c)throw Err{"tenue invalide"};int id=mats[mt].tex;
    if(id>=1&&id<=int(F.base.size())&&low(F.base[id-1].name).rfind("w_",0)==0)continue; // numero et nom vides
    int t=texture(F,id,"r");map<int,uint32_t> seen;auto& P=part(t,mats[mt].col);
    for(size_t q=size_t(a)*3;q<size_t(a+c)*3;q++){int ix;memcpy(&ix,Fc+q*4,4);if(ix<0||ix>=n)throw Err{"tenue invalide"};
     auto s=seen.find(ix);if(s!=seen.end()){P.ix.push_back(s->second);continue;}
     Vtx v={};memcpy(v.t,V+N*12+size_t(ix)*8,8);
     if(j.skin&&ix-lo>=0&&ix-lo<j.vn){
      auto r=d.ptr(j.skin+124*size_t(ix-lo),124);memcpy(v.p,r,12);memcpy(v.n,r+12,12);int cnt,b[10];float w[10];memcpy(&cnt,r+40,4);memcpy(b,r+44,40);memcpy(w,r+84,40);cnt=clamp(cnt,0,10);
      int o4[10];for(int k=0;k<10;k++)o4[k]=k;sort(o4,o4+cnt,[&](int x,int y){return w[x]>w[y];});float sum=0;for(int k=0;k<min(cnt,4);k++)sum+=w[o4[k]];
      for(int k=0;k<min(cnt,4);k++){int bi=b[o4[k]];if(bi<0||bi>=nn)bi=0;v.b[k]=float(bi);v.w[k]=sum>0?w[o4[k]]/sum:0;}if(sum<=0){v.b[0]=float(j.node);v.w[0]=1;}
     }else{float a3[3],n3[3];memcpy(a3,V+size_t(ix)*12,12);memcpy(n3,V+N*20+size_t(ix)*12,12);bikes::apply(bind[j.node],a3,v.p);bikes::apply(bind[j.node],n3,v.n,true);v.b[0]=float(j.node);v.w[0]=1;}
     uint32_t at=uint32_t(f.v.size());f.v.push_back(v);seen[ix]=at;P.ix.push_back(at);}}}
 }
 int find(const char* n){for(size_t i=0;i<f.bone.size();i++)if(low(f.bone[i])==low(n))return int(i);return -1;}
 void attach(const gear::Item& it,const gear::Ref& r,const char* bone,const string& tag){
  int b=find(bone);if(b<0||r.file.empty())return;auto d=gear::read(it,r.file);if(!d||!d->magic("EDF\0"))return;auto F=bikes::openModel(d);
  if(!r.name.empty()&&!F.sub.count(r.name))return;auto m=bikes::scene(F,4,r.name.empty());for(auto& x:bikes::records(*F.d,m.end,F.limit,true))if(x.kind=='A')F.base.push_back(x);
  auto s=r.name.empty()?m:bikes::scene(F,F.sub[r.name]);
  for(auto& g:s.g){int id=s.mats[g.mat].tex;string n=id>=1&&id<=int(F.base.size())?low(F.base[id-1].name):"";auto& P=part(texture(F,id,tag),s.mats[g.mat].col);
   for(auto& q:g.v){Vtx v={};bikes::apply(bind[b],q.p,v.p);bikes::apply(bind[b],q.n,v.n,true);v.t[0]=q.t[0];v.t[1]=q.t[1];v.b[0]=float(b);v.w[0]=1;P.ix.push_back(uint32_t(f.v.size()));f.v.push_back(v);}}
 }
};
static void palette(Fig& F){ // seuls les os utilises sont envoyes a la carte graphique
 auto f=&F;
 vector<int> at2(f->bone.size(),-1);
 for(auto& v:f->v)for(int k=0;k<4;k++){if(!(v.w[k]>0)){v.w[k]=0;v.b[k]=0;continue;}int b=int(v.b[k]+.5f);if(b<0||b>=int(at2.size()))b=0;if(at2[b]<0){at2[b]=int(f->pal.size());f->pal.push_back(b);}v.b[k]=float(at2[b]);}
 if(f->pal.size()>100)throw Err{"squelette trop grand"};
}
#include "objects.h"
#include "work.h"
#include "cast.h"
static void badge(Fig& f,const Look& k){ // logo du team pose sur une tenue des mods : dos et poitrine
 if(k.logo.empty())return;bikes::Tex l;if(!logoImage(k.logo,512,l))return;float ratio=float(l.w)/l.h;X G=f.fix[0];
 auto who=[&](int r){for(size_t i=0;i<f.map.size();i++)if(f.map[i]==r)return int(i);return -1;};int s=who(3),n=who(4),ls=who(7),rs=who(26);if(s<0||n<0||ls<0||rs<0)return;
 auto up=[&](const float* a,float* o){bikes::apply(G,a,o,true);};float S[3],L[3],R[3];up(f.at[n].data(),S);up(f.at[ls].data(),L);up(f.at[rs].data(),R);float cx=(L[0]+R[0])/2,top=(L[1]+R[1])/2;
 auto arm=[&](int b){int m=f.map[b];for(int g=0;m<0&&f.par[b]>=0&&g<200;g++){b=f.par[b];m=f.map[b];}return (m>=7&&m<=24)||m>=26;};
 vector<pair<const vector<uint32_t>*,int>> src;size_t np=f.parts.size();int tex=-1;
 for(int side=0;side<2;side++){if((side==0&&k.place==2)||(side==1&&k.place==1))continue;float w=side?.095f:.27f,h=w/ratio;if(!side&&h>.15f){h=.15f;w=h*ratio;}if(side&&h>.055f){h=.055f;w=h*ratio;}float x0=side?cx-.095f*(L[0]<R[0]?1:-1):cx,y0=side?top-.115f:top-.135f;
  Part q;q.mode=1;vector<Vtx> nv;double s1=0,s2=0;int sn=0;for(size_t p=0;p<np;p++){if(f.parts[p].gear)continue;auto& ix=f.parts[p].ix;for(size_t i=0;i+2<ix.size();i+=3){float P[3][3],N[3];bool in=false,ok=true;float mx[2]={1e9,1e9},Mx[2]={-1e9,-1e9};for(int j=0;j<3;j++){auto& v=f.v[ix[i+j]];up(v.p,P[j]);if(arm(int(v.b[0]+.5f)))ok=false;for(int a=0;a<2;a++){mx[a]=min(mx[a],P[j][a]);Mx[a]=max(Mx[a],P[j][a]);}}
    if(!ok||Mx[0]<x0-w/2||mx[0]>x0+w/2||Mx[1]<y0-h/2||mx[1]>y0+h/2)continue;float a[3]={0,0,0};for(int j=0;j<3;j++){up(f.v[ix[i+j]].n,N);for(int c=0;c<3;c++)a[c]+=N[c];}if(side?a[2]<.75f:a[2]>-.75f)continue;(void)in;
    if(int q3=f.parts[p].tex;q3>=0&&!f.tex[q3].px.empty()){auto& T=f.tex[q3];auto &A=f.v[ix[i]],&B=f.v[ix[i+1]],&C=f.v[ix[i+2]];for(float w:{.2f,.5f,.8f}){float U=A.t[0]*(1-w)+(B.t[0]+C.t[0])*.5f*w,V=A.t[1]*(1-w)+(B.t[1]+C.t[1])*.5f*w;U-=floorf(U);V-=floorf(V);auto x=&T.px[(size_t(min(T.h-1,int(V*T.h)))*T.w+min(T.w-1,int(U*T.w)))*4];double l=x[0]*.3+x[1]*.59+x[2]*.11;s1+=l;s2+=l*l;sn++;}}
    for(int j=0;j<3;j++){Vtx v=f.v[ix[i+j]];for(int c=0;c<3;c++)v.p[c]+=v.n[c]*.0035f;float u=(P[j][0]-(x0-w/2))/w;if(side)u=1-u;v.t[0]=u;v.t[1]=1-(P[j][1]-(y0-h/2))/h;nv.push_back(v);}}}
  if(nv.empty())continue;if(k.place==3&&sn>5&&s2/sn-(s1/sn)*(s1/sn)>18*18)continue; // tissu deja imprime a cet endroit
  if(tex<0){f.tex.push_back(move(l));tex=int(f.tex.size())-1;}q.tex=tex;uint32_t b=uint32_t(f.v.size());for(size_t i=0;i<nv.size();i++)q.ix.push_back(b+uint32_t(i));f.v.insert(f.v.end(),nv.begin(),nv.end());f.parts.push_back(move(q));}
}
static shared_ptr<Fig> build(const Look& k,bool hang=false){
 auto f=make_shared<Fig>();map<string,Over> o;if(!k.rider&&!hang)return character(k);
 for(auto& p:{k.spaint,k.gloves,k.hpaint,k.goggles,k.bpaint})try{overlay(o,p);}catch(Err&){}
 auto it=gear::get("riders",k.suit);if(!it)it=gear::get("riders","default_mx");if(!it)throw Err{"tenue introuvable"};
 Loader L{*f,o,{},{}};
 auto cfg=gear::tree(gear::text(*it,"gfx.cfg"));auto r=gear::resolve(*it,cfg,"model");auto d=gear::read(*it,r.file.empty()?"rider.edf":r.file);auto F=bikes::openModel(d);
 size_t at=4;if(!r.name.empty()&&F.sub.count(r.name))at=F.sub[r.name];
 { // les textures suivent la scene principale : on saute sa geometrie et sa peau
  auto& dd=*F.d;size_t p=4+28+56*size_t(dd.at<int>(28));int n=dd.at<int>(p);p+=4+72*size_t(n);int nf=dd.at<int>(p);p+=4+12*size_t(nf);int nn=dd.at<int>(p);p+=4;if(nn<0||nn>5000)throw Err{"tenue invalide"};
  for(int i=0;i<nn;i++){int fl=dd.at<int>(p+100),nc=dd.at<int>(p+236);size_t z=p+240+4*size_t(nc);int ns=dd.at<int>(z);z+=4+24*size_t(ns);int vn=dd.at<int>(z);z+=8;if(fl&0x2000)z+=124*size_t(vn);if(fl&0x10000){int a=dd.at<int>(z);z+=4;for(int q=0;q<a;q++)z+=4+size_t(dd.at<int>(z))*(40*size_t(vn)+4);}p=z+24;}
  for(auto& x:bikes::records(dd,p,F.limit,true))if(x.kind=='A')F.base.push_back(x);}
 L.body(F,at);if(f->bone.size()>600)throw Err{"squelette trop grand"};
{auto lk=[&](const char* key,const char* def){string v=gear::val(cfg,key);return v.empty()?string(def):v;};
 L.gear=1;
 if(auto h=gear::get("helmets",k.helmet.empty()?"default":k.helmet)){auto c=gear::tree(gear::text(*h,"gfx.cfg"));try{L.attach(*h,gear::resolve(*h,c,"model"),lk("helmetlinkobj","riderRIG_Head").c_str(),"h");}catch(Err&){}}
 L.gear=2;
 if(auto b=gear::get("boots",k.boots.empty()?"default":k.boots)){auto c=gear::tree(gear::text(*b,"gfx.cfg"));
  try{L.attach(*b,gear::resolve(*b,c,"left.model"),lk("leftbootlinkobj","riderRIG_LeftKneeTwist").c_str(),"l");L.attach(*b,gear::resolve(*b,c,"right.model"),lk("rightbootlinkobj","riderRIG_RightKneeTwist").c_str(),"d");}catch(Err& e){expo::note("bottes "+k.boots+" : "+e.what);}}else expo::note("bottes absentes : "+k.boots);
 }
 retarget(*f,L.bind);if(!hang)badge(*f,k);objects(*f);if(hang)return f;
 palette(*f);
 return f;
}
// Equipement expose dans un casier : tenue suspendue, casque sur l'etagere, bottes en bas
static shared_ptr<Fig> locker(const Look& k,int bay){
 auto f=build(k,true);const float cx[3]={-.415f,.361f,1.136f};X G=f->fix[0];size_t B=f->bone.size();
 auto it=clips.find("idle1");if(it==clips.end())throw Err{"gestes absents"};auto& c=it->second;array<Q,RIGN> q;for(int i=0;i<RIGN;i++){auto a=&c.q[size_t(i)*4];q[i]=nlerp({float(a[0]),float(a[1]),float(a[2]),float(a[3])},{float(a[0]),float(a[1]),float(a[2]),float(a[3])},0);}
 for(int i=0;i<6;i++)q[i]={0,0,0,1};for(int i=44;i<RIGN;i++)q[i]={0,0,0,1}; // droit, bras le long du corps
 auto st=[](const Q& q){float x=q.x,y=q.y,z=q.z,w=q.w;return X{1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w),2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w),2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y),0,0,0};};
 vector<X> D(B);for(size_t i=0;i<B;i++){int m=f->map[i],a=f->par[i];D[i]=m>=0?mul(st(q[m]),f->fix[i]):a>=0?D[a]:G;float d[3]={0,0,0},e[3]={0,0,0};if(a>=0){for(int j=0;j<3;j++)d[j]=f->at[i][j]-f->at[a][j];bikes::apply(D[a],d,e,true);}for(int j=0;j<3;j++)D[i][9+j]=(a>=0?D[a][9+j]:0)+e[j];}
 auto off=[&](int b){int m=f->map[b];for(int g=0;m<0&&f->par[b]>=0&&g<200;g++){b=f->par[b];m=f->map[b];}return m==4||m==5||(m>=LHAND&&m<LHAND+16)||(m>=RHAND&&m<RHAND+16)||m==46||m==47||m==50||m==51;};
 float lo[3][3],hi[3][3];for(int g=0;g<3;g++)for(int j=0;j<3;j++){lo[g][j]=1e9;hi[g][j]=-1e9;}
 vector<char> keepArm(f->v.size(),0);for(size_t i=0;i<f->v.size();i++)for(int j=0;j<4;j++)if(f->v[i].w[j]>.3f){int b=int(f->v[i].b[j]+.5f),m=b>=0&&b<int(B)?f->map[b]:-1;for(int g=0;b>=0&&b<int(B)&&m<0&&f->par[b]>=0&&g<200;g++){b=f->par[b];m=f->map[b];}if(m>=3&&m<LTHIGH)keepArm[i]=1;}
 vector<char> tag(f->v.size(),-1),bad(f->v.size(),0);for(auto& p:f->parts)for(auto i:p.ix)tag[i]=char(p.gear);
 for(size_t i=0;i<f->v.size();i++){auto& v=f->v[i];if(tag[i]<0)continue;float P[3]={0,0,0},N[3]={0,0,0};
  if(tag[i]){bikes::apply(G,v.p,P,true);bikes::apply(G,v.n,N,true);}
  else for(int j=0;j<4;j++)if(v.w[j]>0){int b=int(v.b[j]+.5f);if(off(b)&&v.w[j]>.4f)bad[i]=1;float d[3],e[3];for(int a=0;a<3;a++)d[a]=v.p[a]-f->at[b][a];bikes::apply(D[b],d,e);for(int a=0;a<3;a++)P[a]+=e[a]*v.w[j];bikes::apply(D[b],v.n,e,true);for(int a=0;a<3;a++)N[a]+=e[a]*v.w[j];}
  P[0]=-P[0];P[2]=-P[2];N[0]=-N[0];N[2]=-N[2]; // face au garage
  memcpy(v.p,P,12);memcpy(v.n,N,12);for(int j=0;j<4;j++){v.b[j]=0;v.w[j]=j==0;}if(bad[i])continue;int g=tag[i];for(int j=0;j<3;j++){lo[g][j]=min(lo[g][j],P[j]);hi[g][j]=max(hi[g][j],P[j]);}}
 vector<char> arm(f->v.size(),0);arm=keepArm;
 for(auto& p:f->parts)if(!p.gear){vector<uint32_t> k2;auto* T=p.tex>=0&&!f->tex[p.tex].px.empty()?&f->tex[p.tex]:nullptr;auto flesh=[&](uint32_t a,uint32_t b,uint32_t c){if(!T||!(arm[a]&&arm[b]&&arm[c]))return false;if(p.mode==2)return true;int n=0;const float W[4][3]={{.34f,.33f,.33f},{.7f,.15f,.15f},{.15f,.7f,.15f},{.15f,.15f,.7f}};for(auto& w:W){float U=f->v[a].t[0]*w[0]+f->v[b].t[0]*w[1]+f->v[c].t[0]*w[2],V=f->v[a].t[1]*w[0]+f->v[b].t[1]*w[1]+f->v[c].t[1]*w[2];U-=floorf(U);V-=floorf(V);auto x=&T->px[(size_t(min(T->h-1,int(V*T->h)))*T->w+min(T->w-1,int(U*T->w)))*4];float r=x[0]/255.f,g=x[1]/255.f,l=x[2]/255.f,mx=max(r,max(g,l)),mn=min(r,min(g,l));if(mx<.14f||mx==mn)continue;float sat=(mx-mn)/mx,hue=60*(g-l)/(mx-mn);n+=r==mx&&g>=l&&hue>6&&hue<34&&sat>.18f&&sat<.68f;}return n>=3;};for(size_t i=0;i+2<p.ix.size();i+=3)if(!bad[p.ix[i]]&&!bad[p.ix[i+1]]&&!bad[p.ix[i+2]]&&!flesh(p.ix[i],p.ix[i+1],p.ix[i+2]))k2.insert(k2.end(),p.ix.begin()+i,p.ix.begin()+i+3);p.ix.swap(k2);}
 float yaw=-.42f,cy=cosf(yaw),sy=sinf(yaw),tall=max(.1f,hi[0][1]-lo[0][1]),wide=max(.1f,hi[0][0]-lo[0][0]),sc=min(1.f,min(1.40f/tall,.60f/wide));
 for(size_t i=0;i<f->v.size();i++){if(tag[i]<0)continue;auto& v=f->v[i];int g=tag[i];float c0[3];for(int j=0;j<3;j++)c0[j]=(lo[g][j]+hi[g][j])/2;
  if(g==0){v.p[0]=cx[bay]+(v.p[0]-c0[0])*sc;v.p[1]=1.945f+(v.p[1]-hi[0][1])*sc;v.p[2]=2.93f+(v.p[2]-c0[2])*.62f*sc;v.n[2]/=.62f;float l=sqrtf(v.n[0]*v.n[0]+v.n[1]*v.n[1]+v.n[2]*v.n[2]);if(l>0)for(auto& n:v.n)n/=l;}
  else if(g==1){float x=v.p[0]-c0[0],z=v.p[2]-c0[2],nx=v.n[0],nz=v.n[2];v.p[0]=cx[bay]+cy*x+sy*z;v.p[2]=2.90f-sy*x+cy*z;v.p[1]=2.116f+v.p[1]-lo[1][1];v.n[0]=cy*nx+sy*nz;v.n[2]=-sy*nx+cy*nz;}
  else{v.p[0]=cx[bay]+(v.p[0]-c0[0]);v.p[2]=2.88f+v.p[2]-c0[2];v.p[1]=.064f+v.p[1]-lo[2][1];}}
 { // cintre : epaules dans la tenue, crochet pose sur la barre ; la tenue se cale dessus
  float x=cx[bay],y[2]={-9,-9},z=0;int nz=0;auto by=[&](const Vtx& v,float a,float w){return fabsf(fabsf(v.p[0]-x)-a)<w;};
  for(size_t i=0;i<f->v.size();i++)if(tag[i]==0&&!bad[i]){auto& v=f->v[i];if(by(v,.075f,.018f))y[0]=max(y[0],v.p[1]);if(by(v,.155f,.018f))y[1]=max(y[1],v.p[1]);}
  if(y[0]<0||y[1]<0||y[0]-y[1]>.16f){y[0]=1.90f;y[1]=1.86f;}
  for(size_t i=0;i<f->v.size();i++)if(tag[i]==0&&!bad[i]&&by(f->v[i],.12f,.03f)&&f->v[i].p[1]>(y[0]+y[1])/2-.02f){z+=f->v[i].p[2];nz++;}
  float up=1.918f-y[0],dz=nz?2.93f-z/nz:0;for(size_t i=0;i<f->v.size();i++)if(tag[i]==0){f->v[i].p[1]+=up;f->v[i].p[2]+=dz;}
  float yn=1.918f-.013f,ys=y[1]+up-.013f;const float wood[3]={.20f,.125f,.07f},st3[3]={.62f,.64f,.67f};Shape S{*f,0,bikes::ident()};
  for(int s:{-1,1}){S.tube({x,yn+.022f,2.93f},{x+s*.075f,yn,2.93f},.0105f,.0105f,wood,0,10);S.tube({x+s*.075f,yn,2.93f},{x+s*.155f,ys,2.93f},.0105f,.012f,wood,0,10);S.tube({x+s*.155f,ys,2.93f},{x+s*.185f,ys-.022f,2.93f},.012f,.009f,wood,0,10);}
  array<float,3> q{x,yn+.025f,2.93f};auto wire=[&](array<float,3> r){S.tube(q,r,.0022f,.0022f,st3,0,6);q=r;};wire({x,1.952f,2.93f});for(int k=0;k<=9;k++){float a=-1.9f+k*.42f;wire({x,1.98f+.0155f*sinf(a),2.93f+.0155f*cosf(a)});}
 }
 vector<Part> keep;for(auto& p:f->parts)if(!p.ix.empty()&&p.prop==0)keep.push_back(p);f->parts.swap(keep);f->pal={0};f->rider=false;return f;
}
#include "acts.h"
}
