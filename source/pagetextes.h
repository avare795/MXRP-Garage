// Page Textes : langue, noms des casiers, toutes les etiquettes du garage
static int textZone=0,textPick=0;
static wstring wide_(const string& w){int z=MultiByteToWideChar(CP_UTF8,0,w.c_str(),int(w.size()),nullptr,0);wstring t(size_t(z),0);MultiByteToWideChar(CP_UTF8,0,w.c_str(),int(w.size()),&t[0],z);return t;}
static vector<int> textList(){namespace E=expo::etiq;vector<int> r;for(int i=0;i<E::N;i++){int z;if(i<E::NE){char c=E::E[i].id[0];z=c=='b'||c=='z'?0:1;}else z=E::W_[i-E::NE].zone==2?2:3;if(z==textZone)r.push_back(i);}return r;}
static void saveTexts(){ofstream o(dir/"textes.txt",ios::binary);lock_guard<mutex> l(expo::etiq::m);for(auto& a:expo::etiq::mine){wstring t=a.second;for(auto& c:t)if(c==L'\n')c=L'|';o<<a.first<<"="<<narrow(t)<<"\n";}}
static void loadTexts(){auto m=readKeys("textes.txt");lock_guard<mutex> l(expo::etiq::m);expo::etiq::mine.clear();for(auto& a:m){string s=a.second;while(!s.empty()&&s.back()=='\r')s.pop_back();wstring t=wide_(s);for(auto& c:t)if(c==L'|')c=L'\n';if(!t.empty())expo::etiq::mine[a.first]=t;}expo::etiq::stamp++;}
static string textPage(){
 Items u;u.head("Langue");u.list("lg","Langue",expo::etiq::lang,{"English","Français"});
 u.head("Noms sur les casiers");static const char* lab[]={"Vestiaire de gauche","Vestiaire du milieu","Vestiaire de droite","Casier 1 (près du bureau)","Casier 2","Casier 3","Casier 4 (près de l'armoire)"};
 auto field_=[&](const string& id,const string& l,const string& v,int n){u.raw("{\"type\":\"text\",\"id\":\""+id+"\",\"label\":\""+esc(l)+"\",\"value\":\""+esc(v)+"\",\"maxlen\":"+to_string(n)+"}");};
 {lock_guard<mutex> l(expo::plates::m);for(int i=0;i<7;i++)field_("x"+to_string(i),lab[i],narrow(expo::plates::name[i]),24);}
 u.head("Textes du garage");u.list("tz","Où",textZone,{"Étagère et rayons","Cartons, bidons et mallettes","Planning de la semaine","Feuilles sur l'armoire"});
 auto l=textList();vector<string> o;auto flat=[](wstring t){for(auto& c:t)if(c==L'\n')c=L' ';return narrow(t);};for(int k:l)o.push_back(flat(expo::etiq::text(k)));if(l.empty())return u.s;textPick=min(textPick,int(l.size())-1);
 u.list("tq","Texte à modifier",textPick,o);field_("xt","Nouveau texte",o[size_t(textPick)],40);u.button("tr0","Remettre ce texte de départ");u.button("tr1","Remettre tous les textes de départ","Remettre tous les textes de départ ?");return u.s;
}
