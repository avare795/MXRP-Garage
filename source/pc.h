// Ecrans des ordinateurs : un tableur qui se remplit et un logiciel de telemetrie, dessines par le plugin.
namespace pc{
static const int W=640,H=420;static vector<unsigned char> img[2];static bool fresh[2]={};static mutex m;static bool started=false;static atomic<bool> dead{false};static atomic<unsigned long long> asked{0};
struct Can{HDC dc=nullptr;HBITMAP bm=nullptr;unsigned* px=nullptr;HFONT f[3]={};
 bool make(){BITMAPINFO b={};b.bmiHeader={sizeof(BITMAPINFOHEADER),W,-H,1,32,BI_RGB,0,0,0,0,0};dc=CreateCompatibleDC(nullptr);if(!dc)return false;bm=CreateDIBSection(dc,&b,DIB_RGB_COLORS,(void**)&px,nullptr,0);if(!bm)return false;SelectObject(dc,bm);SetBkMode(dc,TRANSPARENT);
  int z[3]={13,16,24};for(int i=0;i<3;i++)f[i]=CreateFontW(-z[i],0,0,0,i==2?700:i==1?600:400,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Segoe UI");return true;}
 void box(int x,int y,int w,int h,COLORREF c){RECT r={x,y,x+w,y+h};HBRUSH b=CreateSolidBrush(c);FillRect(dc,&r,b);DeleteObject(b);}
 void text(int x,int y,int w,const wstring& t,int s,COLORREF c,int al=DT_LEFT){RECT r={x,y,x+w,y+34};SelectObject(dc,f[s]);SetTextColor(dc,c);DrawTextW(dc,t.c_str(),int(t.size()),&r,al|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);}
 void line(const vector<POINT>& p,COLORREF c,int w){if(p.size()<2)return;HPEN n=CreatePen(PS_SOLID,w,c);auto o=SelectObject(dc,n);Polyline(dc,p.data(),int(p.size()));SelectObject(dc,o);DeleteObject(n);}
};
static wstring num(float v,int d){wchar_t b[32];swprintf(b,32,L"%.*f",d,v);for(auto& c:b)if(c==L'.')c=L',';return b;}
static void sheet(Can& c,int t){ // tableur : une cellule se remplit, puis la suivante
 static const wchar_t* job[]={L"Vidange moteur",L"Filtre à air",L"Kit chaîne",L"Plaquettes avant",L"Plaquettes arrière",L"Rayons roue AV",L"Rayons roue AR",L"Suspension AV",L"Suspension AR",L"Embrayage",L"Jeu aux soupapes",L"Pression pneus"};
 static const float hr[]={.5f,.3f,1.2f,.4f,.4f,.6f,.6f,1.5f,1.4f,1.8f,2.2f,.2f},eu[]={42.5f,12.9f,139,34.9f,32.5f,0,0,86,79.5f,168,24,0};
 c.box(0,0,W,H,RGB(250,251,252));c.box(0,0,W,30,RGB(24,112,70));c.text(12,6,400,L"MXRP Garage - Suivi atelier",1,RGB(255,255,255));c.box(0,30,W,26,RGB(240,242,244));c.text(12,34,520,L"Fichier   Accueil   Insertion   Formules   Données   Affichage",0,RGB(60,64,70));
 int step=t/7,k=t%7,cell=step%48,row=cell/4,col=cell%4;const int X[]={30,210,310,400,500,W},Y0=84,R=22;
 c.box(0,56,W,26,RGB(255,255,255));c.text(10,60,40,wstring(1,L"ABCD"[col])+to_wstring(row+2),0,RGB(40,44,50));c.text(60,60,400,col==3?L"=C"+to_wstring(row+2)+L"*55+D"+to_wstring(row+2):L"",0,RGB(40,44,50));
 c.box(0,Y0,W,R,RGB(226,230,234));for(int i=0;i<5;i++)c.text(X[i],Y0+3,X[i+1]-X[i],wstring(1,L"ABCDE"[i]),0,RGB(80,84,90),DT_CENTER);
 const wchar_t* hd[]={L"Opération",L"Heures",L"Pièces",L"Total",L"État"};c.box(30,Y0+R,W-30,R,RGB(33,37,43));for(int i=0;i<5;i++)c.text(X[i]+6,Y0+R+3,X[i+1]-X[i]-8,hd[i],0,RGB(255,255,255));
 float sum=0;for(int i=0;i<12;i++){int y=Y0+R*(i+2);if(i%2)c.box(30,y,W-30,R,RGB(243,246,249));c.box(0,y,30,R,RGB(226,230,234));c.text(0,y+3,30,to_wstring(i+2),0,RGB(80,84,90),DT_CENTER);
  auto put=[&](int j,wstring s,int al){int id=i*4+j;if(id>cell)return;if(id==cell)s=s.substr(0,size_t(ceil(s.size()*min(1.f,(k+1)/5.f))));c.text(X[j]+6,y+3,X[j+1]-X[j]-12,s,0,RGB(30,34,40),al);};
  put(0,job[i],DT_LEFT);put(1,num(hr[i],1),DT_RIGHT);put(2,num(eu[i],2)+L" €",DT_RIGHT);float tot=hr[i]*55+eu[i];put(3,num(tot,2)+L" €",DT_RIGHT);if(i*4+3<cell){sum+=tot;bool ok=(i*7+step/48)%4!=0;c.box(X[4]+8,y+4,84,R-8,ok?RGB(198,236,208):RGB(255,226,170));c.text(X[4]+8,y+3,84,ok?L"Fait":L"En cours",0,ok?RGB(20,100,50):RGB(140,84,0),DT_CENTER);}}
 for(int i=0;i<14;i++)c.box(0,Y0+R*(i+1),W,1,RGB(212,216,220));for(int i=1;i<5;i++)c.box(X[i],Y0,1,R*14,RGB(212,216,220));
 {int x=X[col],y=Y0+R*(row+2),w=X[col+1]-x;COLORREF g=RGB(24,130,80);c.box(x,y,w,2,g);c.box(x,y+R-2,w,2,g);c.box(x,y,2,R,g);c.box(x+w-2,y,2,R,g);}
 c.box(0,H-24,W,24,RGB(24,112,70));c.text(12,H-21,300,L"Moto 1   |   Moto 2   |   Moto 3",0,RGB(255,255,255));c.text(W-260,H-21,250,L"Total : "+num(sum,2)+L" €",0,RGB(255,255,255),DT_RIGHT);
}
static void tele(Can& c,int t){ // telemetrie : courbes qui defilent
 c.box(0,0,W,H,RGB(16,18,23));c.box(0,0,W,34,RGB(28,31,38));c.text(12,8,360,L"MXRP Telemetry",1,RGB(255,255,255));c.box(W-128,9,116,18,RGB(176,22,30));c.text(W-128,9,116,L"SESSION LIVE",0,RGB(255,255,255),DT_CENTER);
 auto wave=[](float x,int k){return .5f+.28f*sinf(x*(1.1f+k*.37f)+k*1.7f)+.16f*sinf(x*(2.9f+k*.6f)+k)+.06f*sinf(x*11+k*3);};
 const wchar_t* nm[]={L"Régime moteur",L"Débattement avant",L"Vitesse"};COLORREF cl[]={RGB(255,92,72),RGB(72,180,255),RGB(120,224,120)};float now=t*.16f;
 for(int k=0;k<3;k++){int y=46+k*98,h=88;c.box(12,y,440,h,RGB(24,27,33));for(int g=1;g<4;g++)c.box(12,y+h*g/4,440,1,RGB(40,44,52));for(int g=1;g<8;g++)c.box(12+440*g/8,y,1,h,RGB(34,38,45));vector<POINT> p;for(int i=0;i<=110;i++){float v=clamp(wave(now-(110-i)*.045f,k),0.f,1.f);p.push_back({12+i*4,LONG(y+h-6-v*(h-22))});}c.line(p,cl[k],2);c.text(20,y+4,200,nm[k],0,RGB(190,196,205));
  float v=clamp(wave(now,k),0.f,1.f);wstring s=k==0?to_wstring(int(3200+v*9800))+L" tr/min":k==1?to_wstring(int(v*300))+L" mm":to_wstring(int(12+v*78))+L" km/h";c.box(464,y,164,h,RGB(24,27,33));c.text(464,y+12,164,nm[k],0,RGB(150,156,166),DT_CENTER);c.text(464,y+36,164,s,2,cl[k],DT_CENTER);}
 c.box(12,342,616,66,RGB(24,27,33));int lap=t/4;c.text(24,350,300,L"Tour "+to_wstring(1+lap/420%12),1,RGB(255,255,255));int cs=(lap*25)%10500;wchar_t b[40];swprintf(b,40,L"%d:%02d,%d",cs/6000,cs/100%60,cs%100/10);c.text(24,374,200,b,2,RGB(255,210,80));c.box(230,372,380,12,RGB(44,48,56));c.box(230,372,int(380*(cs/10500.f)),12,RGB(176,22,30));c.text(230,350,380,L"S1  31,4      S2  38,9      S3  34,2",0,RGB(190,196,205));
}
static void run(){Can a,b;if(!a.make()||!b.make())return;int t=0;while(!dead){if(GetTickCount64()-asked>1500){Sleep(200);continue;}sheet(a,t);tele(b,t);GdiFlush();{lock_guard<mutex> l(m);for(int i=0;i<2;i++){img[i].resize(size_t(W)*H*4);memcpy(img[i].data(),(i?b:a).px,img[i].size());fresh[i]=true;}}t++;Sleep(160);}}
static void need(){asked=GetTickCount64();if(!started){started=true;jobs::Worker(run).detach();}}
}
