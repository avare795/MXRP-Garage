// Equipements de personnages : dossiers libres et archives zip en clair, jeu compris.
namespace gear{
using bikes::Data;using bikes::D;using bikes::Err;using bikes::low;using bikes::ends;using bikes::utf;
struct Loc{fs::path p;string pre;}; // dossier si pre est vide, sinon archive + prefixe
struct Item{string name;vector<Loc> at;};
typedef map<string,Item> Items;
static map<string,Items> store;static fs::path own; // dossier Tenues du plugin : decos au format PNT pour le modele default_mx
static mutex mz;
struct Zip{D d;map<string,bikes::Entry> e;};
static shared_ptr<Zip> zip(const fs::path& p){
 static map<string,shared_ptr<Zip>> cache;lock_guard<mutex> l(mz);auto k=utf(p);auto i=cache.find(k);if(i!=cache.end())return i->second;
 auto z=make_shared<Zip>();z->d=make_shared<Data>();try{if(z->d->open(p))for(auto& x:bikes::zipList(*z->d))z->e[low(x.name)]=x;}catch(Err&){}
 return cache[k]=z;
}
static D read(const Item& it,const string& rel){
 for(auto& l:it.at){
  if(l.pre.empty()){auto d=make_shared<Data>();if(d->open(l.p/fs::u8path(rel)))return d;}
  else{auto z=zip(l.p);string k=low(l.pre+rel);for(auto&c:k)if(c=='\\')c='/';auto i=z->e.find(k);if(i!=z->e.end())return bikes::zipRead(*z->d,i->second);}
 }
 // petits fichiers texte (moins de 16 octets refuses par open) : rien a lire
 return nullptr;
}
static string text(const Item& it,const string& rel){auto d=read(it,rel);return d?string((const char*)d->p,d->n):string();}
static map<string,string> tree(const string& txt){ // "bloc.cle" -> premiere valeur
 map<string,string> r;vector<string> st;string last;size_t i=0;
 auto trim=[](string s){auto a=s.find_first_not_of(" \t\r");if(a==string::npos)return string();return s.substr(a,s.find_last_not_of(" \t\r")-a+1);};
 while(i<txt.size()){auto e=txt.find('\n',i);if(e==string::npos)e=txt.size();string l=txt.substr(i,e-i);i=e+1;auto c=l.find(';');if(c!=string::npos)l.resize(c);l=trim(l);
  if(l.empty())continue;if(l=="{"){st.push_back(last);continue;}if(l=="}"){if(!st.empty())st.pop_back();continue;}
  auto q=l.find('=');if(q==string::npos){last=low(l);continue;}
  string pre;for(auto&x:st)pre+=x+".";r.emplace(pre+low(trim(l.substr(0,q))),trim(l.substr(q+1)));last=low(trim(l.substr(0,q)));}
 return r;
}
static string val(const map<string,string>& t,const string& k){auto i=t.find(k);return i==t.end()?"":i->second;}
struct Ref{string file,name;};
static Ref resolve(const Item& it,const map<string,string>& cfg,const string& key){ // fichier .edf direct ou via .hrc
 Ref r{val(cfg,key+".file"),val(cfg,key+".name")};if(r.file.empty())r.file=val(cfg,key);
 if(ends(low(r.file),".hrc")){auto h=tree(text(it,r.file));r={val(h,"level0.scene"),val(h,"level0.name")};}
 return r;
}
typedef map<string,Items> Store;
static void add(Store& store,const string& cat,const string& name,const Loc& l){auto& x=store[cat][low(name)];if(x.name.empty())x.name=name;x.at.push_back(l);}
static Store scan(){ // parcourt les dossiers : plusieurs dizaines de secondes sur un disque dur au repos
 Store store;error_code ec;
 for(string cat:{"riders","helmets","boots"}){
  const char* model=cat=="riders"?"rider.edf":cat=="helmets"?"helmet.edf":"boots.edf";
  for(auto root:{bikes::mods/"rider"/cat,bikes::gameDir/"rider"/cat}){
   for(auto& e:fs::directory_iterator(root,ec)){error_code e2;if(e.is_directory(e2)){auto m=e.path()/model;if(fs::exists(m,e2)&&!bikes::head(m,"EDF\0"))continue;add(store,cat,utf(e.path().filename()),{e.path(),""});}}
   for(auto& e:fs::directory_iterator(root,ec))if(low(utf(e.path().extension()))==".pkz"&&bikes::head(e.path(),"PK\3\4")){
    auto z=zip(e.path());for(auto& x:z->e)if(ends(x.first,"/gfx.cfg")){string pre=x.second.name.substr(0,x.second.name.size()-7),n=pre.substr(0,pre.size()-1);auto s=n.find_last_of('/');if(s!=string::npos)n=n.substr(s+1);add(store,cat,n,{e.path(),pre});}}
  }
  auto g=zip(bikes::gameDir/"rider.pkz");string base="rider/"+cat+"/";
  for(auto& x:g->e)if(x.first.rfind(base,0)==0&&ends(x.first,"/gfx.cfg")){string pre=x.second.name.substr(0,x.second.name.size()-7);string n=pre.substr(base.size());n.pop_back();add(store,cat,n,{bikes::gameDir/"rider.pkz",pre});}
  auto& s=store[cat];
  for(auto i=s.begin();i!=s.end();){auto c=i->second.at.empty()?nullptr:read(i->second,"gfx.cfg");if(!c)i=s.erase(i);else ++i;}
 }
 return store;}
static const Item* get(const string& cat,const string& n){auto& s=store[cat];auto i=s.find(low(n));return i==s.end()?nullptr:&i->second;}
// Liste gardee d'un lancement a l'autre
static string pack(const Store& st){string r="G1\t"+utf(bikes::mods)+"\n";for(auto& c:st)for(auto& x:c.second){r+=c.first+"\t"+x.second.name;for(auto& l:x.second.at)r+="\t"+utf(l.p)+"\t"+l.pre;r+="\n";}return r;}
static vector<string> cut(const string& l){vector<string> v;size_t i=0;for(;;){auto e=l.find('\t',i);v.push_back(l.substr(i,e==string::npos?e:e-i));if(e==string::npos)return v;i=e+1;}}
static bool unpack(const string& t,Store& st){istringstream f(t);string l;if(!getline(f,l)||l!="G1\t"+utf(bikes::mods))return false;while(getline(f,l)){auto v=cut(l);if(v.size()<4||v.size()%2)return false;Item it;it.name=v[1];for(size_t i=2;i+1<v.size();i+=2)it.at.push_back({fs::u8path(v[i]),v[i+1]});st[v[0]][low(it.name)]=it;}return !st["riders"].empty()||!st["helmets"].empty();}
static vector<bikes::Paint> paints0(const Item& it,const string& sub){
 vector<bikes::Paint> r={{"Déco du modèle",""}};map<string,bikes::Paint> m;error_code ec;
 for(auto& l:it.at){
  if(l.pre.empty()){for(auto& f:fs::directory_iterator(l.p/sub,ec))if(low(utf(f.path().extension()))==".pnt"&&bikes::head(f.path(),"PNT\0")){string n=bikes::paintLabel(utf(f.path().filename()));m.emplace(low(n),bikes::Paint{n,"F:"+utf(f.path())});}}
  else{string k=low(l.pre)+sub+"/";for(auto& x:zip(l.p)->e)if(x.first.rfind(k,0)==0&&ends(x.first,".pnt")){string n=bikes::paintLabel(x.second.name);m.emplace(low(n),bikes::Paint{n,"Z:"+utf(l.p)+"|"+x.first});}}
 }
 if(sub=="paints"&&low(it.name)=="default_mx")for(auto& f:fs::directory_iterator(own,ec))if(low(utf(f.path().extension()))==".pnt"&&bikes::head(f.path(),"PNT\0")){string n=bikes::paintLabel(utf(f.path().filename()));m.emplace(low(n),bikes::Paint{n,"F:"+utf(f.path())});}
 for(auto& x:m)r.push_back(x.second);if(r.size()>600)r.resize(600);return r;
}
// Liste des decos gardee en memoire : des centaines de fichiers a ouvrir sinon, et le menu se figeait. Relue si le dossier a change.
static mutex listMx;static map<string,pair<long long,vector<bikes::Paint>>> listed;
static vector<bikes::Paint> paints(const Item& it,const string& sub){
 string k=low(it.name)+"|"+sub;long long t=1;error_code ec;auto add_=[&](const fs::path& p){auto w=fs::last_write_time(p,ec);t=t*1000003+(ec?7:w.time_since_epoch().count());ec.clear();};for(auto& l:it.at){k+="|"+utf(l.p)+l.pre;add_(l.pre.empty()?l.p/sub:l.p);}if(sub=="paints"&&low(it.name)=="default_mx")add_(own);
 {lock_guard<mutex> q(listMx);auto i=listed.find(k);if(i!=listed.end()&&i->second.first==t)return i->second.second;}
 auto r=paints0(it,sub);lock_guard<mutex> q(listMx);listed[k]={t,r};return r;}
static D openPaint(const string& id){
 if(id.rfind("F:",0)==0){auto d=make_shared<Data>();return d->open(fs::u8path(id.substr(2)))?d:nullptr;}
 if(id.rfind("Z:",0)==0){auto s=id.find('|');if(s==string::npos)return nullptr;auto z=zip(fs::u8path(id.substr(2,s-2)));auto i=z->e.find(id.substr(s+1));return i==z->e.end()?nullptr:bikes::zipRead(*z->d,i->second);}
 return nullptr;
}
}
