// Vestiaire : quand le joueur change une piece de son equipement au menu, son pilote passe devant le vestiaire.
// Le jeu dessine le pilote sans le nommer : son corps suit la vue du decor, ses accessoires bougent d'une image a l'autre, la moto non.
struct Seen{array<float,12> w{};int tex=0,looks=0,moved=0;unsigned long long last=0;};
struct Rack{bool on=false,want=true,look=false,body=false;map<pair<int,int>,Seen> items;map<int,int> nth;set<pair<int,int>> skins,known;vector<pair<int,int>> now;
 unsigned long long looks=0;double since=0,bodySince=0,bikeAt=-9,at=0,clock=0;float eye[3]={},pin[3]={},px=0,pz=0,lx=0,lz=0,sx=0,sz=0,d[2]={};bool has=false;float head[3]={0,-1,0};int fresh=0,lost=0;string why;map<pair<int,int>,array<double,2>> age;float menu[3]={};bool menuOk=false;};
static Rack rack;static const float SPOT[2]={.45f,1.68f};
static double seconds(){LARGE_INTEGER c,f;QueryPerformanceCounter(&c);QueryPerformanceFrequency(&f);return double(c.QuadPart)/f.QuadPart;}
static bool mine=false;static float keepM[16];
static bool dressDraw(int count){ // vrai : la matrice a ete decalee, a remettre apres le dessin
 auto& r=rack;if(!r.want||off||riding||busy||slot>=0||count<3||(!r.on&&!r.look)||!(armed||stage==4))return false;
 GLint pr=0;glGetIntegerv(0x8B8D,&pr);float a[16];glGetFloatv(GL_PROJECTION_MATRIX,a);if(!same(a,P))return false;glGetFloatv(GL_MODELVIEW_MATRIX,a);GLint fb=0;glGetIntegerv(0x8CA6,&fb);if(fb!=sceneFbo)return false;
 bool skin=same(a,M),move=skin;if(skin&&!pr)return false;int k=r.nth[count]++;
 if(skin){r.body|=count>=180;if(r.look){GLint t=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&t);r.now.push_back({count,t});}}
 else{array<float,12> w;for(int i=0;i<3;i++){for(int j=0;j<3;j++){w[i*3+j]=0;for(int q=0;q<3;q++)w[i*3+j]+=M[i*4+q]*a[j*4+q];}w[9+i]=0;for(int q=0;q<3;q++)w[9+i]+=M[i*4+q]*(a[12+q]-M[12+q]);}
  auto& s=r.items[{count,k}];if(r.look){GLint t=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&t);if(s.looks){float e=0;for(int i=0;i<12;i++)e=max(e,fabsf(w[i]-s.w[i]));if(e>2e-4f)s.moved++;}s.w=w;s.tex=t;s.looks++;s.last=r.looks;}
  move=s.moved>0||s.looks<3;if(s.moved>0&&w[10]>1.05f&&w[10]<2.3f&&fabsf(w[9])<8&&fabsf(w[11])<8&&w[10]>r.head[1]){copy(w.begin()+9,w.begin()+12,r.head);}}
 if(!move||!r.on||!r.has)return false;
 copy(a,a+16,keepM);for(int i=0;i<3;i++)a[12+i]+=M[i]*r.d[0]+M[8+i]*r.d[1];GLint mm;glGetIntegerv(GL_MATRIX_MODE,&mm);glMatrixMode(GL_MODELVIEW);glLoadMatrixf(a);glMatrixMode(mm);return mine=true;
}
static void dressBack(){GLint mm;glGetIntegerv(GL_MATRIX_MODE,&mm);glMatrixMode(GL_MODELVIEW);glLoadMatrixf(keepM);glMatrixMode(mm);mine=false;}
static void dressFrame(){ // fin d'image
 auto& r=rack;double t=seconds();float dt=float(min(.1,t-r.clock));r.clock=t;if(!r.want||riding||frames-lastSeen>2){r.on=false;r.look=false;r.nth.clear();r.now.clear();r.since=t;r.items.clear();r.known.clear();r.has=false;return;}
 float e[3];eyeAt(e);float j=hypotf(hypotf(e[0]-r.eye[0],e[1]-r.eye[1]),e[2]-r.eye[2]);copy(e,e+3,r.eye);
 if(!r.menuOk&&seen>120){copy(e,e+3,r.menu);r.menuOk=true;}
 if(j>.25f||(r.on&&hypotf(hypotf(e[0]-r.pin[0],e[1]-r.pin[1]),e[2]-r.pin[2])>.6f)){if(r.on)note("vestiaire : le pilote revient pres de sa moto");r.on=false;r.since=t;r.bodySince=t;r.known.clear();r.items.clear();r.age.clear();}
 if(r.head[1]>0){float x=r.head[0],z=r.head[2];if(!r.has||hypotf(x-r.px,z-r.pz)>1.2f){r.lx=r.sx=x;r.lz=r.sz=z;r.has=true;}r.px=x;r.pz=z;float a=min(1.f,dt/.2f),b=min(1.f,dt/5);r.lx+=(x-r.lx)*a;r.lz+=(z-r.lz)*a;r.sx+=(x-r.sx)*b;r.sz+=(z-r.sz)*b;r.d[0]=SPOT[0]+clamp((r.lx-r.sx)*.3f,-.3f,.3f)-r.lx;r.d[1]=SPOT[1]+clamp((r.lz-r.sz)*.3f,-.15f,.2f)-r.lz;r.d[0]=clamp(x+r.d[0],-.05f,.95f)-x;r.d[1]=clamp(z+r.d[1],1.35f,1.84f)-z;} // jamais plus pres : le banc commence a 2,58
 r.head[1]=-1;
 if(r.look){r.looks++;
  if(!r.body)r.bodySince=t;
  int gone=0,all=0;set<pair<int,int>> cur(r.now.begin(),r.now.end());for(auto i=r.items.begin();i!=r.items.end();){auto& s=i->second;if(s.looks>=3&&!s.moved&&i->first.first>=180){all++;gone+=s.last+1==r.looks?0:1;}else if(s.moved&&s.last+1==r.looks)cur.insert({i->first.first,s.tex});if(s.last+1==r.looks){auto q=r.age.emplace(make_pair(i->first.first,s.tex),array<double,2>{t,t}).first;q->second[1]=t;}if(r.looks-s.last>40)i=r.items.erase(i);else ++i;}
  if(all>8&&gone*2>all){r.bikeAt=t;r.items.clear();r.known.clear();if(r.on){r.on=false;note("vestiaire : autre moto, le pilote revient");}}
  for(auto& k:r.now){auto q=r.age.emplace(k,array<double,2>{t,t}).first;q->second[1]=t;}
  bool settled=t-r.since>1.8&&t-r.bodySince>.8&&t-r.bikeAt>2.5;int added=0,missing=0;for(auto& k:cur)added+=!r.known.count(k)&&t-r.age[k][0]<1.5;for(auto& k:r.known){auto q=r.age.find(k);missing+=!cur.count(k)&&q!=r.age.end()&&t-q->second[1]<3&&q->second[1]-q->second[0]>.5;} // une piece apparait juste quand une autre disparait
  bool menu=r.menuOk&&hypotf(hypotf(e[0]-r.menu[0],e[1]-r.menu[1]),e[2]-r.menu[2])<.10f;
  if(settled&&!r.known.empty()&&added&&missing&&!r.on&&!menu){r.on=true;copy(e,e+3,r.pin);note("vestiaire : changement d'equipement, "+to_string(added)+" nouvelles pieces, "+to_string(missing)+" retirees");}
  for(auto& k:cur)r.known.insert(k);if(settled&&r.on)r.known=cur;
 }
 r.nth.clear();r.now.clear();r.body=false;r.look=frames%5==0;
}
