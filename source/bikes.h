#include <unordered_map>
// Lecture des motos de MX Bikes non protegees : model.edf, paints .pnt, archives zip en clair.
#include <cstring>
#include <map>
#include <memory>
#include <thread>
#include <mutex>
#include <atomic>
#include <cmath>
#include <shlobj.h>
#include <zlib.h>
namespace bikes{
typedef unsigned char u8;
struct Err{const char* what;};
struct Data{ // fichier projete en memoire ou contenu extrait
 const u8* p=nullptr;size_t n=0;vector<u8> own;HANDLE f=INVALID_HANDLE_VALUE,m=nullptr;
 Data(){}Data(const Data&)=delete;Data& operator=(const Data&)=delete;
 ~Data(){if(m){UnmapViewOfFile(p);CloseHandle(m);}if(f!=INVALID_HANDLE_VALUE)CloseHandle(f);}
 bool open(const fs::path& x){
  f=CreateFileW(x.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,0,nullptr);
  LARGE_INTEGER s;if(f==INVALID_HANDLE_VALUE||!GetFileSizeEx(f,&s)||s.QuadPart<16)return false;
  m=CreateFileMappingW(f,nullptr,PAGE_READONLY,0,0,nullptr);if(!m)return false;
  p=(const u8*)MapViewOfFile(m,FILE_MAP_READ,0,0,0);n=size_t(s.QuadPart);if(!p){CloseHandle(m);m=nullptr;}return p;
 }
 template<class T>T at(size_t o)const{if(o>n||n-o<sizeof(T))throw Err{"fichier tronque"};T v;memcpy(&v,p+o,sizeof v);return v;}
 const u8* ptr(size_t o,size_t len)const{if(o>n||n-o<len)throw Err{"fichier tronque"};return p+o;}
 bool magic(const char* s)const{return n>=4&&!memcmp(p,s,4);}
};
typedef shared_ptr<Data> D;
static size_t inflateTo(const u8* src,size_t n,vector<u8>& out,size_t want){
 out.resize(want);z_stream z={};z.next_in=(Bytef*)src;z.avail_in=uInt(min<size_t>(n,0x7fffffff));z.next_out=out.data();z.avail_out=uInt(want);
 if(inflateInit2(&z,-15)!=Z_OK)return 0;
 inflate(&z,Z_FINISH);size_t got=z.total_out;inflateEnd(&z);out.resize(got);return got;
}
struct Entry{string name;size_t off=0,packed=0,size=0;int method=0;};
static vector<Entry> zipList(const Data& d){ // zip standard non chiffre uniquement
 vector<Entry> r;if(!d.magic("PK\3\4"))return r;
 size_t e=0;for(size_t i=d.n-22,k=0;k<66000;i--,k++){if(d.at<uint32_t>(i)==0x06054b50){e=i;break;}if(!i)break;}
 if(!e)return r;
 size_t p=d.at<uint32_t>(e+16);int c=d.at<uint16_t>(e+10);
 for(int i=0;i<c;i++){
  if(d.at<uint32_t>(p)!=0x02014b50)break;
  Entry x;int flags=d.at<uint16_t>(p+8);x.method=d.at<uint16_t>(p+10);x.packed=d.at<uint32_t>(p+20);x.size=d.at<uint32_t>(p+24);
  int a=d.at<uint16_t>(p+28),b=d.at<uint16_t>(p+30),k=d.at<uint16_t>(p+32);size_t h=d.at<uint32_t>(p+42);
  x.name.assign((const char*)d.ptr(p+46,a),a);for(auto&q:x.name)if(q=='\\')q='/';p+=46+a+b+k;
  if(flags&1||(x.method!=0&&x.method!=8))continue;
  if(d.at<uint32_t>(h)!=0x04034b50)continue;
  x.off=h+30+d.at<uint16_t>(h+26)+d.at<uint16_t>(h+28);r.push_back(x);
 }
 return r;
}
static D zipRead(const Data& d,const Entry& e){
 auto r=make_shared<Data>();if(e.size>900000000)return r;
 auto s=d.ptr(e.off,e.packed);
 if(e.method==0)r->own.assign(s,s+e.packed);else inflateTo(s,e.packed,r->own,e.size);
 r->p=r->own.data();r->n=r->own.size();return r;
}
static string low(string s){for(auto&c:s)c=char(tolower((u8)c));return s;}
static bool ends(const string&s,const char*e){size_t n=strlen(e);return s.size()>=n&&s.compare(s.size()-n,n,e)==0;}

struct Bike{string id,label,pack;fs::path dir,zip;string inner;}; // dir : dossier libre, zip : archive en clair
static vector<Bike> all;static vector<string> packs;static int locked=0;static fs::path mods,gameDir,profiles;
static bool head(const fs::path& p,const char* m){char b[4]={};ifstream f(p,ios::binary);return f.read(b,4)&&!memcmp(b,m,4);}
static string utf(const fs::path& p){return p.u8string();}
static void findMods(){
 wchar_t d[MAX_PATH]={};SHGetFolderPathW(nullptr,CSIDL_PERSONAL,nullptr,0,d);
 fs::path base=fs::path(d)/"PiBoSo"/"MX Bikes";mods=base/"mods";profiles=base/"profiles";
 ifstream f(base/"global.ini");string l;bool in=false;
 while(getline(f,l)){
  while(!l.empty()&&(l.back()=='\r'||l.back()==' '))l.pop_back();
  if(!l.empty()&&l[0]=='[')in=low(l)=="[mods]";
  else if(in&&low(l).rfind("folder",0)==0){auto i=l.find('=');if(i!=string::npos){l=l.substr(i+1);while(!l.empty()&&l[0]==' ')l.erase(0,1);error_code ec;if(!l.empty()&&fs::is_directory(fs::path(l),ec))mods=fs::path(l);}}
 }
}
static string packOf(const string& n){
 if(n.rfind("AK ",0)==0)return "AK";
 auto i=n.find('_');if(i!=string::npos){string p=n.substr(0,i);if(ends(p,"OEM")||p=="FREERIDE"||p=="FACTORY")return p;}
 return "Autres";
}
static string pretty(const string& n,const string& pack){
 string s=pack=="Autres"||n.size()<=pack.size()+1?n:n.substr(pack.size()+1);for(auto&c:s)if(c=='_')c=' ';return s;
}
struct Found{vector<Bike> all;vector<string> packs;int locked=0;};
static void group(Found& r){auto& K=r.packs;K.clear();for(auto& x:r.all)if(find(K.begin(),K.end(),x.pack)==K.end())K.push_back(x.pack);sort(K.begin(),K.end(),[](auto&a,auto&b){return make_pair(a=="Autres",a)<make_pair(b=="Autres",b);});}
static string pack(const Found& r){string t="B1\t"+utf(mods)+"\t"+to_string(r.locked)+"\n";for(auto& b:r.all)t+=b.id+"\t"+b.label+"\t"+b.pack+"\t"+utf(b.dir)+"\t"+utf(b.zip)+"\t"+b.inner+"\n";return t;}
static bool unpack(const string& t,Found& r){istringstream f(t);string l;string h="B1\t"+utf(mods)+"\t";if(!getline(f,l)||l.rfind(h,0)!=0)return false;r.locked=atoi(l.c_str()+h.size());while(getline(f,l)){string v[6];size_t i=0;int n=0;for(;n<6;n++){auto e=l.find('\t',i);v[n]=l.substr(i,e==string::npos?e:e-i);if(e==string::npos){n++;break;}i=e+1;}if(n!=6)return false;Bike b;b.id=v[0];b.label=v[1];b.pack=v[2];b.dir=fs::u8path(v[3]);b.zip=fs::u8path(v[4]);b.inner=v[5];r.all.push_back(b);}group(r);return !r.all.empty();}
static Found scanBikes(){
 vector<Bike> A;vector<string> K;int c=0;error_code ec;map<string,Bike> found;map<string,bool> shut;
 for(auto& e:fs::directory_iterator(mods/"bikes",ec)){
  try{
   if(e.is_directory(ec)){
    string n=utf(e.path().filename());Bike b;b.id=n;b.pack=packOf(n);b.label=pretty(n,b.pack);b.dir=e.path();
    if(head(e.path()/"model.edf",string("EDF\0",4).c_str()))found[n]=b;
    else if(fs::exists(e.path()/"model.edf",ec))shut[n]=true;
   }else if(low(utf(e.path().extension()))==".pkz"){
    string n=utf(e.path().stem());
    if(!head(e.path(),"PK\3\4")){shut[n]=true;continue;}
    Data d;if(!d.open(e.path()))continue;
    for(auto& z:zipList(d))if(ends(low(z.name),"/model.edf")&&count(z.name.begin(),z.name.end(),'/')==1){
     Bike b;b.id=n;b.pack=packOf(n);b.label=pretty(n,b.pack);b.zip=e.path();b.inner=z.name.substr(0,z.name.size()-9);
     if(!found.count(n))found[n]=b;}
   }
  }catch(...){}
 }
 for(auto& x:shut)if(!found.count(x.first))c++;
 for(auto& x:found)A.push_back(x.second);
 Found r;r.all.swap(A);r.locked=c;group(r);return r;}
static const Bike* get(const string& id){for(auto& b:all)if(b.id==id)return &b;return nullptr;}
struct Paint{string label,id;}; // id : "" origine, "F:chemin" fichier, "Z:nom" dans l'archive
static string brand(const string& n){auto a=n.find('_');auto b=a==string::npos?a:n.find('_',a+1);if(b==string::npos)return "";auto c=n.find('_',b+1);return n.substr(b+1,c==string::npos?c:c-b-1);}
static string paintLabel(string s){auto i=s.find_last_of("/\\");if(i!=string::npos)s=s.substr(i+1);if(ends(low(s),".pnt"))s.resize(s.size()-4);return s;}
static vector<Paint> paints(const Bike& b,int& shut){
 vector<Paint> r={{"Déco du modèle",""}};shut=0;error_code ec;
 string root=b.id.substr(0,b.id.find('/'));
 auto folder=[&](const fs::path& d,const string& pre){
  vector<Paint> v;error_code e;
  for(auto& f:fs::directory_iterator(d,e))if(low(utf(f.path().extension()))==".pnt"){
   if(head(f.path(),"PNT\0"))v.push_back({pre+paintLabel(utf(f.path().filename())),"F:"+utf(f.path())});else if(pre.empty())shut++;}
  sort(v.begin(),v.end(),[](auto&a,auto&b){return low(a.label)<low(b.label);});r.insert(r.end(),v.begin(),v.end());};
 folder(mods/"bikes"/fs::u8path(root)/"paints","");
 if(!b.zip.empty()){Data d;if(d.open(b.zip))for(auto& z:zipList(d))if(ends(low(z.name),".pnt"))r.push_back({paintLabel(z.name),"Z:"+z.name});}
 if(string m=brand(root);!m.empty())for(auto& e:fs::directory_iterator(mods/"bikes",ec)){
  string n=utf(e.path().filename());if(n!=root&&e.is_directory(ec)&&brand(n)==m){string p=packOf(n);folder(e.path()/"paints",pretty(n,p)+" > ");}}
 string own=brand(root);vector<fs::path> rest;for(auto& e:fs::directory_iterator(mods/"bikes",ec)){error_code e2;string n=utf(e.path().filename());if(n!=root&&e.is_directory(e2)&&(own.empty()||brand(n)!=own))rest.push_back(e.path());}
 sort(rest.begin(),rest.end());for(auto& e:rest){string n=utf(e.filename());folder(e/"paints",pretty(n,packOf(n))+" > ");}
 if(r.size()>800)r.resize(800);
 return r;
}

struct Rec{string name;int w,h;size_t a,e;char kind;};
static bool header(const Data& d,size_t p,Rec& r){
 if(p+144>d.n)return false;auto s=d.p+p;auto z=(const u8*)memchr(s,0,100);if(!z||z==s)return false;
 for(auto q=s;q<z;q++)if(*q<32)return false;
 for(int k=0;k<3;k++){
  size_t o=k==0?104:100,sz=k==0?132:k==1?128:124;
  if(k==0&&d.at<uint32_t>(p+100)>8)continue;if(k==1&&d.at<uint32_t>(p+124)>8)continue;
  uint32_t w=d.at<uint32_t>(p+o),h=d.at<uint32_t>(p+o+4),n=d.at<uint32_t>(p+sz);
  if(w<1||h<1||w>16384||h>16384||n<=8||n>d.n-p-sz-4)continue;
  r={string((const char*)s,z-s),int(w),int(h),p+sz+12,p+sz+4+n,"ACB"[k]};return true;
 }
 return false;
}
static vector<Rec> records(const Data& d,size_t p,size_t limit,bool model){
 vector<Rec> r;int n=d.at<int>(p),bases=0;size_t q=p+4;
 while(q<limit){
  Rec h;bool ok=false;
  for(int g=0;g<100&&!ok;g+=4)ok=header(d,q+g,h);
  if(!ok){
   if(!model||bases>=n)break;
   for(size_t i=q;i+144<limit&&!ok;i++){ // texture animee intercalee : reprise a l'en-tete suivant
    if(d.p[i]<33||d.p[i]>126||d.p[i+99]||d.p[i+70])continue;
    size_t k=i;while(k<i+61&&d.p[k]>=32&&d.p[k]<127)k++;
    bool zero=true;for(size_t j=k;j<i+100&&zero;j++)zero=!d.p[j];
    if(zero&&header(d,i,h)&&h.kind=='A')ok=true;
   }
   if(!ok)break;
  }
  if(h.kind=='A')bases++;
  r.push_back(h);q=h.e;
 }
 return r;
}
struct Tex{bool full=false; int w=0,h=0;bool alpha=false;vector<u8> px;GLuint id=0;vector<vector<u8>> lv;bool opaque=false;};
struct Vert{float p[3],n[3],t[2];float a[3]={1,1,0};}; // a : jour ambiant, jour des lampes, caoutchouc
struct Part{vector<u8> st;int tex=-1,nrm=-1;float col[3]={1,1,1};vector<Vert> v;};
struct Skin{ // relief vu de cote : pour chaque flanc, distance a l'axe de la moto par case de 2 cm
 static const int W=116,H=64;vector<float> x[2];float front[2]={.355f,-.735f},rear[2]={.355f,.735f};float sp[3]={},sd[3]={0,1,0};bool steers=false,ok=false;int chainAx=0;float chainUnit=0,chainR=.105f,chainFit=0; // sp, sd : axe de direction
 Skin(){for(auto& v:x)v.assign(W*H,-1);}
 static int iz(float z){return int(floorf((z+1.16f)*50));}static int iy(float y){return int(floorf(y*50));}
 void put(int s,int i,int j,float v){if(i<0||j<0||i>=W||j>=H)return;float& q=x[s][j*W+i];if(v>q)q=v;}
 void tri(const float* a,const float* b,const float* c){
  int i0=max(0,iz(min({a[2],b[2],c[2]}))),i1=min(W-1,iz(max({a[2],b[2],c[2]}))),j0=max(0,iy(min({a[1],b[1],c[1]}))),j1=min(H-1,iy(max({a[1],b[1],c[1]})));
  for(auto q:{a,b,c})put(q[0]>0,iz(q[2]),iy(q[1]),fabsf(q[0]));
  float d=(b[2]-a[2])*(c[1]-a[1])-(c[2]-a[2])*(b[1]-a[1]);if(fabsf(d)<1e-8f)return;
  for(int j=j0;j<=j1;j++)for(int i=i0;i<=i1;i++){float z=(i+.5f)*.02f-1.16f,y=(j+.5f)*.02f,u=((z-a[2])*(c[1]-a[1])-(c[2]-a[2])*(y-a[1]))/d,v=((b[2]-a[2])*(y-a[1])-(z-a[2])*(b[1]-a[1]))/d;if(u<0||v<0||u+v>1)continue;float X=a[0]+(b[0]-a[0])*u+(c[0]-a[0])*v;put(X>0,i,j,fabsf(X));}}
 float at(int s,float y,float z,int r=1)const{float m=-1;int i=iz(z),j=iy(y);for(int b=-r;b<=r;b++)for(int a=-r;a<=r;a++)if(i+a>=0&&i+a<W&&j+b>=0&&j+b<H)m=max(m,x[s][(j+b)*W+i+a]);return m;}
 float top(float z)const{int i=iz(z);for(int j=H-1;j>0;j--)for(int s=0;s<2;s++)if(i>=0&&i<W&&x[s][j*W+i]>=0&&x[s][j*W+i]<.3f)return (j+1)*.02f;return -1;}
};
struct Mesh;static void shade(Mesh& m,bool under=false);
struct Mesh{vector<Tex> tex;vector<Part> parts;size_t tris=0;string warn;Skin skin;vector<vector<u8>> turn;};
// Roues : morceaux tenus tout entiers dans le cercle d'une roue et centres sur son axe (ou assez fins pour etre des rayons)
static void splitWheels(Mesh& M){M.turn.clear();for(auto& p:M.parts){size_t n=p.v.size()/3;vector<u8> o(n,0);vector<int> up(n);for(size_t i=0;i<n;i++)up[i]=int(i);auto root=[&](int i){while(up[i]!=i){up[i]=up[up[i]];i=up[i];}return i;};
  unordered_map<uint64_t,int> at;for(size_t i=0;i<n*3;i++){auto& q=p.v[i].p;uint64_t k=0;for(int j=0;j<3;j++)k=k*2097152u+uint64_t(int(floorf(q[j]*4000+.5f))+1000000);int t=int(i/3);auto r=at.emplace(k,t);if(!r.second){int a=root(t),c=root(r.first->second);if(a!=c)up[a]=c;}}
  struct C{float r[2]={},m[2]={9,9},x=0,y=0,z=0;int n=0;};unordered_map<int,C> cs;for(size_t i=0;i<n*3;i++){auto& q=p.v[i].p;auto& c=cs[root(int(i/3))];c.x=max(c.x,fabsf(q[0]));c.y+=q[1];c.z+=q[2];c.n++;for(int w=0;w<2;w++){auto h=w?M.skin.rear:M.skin.front;float d=hypotf(q[1]-h[0],q[2]-h[1]);c.r[w]=max(c.r[w],d);c.m[w]=min(c.m[w],d);}}
  for(size_t i=0;i<n;i++){auto& c=cs[root(int(i))];for(int w=0;w<2;w++){auto h=w?M.skin.rear:M.skin.front;float d=hypotf(c.y/c.n-h[0],c.z/c.n-h[1]);if(c.r[w]<.375f&&((c.x<.085f&&d<.022f)||(c.x<.050f&&((c.m[w]<.07f&&c.r[w]>.20f)||c.m[w]>.20f))))o[i]=u8(w+1);}if(i<p.st.size()){if(p.st[i]==2)o[i]=4;else if(!o[i]&&M.skin.steers&&p.st[i])o[i]=3;}}
  // crampons du bord : morceaux separes trop larges pour la regle ci-dessus, mais dans une matiere qui est deja surtout de la roue
  if(p.v.size()){float ar[3]={},all=0;auto area=[&](size_t i){auto&A=p.v[i*3].p;auto&B=p.v[i*3+1].p;auto&C=p.v[i*3+2].p;float u[3],s[3];for(int k=0;k<3;k++){u[k]=B[k]-A[k];s[k]=C[k]-A[k];}float a=u[1]*s[2]-u[2]*s[1],b=u[2]*s[0]-u[0]*s[2],c=u[0]*s[1]-u[1]*s[0];return sqrtf(a*a+b*b+c*c);};
   for(size_t i=0;i<n;i++){float a=area(i);all+=a;if(o[i]==1||o[i]==2)ar[o[i]]+=a;}
   if(ar[1]+ar[2]>all*.5f)for(size_t i=0;i<n;i++)if(!o[i]||o[i]==3){auto& c=cs[root(int(i))];for(int w=0;w<2;w++)if(ar[w+1]>0&&c.r[w]<.375f&&c.x<.11f){o[i]=u8(w+1);break;}}}
  M.turn.push_back(move(o));}}
// Chaine : sens et longueur d'un motif de sa texture, pour la faire defiler avec la roue arriere
static void findChain(Mesh& M){auto& K=M.skin;K.chainAx=0;struct T{float y,z,g[2][2],a;};vector<T> t;float lo=9,fy=0,rm=0;int n=0;auto each=[&](auto&& f){for(size_t q=0;q<M.parts.size()&&q<M.turn.size();q++)for(size_t i=0;i+2<M.parts[q].v.size();i+=3)if(M.turn[q][i/3]==4)f(&M.parts[q].v[i]);};vector<pair<Vert*,int>> way[2];float al[2]={};
 each([&](const Vert* v){for(int k=0;k<3;k++)lo=min(lo,v[k].p[2]);});if(lo>8)return;each([&](const Vert* v){for(int k=0;k<3;k++){if(v[k].p[2]<lo+.05f){fy+=v[k].p[1];n++;}if(v[k].p[2]>K.rear[1]+.03f)rm=max(rm,hypotf(v[k].p[1]-K.rear[0],v[k].p[2]-K.rear[1]));}});fy/=max(1,n);if(rm>.05f)K.chainR=rm-.008f;
 float ay=K.rear[0],az=K.rear[1],by=fy,bz=lo+.03f,dy=by-ay,dz=bz-az,L=dy*dy+dz*dz;float s[2]={},w[2]={};vector<array<float,2>> len[2];
 each([&](Vert* v){float e1[2]={v[1].p[1]-v[0].p[1],v[1].p[2]-v[0].p[2]},e2[2]={v[2].p[1]-v[0].p[1],v[2].p[2]-v[0].p[2]},u1=v[1].t[0]-v[0].t[0],u2=v[2].t[0]-v[0].t[0],q1=v[1].t[1]-v[0].t[1],q2=v[2].t[1]-v[0].t[1],D=u1*q2-u2*q1;if(fabsf(D)<1e-7f)return;float y=(v[0].p[1]+v[1].p[1]+v[2].p[1])/3,z=(v[0].p[2]+v[1].p[2]+v[2].p[2])/3,k=clamp(((y-ay)*dy+(z-az)*dz)/max(L,1e-5f),0.f,1.f),ry=y-ay-dy*k,rz=z-az-dz*k,rl=hypotf(ry,rz);if(rl<.02f)return;float ty=-rz/rl,tz=ry/rl;
  for(int c=0;c<2;c++){float g[2];for(int j=0;j<2;j++)g[j]=c?(e2[j]*u1-e1[j]*u2)/D:(e1[j]*q2-e2[j]*q1)/D;float along=g[0]*ty+g[1]*tz,l=hypotf(g[0],g[1]);float x1=v[1].p[0]-v[0].p[0],x2=v[2].p[0]-v[0].p[0],gx=c?(x2*u1-x1*u2)/D:(x1*q2-x2*q1)/D;float full=sqrtf(l*l+gx*gx);w[c]+=1;if(full<1e-4f||fabsf(along)<.80f*full)continue;s[c]+=along>0?1:-1;al[c]+=1;way[c].push_back({v,along>0?1:-1});len[c].push_back({full,1});}});
 for(int c=0;c<2;c++){float f=w[c]>0?al[c]/w[c]:0;if(f>K.chainFit&&f>.6f&&!len[c].empty()){sort(len[c].begin(),len[c].end());K.chainFit=f;K.chainAx=c+1;K.chainUnit=len[c][len[c].size()/2][0]*(s[c]>0?1:-1);}}
 if(K.chainAx)for(auto& p:way[K.chainAx-1])if((p.second>0)!=(K.chainUnit>0))for(int k=0;k<3;k++)p.first[k].t[K.chainAx-1]=1-p.first[k].t[K.chainAx-1];} // une face dessinee a l'envers : remise dans le meme sens
// Poignee : dans un plan de cote, le tube d'environ 3 cm de diametre dont on voit le plus grand tour
static bool tube(const Mesh& M,float x,float* c){struct S{float y,z,ny,nz;};vector<S> s;
 for(auto& p:M.parts)for(size_t i=0;i+2<p.v.size();i+=3){auto*v=&p.v[i];float d[3];int up=0;for(int k=0;k<3;k++){d[k]=v[k].p[0]-x;up+=d[k]>0;}if(up==0||up==3)continue;float q[2][2];int n=0;for(int k=0;k<3&&n<2;k++){int l=(k+1)%3;if((d[k]>0)==(d[l]>0))continue;float t=d[k]/(d[k]-d[l]);for(int j=0;j<2;j++)q[n][j]=v[k].p[j+1]+(v[l].p[j+1]-v[k].p[j+1])*t;n++;}
  if(n<2)continue;float dy=q[1][0]-q[0][0],dz=q[1][1]-q[0][1],l=hypotf(dy,dz);if(l<1e-4f||l>.03f)continue;for(float t:{.17f,.5f,.83f}){S e;e.y=q[0][0]+dy*t;e.z=q[0][1]+dz*t;if(e.y<.80f||e.y>1.40f||e.z<-.85f||e.z>.15f)continue;e.ny=dz/l;e.nz=-dy/l;s.push_back(e);e.ny=-e.ny;e.nz=-e.nz;s.push_back(e);}}
#ifdef TUBE
 if(x>0&&fabsf(x-.34f)<.001f){ofstream o("tube.txt");for(auto& e:s)o<<e.y<<" "<<e.z<<" "<<e.ny<<" "<<e.nz<<"\n";}
#endif
 float best=0;for(float r:{.0125f,.0145f,.0165f,.0185f,.0205f}){map<pair<int,int>,int> g;for(auto& e:s)g[{int(floorf((e.y-e.ny*r)*250)),int(floorf((e.z-e.nz*r)*250))}]++;vector<pair<int,pair<int,int>>> o;for(auto& k:g)if(k.second>2)o.push_back({k.second,k.first});sort(o.rbegin(),o.rend());if(o.size()>60)o.resize(60);
  for(auto& k:o){float y=(k.second.first+.5f)/250,z=(k.second.second+.5f)/250;for(int it=0;it<2;it++){float sy=0,sz=0;int n=0;for(auto& e:s){float a=e.y-e.ny*r-y,b=e.z-e.nz*r-z;if(a*a+b*b<.004f*.004f){sy+=a;sz+=b;n++;}}if(n){y+=sy/n;z+=sz/n;}}
   int bins=0;float in=0,out=0;for(auto& e:s){float a=e.y-y,b=e.z-z,l=hypotf(a,b);if(l<.05f&&fabsf(l-r)>.004f&&l<r)in++;if(fabsf(l-r)<.0028f&&(a*e.ny+b*e.nz)>l*.75f){bins|=1<<int((atan2f(a,b)+3.14159f)*2.5464f*.9999f);out++;}}
   int n=0;for(int j=0;j<16;j++)n+=bins>>j&1;float sc=n+(r>.0135f?1.f:0.f)+r*20;if(n>=10&&sc>best){best=sc;c[0]=y;c[1]=z;c[2]=r;}}}
 return best>0;}
static int texLimit=2048;
static bool decode(const Data& d,const Rec& r,Tex& t,int cap=0){int texLimit=cap?min(cap,bikes::texLimit):bikes::texLimit;
 vector<u8> raw;size_t px=size_t(r.w)*r.h;inflateTo(d.ptr(r.a,r.e-r.a),r.e-r.a,raw,px*4);
 int c=raw.size()>=px*4?4:raw.size()>=px*3?3:raw.size()>=px?1:0;if(!c)return false;
 int f=1;while(r.w/f>texLimit||r.h/f>texLimit)f*=2;
 int w=max(1,r.w/f),h=max(1,r.h/f);t.w=w;t.h=h;t.px.resize(size_t(w)*h*4);size_t low=0;
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  unsigned s[4]={};for(int j=0;j<f;j++)for(int i=0;i<f;i++){auto q=&raw[(size_t(y*f+j)*r.w+x*f+i)*c];if(c==1){s[0]+=*q;s[1]+=*q;s[2]+=*q;s[3]+=255;}else{s[0]+=q[0];s[1]+=q[1];s[2]+=q[2];s[3]+=c==4?q[3]:255;}}
  auto o=&t.px[(size_t(y)*w+x)*4];for(int k=0;k<4;k++)o[k]=u8(s[k]/(f*f));if(o[3]<128)low++;}
 t.alpha=low>0;return true;
}
// Relief d'une texture (_n) avec son reflet (_r) dans le canal alpha
static bool relief(const Data& d,const vector<Rec>& all,const string& name,Tex& t){
 const Rec *n=nullptr,*r=nullptr;string q=low(name);for(auto& x:all){string k=low(x.name);if(k==q+"_n")n=&x;else if(k==q+"_r")r=&x;}
 if(!n)return false;if(!decode(d,*n,t,1024))return false;Tex g;bool ok=r&&decode(d,*r,g,512);
 for(int y=0;y<t.h;y++)for(int x=0;x<t.w;x++){auto o=&t.px[(size_t(y)*t.w+x)*4];if(ok){auto k=&g.px[(size_t(y*g.h/t.h)*g.w+x*g.w/t.w)*4];o[3]=max(k[0],max(k[1],k[2]));}else o[3]=90;}
 t.alpha=false;return true;}
