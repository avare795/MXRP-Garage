#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "mxbui_plugin_api.h"
#include <shellapi.h>
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <vector>
#include <string>
namespace fs=std::filesystem;
using namespace std;
static fs::path dir;
static int h;
static const MXBUI_Api* ui;
static vector<string> files; // images du dossier Logos
static string status="MXRP Garage 7.0";
#include <shlobj.h>
#include "expo.h"
#include "pretes.h"
static recursive_mutex mx;
static void publish();
struct Slot{string pack,bike,paint,info,tyre;vector<bikes::Paint> paints;int shut=0,other=0;atomic<int> gen{0};}; // pack : "" vide, "*" scan
static Slot slots[3];
static bool listed=false;
static vector<string> tyreL;static int texChoice=2;
static void saveOpt(){
 ofstream o(dir/"reglages.txt",ios::binary);
 for(int i=0;i<3;i++){auto& p=expo::place[i];string n=to_string(i);o<<"yaw"+n+"="<<p.yaw<<"\nside"+n+"="<<p.side<<"\nfront"+n+"="<<p.front<<"\nup"+n+"="<<p.up<<"\ntyre"+n+"="<<slots[i].tyre<<"\n";}
 o<<"light="<<expo::light<<"\nwarm="<<expo::warm<<"\nshine="<<expo::shine<<"\nshadows="<<expo::crewgl::shadows<<"\nbikes="<<expo::showBikes<<"\ncrew="<<expo::crewgl::showCrew<<"\ntempo="<<people::tempo<<"\ntalk="<<people::talk<<"\ntex="<<texChoice<<"\nwall="<<expo::signs[0].name<<"\nmat="<<expo::signs[1].name<<"\npc="<<expo::screens<<"\nvestiaire="<<expo::rack.want<<"\nsons="<<sfx::on<<"\nsontele="<<sfx::tvOn<<"\nlangue="<<expo::etiq::lang<<"\ntapis="<<expo::carpet.name<<"\ntapislogo="<<expo::carpet.logo<<"\nimage="<<expo::grade::mode<<"\nclarte="<<expo::grade::clar<<"\nporte="<<people::ride.doorMode<<"\nsortie="<<people::ride.on<<"\nambiance="<<expo::mood::want<<"\nsale="<<people::ride.mess<<"\nduree="<<people::ride.dur<<"\nvolume="<<sfx::vol<<"\nvolpnj="<<sfx::volCrew<<"\ndecorhd="<<expo::hd::on<<"\nvoltele="<<sfx::volTv<<"\nvolfond="<<sfx::volAir<<"\ntv="<<tv::pick<<"\n";
}
static map<string,string> readKeys(const char* f){map<string,string> r;ifstream i(dir/f,ios::binary);string l;while(getline(i,l)){auto e=l.find('=');if(e!=string::npos)r[l.substr(0,e)]=l.substr(e+1);}return r;}
static float num(const map<string,string>& m,const string& k,float d,float a,float b){auto i=m.find(k);if(i==m.end())return d;float v=d;sscanf(i->second.c_str(),"%f",&v);return v>=a&&v<=b?v:d;}
static void setTex(){bikes::texLimit=512<<clamp(texChoice,0,2);}
static void loadOpt(){
 auto m=readKeys("reglages.txt");
 for(int i=0;i<3;i++){auto& p=expo::place[i];string n=to_string(i);p.yaw=num(m,"yaw"+n,0,-180,180);p.side=num(m,"side"+n,0,-1,1);p.front=num(m,"front"+n,0,-1,1);p.up=num(m,"up"+n,0,-1,1);slots[i].tyre=m["tyre"+n];}
 expo::light=num(m,"light",1,.3f,2);expo::warm=num(m,"warm",0,-.3f,.3f);expo::shine=num(m,"shine",1,0,3);expo::crewgl::shadows=num(m,"shadows",1,0,1)>0;expo::showBikes=num(m,"bikes",1,0,1)>0;expo::crewgl::showCrew=num(m,"crew",1,0,1)>0;people::tempo=num(m,"tempo",1,0,3);people::talk=num(m,"talk",1,0,1)>0;texChoice=int(num(m,"tex",2,0,2));setTex();if(m.count("wall"))expo::signs[0].name=m["wall"];if(m.count("mat"))expo::signs[1].name=m["mat"];expo::screens=num(m,"pc",1,0,1)>0;expo::rack.want=num(m,"vestiaire",1,0,1)>0;expo::hd::on=num(m,"decorhd",1,0,1)>0;sfx::on=num(m,"sons",1,0,1)>0;sfx::tvOn=num(m,"sontele",1,0,1)>0;expo::etiq::lang=int(num(m,"langue",0,0,1));if(m.count("tapis")){expo::carpet.name=m["tapis"];while(!expo::carpet.name.empty()&&expo::carpet.name.back()=='\r')expo::carpet.name.pop_back();}expo::carpet.logo=num(m,"tapislogo",0,0,1)>0;expo::grade::mode=int(num(m,"image",1,0,1));expo::grade::clar=num(m,"clarte",1,.7f,1.5f);people::ride.doorMode=int(num(m,"porte",0,0,2));people::ride.mess=num(m,"sale",1,0,1)>0;expo::mood::want=int(num(m,"ambiance",0,0,4));people::ride.on=num(m,"sortie",1,0,1)>0;people::ride.dur=num(m,"duree",45,15,180);sfx::vol=num(m,"volume",.6f,0,1);sfx::volCrew=num(m,"volpnj",1,0,2);sfx::volTv=num(m,"voltele",1,0,2);sfx::volAir=num(m,"volfond",1,0,2);if(m.count("tv"))tv::pick=m["tv"];
}
static void savePick(){ofstream o(dir/"motos.txt",ios::binary);for(auto&s:slots)o<<s.pack<<"\n"<<s.bike<<"\n"<<s.paint<<"\n";}
static bool firstPick=false;static void setBays();
static void loadPick(){
 {error_code e0;firstPick=!fs::exists(dir/"motos.txt",e0)&&!fs::exists(dir/"expo1.bin",e0);}
 ifstream f(dir/"motos.txt",ios::binary);error_code ec;
 for(int i=0;i<3;i++){auto&s=slots[i];if(f){getline(f,s.pack);getline(f,s.bike);getline(f,s.paint);}else if(fs::exists(dir/("expo"+to_string(i+1)+".bin"),ec))s.pack="*";expo::showScan[i]=s.pack=="*";}
}
static string esc(const string& a){string r;for(unsigned char c:a){if(c=='"'||c=='\\')r+='\\';if(c>=32)r+=char(c);}return r;}
static void loadStand(){ // le support du jeu (misc/stand), donc le tien si tu le remplaces
 expo::models[3].wanted=true;jobs::Worker([]{try{fs::path p=bikes::gameDir/"misc"/"stand"/"stand.edf";shared_ptr<bikes::Mesh> m;error_code ec;if(fs::exists(p,ec))try{m=bikes::simple(p);}catch(...){m=nullptr;}
  if(!m){bikes::Data z;if(!z.open(bikes::gameDir/"misc.pkz"))throw bikes::Err{"misc.pkz absent"};for(auto& e:bikes::zipList(z))if(bikes::low(e.name)=="misc/stand/stand.edf"){m=bikes::simple(p,true,bikes::zipRead(z,e));break;}if(!m)throw bikes::Err{"support absent"};} // support d'origine, dans l'archive du jeu
  expo::note("support : "+to_string(m->tris)+" triangles, "+to_string(m->tex.size())+" textures");lock_guard<mutex> q(expo::lock);expo::models[3].ready=m;}catch(bikes::Err& e){expo::note(string("support du jeu illisible : ")+e.what);}catch(...){}}).detach();
}
static void load(int i){if(i==3){loadStand();return;} // chargement en arriere-plan, le dernier choix gagne
 auto& s=slots[i];int g=++s.gen;auto b=bikes::get(s.bike);
 expo::models[i].wanted=b!=nullptr;
 if(!b){if(!s.bike.empty())s.info="Moto introuvable ou protégée";return;}
 s.info="Chargement…";bikes::Bike copy=*b;string paint=s.paint,tyre=s.tyre;
 jobs::Worker([i,g,copy,paint,tyre]{
  static mutex one;lock_guard<mutex> l(one);if(slots[i].gen!=g)return;
  string info;shared_ptr<bikes::Mesh> m;auto t=GetTickCount64();
  bool need;{lock_guard<recursive_mutex> k(mx);need=slots[i].paints.empty();}
  if(need){int sh=0,ot=0;vector<bikes::Paint> v;try{v=bikes::paints(copy,sh);}catch(...){}
   if(slots[i].gen!=g)return;lock_guard<recursive_mutex> k(mx);slots[i].paints=v;slots[i].shut=sh;slots[i].other=ot;publish();}
  try{m=bikes::build(copy,paint,tyre);info=m->warn.empty()?"Moto 3D":m->warn;}
  catch(bikes::Err& e){info=string("Lecture impossible : ")+e.what;}
  catch(exception& e){info=string("Lecture impossible : ")+e.what();}
  if(slots[i].gen!=g)return;shared_ptr<people::Stand> sz;if(m)try{expo::dxt::all(*m);sz=make_shared<people::Stand>();expo::measure(*sz,*m,i);}catch(...){sz=nullptr;}if(slots[i].gen!=g)return;
  lock_guard<recursive_mutex> k(mx);
  expo::note("support "+to_string(i+1)+" : "+copy.id+" | "+paint+" | "+info+" | "+to_string(GetTickCount64()-t)+" ms");
  if(m){lock_guard<mutex> q(expo::lock);expo::models[i].ready=m;expo::models[i].sizedNew=sz;}
  slots[i].info=info;publish();
 }).detach();
}
static string slurp(const fs::path& p){ifstream f(p,ios::binary);stringstream o;o<<f.rdbuf();return o.str();}
static void spill(const fs::path& p,const string& t){auto q=p;q+=".tmp";{ofstream f(q,ios::binary);f<<t;if(!f)return;}error_code ec;fs::rename(q,p,ec);if(ec)fs::remove(q,ec);}
// Travaux de lecture qui peuvent attendre : une fois le menu installe, jamais en course, en priorite basse pour le disque
static bool later(int s){for(int k=0;k<600&&!expo::off&&!expo::seen;k++)Sleep(200);for(int k=0;(k<s*5||expo::riding)&&!expo::off;k++)Sleep(200);if(expo::off)return false;SetThreadPriority(GetCurrentThread(),THREAD_MODE_BACKGROUND_BEGIN);return true;}
static void takeBikes(bikes::Found& r,bool fresh){ // sous verrou
  bikes::all.swap(r.all);bikes::packs.swap(r.packs);bikes::locked=r.locked;listed=true;(void)fresh;
  if(firstPick){ // premier lancement : la moto du joueur en replique, puis deux motos de ses mods s'il en a
   firstPick=false;slots[0].pack="*";expo::showScan[0]=true;vector<int> v;for(int i=0;i<int(bikes::all.size());i++)if(bikes::low(bikes::all[i].id).find("250")!=string::npos||bikes::low(bikes::all[i].id).find("450")!=string::npos)v.push_back(i);if(v.empty())for(int i=0;i<int(bikes::all.size());i++)v.push_back(i);
   for(int k=1;k<3&&!v.empty();k++){int q=int(GetTickCount64()/7*(k*31+1)%v.size());auto& b=bikes::all[v[q]];slots[k].pack=b.pack;slots[k].bike=b.id;slots[k].paint="";v.erase(v.begin()+q);}savePick();setBays();}
  for(int i=0;i<3;i++){slots[i].paints.clear();if(!slots[i].bike.empty())load(i);}
  publish();
}
static void listBikes(bool again=false){
 if(again)bikes::findMods();
 jobs::Worker([again]{
  auto t=GetTickCount64();{static bool once=false;if(!once){once=true;bikes::loadGeo(dir/"geometrie.txt");}}
#ifdef BANC
 {static bool did=false;if(!did){did=true;jobs::Worker([]{vector<bikes::Bike> v;{lock_guard<recursive_mutex> k(mx);v=bikes::all;}ofstream o(dir/"banc.txt");set<string> seen;int n=0;for(auto& b:v){string id=b.id.substr(0,b.id.find('/'));if(!seen.insert(id).second)continue;o<<b.id<<"|";try{auto m=bikes::build(b,"");people::Stand s;expo::measure(s,*m,0);auto& K=*s.skin;o<<m->tris<<"|"<<m->warn<<"|guidon "<<K.steers<<"|chaine "<<K.chainAx<<" "<<K.chainUnit*1000<<" "<<K.chainFit<<" "<<K.chainR*1000<<"|poignees "<<s.hold[0].x<<" "<<s.hold[0].y<<" "<<s.hold[0].z<<" "<<s.hold[1].x<<" "<<s.hold[1].y<<" "<<s.hold[1].z<<"|moyeux "<<K.front[0]<<" "<<K.front[1]<<" "<<K.rear[0]<<" "<<K.rear[1]<<"|bas "<<s.bot[0]<<" "<<s.bot[1];for(float q:{.42f,.50f,.58f})o<<"|"<<K.top(q)<<" "<<K.at(1,K.top(q)-.03f,q,1);}catch(bikes::Err& e){o<<"ERREUR "<<e.what;}catch(exception& e){o<<"ERREUR "<<e.what();}o<<"\n";o.flush();n++;}o<<"FIN "<<n<<"\n";}).detach();}}
#endif
  string had;bool cached=false;if(!again){bikes::Found r;had=slurp(dir/"liste-motos.txt");if(bikes::unpack(had,r)){cached=true;expo::note("mods, liste gardee : "+to_string(r.all.size())+" modeles, "+to_string(GetTickCount64()-t)+" ms");lock_guard<recursive_mutex> k(mx);takeBikes(r,false);}else had.clear();}
  if(cached&&!later(20))return;t=GetTickCount64();auto r=bikes::scanBikes();auto ty=bikes::tyreSets();string now=bikes::pack(r);
  expo::note("mods : "+bikes::utf(bikes::mods)+", "+to_string(r.all.size())+" modeles lisibles, "+to_string(r.locked)+" proteges, "+to_string(GetTickCount64()-t)+" ms");
  if(now!=had)spill(dir/"liste-motos.txt",now);
  {lock_guard<recursive_mutex> k(mx);tyreL=ty;if(!cached||now!=had)takeBikes(r,true);else publish();}
  if(!cached&&!later(10))return;
  vector<bikes::Bike> copy;vector<string> first;{lock_guard<recursive_mutex> k(mx);copy=bikes::all;first={bikes::current()};for(auto& s:slots)first.push_back(s.bike);}
  expo::note("moto du profil : "+first[0]);auto t2=GetTickCount64();try{bikes::indexModels(copy,first);auto v=bikes::spread();if(!v.empty())bikes::saveGeo(dir/"geometrie.txt");for(auto& id:v){lock_guard<recursive_mutex> q(mx);for(int i=0;i<3;i++)if(slots[i].bike==id)load(i);}}catch(...){}expo::note("empreintes : "+to_string(bikes::idents.size())+" modeles, "+to_string(GetTickCount64()-t2)+" ms");
 }).detach();
}
// Copie automatique : des que la moto ou sa deco change au menu, le support en mode copie est refait
static string shotKey(){ // moto et deco choisies dans le jeu
 string id,sec,r;fs::file_time_type last{};fs::path best;error_code ec;for(auto& e:fs::directory_iterator(bikes::profiles,ec)){error_code x;auto p=e.path()/"profile.ini";auto t=fs::last_write_time(p,x);if(!x&&(best.empty()||t>last)){last=t;best=p;}}
 if(best.empty())return "";ifstream f(best);string l;vector<pair<string,string>> all;while(getline(f,l)){while(!l.empty()&&(l.back()=='\r'||l.back()==' '))l.pop_back();if(l.empty())continue;if(l[0]=='['){sec=bikes::low(l);continue;}if(bikes::low(l).rfind("bikeid=",0)==0)id=l.substr(7);all.push_back({sec,l});}
 if(id.empty())return "";r=id;for(auto& a:all)if((a.first=="[paint]"||a.first=="[bike_font]"||a.first=="[tyres]")&&a.second.rfind(id+"=",0)==0)r+="|"+a.second.substr(id.size()+1);return r;}
