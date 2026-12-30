// Personnages et animations de equipe.dat : corps Microsoft Rocketbox (licence MIT), gestes Rocketbox et CMU.
extern "C" const unsigned char _binary_logo_png_start[],_binary_logo_png_end[];
struct Clip{int frames=0;float fps=30,hand[3]={};vector<float> p;vector<short> q;float len()const{return (frames-1)/fps;}float end(int k)const{return p[size_t(frames-1)*3+k];}};
static map<string,Clip> clips;
struct Actor{string name,desc;bool mec=false,donor=false,back=false,chest=false;int jacket=-1;float gain[3]={1,1,1};float mean[2]={};size_t at=0;int parts=0,texs=0;vector<array<float,3>> rest;};
static vector<Actor> actors;static bikes::D cast;static fs::path logos;
static bool openCast(const fs::path& file){
 auto d=make_shared<bikes::Data>();if(!d->open(file)||memcmp(d->p,"CRW2",4))return false;
 int nb=d->at<int>(4),nc=d->at<int>(8),na=d->at<int>(12);if(nb!=RIGN||nc<1||nc>200||na<1||na>100)return false;size_t p=16;
 for(int i=0;i<nb;i++,p+=28)if(d->at<int>(p+24)>=i||d->at<int>(p+24)<-1||string((const char*)d->ptr(p,24))!=string("Bip01 ")+RIG[i])return false;
 for(int i=0;i<nc;i++){string n((const char*)d->ptr(p,12));Clip c;c.frames=d->at<int>(p+12);c.fps=d->at<float>(p+16);for(int k=0;k<3;k++)c.hand[k]=d->at<float>(p+20+4*k);p+=32;if(c.frames<2||c.frames>20000||!(c.fps>1&&c.fps<500))return false;
  c.p.resize(size_t(c.frames)*3);memcpy(c.p.data(),d->ptr(p,c.p.size()*4),c.p.size()*4);for(auto& q:c.p)if(!(fabsf(q)<100))q=0;p+=c.p.size()*4;c.q.resize(size_t(c.frames)*RIGN*4);memcpy(c.q.data(),d->ptr(p,c.q.size()*2),c.q.size()*2);p+=c.q.size()*2;clips[n]=move(c);}
 for(int i=0;i<na;i++){Actor a;a.name=(const char*)d->ptr(p,24);a.desc=(const char*)d->ptr(p+24,48);a.mec=d->at<int>(p+72)&1;a.donor=(d->at<int>(p+72)&2)!=0;for(int k=0;k<2;k++)a.mean[k]=d->at<float>(p+76+4*k);a.parts=d->at<int>(p+84);a.texs=d->at<int>(p+88);a.jacket=d->at<int>(p+92);for(int k=0;k<3;k++)a.gain[k]=d->at<float>(p+96+4*k);p+=108;
  a.rest.resize(RIGN);memcpy(a.rest.data(),d->ptr(p,RIGN*12),RIGN*12);p+=RIGN*12;a.at=p;
  for(int k=0;k<a.parts;k++){string pn((const char*)d->ptr(p,12));a.back|=pn=="dos";a.chest|=pn=="poitrine";int v=d->at<int>(p+12),n=d->at<int>(p+16);p+=20+size_t(v)*(12+6+8+4+4)+size_t(n)*2;}for(int k=0;k<a.texs;k++)p+=4+size_t(d->at<int>(p));for(auto& r:a.rest)for(auto& q:r)if(!(fabsf(q)<10))q=0;for(auto& q:a.gain)if(!(q>0&&q<9))q=1;if(a.parts<0||a.parts>40||a.texs<0||a.texs>20)return false;actors.push_back(a);}
 for(const char* k:{"walk","tl90","tr90","crin","crwork","crout","bolt","table","read","idle1","talk1","lis1"})if(!clips.count(k))return false;
 copy(actors[0].rest.begin(),actors[0].rest.end(),rig.rest.begin());cast=d;return rig.ok=true;
}
static const Actor* actor(const string& n){for(auto& a:actors)if(a.name==n)return &a;return actors.empty()?nullptr:&actors[0];}
static const Actor* dressed(const Look& k){auto a=actor(k.who);return a&&k.jacket&&a->jacket>=0&&a->jacket<int(actors.size())?&actors[a->jacket]:a;} // corps affiche : le sien ou celui de la veste du team
static void rgb(const string& s,float* c){unsigned v=0;sscanf(s.c_str(),"#%x",&v);c[0]=((v>>16)&255)/255.f;c[1]=((v>>8)&255)/255.f;c[2]=(v&255)/255.f;}
// Image (fichier ou memoire) en RGBA, reduite a lim pixels ; trim : bords transparents retires
static bool picture(const void* mem,size_t size,const fs::path* file,int lim,bool trim,bikes::Tex& t){
 CoInitializeEx(nullptr,COINIT_MULTITHREADED);bool ok=false;
 IWICImagingFactory* f=nullptr;IWICStream* s=nullptr;IWICBitmapDecoder* d=nullptr;IWICBitmapFrameDecode* fr=nullptr;IWICFormatConverter* c=nullptr;
 if(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_IWICImagingFactory,(void**)&f))){
  HRESULT h=file?f->CreateDecoderFromFilename(file->c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&d):f->CreateStream(&s);
  if(!file&&SUCCEEDED(h)&&SUCCEEDED(h=s->InitializeFromMemory((BYTE*)mem,DWORD(size))))h=f->CreateDecoderFromStream(s,nullptr,WICDecodeMetadataCacheOnDemand,&d);
  if(SUCCEEDED(h)&&SUCCEEDED(d->GetFrame(0,&fr))&&SUCCEEDED(f->CreateFormatConverter(&c))&&SUCCEEDED(c->Initialize(fr,GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom))){
   UINT w=0,H=0;c->GetSize(&w,&H);
   if(w&&H&&w<=8192&&H<=8192){vector<bikes::u8> a(size_t(w)*H*4);if(SUCCEEDED(c->CopyPixels(nullptr,w*4,UINT(a.size()),a.data()))){
    UINT x0=0,y0=0,x1=w-1,y1=H-1;if(trim){x0=w;y0=H;x1=y1=0;for(UINT y=0;y<H;y++)for(UINT x=0;x<w;x++)if(a[(size_t(y)*w+x)*4+3]>40){x0=min(x0,x);x1=max(x1,x);y0=min(y0,y);y1=max(y1,y);}}
    if(x1>=x0&&y1>=y0){UINT W=x1-x0+1,Hh=y1-y0+1;
     if(int(max(W,Hh))<=lim&&!trim){t.w=W;t.h=Hh;t.px=move(a);}
     else{float k=max(1.f,max(W,Hh)/float(lim));t.w=max(1,int(W/k));t.h=max(1,int(Hh/k));t.px.resize(size_t(t.w)*t.h*4);
      for(int y=0;y<t.h;y++)for(int x=0;x<t.w;x++){UINT xa=x0+UINT(x*k),ya=y0+UINT(y*k),xb=min(x1+1,x0+UINT((x+1)*k)),yb=min(y1+1,y0+UINT((y+1)*k));if(xb<=xa)xb=xa+1;if(yb<=ya)yb=ya+1;double r[4]={};int n=0;
       for(UINT v=ya;v<yb;v++)for(UINT u=xa;u<xb;u++){auto q=&a[(size_t(v)*w+u)*4];double al=q[3];r[0]+=q[0]*al;r[1]+=q[1]*al;r[2]+=q[2]*al;r[3]+=al;n++;}
       auto o=&t.px[(size_t(y)*t.w+x)*4];for(int j=0;j<3;j++)o[j]=r[3]>0?bikes::u8(r[j]/r[3]):0;o[3]=bikes::u8(r[3]/n);}}
     ok=true;}}}}}
 if(c)c->Release();if(fr)fr->Release();if(d)d->Release();if(s)s->Release();if(f)f->Release();CoUninitialize();return ok;
}
static bool logoImage(const string& name,int lim,bikes::Tex& t){ // "*" : MXRP ; sinon fichier du dossier Logos
 if(name.empty())return false;if(name!="*"){auto p=logos/fs::u8path(name);if(picture(nullptr,0,&p,lim,true,t))return true;}
 return picture(_binary_logo_png_start,_binary_logo_png_end-_binary_logo_png_start,nullptr,lim,true,t);
}
// Chaque triangle est coupe en quatre en suivant la courbure : plus d'aretes visibles sur les epaules ni les visages
static void refine(Fig& f,Part& r){
 map<pair<uint32_t,uint32_t>,uint32_t> mid;vector<uint32_t> o;o.reserve(r.ix.size()*4);
 auto M=[&](uint32_t a,uint32_t b){auto k=make_pair(min(a,b),max(a,b));auto i=mid.find(k);if(i!=mid.end())return i->second;const Vtx A=f.v[k.first],B=f.v[k.second];Vtx v={};float w1=0,w2=0,l=0;for(int c=0;c<3;c++){w1+=(B.p[c]-A.p[c])*A.n[c];w2+=(A.p[c]-B.p[c])*B.n[c];}
  float d=0;for(int c=0;c<3;c++)d+=A.n[c]*B.n[c];float g=d>.2f?1.f:0.f; // arete vive : gardee
  for(int c=0;c<3;c++){v.p[c]=(A.p[c]+B.p[c])*.5f-g*(w1*A.n[c]+w2*B.n[c])*.125f;v.n[c]=A.n[c]+B.n[c];l+=v.n[c]*v.n[c];}l=sqrtf(max(l,1e-9f));for(int c=0;c<3;c++)v.n[c]/=l;for(int c=0;c<2;c++)v.t[c]=(A.t[c]+B.t[c])*.5f;
  vector<pair<float,float>> q;auto put=[&](const Vtx& s){for(int j=0;j<4;j++){if(s.w[j]<=0)continue;bool h=false;for(auto& x:q)if(x.second==s.b[j]){x.first+=s.w[j]*.5f;h=true;}if(!h)q.push_back({s.w[j]*.5f,s.b[j]});}};put(A);put(B);sort(q.begin(),q.end(),[](auto& x,auto& y){return x.first>y.first;});float z=0;for(size_t j=0;j<4&&j<q.size();j++)z+=q[j].first;for(size_t j=0;j<4&&j<q.size();j++){v.w[j]=q[j].first/z;v.b[j]=q[j].second;}
  uint32_t n=uint32_t(f.v.size());f.v.push_back(v);return mid[k]=n;};
 for(size_t i=0;i+2<r.ix.size();i+=3){uint32_t a=r.ix[i],b=r.ix[i+1],c=r.ix[i+2],x=M(a,b),y=M(b,c),z=M(c,a);for(uint32_t q:{a,x,z,x,b,y,z,y,c,x,y,z})o.push_back(q);}
 r.ix.swap(o);
}
static shared_ptr<Fig> character(const Look& k){
 auto own=actor(k.who),a=dressed(k);if(!a||!cast)throw Err{"equipe.dat absent"};auto f=make_shared<Fig>();auto& d=*cast;bool swap=a!=own;
 for(int i=0;i<RIGN;i++){f->bone.push_back(RIG[i]);f->map.push_back(i);f->fix.push_back(bikes::ident());f->at.push_back(a->rest[i]);}
 {size_t p=16;for(int i=0;i<RIGN;i++,p+=28)f->par.push_back(d.at<int>(p+24));}
 vector<string> kind;int tex[6]={-1,-1,-1,-1,-1,-1};
 auto take=[&](const Actor* A,bool body,bool head){ // la tete garde sa place au-dessus du corps choisi
  size_t p=A->at;
  for(int q=0;q<A->parts;q++){
   string n((const char*)d.ptr(p,12));int nv=d.at<int>(p+12),ni=d.at<int>(p+16);if(nv<0||ni<0||nv>65536||ni>3000000)throw Err{"equipe.dat abime"};p+=20;size_t P=p,N=P+size_t(nv)*12,U=N+size_t(nv)*6,B=U+size_t(nv)*8,W=B+size_t(nv)*4,I=W+size_t(nv)*4;p=I+size_t(ni)*2;
   bool h=n=="head"||n=="opacity";if(h?!head:!body)continue;if((n=="dos"&&k.place==2)||(n=="poitrine"&&k.place==1))continue;
   Part r;uint32_t base=uint32_t(f->v.size());auto pp=(const float*)d.ptr(P,size_t(nv)*12);auto nn=(const short*)d.ptr(N,size_t(nv)*6);auto uu=(const float*)d.ptr(U,size_t(nv)*8);auto bb=d.ptr(B,size_t(nv)*4);auto ww=d.ptr(W,size_t(nv)*4);auto ii=(const uint16_t*)d.ptr(I,size_t(ni)*2);
   for(int i=0;i<nv;i++){Vtx v={};memcpy(v.p,(const char*)pp+i*12,12);for(int j=0;j<3;j++)if(!(fabsf(v.p[j])<10))v.p[j]=0;short s[3];memcpy(s,(const char*)nn+i*6,6);for(int j=0;j<3;j++)v.n[j]=s[j]/32767.f;memcpy(v.t,(const char*)uu+i*8,8);float sum=0;for(int j=0;j<4;j++)sum+=ww[i*4+j];for(int j=0;j<4;j++){v.b[j]=bb[i*4+j]<RIGN?float(bb[i*4+j]):0.f;v.w[j]=sum>0?ww[i*4+j]/sum:j==0;}
    if(A!=a)for(int j=0;j<4;j++){int b=int(v.b[j]);for(int c=0;c<3;c++)v.p[c]+=v.w[j]*(a->rest[b][c]-A->rest[b][c]);}
    f->v.push_back(v);}
   for(int i=0;i<ni;i++){uint16_t x;memcpy(&x,(const char*)ii+i*2,2);r.ix.push_back(base+(x<nv?x:0));}
   if(n=="dos"||n=="poitrine")r.mode=1;else if(n!="body")r.mode=2;kind.push_back(n);f->parts.push_back(move(r));}
  for(int q=0;q<A->texs;q++){int n=d.at<int>(p);if(n<0)throw Err{"equipe.dat abime"};p+=4;bikes::Tex t;bool h=q==2||q==3||q==5;if(q<6&&(h?head:body)&&picture(d.ptr(p,n),n,nullptr,bikes::texLimit,false,t)){f->tex.push_back(move(t));tex[q]=int(f->tex.size())-1;}p+=n;}};
 take(a,true,!swap);if(swap){take(own,false,true);for(int j=0;j<3;j++)f->gain[j]=clamp(own->gain[j],.3f,2.f);f->gain[3]=1;}
 bool tint=swap;for(int j=0;j<2;j++){auto& c=j?k.bottom:k.top;if(c.empty()||a->mean[j]<=0)continue;tint=true;rgb(c,f->tint+j*4);f->tint[j*4+3]=1/a->mean[j]*255;}
 bikes::Tex l;float ratio=1;int logo=-1;if(logoImage(k.logo,512,l)){ratio=float(l.w)/l.h/1.8f;f->tex.push_back(move(l));logo=int(f->tex.size())-1;}
 for(size_t q=0;q<kind.size();q++){auto& r=f->parts[q];auto& n=kind[q];
  if(r.mode==1){r.tex=logo;if(logo<0){r.ix.clear();continue;}set<uint32_t> once(r.ix.begin(),r.ix.end());for(auto i:once){auto& v=f->v[i];if(ratio>1)v.t[1]=(v.t[1]-.5f)*ratio+.5f;else v.t[0]=(v.t[0]-.5f)/ratio+.5f;}}
  else if(n=="body"){r.tex=tex[0];r.nrm=tex[1];r.mask=tint?tex[4]:-1;}else if(n=="head"){r.tex=tex[2];r.nrm=tex[3];}else r.tex=tex[5];}
 for(size_t q=0;q<kind.size();q++)if(kind[q]!="opacity"&&bikes::texLimit>512)refine(*f,f->parts[q]);
 objects(*f);palette(*f);return f;
}