typedef array<float,12> X; // rotation 3x3 par lignes puis translation
static X mul(const X&a,const X&b){X r;for(int i=0;i<3;i++){for(int j=0;j<3;j++){r[i*3+j]=0;for(int k=0;k<3;k++)r[i*3+j]+=a[i*3+k]*b[k*3+j];}r[9+i]=a[9+i];for(int k=0;k<3;k++)r[9+i]+=a[i*3+k]*b[9+k];}return r;}
static X ident(float y=0,float z=0){return {1,0,0,0,1,0,0,0,1,0,y,z};}
static X pitch(float a,float y,float z){float c=cosf(a),s=sinf(a);return {1,0,0,0,c,s,0,-s,c,0,y,z};}
static void apply(const X&m,const float*v,float*o,bool dir=false){for(int i=0;i<3;i++)o[i]=m[i*3]*v[0]+m[i*3+1]*v[1]+m[i*3+2]*v[2]+(dir?0:m[9+i]);}
struct Group{int mat;bool chain;vector<Vert> v;}; // triangles deja places dans le repere de la piece
struct Mat{int tex;float col[3];};
struct Scene{vector<Mat> mats;vector<Group> g;size_t end=0;vector<pair<int,X>> marks;}; // marks : nombre d'indices et repere de chaque objet
struct File{D d;map<string,size_t> sub;size_t limit=0;vector<Rec> base,extra;};
static File openModel(D d){
 File f;f.d=d;if(!d||!d->magic("EDF\0"))throw Err{"modele illisible"};
 f.sub[""]=4;f.limit=d->n;
 if(d->n>16&&!memcmp(d->p+d->n-8,"EXT\0",4)){
  size_t n=d->at<uint32_t>(d->n-4);if(n<8||n>d->n)throw Err{"index invalide"};
  size_t p=d->n-n;int c=d->at<int>(p+4);p+=8;if(c<0||c>500)throw Err{"index invalide"};
  for(int i=0;i<c;i++,p+=104){auto s=(const char*)d->ptr(p,104);string k(s,strnlen(s,100));size_t o=d->at<uint32_t>(p+100);f.sub[k]=o;if(o>4)f.limit=min(f.limit,o);}
 }
 return f;
}
static Scene scene(const File& F,size_t o,bool geometry=true){
 auto& d=*F.d;Scene s;int nm=d.at<int>(o+24);if(nm<0||nm>500)throw Err{"materiaux invalides"};
 for(int i=0;i<nm;i++){size_t p=o+28+56*i;Mat m;m.tex=d.at<int>(p+44);for(int k=0;k<3;k++)m.col[k]=d.at<float>(p+4+4*k);s.mats.push_back(m);}
 size_t p=o+28+56*size_t(nm);int n=d.at<int>(p);p+=4;if(n<0||n>5000000)throw Err{"sommets invalides"};
 auto V=d.ptr(p,size_t(n)*72);size_t N=n;p+=N*72;int nf=d.at<int>(p);p+=4;if(nf<0||nf>10000000)throw Err{"faces invalides"};
 auto Fc=d.ptr(p,size_t(nf)*12);p+=size_t(nf)*12;int nn=d.at<int>(p);p+=4;if(nn<0||nn>5000)throw Err{"noeuds invalides"};
 vector<X> W={ident()};vector<char> ch={0},hide={0};
 for(int k=0;k<nn;k++){
  auto q=(const char*)d.ptr(p,240);string name=low(string(q,strnlen(q,100)));int flags=d.at<int>(p+100);
  float M[16];memcpy(M,q+104,64);X m={M[0],M[1],M[2],M[4],M[5],M[6],M[8],M[9],M[10],M[3],M[7],M[11]};
  int par=d.at<int>(p+232),nc=d.at<int>(p+236);if(par<0||par>k||nc<0||nc>5000)throw Err{"noeud invalide"};
  size_t z=p+240+4*size_t(nc);int ns=d.at<int>(z);z+=4;if(ns<0||ns>5000)throw Err{"noeud invalide"};
  W.push_back(mul(W[par],m));ch.push_back(ch[par]||name=="chain");
  hide.push_back(hide[par]||name.rfind("mb_",0)==0||name.find("blur")!=string::npos||name.rfind("lod",0)==0);
  for(int i=0;i<ns;i++,z+=24){
   int mat=d.at<int>(z+4),a=d.at<int>(z+8),c=d.at<int>(z+12);if(!hide.back()&&c>60&&c<2000000)s.marks.push_back({c*3,W.back()});
   if(!geometry||hide.back())continue;
   if(mat<0||mat>=nm||a<0||c<0||a>nf-c)throw Err{"groupe invalide"};
   Group g;g.mat=mat;g.chain=ch.back();g.v.reserve(size_t(c)*3);
   for(size_t j=size_t(a)*3;j<size_t(a+c)*3;j++){
    int ix;memcpy(&ix,Fc+j*4,4);if(ix<0||ix>=n)throw Err{"face invalide"};
    float v[3],nr[3];Vert t;memcpy(v,V+size_t(ix)*12,12);memcpy(t.t,V+N*12+size_t(ix)*8,8);memcpy(nr,V+N*20+size_t(ix)*12,12);
    apply(W.back(),v,t.p);apply(W.back(),nr,t.n,true);g.v.push_back(t);
   }
   s.g.push_back(move(g));
  }
  int vn=d.at<int>(z);z+=8;
  if(flags&0x10000){int a=d.at<int>(z);z+=4;for(int i=0;i<a;i++){long long b=d.at<int>(z);if(b<0||vn<0||b>10000)throw Err{"animation invalide"};z+=4+size_t(b)*(40*size_t(vn)+4);}}
  p=z+24;
 }
 s.end=p;return s;
}
static map<string,array<float,3>> pairs(const string& txt){ // cles a plat, "bloc.cle" pour les blocs
 map<string,array<float,3>> r;vector<string> st;string last;size_t i=0;
 while(i<txt.size()){auto e=txt.find('\n',i);if(e==string::npos)e=txt.size();string l=txt.substr(i,e-i);i=e+1;
  auto a=l.find_first_not_of(" \t\r");if(a==string::npos)continue;l=l.substr(a);l=l.substr(0,l.find_last_not_of(" \t\r")+1);
  if(l=="{"){st.push_back(last);continue;}if(l=="}"){if(!st.empty())st.pop_back();continue;}
  auto q=l.find('=');if(q==string::npos){last=low(l);continue;}
  string k=low(l.substr(0,q));k=k.substr(0,k.find_last_not_of(" \t")+1);array<float,3> v={0,0,0};sscanf(l.c_str()+q+1," %f , %f , %f",&v[0],&v[1],&v[2]);
  string pre;for(auto&x:st)pre+=x+".";r.emplace(pre+k,v);}
 return r;
}
static string textOf(const fs::path& p){ifstream f(p,ios::binary);return string(istreambuf_iterator<char>(f),{});}
static string value(const string& t,const char* key){ // premiere valeur texte d'une cle
 size_t i=0;while((i=low(t).find(key,i))!=string::npos){size_t e=t.find('=',i),n=t.find('\n',i);if(e!=string::npos&&(n==string::npos||e<n)){string s=t.substr(e+1,n==string::npos?n:n-e-1);auto a=s.find_first_not_of(" \t"),b=s.find_last_not_of(" \t\r");return a==string::npos?"":s.substr(a,b-a+1);}i++;}
 return "";
}
// ---- Vraie geometrie : relevee sur la moto affichee par le jeu, puis gardee dans geometrie.txt ----
struct Geo{X steer,fork,arm;float fw[2]={},rw[2]={};X body;}; // body : place exacte du cadre sur le support, relevee dans le jeu
static map<string,Geo> geos;static mutex geoLock;
struct Ident{string id;map<string,vector<pair<int,X>>> part;};static vector<Ident> idents;static vector<vector<pair<int,X>>> wheelF,wheelR;
static X inv(const X& m){X r;for(int i=0;i<3;i++)for(int j=0;j<3;j++)r[i*3+j]=m[j*3+i];for(int i=0;i<3;i++)r[9+i]=-(r[i*3]*m[9]+r[i*3+1]*m[10]+r[i*3+2]*m[11]);return r;}
static string current(){ // moto choisie dans le profil du jeu le plus recent
 string id;fs::file_time_type last{};error_code ec;for(auto& e:fs::directory_iterator(profiles,ec)){auto p=e.path()/"profile.ini";error_code x;auto t=fs::last_write_time(p,x);if(x||(!id.empty()&&t<last))continue;ifstream f(p);string l;while(getline(f,l))if(low(l).rfind("bikeid=",0)==0){id=l.substr(7);while(!id.empty()&&(id.back()=='\r'||id.back()==' '))id.pop_back();last=t;break;}}return id;
}
static atomic<int> indexGen{0};
static void indexModels(vector<Bike> v,const vector<string>& first){ // empreintes des modeles lisibles, sans lire leur maillage ; les motos utiles d'abord
 int gen=++indexGen;{lock_guard<mutex> l(geoLock);idents.clear();}
 auto rank=[&](const Bike& b){for(size_t i=0;i<first.size();i++)if(low(first[i])==low(b.id))return int(i);return int(first.size());};
 stable_sort(v.begin(),v.end(),[&](const Bike&a,const Bike&b){return rank(a)<rank(b);});
 vector<vector<pair<int,X>>> F_,R_;error_code ec;for(auto& e:fs::directory_iterator(mods/"tyres",ec))try{auto p=e.path()/"p_mx.edf";if(!head(p,"EDF\0"))continue;auto d=make_shared<Data>();if(!d->open(p))continue;File f=openModel(d);if(f.sub.count("fwheel"))F_.push_back(scene(f,f.sub["fwheel"],false).marks);if(f.sub.count("rwheela"))R_.push_back(scene(f,f.sub["rwheela"],false).marks);}catch(Err&){}
 {lock_guard<mutex> l(geoLock);wheelF.swap(F_);wheelR.swap(R_);}
 for(int pass=0;pass<2;pass++)for(auto& b:v)if(b.zip.empty()==(pass==0))try{if(gen!=indexGen)return;auto d=make_shared<Data>();if(pass){if(rank(b)<int(first.size())){}Data z;if(!z.open(b.zip))continue;D m;for(auto& e:zipList(z)){string n=low(e.name);if(n==low(b.inner)+"model.edf"||n==low(b.inner)+"/model.edf")m=zipRead(z,e);}if(!m)continue;d=m;}else if(!d->open(b.dir/"model.edf"))continue;File f=openModel(d);Ident k;k.id=b.id;k.part[""]=scene(f,4,false).marks;for(const char* s:{"steer","fsusp","rsusp"})if(f.sub.count(s))k.part[s]=scene(f,f.sub[s],false).marks;lock_guard<mutex> l(geoLock);idents.push_back(move(k));}catch(Err&){}
}
static const char GEOBASE[]=
#include "geobase.inc"
; // releves deja faits dans le jeu
static void readGeo(istream& f){string l;while(getline(f,l)){auto s=l.find('|');if(s==string::npos)continue;istringstream i(l.substr(s+1));Geo g;for(X* x:{&g.steer,&g.fork,&g.arm})for(auto& v:*x)i>>v;i>>g.fw[0]>>g.fw[1]>>g.rw[0]>>g.rw[1];for(auto& v:g.body)i>>v;if(i)geos[l.substr(0,s)]=g;}}
static void loadGeo(const fs::path& p){lock_guard<mutex> k(geoLock);istringstream b(GEOBASE);readGeo(b);ifstream f(p);readGeo(f);}
static vector<string> spread(){ // meme modele sous un autre nom : meme geometrie
 lock_guard<mutex> k(geoLock);vector<string> r;auto same=[](const Ident& a,const Ident& b){if(a.part.size()!=b.part.size())return false;for(auto& x:a.part){auto i=b.part.find(x.first);if(i==b.part.end()||i->second.size()!=x.second.size())return false;for(size_t j=0;j<x.second.size();j++)if(x.second[j].first!=i->second[j].first)return false;}return true;};
 for(auto& a:idents)if(!geos.count(a.id))for(auto& b:idents)if(geos.count(b.id)&&same(a,b)){geos[a.id]=geos[b.id];r.push_back(a.id);break;}return r;}