static string keyOf(int i){ifstream f(dir/("expo"+to_string(i+1)+".cle"),ios::binary);string s;getline(f,s);return s;}
static void autoShot(){}
static void oldShot(){ // ancienne copie par points, gardee pour memoire ; appele de temps en temps, menu affiche et moto immobile
 static atomic<bool> busyShot{false};if(busyShot||!expo::framed)return;busyShot=true;jobs::Worker([]{try{
  static string before;static size_t signDone=0;string k=shotKey();size_t sg=expo::bikeSign;bool live=signDone&&sg&&sg!=signDone;unique_lock<recursive_mutex> g(mx);int pick=-1;if(!k.empty()&&k==before){bool done=false;fs::file_time_type old{};for(int i=0;i<3;i++)if(slots[i].pack=="*"){if(!live&&keyOf(i)==k)done=true;error_code x;auto t=fs::last_write_time(dir/("expo"+to_string(i+1)+".cle"),x);if(x){if(pick<0||old!=fs::file_time_type::min()){pick=i;old=fs::file_time_type::min();}}else if(pick<0||t<old){pick=i;old=t;}}if(done){pick=-1;if(sg)signDone=sg;}if(!sg||sg==signDone)pick=-1;}
  before=k;if(pick>=0){static string want;static size_t wantS=0;static bool wantLive=false;if(live)k+="|"+to_string(sg);want=k;wantS=sg;wantLive=live;static int tries=0;static string tried;if(tried!=k){tried=k;tries=0;}if(tries++<4){expo::note("copie automatique : support "+to_string(pick+1)+", "+k);expo::action(pick,1,[](int i,int code){if(code==1){ofstream(dir/("expo"+to_string(i+1)+".cle"),ios::binary)<<(wantLive?"?":want)<<"\n";signDone=wantS;}lock_guard<recursive_mutex> l(mx);status=code==1?"Moto "+to_string(i+1)+" copiée":"Copie incomplète, nouvel essai";publish();});}}
 }catch(...){}busyShot=false;}).detach();}
