#pragma once
// Personnes deja preparees (geometrie et textures compressees), gardees d'un lancement a l'autre : lues en quelques millisecondes au lieu d'etre refaites.
namespace pretes{using people::Fig;
static uint64_t hash(const void* p,size_t n,uint64_t h=1469598103934665603ull){auto b=(const unsigned char*)p;size_t i=0;for(;i+8<=n;i+=8){uint64_t v;memcpy(&v,b+i,8);h=(h^v)*1099511628211ull;h^=h>>29;}for(;i<n;i++)h=(h^b[i])*1099511628211ull;return h;}
template<class F>static void walk(F& f,Fig& g){ // meme parcours a l'ecriture et a la lecture
 f.one(g.rider);f.one(g.grip);f.one(g.where);f.one(g.chir);f.one(g.gain);f.one(g.hip);f.one(g.tint);f.many(g.par);f.many(g.rest);f.many(g.inv);f.many(g.fix);f.many(g.map);f.many(g.at);f.many(g.pal);f.many(g.v);
 f.size(g.bone);for(auto& s:g.bone)f.many(s);
 f.size(g.parts);for(auto& p:g.parts){f.one(p.tex);f.one(p.nrm);f.one(p.mask);f.one(p.col);f.one(p.prop);f.one(p.mode);f.one(p.gear);f.many(p.ix);}
 f.size(g.tex);for(auto& t:g.tex){f.one(t.full);f.one(t.w);f.one(t.h);f.one(t.alpha);f.one(t.opaque);f.many(t.px);f.size(t.lv);for(auto& l:t.lv)f.many(l);}}
struct Out{string b;template<class T>void one(T& x){b.append((const char*)&x,sizeof x);}template<class V>void size(V& v){uint32_t n=uint32_t(v.size());one(n);}template<class V>void many(V& v){size(v);if(!v.empty())b.append((const char*)&v[0],v.size()*sizeof v[0]);}};
struct In{const char* p,*e;template<class T>void one(T& x){if(size_t(e-p)<sizeof x)throw 1;memcpy((void*)&x,p,sizeof x);p+=sizeof x;}template<class V>void size(V& v){uint32_t n;one(n);if(n>size_t(e-p))throw 1;v.resize(n);}template<class V>void many(V& v){uint32_t n;one(n);if(size_t(n)*sizeof v[0]>size_t(e-p))throw 1;v.resize(n);if(n)memcpy((void*)&v[0],p,n*sizeof v[0]);p+=n*sizeof v[0];}};
static fs::path file(const fs::path& dir,const people::Look& k){
 error_code ec;string s="1 " __DATE__ " " __TIME__ "|";for(auto x:{&k.who,&k.top,&k.bottom,&k.logo})s+=*x+"|";s+=to_string(k.jacket)+"|"+to_string(k.place)+"|"+to_string(bikes::texLimit);
 auto stamp=[&](const fs::path& p){auto t=fs::last_write_time(p,ec);s+="|"+to_string(ec?0:t.time_since_epoch().count());ec.clear();auto n=fs::file_size(p,ec);s+="|"+to_string(ec?0:n);ec.clear();};stamp(dir/"equipe.dat");if(!k.logo.empty()&&k.logo!="*")stamp(dir/"Logos"/fs::u8path(k.logo));
 char q[32];snprintf(q,32,"%016llx.bin",(unsigned long long)hash(s.data(),s.size()));return dir/"Pretes"/q;}
static shared_ptr<Fig> load(const fs::path& p){
 try{bikes::Data d;error_code ec;if(!fs::exists(p,ec)||!d.open(p)||d.n<32||memcmp(d.p,"MXPR",4))return nullptr;uint64_t h;memcpy(&h,d.p+8,8);if(h!=hash(d.p+16,d.n-16))return nullptr;In f{(const char*)d.p+16,(const char*)d.p+d.n};auto g=make_shared<Fig>();walk(f,*g);if(f.p!=f.e||g->v.empty()||g->map.empty())return nullptr;return g;}catch(...){return nullptr;}}
static void save(const fs::path& p,Fig& g){
 try{Out f;f.b.assign("MXPR\0\0\0\0\0\0\0\0\0\0\0\0",16);walk(f,g);uint64_t h=hash(f.b.data()+16,f.b.size()-16);memcpy(&f.b[8],&h,8);error_code ec;fs::create_directories(p.parent_path(),ec);
  vector<pair<fs::file_time_type,fs::path>> v;for(auto& e:fs::directory_iterator(p.parent_path(),ec))if(e.path().extension()==".bin"){error_code x;v.push_back({fs::last_write_time(e.path(),x),e.path()});}sort(v.begin(),v.end());for(size_t i=0;i+20<v.size();i++)fs::remove(v[i].second,ec);
  auto q=p;q+=to_string(GetCurrentThreadId());bool ok;{ofstream o(q,ios::binary);o.write(f.b.data(),streamsize(f.b.size()));ok=bool(o);}if(ok)fs::rename(q,p,ec);if(!ok||ec)fs::remove(q,ec);}catch(...){}}
}