static void saveGeo(const fs::path& p){ofstream f(p);lock_guard<mutex> k(geoLock);for(auto& x:geos){f<<x.first<<"|";for(const X* m:{&x.second.steer,&x.second.fork,&x.second.arm})for(float v:*m)f<<v<<" ";f<<x.second.fw[0]<<" "<<x.second.fw[1]<<" "<<x.second.rw[0]<<" "<<x.second.rw[1]<<" ";for(float v:x.second.body)f<<v<<" ";f<<"\n";}}
typedef vector<pair<int,X>> Marks;
static int fit(const Marks& m,const map<int,vector<X>>& seen,X& out,int least){ // repere commun au plus grand nombre d'objets reconnus
 vector<X> c;vector<int> w;for(auto& k:m){if(k.first<least)continue;auto i=seen.find(k.first);if(i==seen.end())continue;for(auto& a:i->second){c.push_back(mul(a,inv(k.second)));w.push_back(k.first);}}
 long long best=0;int hits=0;for(auto& a:c){long long s=0;int n=0;for(size_t j=0;j<c.size();j++){float d=0;for(int k=0;k<12;k++)d=max(d,fabsf(a[k]-c[j][k])*(k<9?.3f:1));if(d<.004f){s+=w[j];n++;}}if(s>best){best=s;hits=n;out=a;}}
 return hits;
}
static X flat(X m){float a=atan2f(m[5],m[4]);X r=pitch(a,m[10],m[11]);return r;} // bras de guidon droit, dans l'axe
static string learn(const Marks& frame){ // frame : objets dessines dans l'image, reperes de la vue
 map<int,vector<X>> seen;for(auto& x:frame)seen[x.first].push_back(x.second);lock_guard<mutex> l(geoLock);
 int best=0;const Ident* id=nullptr;Geo g;X chassis;vector<string> twins; // modeles identiques sous un autre nom
 for(auto& k:idents){auto part=[&](const char* n)->const Marks&{static const Marks none;auto i=k.part.find(n);return i==k.part.end()?none:i->second;};
  X c,s,f,r;int a=fit(part(""),seen,c,600);if(!a)continue;int b=fit(part("steer"),seen,s,300),e=fit(part("fsusp"),seen,f,300),h=fit(part("rsusp"),seen,r,300);if(!b||!e||!h)continue;int n=a+b+e+h;
  X i=inv(c),S=mul(i,s),K=mul(i,f),R=mul(i,r);if(fabsf(c[9])>.25f||fabsf(c[10])>.9f||fabsf(c[11])>1.2f||c[4]<.8f)continue;if(!(S[10]>.6f&&S[10]<1.3f&&fabsf(S[11])<.8f&&K[10]>.1f&&K[10]<1.f&&R[10]>.2f&&R[10]<.8f&&S[4]>.7f&&R[4]>.7f))continue;
  if(n==best&&id)twins.push_back(k.id);
  if(n>best){twins.clear();best=n;id=&k;g.body=c;g.steer=flat(S);g.arm=flat(R);
   {float dy=K[10]-S[10],dz=K[11]-S[11],dx=K[9]-S[9],t=atan2f(-S[6],S[8]);float x=cosf(t)*dz+sinf(t)*dx;(void)x;g.fork=g.steer;float loc[3]={0,0,0},d[3]={dx,dy,dz};X q=inv(S);q[9]=q[10]=q[11]=0;apply(q,d,loc,true);loc[0]=0;float o[3];apply(g.steer,loc,o);g.fork[9]=0;g.fork[10]=o[1];g.fork[11]=o[2];chassis=i;
    auto hub=[&](const vector<Marks>& L,float* out,float lo,float hi){int bh=0;for(auto& m:L){X w;int n=fit(m,seen,w,300);if(n<=bh)continue;X p=mul(chassis,w);float v[3]={p[9],p[10],p[11]};if(&L==&wheelF){float u[3],z[3]={v[0]-S[9],v[1]-S[10],v[2]-S[11]};apply(q,z,u,true);u[0]=0;apply(g.steer,u,v);}if(v[1]<-.2f||v[1]>.8f||v[2]<lo||v[2]>hi)continue;bh=n;out[0]=v[1];out[1]=v[2];}return bh;};
    g.fw[0]=g.rw[0]=-9;hub(wheelF,g.fw,.3f,1.3f);hub(wheelR,g.rw,-1.2f,-.3f);}}}
 if(!id||best<5)return "";bool more=false;for(auto& t:twins)if(!geos.count(t)){geos[t]=g;more=true;}if(!geos.count(id->id)){geos[id->id]=g;return id->id;}auto old=geos.find(id->id);
 if(old!=geos.end()){auto& o=old->second;float d=0;for(int k=0;k<12;k++)d=max(d,max(fabsf(o.steer[k]-g.steer[k]),fabsf(o.fork[k]-g.fork[k])));for(int k=0;k<2;k++)d=max(d,fabsf(o.fw[k]-g.fw[k]));for(int k=0;k<12;k++)d=max(d,fabsf(o.body[k]-g.body[k]));if(d<.012f)return more?twins[0]:"";if(g.fw[0]<-5&&o.fw[0]>-5)return "";}
 geos[id->id]=g;return id->id;
}
static vector<string> tyreSets(){ // jeux de pneus lisibles
 vector<string> r;error_code ec;for(auto& e:fs::directory_iterator(mods/"tyres",ec)){error_code e2;if(e.is_directory(e2)&&head(e.path()/"p_mx.edf","EDF\0"))r.push_back(utf(e.path().filename()));}sort(r.begin(),r.end());return r;
}
static bool axle(const Scene& s,float* ax){ // axe de roue avant : alesage du bas de fourche, cercle le plus complet des deux cotes
 vector<array<float,3>> p;set<array<int,3>> once;for(auto& g:s.g)for(auto& v:g.v){float x=fabsf(v.p[0]);if(x<.055f||x>.15f||v.p[1]>-.12f||v.p[1]<-.44f||v.p[2]<-.02f||v.p[2]>.12f)continue;array<int,3> k={int(v.p[0]*2500),int(v.p[1]*2500),int(v.p[2]*2500)};if(once.insert(k).second)p.push_back({v.p[0],v.p[1],v.p[2]});}
 if(p.size()<40)return false;double best=0;float by=0,bz=0;
 for(float y=-.40f;y<=-.19f;y+=.002f)for(float z=.015f;z<=.075f;z+=.002f){double t=0;
  for(int side=-1;side<=1;side+=2){int bins[4][12]={};for(auto& q:p){if(q[0]*side<0)continue;float dy=q[1]-y,dz=q[2]-z,r=hypotf(dy,dz);if(r<.006f||r>.026f)continue;int a=int((atan2f(dy,dz)+3.1416f)*12/6.2832f)%12;bins[min(3,int((r-.006f)/.005f))][a]++;}
   for(auto& b:bins){int n=0;for(int c:b)n+=c>0;t+=n>=6?(n-5)*(n-5):0;}}
  if(t>best){best=t;by=y;bz=z;}}
 if(best<20)return false;ax[1]=by;ax[2]=bz;return true;
}
static shared_ptr<Mesh> build(const Bike& b,const string& paint,const string& tyre=""){
 auto out=make_shared<Mesh>();D model;string gfx,geom;auto arch=make_shared<Data>();vector<Entry> list;
 fs::path root=mods/"bikes"/fs::u8path(b.id.substr(0,b.id.find('/')));
 if(!b.zip.empty()){
  if(!arch->open(b.zip))throw Err{"archive inaccessible"};list=zipList(*arch);
  for(auto& z:list){string n=low(z.name);auto txt=[&]{auto x=zipRead(*arch,z);return string((const char*)x->p,x->n);};
   if(low(b.inner)+"model.edf"==n||low(b.inner)+"/model.edf"==n)model=zipRead(*arch,z);
   else if(ends(n,"/gfx.cfg"))gfx=txt();else if(ends(n,".geom")&&geom.empty())geom=txt();}
 }else{
  model=make_shared<Data>();if(!model->open(b.dir/"model.edf"))throw Err{"modele inaccessible"};
  gfx=textOf(b.dir/"gfx.cfg");if(gfx.empty())gfx=textOf(root/"gfx.cfg");
  error_code ec;for(auto& e:fs::directory_iterator(root,ec))if(low(utf(e.path().extension()))==".geom"){string t=textOf(e.path());if(t.find("chassis_steer")!=string::npos)geom=t;}
 }
 D pnt;vector<Rec> pr;
 if(paint.rfind("F:",0)==0){pnt=make_shared<Data>();if(!pnt->open(fs::u8path(paint.substr(2))))throw Err{"paint inaccessible"};}
 else if(paint.rfind("Z:",0)==0)for(auto& z:list)if(z.name==paint.substr(2))pnt=zipRead(*arch,z);
 if(pnt){if(!pnt->magic("PNT\0"))throw Err{"paint protege"};pr=records(*pnt,104,pnt->n,false);}
 // geometrie du cadre : fichier .geom si lisible, sinon gabarit commun aux packs MX
 auto G=pairs(geom),K=pairs(gfx);bool hasG=G.count("chassis_steer");
 auto gv=[&](const char*k,int i,float def){auto x=G.find(k);return x==G.end()?def:x->second[i];};
 float sy=gv("chassis_steer",1,.9834f),sz=gv("chassis_steer",2,.3326f),rake=gv("rakeangle_min",0,27.5f)*.0174533f;
 float ext=-gv("front_upper",1,-.4482f)+gv("front_length",0,.286f)+gv("front_lower",1,-.3099f);
 float ry=gv("chassis_rsusp_min",1,.4948f),rz=gv("chassis_rsusp_min",2,-.163f);
 X steer=mul(pitch(rake,sy,sz),ident(-gv("steer_joint",1,0),-gv("steer_joint",2,-.021f))),fork=mul(steer,ident(-ext,gv("front_upper",2,.0009f)-gv("front_lower",2,0)));
 Geo known;bool real=false;{lock_guard<mutex> l(geoLock);auto i=geos.find(b.id);if(i==geos.end()&&b.id.rfind("AK ",0)==0)i=geos.find("AK Honda CRF 250F");if(i!=geos.end()){known=i->second;real=true;}}
 if(real){steer=known.steer;fork=known.fork;}float ax[3]={0,gv("fwheel",1,-.3411f),gv("fwheel",2,.042f)},fw[3];apply(fork,ax,fw);
 File F=openModel(model);Scene main=scene(F,4);
 for(auto& r:records(*F.d,main.end,F.limit,true))(r.kind=='A'?F.base:F.extra).push_back(r);
 map<string,Scene> sc;for(const char*k:{"steer","fsusp","rsusp"})if(F.sub.count(k))sc[k]=scene(F,F.sub[k]);
 float ay=-.0703f,az=-.613f;
 if(hasG){ay=gv("rwheel_min",1,ay);az=gv("rwheel_min",2,az);}
 else if(sc.count("rsusp")){ // axe arriere estime au bout du bras oscillant
  float zm=1e9;vector<float> ys;for(auto&g:sc["rsusp"].g)for(auto&v:g.v)zm=min(zm,v.p[2]);
  for(auto&g:sc["rsusp"].g)for(auto&v:g.v)if(v.p[2]<zm+.07f)ys.push_back(v.p[1]);
  if(ys.size()>50&&zm<-.4f){nth_element(ys.begin(),ys.begin()+ys.size()/2,ys.end());ay=ys[ys.size()/2];az=zm+.03f;}
 }
 if(!hasG&&!real&&sc.count("fsusp")){if(axle(sc["fsusp"],ax))apply(fork,ax,fw);}
 if(real&&known.fw[0]>-5){fw[1]=known.fw[0];fw[2]=known.fw[1];}
 float L=hypotf(ay,az),drop=asinf(clamp((ry-(fw[1]+.03f))/L,-.5f,.5f))+atan2f(ay,-az);
 X arm=pitch(-drop,ry,rz);{float t[3]={0,ay,az},o[3];apply(arm,t,o);if(o[1]>ry+ay)arm=pitch(drop,ry,rz);}
 if(real)arm=known.arm;float a2[3]={0,ay,az},rw[3];apply(arm,a2,rw);if(real&&known.rw[0]>-5){rw[1]=known.rw[0];rw[2]=known.rw[1];}
 map<int,int> used,reliefs; // texture du modele -> texture chargee
 // Paint fait pour un autre modele : sa plus grande image de couleur est posee sur l'habillage principal
 int skin=0;const Rec* force=nullptr;
 if(pnt){
  map<int,double> area;auto sum=[&](const Scene& s){for(auto& g:s.g){int id=s.mats[g.mat].tex;if(id<1||id>int(F.base.size()))continue;double a=0;for(size_t i=0;i+2<g.v.size();i+=3){auto A=g.v[i].p,B=g.v[i+1].p,C=g.v[i+2].p;float u[3],v[3];for(int k=0;k<3;k++){u[k]=B[k]-A[k];v[k]=C[k]-A[k];}float x=u[1]*v[2]-u[2]*v[1],y=u[2]*v[0]-u[0]*v[2],z=u[0]*v[1]-u[1]*v[0];a+=sqrt(x*x+y*y+z*z);}area[id]+=a;}};
  sum(main);for(auto& s:sc)sum(s.second);
  auto has=[&](const string& n){for(auto& p:pr)if(low(p.name)==n)return true;return false;};
  double best=0;for(auto& x:area){string n=low(F.base[x.first-1].name);double w=x.second;for(const char* k:{"plastic","body","livery","fairing","graphic","deco"})if(n.find(k)!=string::npos)w*=3;for(const char* k:{"engine","motor","frame","chain","misc","metal","carbon"})if(n.find(k)!=string::npos)w*=.4;if(w>best){best=w;skin=x.first;}}
  size_t un=0,ok=0;
  for(auto& p:pr){string n=low(p.name);if(ends(n,"_n")||ends(n,"_r")||ends(n,"_s"))continue;size_t a=size_t(p.w)*p.h;bool match=false;for(auto& t:F.base)match|=low(t.name)==n;
   if(match)ok=max(ok,a);else if(a>un){un=a;force=&p;}}
  if(!skin||has(low(F.base[skin-1].name))||un<ok)force=nullptr;
 }
 auto addTex=[&](const File& X_,int id,int bankOff)->int{
  if(id<1||id>int(X_.base.size()))return -1;
  int key=bankOff+id;auto it=used.find(key);if(it!=used.end())return it->second;
  auto& r=X_.base[id-1];Tex t;bool ok=false;
  for(auto& p:pr)if(low(p.name)==low(r.name))ok=decode(*pnt,p,t);
  if(!ok&&force&&!bankOff&&low(r.name)==low(F.base[skin-1].name))ok=decode(*pnt,*force,t);
  if(!ok)ok=decode(*X_.d,r,t);else out->warn="ok";
  {Tex q;bool h=false;if(!pr.empty())h=relief(*pnt,pr,r.name,q);if(!h&&!X_.extra.empty())h=relief(*X_.d,X_.extra,r.name,q);if(h){reliefs[key]=int(out->tex.size());out->tex.push_back(move(q));}}
  if(!ok)return used[key]=-1;
  out->tex.push_back(move(t));return used[key]=int(out->tex.size())-1;};
 float cz=(fw[2]+rw[2])/2-.035f,mn=1e9;const X world=known.body;
 map<pair<int,int>,int> slot;
 u8 front_=0;auto put=[&](const File& X_,const Scene& s,const X& m,int bank,int chain){
  for(auto& g:s.g){
   if(chain>=0&&int(g.chain)!=chain)continue;
   auto& mt=s.mats[g.mat];int t=addTex(X_,mt.tex,bank);
   auto key=make_pair(t,t<0?int(mt.col[0]*255)*65536+int(mt.col[1]*255)*256+int(mt.col[2]*255):0);
   if(!slot.count(key)){slot[key]=int(out->parts.size());Part p;p.tex=t;{auto h=reliefs.find(bank+mt.tex);if(h!=reliefs.end())p.nrm=h->second;}copy(mt.col,mt.col+3,p.col);out->parts.push_back(p);}
   auto& v=out->parts[slot[key]].v;v.reserve(v.size()+g.v.size());out->parts[slot[key]].st.resize((v.size()+g.v.size())/3,front_);
   for(auto& q:g.v){Vert o;apply(m,q.p,o.p);apply(m,q.n,o.n,true);o.t[0]=q.t[0];o.t[1]=q.t[1];
    if(real){Vert w=o;apply(world,w.p,o.p);apply(world,w.n,o.n,true);}else{o.p[0]=-o.p[0];o.p[2]=cz-o.p[2];o.n[0]=-o.n[0];o.n[2]=-o.n[2];}o.a[2]=bank&&chain<=0&&hypotf(q.p[1],q.p[2])>.258f?1.f:0.f;v.push_back(o);if(bank)mn=min(mn,o.p[1]);}
  }};
 put(F,main,ident(),0,-1);
 front_=1;if(sc.count("steer"))put(F,sc["steer"],steer,0,-1);if(sc.count("fsusp"))put(F,sc["fsusp"],fork,0,-1);front_=0;if(sc.count("rsusp"))put(F,sc["rsusp"],arm,0,-1);
 // roues : pneus du pack demande, sinon le premier jeu MX lisible
 vector<fs::path> ty;string id=value(gfx,"tyres");
 for(string k:{tyre,id,string("oem_mx"),string("AK_mx"),string("Factory_tyre"),string("oem_freeride")})if(!k.empty())ty.push_back(mods/"tyres"/fs::u8path(k)/"p_mx.edf");
 File T;bool wheels=false;
 ty.push_back(fs::path());
 for(auto& p:ty)if(p.empty()||head(p,"EDF\0"))try{
  auto d=make_shared<Data>();
  if(p.empty()){Data z;d=nullptr;if(z.open(gameDir/"tyres.pkz"))for(auto& e:zipList(z))if(ends(low(e.name),"p_mx/p_mx.edf"))d=zipRead(z,e);if(!d)continue;}
  else if(!d->open(p))continue;
  T=openModel(d);
  Scene tm=scene(T,4,false);for(auto& r:records(*T.d,tm.end,T.limit,true))(r.kind=='A'?T.base:T.extra).push_back(r);
  if(!T.sub.count("fwheel")||!T.sub.count("rwheela"))continue;
  Scene f=scene(T,T.sub["fwheel"]),r=scene(T,T.sub["rwheela"]);
  put(T,f,ident(fw[1],fw[2]),10000,-1);put(T,r,ident(rw[1],rw[2]),10000,0);
  auto e=K.find("chassis.chain.engine.y");auto e2=K.find("chassis.chain.engine.z");
  float ey=e==K.end()?.467f:e->second[0],ez=e2==K.end()?-.109f:e2->second[0],dy=ey-rw[1],dz=ez-rw[2],l=hypotf(dy,dz);dy/=l;dz/=l;
  float lo=1e9,hi=-1e9;for(auto&g:r.g)if(g.chain)for(auto&v:g.v){lo=min(lo,v.p[0]);hi=max(hi,v.p[0]);}
  if(hi>lo){X c={1,0,0,0,dy,-dz,0,dz,dy,-.074f-(lo+hi)/2,rw[1],rw[2]};
   {float a=0,w=0;for(int k=0;k<2;k++)for(auto&g:r.g)if(g.chain)for(auto&v:g.v){float q=hypotf(v.p[1],v.p[2]);if(!k)w=max(w,q);else if(q>w-.05f)a+=v.p[1];}
    if(a<0)c={-1,0,0,0,-dy,-dz,0,-dz,dy,-.074f+(lo+hi)/2,rw[1],rw[2]};} // certains pneus dessinent la chaine vers l'arriere : demi-tour
   float keep=mn;front_=2;put(T,r,c,10000,1);front_=0;mn=keep;}
  wheels=true;break;
 }catch(Err&){}
 float up=real?0:wheels?.035f-mn:.046f;
 for(auto& p:out->parts){out->tris+=p.v.size()/3;for(auto& v:p.v)v.p[1]+=up;for(size_t i=0;i+2<p.v.size();i+=3)out->skin.tri(p.v[i].p,p.v[i+1].p,p.v[i+2].p);}
 {auto hub=[&](const float* w,float* o){if(real){float a[3]={0,w[1],w[2]},b[3];apply(world,a,b);o[0]=b[1];o[1]=b[2];}else{o[0]=w[1]+up;o[1]=cz-w[2];}};hub(fw,out->skin.front);hub(rw,out->skin.rear);}if(sc.count("steer")&&sc.count("fsusp")){float a[3]={0,gv("steer_joint",1,0),gv("steer_joint",2,-.021f)},d[3]={0,1,0},p[3],q[3];apply(steer,a,p);apply(steer,d,q,true);auto& S=out->skin;if(real){apply(world,p,S.sp);apply(world,q,S.sd,true);}else{S.sp[1]=p[1]+up;S.sp[2]=cz-p[2];S.sd[1]=q[1];S.sd[2]=-q[2];}S.sp[0]=S.sd[0]=0;S.steers=S.sd[1]>.5f;}
 out->skin.ok=true;shade(*out);splitWheels(*out);findChain(*out);
 if(!wheels)out->warn="Pneus introuvables dans mods/tyres";
 else if(force)out->warn="Paint d'un autre modèle, posé de force";
 else if(pnt&&out->warn!="ok")out->warn="Ce paint ne contient pas de déco utilisable";
 else out->warn="";
 return out;
}
// Jour recu par chaque point : la moto est remplie en petits cubes, puis des rayons partent de chaque sommet
static void shade(Mesh& m,bool under){
 const int NX=44,NY=60,NZ=100;const float C=.025f,X0=-.55f,Y0=-.02f,Z0=-1.25f;vector<char> g(size_t(NX)*NY*NZ,0);auto at=[&](float x,float y,float z)->int{int i=int(floorf((x-X0)/C)),j=int(floorf((y-Y0)/C)),k=int(floorf((z-Z0)/C));return i<0||j<0||k<0||i>=NX||j>=NY||k>=NZ?-1:(k*NY+j)*NX+i;};
 for(auto& p:m.parts)for(size_t i=0;i+2<p.v.size();i+=3){auto A=p.v[i].p,B=p.v[i+1].p,D=p.v[i+2].p;float l=0;for(int k=0;k<3;k++)l=max(l,max(fabsf(B[k]-A[k]),fabsf(D[k]-A[k])));int n=min(60,int(l/(C*.7f))+1);for(int a=0;a<=n;a++)for(int b=0;a+b<=n;b++){float u=float(a)/n,v=float(b)/n;int c=at(A[0]+(B[0]-A[0])*u+(D[0]-A[0])*v,A[1]+(B[1]-A[1])*u+(D[1]-A[1])*v,A[2]+(B[2]-A[2])*u+(D[2]-A[2])*v);if(c>=0&&g[c]<3)g[c]++;}}
 if(under)for(float x=-.13f;x<.13f;x+=C)for(float y=.44f;y<.95f;y+=C)for(float z=-.42f;z<.36f;z+=C){int c=at(x,y,z);if(c>=0)g[c]=3;} // support : le moteur est pose dessus
 static vector<array<float,3>> dir;static mutex dm;{lock_guard<mutex> l(dm);if(dir.empty())for(int i=0;i<44;i++){float y=1-2*(i+.5f)/44,r=sqrtf(1-y*y),a=i*2.39996f;dir.push_back({cosf(a)*r,y,sinf(a)*r});}}
 unordered_map<uint64_t,array<float,2>> seen;
 for(auto& p:m.parts)for(auto& v:p.v){float n[3]={v.n[0],v.n[1],v.n[2]},l=sqrtf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);if(l<1e-6f)continue;for(auto& x:n)x/=l;
  uint64_t key=0;for(int k=0;k<3;k++)key=key*4096+uint64_t(int((v.p[k]+2)*70)&4095);for(int k=0;k<3;k++)key=key*6+uint64_t(int((n[k]+1)*2.499f));auto it=seen.find(key);
  if(it==seen.end()){float best=0,bup=0;
   for(int side=0;side<2;side++){float w=side?-1.f:1.f,o[3];for(int k=0;k<3;k++)o[k]=v.p[k]+w*n[k]*C*1.7f;float sum=0,open=0; // certains modeles ont des faces retournees : le cote le plus degage compte
   for(auto& d:dir){float c=w*(d[0]*n[0]+d[1]*n[1]+d[2]*n[2]);if(c<.08f)continue;float hit=1;for(float t=C;t<.50f;t+=C*1.1f){float y=o[1]+d[1]*t;if(y<0){hit=.45f+.55f*min(1.f,t/.4f);break;}int q=at(o[0]+d[0]*t,y,o[2]+d[2]*t);if(q>=0&&g[q]){hit=min(1.f,.10f+t*1.2f);break;}}sum+=c;open+=c*hit;}
   float up=0;int un=0;for(int a=0;a<7;a++){float s=a?.42f:0,x=cosf(a*1.0472f)*s,z=sinf(a*1.0472f)*s*1.5f;float hit=1;for(float t=C;t<1.1f;t+=C*1.2f){int q=at(o[0]+x*t,o[1]+t,o[2]+z*t);if(q>=0&&g[q]){hit=0;break;}}up+=hit;un++;}
   float r=sum>0?open/sum:1;if(r>best){best=r;bup=up/un;}if(!side&&r>.55f)break;}
   float sum=1,open=best,up=bup;int un=1;
   it=seen.emplace(key,array<float,2>{sum>0?open/sum:1,up/un}).first;}
  v.a[0]=it->second[0];v.a[1]=it->second[1];}
}
// Controle d'une deco : vide si elle correspond au modele, sinon la raison
static string probe(const Bike& b,const string& paint){
 static string last;static set<string> base;static shared_ptr<Data> arch;static vector<Entry> list;
 if(last!=b.id){last=b.id;base.clear();list.clear();arch=make_shared<Data>();D m;if(!b.zip.empty()){if(!arch->open(b.zip))throw Err{"archive inaccessible"};list=zipList(*arch);for(auto& z:list){string n=low(z.name);if(low(b.inner)+"model.edf"==n||low(b.inner)+"/model.edf"==n)m=zipRead(*arch,z);}}else{m=make_shared<Data>();if(!m->open(b.dir/"model.edf"))throw Err{"modele inaccessible"};}File F=openModel(m);Scene s=scene(F,4);for(auto& r:records(*F.d,s.end,F.limit,true))if(r.kind=='A')base.insert(low(r.name));}
 D d;if(paint.rfind("F:",0)==0){d=make_shared<Data>();if(!d->open(fs::u8path(paint.substr(2))))return "inaccessible";}else for(auto& z:list)if(z.name==paint.substr(2))d=zipRead(*arch,z);
 if(!d||!d->magic("PNT\0"))return "illisible";auto r=records(*d,104,d->n,false);if(r.empty())return "vide";string n;for(auto& x:r){if(base.count(low(x.name)))return "";n+=x.name+" ";}return "aucune texture commune ("+n+")";
}
static shared_ptr<Mesh> simple(const fs::path& p,bool whole=true,D ready=nullptr){ // petit modele fixe : support, tel que le jeu le pose
 auto d=ready?ready:make_shared<Data>();if(!ready&&!d->open(p))throw Err{"modele inaccessible"};File F=openModel(d);auto out=make_shared<Mesh>();Scene s=scene(F,4);for(auto& r:records(*F.d,s.end,F.limit,true))if(r.kind=='A')F.base.push_back(r);
 map<int,int> tx;map<int,int> slot;for(auto& g:s.g){int id=s.mats[g.mat].tex,t=-1;if(id>=1&&id<=int(F.base.size())){auto i=tx.find(id);if(i!=tx.end())t=i->second;else{Tex k;if(decode(*F.d,F.base[id-1],k)){out->tex.push_back(move(k));t=int(out->tex.size())-1;}tx[id]=t;}}
  if(!slot.count(g.mat)){slot[g.mat]=int(out->parts.size());Part q;q.tex=t;copy(s.mats[g.mat].col,s.mats[g.mat].col+3,q.col);out->parts.push_back(q);}auto& v=out->parts[slot[g.mat]].v;v.insert(v.end(),g.v.begin(),g.v.end());out->tris+=g.v.size()/3;}
 shade(*out,true);(void)whole;return out;
}
}