static void learnedBike(const string& id){lock_guard<recursive_mutex> k(mx);for(int i=0;i<3;i++)if(slots[i].bike==id)load(i);}
// ---- Equipe ----
static const char* roleNames[]={"Mécano moteur","Mécano roues","Chef d'équipe","Préparateur à l'établi","Visiteur"};
static int page=0,who=0,mover=0;static bool gearReady=false,castReady=false;static mutex gearMx;
static vector<string> riderL,helmetL,bootL;
struct Lists{string key;vector<bikes::Paint> v[5];};static Lists lists; // decos tenue, gants, casque, lunettes, bottes de la personne affichee
static string* fieldOf(people::Look& l,int k){string* f[]={&l.suit,&l.spaint,&l.gloves,&l.helmet,&l.hpaint,&l.goggles,&l.boots,&l.bpaint};return f[k];}
static void saveCrew(){
 ofstream o(dir/"equipe6.txt",ios::binary);o<<"n="<<people::crewCount<<"\n";
 for(int i=0;i<8;i++){auto&p=people::crew[i];string n=to_string(i)+".";o<<n<<"role="<<p.role<<"\n"<<n<<"bay="<<p.bay<<"\n"<<n<<"act="<<p.act<<"\n"<<n<<"tool="<<p.tool<<"\n"<<n<<"size="<<p.size<<"\n"<<n<<"pace="<<p.pace<<"\n"
  <<n<<"rider="<<p.look.rider<<"\n"<<n<<"jacket="<<p.look.jacket<<"\n"<<n<<"place="<<p.look.place<<"\n"<<n<<"who="<<p.look.who<<"\n"<<n<<"top="<<p.look.top<<"\n"<<n<<"bottom="<<p.look.bottom<<"\n"<<n<<"logo="<<p.look.logo<<"\n";for(int k=0;k<8;k++)o<<n<<"g"<<k<<"="<<*fieldOf(p.look,k)<<"\n";}
}
static int roll(int n){return max(0,min(n-1,int(people::rnd()*n)));}
static bool anyOf(const string& n,initializer_list<const char*> l){string x=bikes::low(n);for(auto k:l)if(x.find(k)!=string::npos)return true;return false;}
static bool civilSuit(const string& n){return anyOf(n,{"hoodie","shirt","sweat","short","jean","pants","puffer","fit","callzen"})&&!anyOf(n,{"no_rider"});}
static bool faceHat(const string& n){return anyOf(n,{"cap","beanie","mask","bikelife","callzen","yass"})&&!anyOf(n,{"female"});}
static bool sneakerName(const string& n);
static bool raceHat(const string& n){return anyOf(n,{"6d","airoh","aviator","tld","troy","se4","se5","bell","moto-9","moto9","moto-10","moto10","fox","v3","answer","alpinestar","sm10","sm-10","shoei","vfx","leatt","klim","fly","oneal","o'neal","thor","just1","suomy","kyt","scorpion","100%","swervo","helmet"})&&!anyOf(n,{"mask","cap","beanie","open","ladrao","bikelife","female","jet ","visage","face"});}
static bool raceBoot(const string& n){return anyOf(n,{"tech","t10","t7","instinct","sidi","crossfire","gaerne","sg12","tcx","boots","alpinestar","asw","forma","leatt"})&&!sneakerName(n);}
static bool sneakerName(const string& n){return anyOf(n,{"jordan","nike","force","af1","airmax","airs by","yeezy","balenc","crocs","mola","mizuno","990","700v3","shox","waverunner","lacoste","callzen","deafly","reebok","timbs","rick owens","j3_"});}
static bool sneaker(const string& n){return sneakerName(n);}
static string pickName(const vector<string>& v,bool(*ok)(const string&),bool want,const set<string>& used){vector<string> a,b;for(auto& n:v)if(ok(n)==want&&!anyOf(n,{"no_rider","default_sm"})){b.push_back(n);if(!used.count(n))a.push_back(n);}auto& c=a.empty()?b:a;return c.empty()?"":c[roll(int(c.size()))];}
static string pickPaint(const char* cat,const string& n,const char* sub,const char* prefer=nullptr){auto it=gear::get(cat,n);if(!it)return "";auto v=gear::paints(*it,sub);if(prefer){vector<string> w;for(auto& p:v)if(p.label.find(prefer)!=string::npos)w.push_back(p.id);if(!w.empty())return w[roll(int(w.size()))];}return v[roll(int(v.size()))].id;}
static void gearLook(people::Look& k,bool civil,const set<string>& used,const char* prefer=nullptr){ // tenue complete tiree du dossier Rider
 k.rider=1;k.jacket=0;string s=pickName(riderL,civilSuit,civil,used);k.suit=s.empty()?"default_mx":s;if(!civil&&find(riderL.begin(),riderL.end(),"default_mx")!=riderL.end()&&(prefer||roll(3)))k.suit="default_mx";
 k.spaint=pickPaint("riders",k.suit,"paints",prefer);k.gloves=pickPaint("riders",k.suit,"gloves");string h=pickName(helmetL,faceHat,civil,used);k.helmet=h.empty()?"default":h;k.hpaint=pickPaint("helmets",k.helmet,"paints");k.goggles=pickPaint("helmets",k.helmet,"goggles");
 string b=pickName(bootL,sneaker,civil,used);k.boots=b.empty()?"default":b;k.bpaint=pickPaint("boots",k.boots,"paints");}
static set<string> usedNames(int but){set<string> r;for(int j=0;j<people::crewCount;j++)if(j!=but&&people::crew[j].look.rider){auto& q=people::crew[j].look;r.insert(q.suit);r.insert(q.helmet);r.insert(q.boots);}return r;}
static void defaults(int i){ // look de depart : les personnages fournis, jamais les riders de l'utilisateur (choix possible personne par personne)
 auto& p=people::crew[i];auto& k=p.look;k={};k.suit="default_mx";k.helmet=k.boots="default";
 static const char* mec[]={"Marc","Malik","Bruno","Nico","Hugo","Marc","Malik","Bruno"};static const char* civ[]={"Yanis","Emma","Lucas","Enzo","Léa","Kenji","Paul","Sam"};
 if(p.role==people::CHIEF)k.who="Karim";else if(p.role==people::VISITOR){k.who=civ[i&7];k.jacket=i%3==2;}else{k.who=mec[i&7];k.top="#26282d";}
}
static bool loadCrew(){
 auto m=readKeys("equipe6.txt");bool old=m.empty(),v4=false;if(old){m=readKeys("equipe5.txt");if(m.empty())m=readKeys("equipe4.txt");v4=!m.empty();if(!v4)m=readKeys("equipe3.txt");}if(m.empty())return false;people::crewCount=int(num(m,"n",4,0,8));
 for(int i=0;i<8;i++){auto&p=people::crew[i];string n=to_string(i)+".";int r=int(num(m,n+"role",0,0,5));p.role=old&&!v4?(r>=4?4:r):min(r,int(people::NROLE)-1); // avant la 5.1, le role 4 etait un pilote
  p.bay=int(num(m,n+"bay",0,0,3));p.act=int(num(m,n+"act",0,0,3));p.size=num(m,n+"size",1,.8f,1.2f);p.pace=num(m,n+"pace",1,.4f,1.6f);p.tool=int(num(m,n+"tool",0,0,7));
  if(old||!m.count(n+"who")){defaults(i);continue;}
  auto& k=p.look;k.who=m[n+"who"];k.top=m[n+"top"];k.bottom=m[n+"bottom"];k.logo=m[n+"logo"];k.rider=num(m,n+"rider",0,0,1)>.5f;k.jacket=num(m,n+"jacket",0,0,1)>.5f;k.place=int(num(m,n+"place",0,0,3));if(old&&p.role==people::VISITOR&&k.logo.empty())k.logo="*";
  for(int j=0;j<8;j++)*fieldOf(k,j)=m[n+"g"+to_string(j)];if(k.suit.empty())k.suit="default_mx";}
 return true;
}
static void setBays(){people::bays.clear();for(int i=0;i<3;i++)if(!slots[i].pack.empty())people::bays.push_back(i+1);}
static void dress(int i){ // (re)construit une personne en arriere-plan
 auto& p=people::crew[i];int g=++p.gen;if(i>=people::crewCount||!(p.look.rider?gearReady:castReady))return;people::Look k=p.look;p.info="Chargement…";
 jobs::Worker([i,g,k]{
  unique_lock<mutex> l(gearMx,defer_lock);if(k.rider)l.lock();auto& p=people::crew[i];if(p.gen!=g)return;auto t=GetTickCount64();string info;shared_ptr<people::Fig> f;
  fs::path kept;bool ready=false;if(!k.rider){kept=pretes::file(dir,k);f=pretes::load(kept);ready=f!=nullptr;}
  if(!f)try{f=people::build(k);}catch(bikes::Err& e){info=string("Lecture impossible : ")+e.what;}catch(exception& e){info=string("Lecture impossible : ")+e.what();}
  if(p.gen!=g)return;if(f&&!ready){expo::dxt::all(*f);if(!k.rider&&info.empty())pretes::save(kept,*f);}if(p.gen!=g)return;lock_guard<recursive_mutex> u(mx);expo::note("personne "+to_string(i+1)+" : "+(k.rider?k.suit+" | "+k.helmet+" | "+k.boots:k.who)+" | "+(info.empty()?"ok":info)+" | "+to_string(GetTickCount64()-t)+" ms");
  if(f){lock_guard<mutex> q(expo::lock);p.ready=f;}p.info=info;publish();
 }).detach();
}
static void dressAll(){for(int i=0;i<8;i++)dress(i);}
static const pair<const char*,const char*> colorL[]={{"D'origine",""},{"Noir","#17181b"},{"Anthracite","#26282d"},{"Gris foncé","#4a4f58"},{"Gris clair","#a4a8ae"},{"Blanc","#e8e8e8"},{"Rouge","#b3161c"},{"Rouge vif","#e0201c"},{"Bordeaux","#5a1420"},{"Orange","#ee5a00"},{"Jaune","#e8c41a"},{"Jaune fluo","#d8f01a"},{"Vert clair","#3fae1c"},{"Vert foncé","#1f6b34"},{"Kaki","#4b4f33"},{"Turquoise","#1a9a94"},{"Bleu ciel","#4a90d0"},{"Bleu","#1d3f8f"},{"Bleu jean","#2b4a78"},{"Bleu marine","#1f2a3d"},{"Violet","#5a2f86"},{"Rose","#d6508c"},{"Marron","#5b3a20"},{"Beige","#b59a74"}};
static const int NCOL=sizeof colorL/sizeof*colorL;
static void surprise(int i){
 auto& k=people::crew[i].look;
 if(!k.rider){bool mec=people::actor(k.who)->mec;vector<string> v;for(auto& a:people::actors)if(a.mec==mec&&!a.donor&&a.name!=k.who)v.push_back(a.name);if(!v.empty())k.who=v[roll(int(v.size()))];k.top=colorL[mec?1+roll(NCOL-1):roll(3)?0:roll(NCOL)].second;k.bottom=roll(3)?"":colorL[roll(NCOL)].second;return;}
  gearLook(k,true,usedNames(i));
}
static void refreshLists(const people::Look& k){ // decos disponibles pour l'equipement affiche
 string key=k.suit+"|"+k.helmet+"|"+k.boots;if(key==lists.key||!gearReady)return;lists.key=key;
 const char* cat[]={"riders","riders","helmets","helmets","boots"};const char* sub[]={"paints","gloves","paints","goggles","paints"};string n[]={k.suit,k.suit,k.helmet,k.helmet,k.boots};
 for(int j=0;j<5;j++){auto it=gear::get(cat[j],n[j]);lists.v[j]=it?gear::paints(*it,sub[j]):vector<bikes::Paint>{{"Déco du modèle",""}};}
}
static void loadLock();
static bool dressRiders(){bool r=false;for(int i=0;i<8;i++)if(people::crew[i].look.rider){dress(i);r=true;}return r;}
static void takeGear(gear::Store& st){ // les listes changent : personne ne doit lire pendant ce temps
 lock_guard<mutex> l(gearMx);lock_guard<recursive_mutex> k(mx);gear::store.swap(st);
 auto names=[](const char* c){vector<string> r;for(auto& x:gear::store[c])r.push_back(x.second.name);return r;};
 riderL=names("riders");helmetL=names("helmets");bootL=names("boots");gearReady=people::rig.ok;lists.key="";
}
static void loadGear(bool again=false){
 jobs::Worker([again]{
  if(!again){ // les personnes d'abord : elles ne dependent d'aucun mod, et se preparent toutes en meme temps
   auto t=GetTickCount64();try{if(!people::openCast(dir/"equipe.dat"))expo::note("equipe.dat absent ou incomplet : pas de personnages");}catch(...){expo::note("equipe.dat illisible");}
   lock_guard<recursive_mutex> k(mx);castReady=people::rig.ok;
   if(castReady){if(!loadCrew()){people::crewCount=5;int roles[8]={0,1,2,3,4,4,0,1};for(int i=0;i<8;i++){people::crew[i].role=roles[i];defaults(i);}}saveCrew();}
   for(auto&p:people::crew)p.hide=false;
   setBays();dressAll();publish();expo::note("equipe : "+to_string(people::actors.size())+" personnages, "+to_string(people::clips.size())+" gestes, "+to_string(GetTickCount64()-t)+" ms");}
  auto say=[](unsigned long long t,const char* w){expo::note(string("equipement")+w+" : "+to_string(riderL.size())+" tenues, "+to_string(helmetL.size())+" casques, "+to_string(bootL.size())+" bottes, "+to_string(GetTickCount64()-t)+" ms");};
  auto settle=[]{lock_guard<recursive_mutex> k(mx);loadLock();dressRiders();publish();};
  string had;bool cached=false;auto t=GetTickCount64();if(!again){gear::Store st;had=slurp(dir/"liste-tenues.txt");if(gear::unpack(had,st)){cached=true;takeGear(st);say(t,", liste gardee");settle();}else had.clear();}
  if(cached&&!later(25))return;t=GetTickCount64();gear::Store st;try{st=gear::scan();}catch(...){return;}string now=gear::pack(st);
  if(now!=had)spill(dir/"liste-tenues.txt",now);if(!cached||now!=had){takeGear(st);settle();}say(t,"");
  if(!cached&&!later(15))return;
  vector<pair<string,gear::Item>> all_;{lock_guard<mutex> l(gearMx);for(auto& c:gear::store)for(auto& x:c.second)all_.push_back({c.first,x.second});} // listes de decos lues d'avance : ouvrir une page ne fige plus le menu
  t=GetTickCount64();int n=0;for(auto& x:all_)for(const char* sub:{"paints","gloves","goggles"}){while(expo::riding&&!expo::off)Sleep(200);if(expo::off)return;if((!strcmp(sub,"gloves")&&x.first!="riders")||(!strcmp(sub,"goggles")&&x.first!="helmets"))continue;try{n+=int(gear::paints(x.second,sub).size())-1;}catch(...){}}expo::note("decos des tenues : "+to_string(n)+", "+to_string(GetTickCount64()-t)+" ms");
 }).detach();
}
// ---- Reglages ----
static int command(int i,int c,void(*cb)(int,int)=nullptr){return expo::action(i,c,cb);}
static vector<const bikes::Bike*> ofPack(const string& p){vector<const bikes::Bike*> r;for(auto&b:bikes::all)if(b.pack==p)r.push_back(&b);return r;}
static void scanLogos(){
 files.clear();error_code ec;
 for(auto& p:fs::directory_iterator(dir/"Logos",ec)){auto e=bikes::low(bikes::utf(p.path().extension()));auto n=bikes::utf(p.path().filename());if(p.is_regular_file(ec)&&n.size()<120&&(e==".png"||e==".jpg"||e==".jpeg"||e==".webp"||e==".bmp"))files.push_back(n);}
 sort(files.begin(),files.end());if(files.size()>60)files.resize(60);
}
struct Items{ // construit la liste des reglages d'une page
 string s;
 void raw(const string& a){if(!s.empty())s+=",";s+=a;}
 void head(const string& t){raw("{\"type\":\"heading\",\"label\":\""+esc(t)+"\"}");}
 void text(const string& t){raw("{\"type\":\"note\",\"text\":\""+esc(t)+"\"}");}
 void button(const string& id,const string& l,const string& confirm=""){raw("{\"type\":\"button\",\"id\":\""+id+"\",\"label\":\""+esc(l)+"\""+(confirm.empty()?"":",\"confirm\":\""+esc(confirm)+"\"")+"}");}
 void toggle(const string& id,const string& l,bool v){raw("{\"type\":\"toggle\",\"id\":\""+id+"\",\"label\":\""+l+"\",\"value\":"+(v?"true":"false")+"}");}
 void list(const string& id,const string& l,int v,const vector<string>& o){string r="{\"type\":\"choice\",\"style\":\"dropdown\",\"id\":\""+id+"\",\"label\":\""+esc(l)+"\",\"value\":"+to_string(v)+",\"options\":[";for(size_t k=0;k<o.size();k++)r+=(k?",\"":"\"")+esc(o[k])+"\"";raw(r+"]}");}
 void slide(const string& id,const string& l,float v,float a,float b,float st,const string& txt){char t[200];snprintf(t,200,"\"value\":%g,\"min\":%g,\"max\":%g,\"step\":%g",v,a,b,st);raw("{\"type\":\"number\",\"id\":\""+id+"\",\"label\":\""+l+"\","+t+",\"slider\":true,\"text\":\""+txt+"\"}");}
 void color(const string& id,const string& l,const string& v){vector<string> o;int k=-1;for(int i=0;i<NCOL;i++){o.push_back(colorL[i].first);if(v==colorL[i].second)k=i;}if(k<0){k=NCOL;o.push_back("Autre");}list(id,l,k,o);}
 void logo(const string& id,const string& l,const string& v){vector<string> o={"Aucun","MXRP MODING"};int k=v.empty()?0:1;for(auto& f:files){o.push_back(f);if(f==v)k=int(o.size())-1;}list(id,l,k,o);}
};
static string logoOf(int v){return v<=0?"":v==1||v-2>=int(files.size())?"*":files[v-2];}
static string pct(float v){return to_string(int(lroundf(v*100)))+" %";}
static string cm(float v){char b[24];snprintf(b,24,"%+d cm",int(lroundf(v*100)));return b;}
static const char* spots[]={"Moto 1 (la plus proche)","Moto 2 (au milieu)","Moto 3 (au fond)"};
static string bikePage(){
 Items u;if(!listed){u.text("Lecture de tes motos…");return u.s;}
 for(int i=0;i<3;i++){
  auto& t=slots[i];string n=to_string(i);u.head(string(spots[i])+(t.info.empty()||t.info=="Moto 3D"||t.pack.empty()?"":" • "+t.info));
  vector<string> o={"Aucune moto"};int v=0;for(auto&p:bikes::packs){o.push_back(p);if(p==t.pack)v=int(o.size())-1;}o.push_back("Réplique exacte de ma moto");if(t.pack=="*")v=int(o.size())-1;u.list("k"+n,"Pack",v,o);
  if(t.pack=="*"){u.text("La moto que tu choisis au menu apparaît ici à l'identique, avec sa déco, même protégée.");u.text(expo::replica::state.empty()?"En attente : ouvre une fois la page Garage du jeu, avec ta moto entière à l'écran. Elle est copiée toute seule.":"C'est fait : "+expo::replica::state+".");u.button("c"+n,"Refaire la réplique");}
  else if(!t.pack.empty()){
   o={"Choisir…"};v=0;for(auto b:ofPack(t.pack)){o.push_back(b->label);if(b->id==t.bike)v=int(o.size())-1;}u.list("m"+n,"Moto",v,o);
   if(!t.paints.empty()){o.clear();v=0;for(auto&p:t.paints){o.push_back(p.label);if(p.id==t.paint)v=int(o.size())-1;}u.list("p"+n,"Paint",v,o);}
   if(!t.bike.empty()){o={"D'origine"};v=0;for(auto&q:tyreL){o.push_back(q);if(q==t.tyre)v=int(o.size())-1;}u.list("t"+n,"Pneus",v,o);}
   u.button("j"+n,"Une autre moto au hasard");}}
 auto& p=expo::place[mover];u.head("Position");u.list("mv","Moto à déplacer",mover,{spots[0],spots[1],spots[2]});
 u.slide("y","Tourner",p.yaw,-180,180,5,to_string(int(p.yaw))+"°");u.slide("f","Avancer / reculer",p.front,-.5f,.5f,.02f,cm(p.front));u.slide("s","Gauche / droite",p.side,-.5f,.5f,.02f,cm(p.side));u.slide("u","Hauteur",p.up,-.4f,.4f,.01f,cm(p.up));u.button("home","Remettre droite sur son support");
 u.head("Tes mods");u.button("bikes","Relire mes motos");
 string x="Les paints des autres motos sont en bas de la liste Paint.";if(bikes::locked)x+=" "+to_string(bikes::locked)+" motos protégées par leur auteur ne sont pas lisibles : choisis-en une au menu du jeu puis « Réplique exacte de ma moto ».";u.text(x);
 return u.s;
}
static string personName(int i){auto& k=people::crew[i].look;return to_string(i+1)+" · "+(k.rider?k.suit:people::actor(k.who)?people::actor(k.who)->name:k.who);}
static void gearLists(Items& u,people::Look& k){
 refreshLists(k);const char* lab[]={"Tenue","Déco de la tenue","Gants","Casque ou casquette","Déco du casque","Masque","Bottes ou baskets","Déco des bottes"};int li[]={-1,0,1,-2,2,3,-3,4};
 for(int j=0;j<8;j++){string id="g"+to_string(j),cur=*fieldOf(k,j);vector<string> o;int v=0;
  if(li[j]<0){for(auto& x:li[j]==-1?riderL:li[j]==-2?helmetL:bootL){if(bikes::low(x)==bikes::low(cur))v=int(o.size());o.push_back(x);}}
  else{auto& l=lists.v[li[j]];if(l.size()<2)continue;for(auto& x:l){if(x.id==cur)v=int(o.size());o.push_back(x.label);}}u.list(id,lab[j],v,o);}
}
static bool setGear(people::Look& k,int i,int v){
 int li[]={-1,0,1,-2,2,3,-3,4};if(i<0||i>7||v<0)return false;refreshLists(k);
 if(li[i]<0){auto& l=li[i]==-1?riderL:li[i]==-2?helmetL:bootL;if(v<int(l.size())){*fieldOf(k,i)=l[v];if(i==0)k.spaint=k.gloves="";if(i==3)k.hpaint=k.goggles="";if(i==6)k.bpaint="";}}
 else{auto& l=lists.v[li[i]];if(v<int(l.size()))*fieldOf(k,i)=l[v].id;}return true;
}
// ---- Vestiaire : trois casiers remplis avec l'equipement des mods ----
static people::Look lockL[3];static int lockSel=0;static atomic<int> lockGen[3];
static people::Look lockKeep[3];static string narrow(const wstring& t){int z=WideCharToMultiByte(CP_UTF8,0,t.c_str(),int(t.size()),nullptr,0,nullptr,nullptr);string s(size_t(z),0);WideCharToMultiByte(CP_UTF8,0,t.c_str(),int(t.size()),&s[0],z,nullptr,nullptr);return s;}
static void saveNames(){ofstream o(dir/"noms.txt",ios::binary);for(auto& n:expo::plates::name)o<<narrow(n)<<"\n";}
static void loadNames(){ifstream f(dir/"noms.txt",ios::binary);string l;for(int i=0;i<7&&getline(f,l);i++){while(!l.empty()&&l.back()=='\r')l.pop_back();int z=MultiByteToWideChar(CP_UTF8,0,l.c_str(),int(l.size()),nullptr,0);wstring t(size_t(z),0);MultiByteToWideChar(CP_UTF8,0,l.c_str(),int(l.size()),&t[0],z);expo::plates::name[i]=t;}expo::plates::stamp++;}
static void saveLock(){ofstream o(dir/"vestiaire2.txt",ios::binary);for(int i=0;i<3;i++)for(int k=0;k<8;k++)o<<i<<".g"<<k<<"="<<*fieldOf(lockL[i],k)<<"\n";}
static void fillLocker(int i){
 int g=++lockGen[i];expo::replica::manne[i]=lockL[i].suit=="@jeu";if(!gearReady)return;if(expo::replica::manne[i]){auto f=make_shared<people::Fig>();f->bone.push_back("k");f->par.push_back(-1);f->map.push_back(-1);f->fix.push_back(bikes::ident());f->at.push_back({0,0,0});f->pal={0};lock_guard<mutex> q(expo::lock);expo::crewgl::rackP[i].ready=f;return;}people::Look k=lockL[i];k.logo="";
 jobs::Worker([i,g,k]{lock_guard<mutex> l(gearMx);if(lockGen[i]!=g)return;auto t=GetTickCount64();string info="ok";shared_ptr<people::Fig> f;try{f=people::locker(k,i);}catch(bikes::Err& e){info=e.what;}catch(exception& e){info=e.what();}
  if(lockGen[i]!=g)return;if(f)expo::dxt::all(*f);expo::note("casier "+to_string(i+1)+" : "+k.suit+" | "+k.helmet+" | "+k.boots+" | "+info+" | "+to_string(GetTickCount64()-t)+" ms");if(f){lock_guard<mutex> q(expo::lock);expo::crewgl::rackP[i].ready=f;}}).detach();
}
static void lockLook(int i){set<string> used;for(int j=0;j<3;j++)if(j!=i){used.insert(lockL[j].helmet);used.insert(lockL[j].boots);}gearLook(lockL[i],false,used,"795");auto& k=lockL[i];string h=pickName(helmetL,raceHat,true,used),b=pickName(bootL,raceBoot,true,used);if(!h.empty()){k.helmet=h;k.hpaint=pickPaint("helmets",h,"paints");k.goggles=pickPaint("helmets",h,"goggles");}if(!b.empty()){k.boots=b;k.bpaint=pickPaint("boots",b,"paints");}}
// Vestiaire au premier lancement : uniquement l'equipement fourni avec le jeu (aucun mod necessaire)
static string stockPaint(const char* cat,const string& model,const char* sub,const string& file){auto it=gear::get(cat,model);if(!it)return "";string e="/"+file+".pnt";for(auto& p:gear::paints(*it,sub))if(p.id.size()>e.size()&&p.id.rfind("Z:",0)==0&&bikes::low(p.id.substr(p.id.size()-e.size()))==e)return p.id;return "";}
static bool baseLook(int i){
 static const char* T[3][5]={ // tenue, gants, casque, masque, bottes
  {"red_white","red","red_white","red_blue","red_white"},
  {"white_navy","teal","red_white_blue","red_blue","white"},
  {"yellow_black_red","fluo_yellow","black_yellow","flo_yellow","black_fluo"}};
 if(!gear::get("riders","default_mx")||!gear::get("helmets","default")||!gear::get("boots","default"))return false;
 auto& t=T[i];auto& k=lockL[i];k={};k.rider=1;k.jacket=0;k.suit="default_mx";k.helmet=k.boots="default";k.logo="";
 k.spaint=stockPaint("riders","default_mx","paints",t[0]);k.gloves=stockPaint("riders","default_mx","gloves",t[1]);k.hpaint=stockPaint("helmets","default","paints",t[2]);k.goggles=stockPaint("helmets","default","goggles",t[3]);k.bpaint=stockPaint("boots","default","paints",t[4]);return true;}
static void loadLock(){auto m=readKeys("vestiaire2.txt");for(int i=0;i<3;i++){if(m.empty()){if(!baseLook(i))lockLook(i);}else for(int k=0;k<8;k++)*fieldOf(lockL[i],k)=m[to_string(i)+".g"+to_string(k)];}if(m.empty())saveLock();for(int i=0;i<3;i++)fillLocker(i);}
static string crewPage(){
 Items u;vector<string> o;if(!gearReady){u.text(people::actors.empty()&&!riderL.empty()?"Le fichier equipe.dat manque : pas de personnages.":"Lecture de l'équipe…");return u.s;}
 for(int i=0;i<=8;i++)o.push_back(i==0?"Personne":to_string(i));u.head("L'équipe");u.list("n","Nombre de personnes",people::crewCount,o);
 vector<string> roles(roleNames,roleNames+people::NROLE);for(int i=0;i<people::crewCount;i++)u.list("r"+to_string(i),"Rôle de "+personName(i),people::crew[i].role,roles);
 u.toggle("e8","Ils discutent entre eux",people::talk);u.slide("e7","Vitesse des mouvements",people::tempo,0,2,.1f,people::tempo<.05f?"Pause":pct(people::tempo));if(!people::crewCount)return u.s;
 auto& p=people::crew[who];auto& k=p.look;u.head("Une personne en détail"+(p.info.empty()?"":" • "+p.info));o.clear();for(int i=0;i<people::crewCount;i++)o.push_back(personName(i)+", "+roleNames[people::crew[i].role]);u.list("w","Personne à régler",who,o);
 int v=0;u.list("z","Apparence",k.rider?0:k.jacket?2:1,{"Tes modèles Rider","Personnage de base","Personnage de base, veste du team"});
 if(!k.rider){o.clear();for(auto& a:people::actors){if(a.donor)continue;if(a.name==k.who)v=int(o.size());o.push_back(a.name+" : "+a.desc+(a.mec?" (mécano)":""));}u.list("c","Qui",v,o);
  auto a=people::actor(k.who),d=people::dressed(k);
  if(d->mean[0]>0)u.color("x0",d->donor?"Couleur de la veste":a->mec?"Couleur de la tenue":"Couleur du haut",k.top);if(d->mean[1]>0)u.color("x1","Couleur du bas",k.bottom);
  if(d->back||d->chest)u.logo("l","Logo sur la tenue",k.logo);if(d->back&&d->chest&&!k.logo.empty())u.list("lp","Place du logo",k.place,{"Dos et poitrine","Dos seulement","Poitrine seulement","Là où le tissu est uni"});}
 else{u.button("rnd","Autre look civil au hasard");u.button("rndp","Autre tenue de pilote au hasard");gearLists(u,k);u.logo("l","Logo du team",k.logo);if(!k.logo.empty())u.list("lp","Place du logo",k.place,{"Dos et poitrine","Dos seulement","Poitrine seulement","Là où le tissu est uni"});}
 u.list("b","S'occupe de",p.bay,{"N'importe quelle moto",spots[0],spots[1],spots[2]});u.list("a","Comportement",p.act,{"Naturel","Travaille sans pause","Reste sur place","Bouge beaucoup"});u.list("o","Dans la main",p.tool,{"Selon la tâche","Rien","Clé","Bloc-notes","Tournevis","Téléphone","Café","Chiffon"});
 u.slide("h","Taille",p.size,.85f,1.15f,.01f,pct(p.size));u.slide("q","Vitesse de marche",p.pace,.5f,1.5f,.05f,pct(p.pace));
 u.button("go","Changer de tâche maintenant");if(!k.rider)u.button("rnd","Look au hasard");u.button("tenue","Look de départ");if(people::crewCount>1)u.button("all",k.rider?"Même tenue de pilote pour tous ceux en pilote":"Mêmes couleurs et logo pour tous");
 u.head("Tes mods");u.button("gear","Relire mes équipements");
 return u.s;
}
static vector<string> matL;static void scanMats(){matL.clear();error_code ec;fs::create_directories(dir/"Tapis",ec);for(auto& p:fs::directory_iterator(dir/"Tapis",ec)){auto e=bikes::low(bikes::utf(p.path().extension()));auto n=bikes::utf(p.path().filename());if(p.is_regular_file(ec)&&n.size()<120&&(e==".png"||e==".jpg"||e==".jpeg"||e==".webp"||e==".bmp"))matL.push_back(n);}sort(matL.begin(),matL.end());if(matL.size()>60)matL.resize(60);}
static string garagePage(){
 Items u;u.head("Logos");u.logo("l0","Mur du fond",expo::signs[0].name);u.logo("l1","Logo des tapis",expo::signs[1].name);u.button("folder","Ouvrir le dossier des logos");u.button("sync","Relire le dossier");
 {u.head("Tapis des motos");vector<string> o={"Tapis du garage, logo au choix"};int v=0;for(auto& f:matL){o.push_back(f);if(f==expo::carpet.name)v=int(o.size())-1;}u.list("tp","Modèle du tapis",v,o);if(v)u.toggle("tg","Garder le logo par-dessus mon image",expo::carpet.logo);u.text("Modèle à modifier : Modele-tapis.psd dans ce dossier. Enregistre ton image en PNG ou JPG à côté, elle apparaît dans la liste.");u.button("tapisdir","Ouvrir le dossier des tapis");u.button("tapissync","Relire les tapis");}
 {u.head("Télé"+(tv::info.empty()?"":" • "+tv::info));vector<string> o={"Éteinte","Toutes les vidéos à la suite"};int v=tv::pick.empty()?0:1;for(auto& f:tv::list){o.push_back(f);if(f==tv::pick)v=int(o.size())-1;}u.list("tv","Vidéo",v,o);u.button("videos","Ouvrir le dossier des vidéos");u.button("resync","Relire les vidéos");u.text("Toutes les tailles de vidéo marchent. L'écran est en 16/9 ; 1280 x 720 suffit.");if(tv::list.empty())u.text("Mets un fichier .mp4 dans le dossier Videos : il tournera en boucle, sans le son.");}
 if(gearReady){u.head("Vestiaire");u.list("ls","Casier à régler",lockSel,{"Casier de gauche","Casier du milieu","Casier de droite"});{bool g=lockL[lockSel].suit=="@jeu";u.toggle("lj","Montrer la tenue que je porte dans le jeu, même verrouillée",g);if(g)u.text(expo::replica::stateR.empty()?"En attente : reste au menu, ton pilote debout à sa place et entier à l'écran.":"C'est fait : "+expo::replica::stateR+", sur un mannequin.");else gearLists(u,lockL[lockSel]);if(g)u.button("lkc","Refaire la copie de ma tenue");}u.button("lkb","Remettre la base Alpinestars");u.button("lkr","Remplir ce casier au hasard");u.button("lka","Remplir les trois au hasard");}
 if(expo::mood::have){u.head("Heure et météo dehors");u.list("mo","Ambiance",expo::mood::want,{"Selon l'heure de mon PC","Plein jour","Coucher de soleil","Nuit","Pluie"});if(expo::mood::want==0){int c=expo::mood::clockMood();u.text(c==expo::mood::NUIT?"En ce moment : nuit.":c==expo::mood::SOIR?"En ce moment : soleil bas.":"En ce moment : plein jour.");}}
 {u.head("Portes et sortie de la moto");auto& r=people::ride;u.list("po","Portes",r.doorMode,{"S'ouvrent quand un mécano sort","Toujours ouvertes","Toujours fermées"});u.toggle("eg","Un mécano sort une moto en la poussant",r.on);u.toggle("es","Elle revient sale, puis un mécano la nettoie",r.mess);u.slide("eh","Temps passé dehors",r.dur/60,.25f,3,.25f,to_string(int(lroundf(r.dur)))+" s");if(r.doorMode!=2)u.button("ride","Faire sortir un mécano maintenant");else u.text("Portes toujours fermées : personne ne sort.");}
 {u.head("Image");u.list("ci","Couleurs du garage",expo::grade::mode?0:1,{"Corrigées (fidèles, plus nettes)","Telles que les mods graphiques les rendent"});if(expo::grade::mode)u.text(expo::grade::state.empty()?"Mesure en cours…":"Image "+expo::grade::state+". Seul le menu est concerné, pas la course.");u.slide("cl","Clarté",expo::grade::clar,.7f,1.5f,.05f,pct(expo::grade::clar));}
 u.head("Lumière des motos et de l'équipe");u.slide("e4","Luminosité",expo::light,.5f,1.6f,.05f,pct(expo::light));u.slide("e5","Froid / chaud",expo::warm,-.2f,.2f,.02f,expo::warm<-.01f?"Froid":expo::warm>.01f?"Chaud":"Neutre");u.slide("e6","Reflets",expo::shine,0,2.5f,.1f,pct(expo::shine));
 u.head("Sons");u.toggle("ec","Bruitages de l'atelier",sfx::on);u.toggle("ed","Son de la télé",sfx::tvOn);u.slide("ef","Volume général",sfx::vol,0,1,.05f,pct(sfx::vol));u.slide("em","Volume des mécanos et outils",sfx::volCrew,0,2,.05f,pct(sfx::volCrew));u.slide("en","Volume de la télé",sfx::volTv,0,2,.05f,pct(sfx::volTv));u.slide("eo","Volume du fond d'atelier",sfx::volAir,0,2,.05f,pct(sfx::volAir));
 u.head("Affichage");u.toggle("e1","Motos exposées",expo::showBikes);u.toggle("e2","Équipe",expo::crewgl::showCrew);u.toggle("e3","Ombres au sol",expo::crewgl::shadows);u.toggle("eb","Écrans des ordinateurs animés",expo::screens);u.toggle("ea","Mon pilote va au vestiaire quand je change sa tenue",expo::rack.want);if(expo::hd::known)u.toggle("eq","Décor en haute définition (au prochain lancement)",expo::hd::on);u.list("e9","Qualité des textures",texChoice,{"Légère","Moyenne","Haute"});u.button("mood0","Tout remettre comme au départ","Remettre la lumière et l'affichage de départ ?");
 return u.s;
}
#include "langue.h"
#include "pagetextes.h"
static string desc(){
 static const char* id[]={"motos","equipe","garage","textes"};string s=R"({"pages":[{"id":"motos","label":"Motos"},{"id":"equipe","label":"Équipe"},{"id":"garage","label":"Garage"},{"id":"textes","label":"Textes"}],"page":")";
 return say(s+id[page]+"\",\"items\":["+(page==1?crewPage():page==2?garagePage():page==3?textPage():bikePage())+"],\"status\":\""+esc(status)+"\"}");
}
static string field(string e,string key){
 auto i=e.find("\""+key+"\"");if(i==string::npos)return "";
 i=e.find(':',i);if(i==string::npos)return "";
 i=e.find_first_not_of(" \t\r\n\"",i+1);if(i==string::npos)return "";
 return e.substr(i,e.find_first_of("\",} ",i)-i);
}
static string words(const string& e,const string& key){ // texte complet, espaces et accents compris
 auto i=e.find("\""+key+"\"");if(i==string::npos)return "";i=e.find(':',i);if(i==string::npos)return "";i=e.find_first_not_of(" \t\r\n",i+1);if(i==string::npos||e[i]!='"')return field(e,key);string o;
 for(i++;i<e.size()&&e[i]!='"';i++){if(e[i]!='\\'){o+=e[i];continue;}if(++i>=e.size())break;if(e[i]=='u'&&i+4<e.size()){unsigned u=unsigned(strtoul(e.substr(i+1,4).c_str(),nullptr,16));i+=4;if(u<128)o+=char(u);else if(u<2048){o+=char(192|u>>6);o+=char(128|(u&63));}else{o+=char(224|u>>12);o+=char(128|(u>>6&63));o+=char(128|(u&63));}}else o+=e[i]=='n'||e[i]=='t'?' ':e[i];}return o;}
// Controle complet, demande par un fichier controle.txt : chaque modele est monte, chaque deco est comparee a son modele
static void audit(){
 error_code ec;if(!fs::exists(dir/"controle.txt",ec))return;fs::remove(dir/"controle.txt",ec);
 jobs::Worker([]{for(int k=0;k<600&&(!gearReady||!listed)&&!expo::off;k++)Sleep(200);Sleep(3000);ofstream o(dir/"controle-resultat.txt",ios::binary);auto t0=GetTickCount64();int good=0,bad=0,pg=0,pb=0;
  auto names=[](const bikes::D& d,bool pnt){set<string> r;if(pnt){for(auto& x:bikes::records(*d,104,d->n,false))r.insert(bikes::low(x.name));}else{auto F=bikes::openModel(d);auto s=bikes::scene(F,4);for(auto& x:bikes::records(*F.d,s.end,F.limit,true))if(x.kind=='A')r.insert(bikes::low(x.name));}return r;};
  auto test=[&](const string& what,const set<string>& base,const vector<bikes::Paint>& l,function<bikes::D(const string&)> open){int ok=0;string ko;for(auto& p:l){if(p.id.empty()||expo::off)continue;string why;try{auto d=open(p.id);if(!d||!d->magic("PNT\0"))why="illisible";else{auto n=names(d,true);bool m=false;for(auto& x:n)m|=base.count(x)>0;if(n.empty())why="vide";else if(!m){why="aucune texture commune (";for(auto& x:n)why+=x+" ";why+=")";}}}catch(bikes::Err& e){why=e.what;}catch(exception& e){why=e.what();}if(why.empty())ok++;else{ko+="    "+p.label+" : "+why+"\n";pb++;}}pg+=ok;o<<"  "<<what<<" : "<<ok<<" decos bonnes\n"<<ko;o.flush();};
  o<<"CONTROLE DU GARAGE\n\n== Tenues, casques, bottes ==\n";
  for(auto [cat,list]:{pair<const char*,vector<string>*>{"riders",&riderL},{"helmets",&helmetL},{"boots",&bootL}})for(auto& n:*list){if(expo::off)return;string why;size_t tri=0;people::Look k;k.rider=true;k.suit="default_mx";k.helmet=k.boots="default";k.logo="";string c=cat;if(c=="riders")k.suit=n;else if(c=="helmets")k.helmet=n;else k.boots=n;
    int keep=bikes::texLimit;try{lock_guard<mutex> l(gearMx);auto f=people::build(k,false);for(auto& p:f->parts)tri+=p.ix.size()/3;for(auto& v:f->v)for(int j=0;j<3;j++)if(!(fabsf(v.p[j])<4)){why="points hors du corps";break;}}catch(bikes::Err& e){why=e.what;}catch(exception& e){why=e.what();}(void)keep;
    (why.empty()?good:bad)++;o<<cat<<" / "<<n<<" : "<<(why.empty()?"ok, "+to_string(tri)+" triangles":"PROBLEME "+why)<<"\n";
    auto it=gear::get(cat,n);if(!it)continue;set<string> base;try{auto cfg=gear::tree(gear::text(*it,"gfx.cfg"));auto r=gear::resolve(*it,cfg,"model");string fl=r.file.empty()?(c=="riders"?"rider.edf":c=="helmets"?"helmet.edf":"boots.edf"):r.file;auto d=gear::read(*it,fl);if(d)base=names(d,false);}catch(...){}if(base.empty()&&c=="riders")base={"rider","gloves","face_parts"};
    auto op=[](const string& id){return gear::openPaint(id);};if(base.empty())continue;test("decos",base,gear::paints(*it,"paints"),op);if(c=="riders")test("gants",base,gear::paints(*it,"gloves"),op);if(c=="helmets")test("lunettes",base,gear::paints(*it,"goggles"),op);}
  o<<"\n== Motos ==\n";for(auto& b:bikes::all){if(expo::off)return;string why;size_t tri=0;string w;try{auto m=bikes::build(b,"");tri=m->tris;w=m->warn;}catch(bikes::Err& e){why=e.what;}catch(exception& e){why=e.what();}(why.empty()?good:bad)++;o<<b.id<<" : "<<(why.empty()?"ok, "+to_string(tri)+" triangles"+(w.empty()?"":" ("+w+")"):"PROBLEME "+why)<<"\n";o.flush();
   if(why.empty()){vector<bikes::Paint> l;try{int shut=0;l=bikes::paints(b,shut);if(shut)o<<"  "<<shut<<" kits proteges, non lisibles\n";l.erase(remove_if(l.begin(),l.end(),[](const bikes::Paint& p){return p.label.find(" > ")!=string::npos;}),l.end());}catch(...){}int ok=0;string ko;for(auto& p:l){if(p.id.empty()||expo::off)continue;try{auto m=bikes::probe(b,p.id);if(m.empty())ok++;else{ko+="    "+p.label+" : "+m+"\n";}}catch(bikes::Err& e){ko+="    "+p.label+" : "+e.what+"\n";}catch(exception& e){ko+="    "+p.label+" : "+e.what()+"\n";}}pg+=ok;pb+=int(count(ko.begin(),ko.end(),'\n'));o<<"  kits deco : "<<ok<<" bons\n"<<ko;o.flush();}}
  o<<"\nBILAN : "<<good<<" modeles bons, "<<bad<<" en probleme ; "<<pg<<" decos bonnes, "<<pb<<" en probleme ; "<<(GetTickCount64()-t0)/1000<<" s\n";expo::note("controle termine");}).detach();}
static void publish(){if(ui&&h>0)ui->Publish(h,desc().c_str());}
static void look(){dress(who);people::show(who);saveCrew();}
static void setValue(const string& a,const string& w){
 bool on=w=="true";float f=on?1.f:w=="false"?0.f:strtof(w.c_str(),nullptr);int v=int(lroundf(f));char c=a[0];int i=a.size()==2?a[1]-'0':-1;
 if(c=='e'&&a.size()==2){
  switch(a[1]){case 'b':expo::screens=on;break;case 'c':sfx::on=on;break;case 'd':sfx::tvOn=on;break;case 'f':sfx::vol=clamp(f,0.f,1.f);break;case 'm':sfx::volCrew=clamp(f,0.f,2.f);break;case 'n':sfx::volTv=clamp(f,0.f,2.f);break;case 'o':sfx::volAir=clamp(f,0.f,2.f);break;case 'a':expo::rack.want=on;break;case 'q':expo::hd::on=on;status="Pris en compte au prochain lancement du jeu";break;case 'g':people::ride.on=on;break;case 's':people::ride.mess=on;if(!on)for(auto& q:people::mud)q=people::Mud();break;case 'h':people::ride.dur=clamp(f*60,15.f,180.f);break;case '1':expo::showBikes=on;break;case '2':expo::crewgl::showCrew=on;break;case '3':expo::crewgl::shadows=on;break;case '4':expo::light=clamp(f,.5f,1.6f);break;case '5':expo::warm=clamp(f,-.2f,.2f);break;case '6':expo::shine=clamp(f,0.f,2.5f);break;case '7':people::tempo=clamp(f,0.f,2.f);break;case '8':people::talk=on;break;
   case '9':texChoice=clamp(v,0,2);setTex();for(int j=0;j<3;j++)if(!slots[j].bike.empty())load(j);dressAll();}
  saveOpt();return;}
 if(page==0){
  if(a=="mv"){mover=clamp(v,0,2);return;}
  if(a.size()==1){auto& p=expo::place[mover];if(c=='y')p.yaw=clamp(f,-180.f,180.f);if(c=='f')p.front=clamp(f,-.5f,.5f);if(c=='s')p.side=clamp(f,-.5f,.5f);if(c=='u')p.up=clamp(f,-.4f,.4f);saveOpt();return;}
  if(i<0||i>2)return;auto& x=slots[i];
  if(c=='t'){x.tyre=v>0&&v<=int(tyreL.size())?tyreL[v-1]:"";load(i);saveOpt();return;}
  if(c=='k'){string p=v<=0?"":v<=int(bikes::packs.size())?bikes::packs[v-1]:"*";if(p!=x.pack){x.pack=p;x.bike=x.paint=x.info="";x.paints.clear();expo::showScan[i]=p=="*";load(i);}}
  else if(c=='m'){auto b=ofPack(x.pack);x.bike=v>0&&v<=int(b.size())?b[v-1]->id:"";x.paint="";x.paints.clear();load(i);}
  else if(c=='p'&&v>=0&&v<int(x.paints.size())){x.paint=x.paints[v].id;load(i);}
  savePick();setBays();return;}
 if(page==3){if(a=="lg"){expo::etiq::lang=v==1;expo::etiq::stamp++;saveOpt();return;}if(a=="tz"){textZone=clamp(v,0,3);textPick=0;return;}if(a=="tq"){textPick=max(0,v);return;}
  if(c=='x'&&i>=0&&i<7){wstring t=wide_(w);if(t.size()>24)t.resize(24);{lock_guard<mutex> l(expo::plates::m);expo::plates::name[i]=t;}expo::plates::stamp++;saveNames();return;}
  if(a=="xt"){auto l=textList();if(textPick<int(l.size())){wstring t=wide_(w);if(t.size()>40)t.resize(40);int k=l[textPick];if(expo::etiq::base(k).find(L'\n')!=wstring::npos){size_t p=0;int n=0;for(size_t q=0;q<t.size();q++){if(t[q]==L' '&&int(q-p)>=6&&n<2){t[q]=L'\n';p=q;n++;}}}expo::etiq::set(k,t);saveTexts();}return;}return;}
 if(page==2){if(a=="tp"){expo::carpet.name=v>0&&v<=int(matL.size())?matL[v-1]:"";expo::carpetLoad();saveOpt();return;}if(a=="tg"){expo::carpet.logo=on;saveOpt();return;}if(a=="ci"){expo::grade::mode=v==0;expo::grade::again=true;saveOpt();return;}if(a=="cl"){expo::grade::clar=clamp(f,.7f,1.5f);saveOpt();return;}if(a=="lj"){if(!gearReady)return;auto& k=lockL[lockSel];if(on){lockKeep[lockSel]=k;k.suit="@jeu";}else{k=lockKeep[lockSel];if(k.suit.empty()||k.suit=="@jeu")if(!baseLook(lockSel))lockLook(lockSel);}saveLock();fillLocker(lockSel);return;}
  if(a=="mo"){expo::mood::want=clamp(v,0,4);saveOpt();return;}
  if(a=="po"){people::ride.doorMode=clamp(v,0,2);saveOpt();return;}
  if(a=="ls"){lockSel=clamp(v,0,2);return;}if(c=='g'&&a.size()==2&&gearReady){if(setGear(lockL[lockSel],i,v)){saveLock();fillLocker(lockSel);}return;}if(a=="tv"){{lock_guard<mutex> l(tv::m);tv::pick=v<=0?"":v==1||v-2>=int(tv::list.size())?"*":tv::list[v-2];tv::info="";}tv::gen++;saveOpt();return;}if(c=='l'&&(i==0||i==1)){expo::signs[i].name=logoOf(v);expo::signLoad(i);saveOpt();}return;}
 if(!gearReady)return;
 if(a=="n"){int old=people::crewCount;people::crewCount=clamp(v,0,8);for(int j=old;j<people::crewCount;j++)dress(j);who=min(who,max(0,people::crewCount-1));saveCrew();return;}
 if(c=='r'&&i>=0&&i<8){auto& p=people::crew[i];int old=p.role;p.role=clamp(v,0,int(people::NROLE)-1);if(old==people::VISITOR&&p.role!=old&&p.look.rider){defaults(i);dress(i);}p.skip=true;saveCrew();return;}
 if(!people::crewCount)return;auto& p=people::crew[who];auto& k=p.look;
 if(a=="w"){who=clamp(v,0,people::crewCount-1);people::show(who);return;}
 if(a=="z"){if(v==0){bool logo=p.role!=people::VISITOR;if(k.suit=="default_mx"&&k.spaint.empty()){gearLook(k,true,usedNames(who));k.logo=logo?"*":"";k.place=3;}k.rider=1;k.jacket=0;}else{k.rider=0;k.jacket=v==2;if(k.jacket&&people::actor(k.who)->jacket<0)k.who="Lucas";if(k.jacket&&k.logo.empty())k.logo="*";k.top="";}look();return;}
 if(a=="lp"){k.place=clamp(v,0,3);look();return;}
 if(a=="c"){int j=-1;for(auto& x:people::actors)if(!x.donor&&++j==v){bool m=people::actor(k.who)->mec;k.who=x.name;if(m!=x.mec)k.top=k.bottom="";if(x.jacket<0&&k.jacket){k.jacket=0;k.top="";}break;}look();return;}
 if(c=='x'&&(i==0||i==1)){if(v>=0&&v<NCOL)(i?k.bottom:k.top)=colorL[v].second;look();return;}
 if(a=="l"){k.logo=logoOf(v);look();return;}
 if(c=='g'&&a.size()==2){if(setGear(k,i,v))look();return;}
 if(a=="b"){p.bay=clamp(v,0,3);p.skip=true;}else if(a=="a"){p.act=clamp(v,0,3);if(v!=2)p.skip=true;}else if(a=="o"){p.tool=clamp(v,0,7);p.hand=p.cur.prop=v?v-1:p.cur.prop;}else if(a=="h")p.size=clamp(f,.85f,1.15f);else if(a=="q")p.pace=clamp(f,.5f,1.5f);
 saveCrew();
}
static void press(const string& a){
 int i=a.size()==2?a[1]-'0':-1;
 if(a=="bikes"){listed=false;listBikes(true);}
 else if(a=="home"){expo::place[mover]={};saveOpt();}
 else if(a=="tapissync"){scanMats();if(!expo::carpet.name.empty())expo::carpetLoad();status=to_string(matL.size())+" image(s) dans le dossier Tapis";}
 else if(a=="tapisdir"){scanMats();error_code ec;ShellExecuteW(nullptr,L"open",(dir/"Tapis").wstring().c_str(),nullptr,nullptr,SW_SHOWNORMAL);}
 else if(a=="tr0"){auto l=textList();if(textPick<int(l.size()))expo::etiq::set(l[textPick],L"");saveTexts();}
 else if(a=="tr1"){{lock_guard<mutex> l(expo::etiq::m);expo::etiq::mine.clear();}expo::etiq::stamp++;saveTexts();}
 else if(a=="ride"){people::ride.now=true;people::ride.on=true;status="Un mécano se prépare à sortir";saveOpt();}
 else if(a=="lkc"){expo::replica::again=2;status="La copie se refait dès que ton pilote est debout à sa place";}
 else if(a=="gear"){gearReady=false;loadGear(true);}
 else if(a=="folder")ShellExecuteW(nullptr,L"open",(dir/L"Logos").c_str(),nullptr,nullptr,SW_SHOWNORMAL);
 else if(a=="lkb"&&gearReady){for(int j=0;j<3;j++)if(!baseLook(j))lockLook(j);saveLock();for(int j=0;j<3;j++)fillLocker(j);}
 else if(a=="lkr"&&gearReady){lockLook(lockSel);saveLock();fillLocker(lockSel);}
 else if(a=="lka"&&gearReady){for(int j=0;j<3;j++)lockLook(j);saveLock();for(int j=0;j<3;j++)fillLocker(j);}
 else if(a=="videos")ShellExecuteW(nullptr,L"open",tv::folder.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
 else if(a=="resync"){{lock_guard<mutex> l(tv::m);tv::scan();tv::info="";}tv::gen++;status=to_string(tv::list.size())+" vidéo(s) dans le dossier Videos";}
 else if(a=="sync"){scanLogos();status=to_string(files.size())+" image(s) dans le dossier Logos";}
 else if(a=="mood0"){expo::light=1;expo::warm=0;expo::shine=1;people::tempo=1;people::talk=expo::showBikes=expo::crewgl::showCrew=expo::crewgl::shadows=true;for(int k=0;k<2;k++){expo::signs[k].name="*";expo::signLoad(k);}saveOpt();}
 else if((a[0]=='c'||a[0]=='v')&&i>=0&&i<3){
  if(a[0]=='c'&&slots[i].pack=="*"){expo::replica::again=1;status="La réplique se refait dès que ta moto entière est à l'écran";publish();return;}
  int r=command(i,a[0]=='c'?1:2,[](int k,int code){lock_guard<recursive_mutex> l(mx);status=code==1?"Moto "+to_string(k+1)+" copiée":code==-3?"Enregistrement impossible":"Copie incomplète : recommence au menu principal";publish();});
  status=r==1?"Copie en cours…":r==0?"Copie effacée":r==-2?"Copie déjà en cours":"Impossible ici : va au menu principal";}
 else if(a[0]=='j'&&i>=0&&i<3&&listed){auto& x=slots[i];auto b=ofPack(x.pack);if(!b.empty()){x.bike=b[roll(int(b.size()))]->id;x.paint="";x.paints.clear();load(i);savePick();setBays();}}
 else if(gearReady&&people::crewCount){
  auto& p=people::crew[who];
  if(a=="go"){people::show(-1);p.skip=true;}
  else if(a=="tenue"){defaults(who);look();}
  else if(a=="rnd"){surprise(who);look();}
  else if(a=="rndp"){gearLook(p.look,false,usedNames(who));look();}
  else if(a=="all"){for(int j=0;j<people::crewCount;j++){auto& q=people::crew[j].look;if(j==who||q.rider!=p.look.rider)continue;if(q.rider)q=p.look;else{q.top=p.look.top;q.bottom=p.look.bottom;q.logo=p.look.logo;q.place=p.look.place;}dress(j);}saveCrew();}}
}
#ifdef CASSE
#define LENTG(x) expo::Lent lentg_(x)
#else
#define LENTG(x) (void)0
#endif
static void eventUI(int id,const char* e,void*){
 LENTG("menu");
 lock_guard<recursive_mutex> guard(mx);
 try{
  string t=field(e,"type"),a=field(e,"id");
  if(t=="open"||t=="page"){string g=field(e,"page");page=g=="equipe"?1:g=="garage"?2:g=="textes"?3:0;status="MXRP Garage 7.0";if(page!=1)people::show(-1);}
  else if(t=="close"){people::show(-1);return;}
  else if(t=="set"&&!a.empty())setValue(a,a[0]=='x'&&page==3?words(e,"value"):field(e,"value"));
  else if((t=="press"||t=="action")&&!a.empty())press(a);
  publish();
 }catch(...){status="Erreur de lecture";}
}
// Memoire illisible dans notre code : laisser une trace dans garage.log avant que le jeu ne se ferme
static LONG CALLBACK trace_(EXCEPTION_POINTERS* e){auto r=e->ExceptionRecord;auto c=r->ExceptionCode;if(c!=0xC0000005&&c!=0xC0000094&&c!=0xC00000FD&&c!=0xC0000374)return EXCEPTION_CONTINUE_SEARCH;static HMODULE me=nullptr;static size_t len=0;if(!me){GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCWSTR)&mx,&me);auto nt=(IMAGE_NT_HEADERS*)((char*)me+((IMAGE_DOS_HEADER*)me)->e_lfanew);len=nt->OptionalHeader.SizeOfImage;}
 size_t a=size_t((char*)r->ExceptionAddress-(char*)me);static int n=0;bool ours=a<len;auto sp=(size_t*)e->ContextRecord->Rsp;size_t st[12];int k=0;if(c!=0xC00000FD)for(int i=0;i<400&&k<12;i++){if(IsBadReadPtr(sp+i,8))break;size_t d=sp[i]-size_t(me);if(d>0x1000&&d<len)st[k++]=d;}if((!ours&&!k)||n++>3)return EXCEPTION_CONTINUE_SEARCH;
 char b[400];int z=snprintf(b,400,"plantage %lx a %zx%s, pile",(unsigned long)c,ours?a:size_t(r->ExceptionAddress),ours?"":" (hors du plugin)");for(int i=0;i<k&&z<380;i++)z+=snprintf(b+z,400-z," %zx",st[i]);z+=snprintf(b+z,400-z,"\r\n");HANDLE f=CreateFileW((dir/"garage.log").c_str(),FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_ALWAYS,0,nullptr);if(f!=INVALID_HANDLE_VALUE){DWORD w;WriteFile(f,b,DWORD(min(z,399)),&w,nullptr);CloseHandle(f);}return EXCEPTION_CONTINUE_SEARCH;}
#ifdef CASSE
#include "casse.h"
#endif
extern "C" {
__declspec(dllexport) char* GetModID(){static char id[]="mxbikes";return id;}
__declspec(dllexport) int GetModDataVersion(){return 8;}
__declspec(dllexport) int GetInterfaceVersion(){return 9;}
__declspec(dllexport) int Startup(char*){
 {HMODULE me=nullptr;GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,(LPCWSTR)&mx,&me);}
 try{
 char p[MAX_PATH];if(!MXBUI_DataDir("MXRP_Garage",p,sizeof p))return -1;dir=p;
 fs::create_directories(dir/"Logos");fs::create_directories(dir/"Tenues");gear::own=dir/"Tenues";scanLogos();loadPick();loadOpt();loadNames();loadTexts();scanMats();people::logos=dir/"Logos";tv::folder=dir/"Videos";tv::scan();tv::say=expo::note;tv::told=[]{lock_guard<recursive_mutex> k(mx);publish();};bikes::gameDir=fs::absolute(dir);{error_code ec;for(int i=0;i<4&&!fs::exists(bikes::gameDir/"rider.pkz",ec);i++)bikes::gameDir=bikes::gameDir.parent_path();}expo::reload=load;expo::learned=learnedBike;expo::calm=autoShot;expo::recrew=dressAll;expo::hd::open(dir/"decor.hd");expo::mood::open(dir/"ambiances.dat");people::noise=sfx::emit;people::motor=[](bool on,float x,float y,float z,float rpm){sfx::motor.x=x;sfx::motor.y=y;sfx::motor.z=z;sfx::motor.rpm=rpm;sfx::motor.on=on;};
#ifdef FILM
 people::more=[]()->bool{static vector<string> v;static bool rd=false;static size_t k=0;if(!rd){rd=true;ifstream f(dir/"essais.txt");string l;while(getline(f,l)){while(l.size()&&l.back()<=' ')l.pop_back();if(l.size())v.push_back(l);}}if(k>=v.size())return false;lock_guard<recursive_mutex> q(mx);slots[0].bike=v[k++];slots[0].paint="";slots[0].paints.clear();expo::note("essai "+slots[0].bike);load(0);return true;};
#endif
 people::chain=[](bool on,float x,float y,float z,float v){sfx::links.x=x;sfx::links.y=y;sfx::links.z=z;sfx::links.v=v;sfx::links.on=on;};sfx::say=expo::note;AddVectoredExceptionHandler(0,trace_);
#ifdef CASSE
 expo::after=casse;
#endif
 expo::install(dir);
 ui=MXBUI_Load();if(ui&&(h=ui->Register("mxrp_garage","MXRP Garage","6.0","MXRP_Garage"))>0){ui->SetCallback(h,eventUI,nullptr);ui->Publish(h,desc().c_str());}
 if(expo::installed){bikes::findMods();loadGear();listBikes();loadStand();audit();}
 }catch(...){return -1;}return 0;
}
__declspec(dllexport) void Shutdown(){if(ui&&h>0)ui->Unregister(h);h=0;expo::off=true;tv::dead=true;pc::dead=true;sfx::dead=true;jobs::wait(5000);}
__declspec(dllexport) int EventInit(void*,int){expo::riding=true;return 0;}
__declspec(dllexport) void EventDeinit(){expo::riding=false;}
}
