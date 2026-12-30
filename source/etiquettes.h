// Tous les textes ecrits dans le garage : anglais de base, francais en option, chacun modifiable.
}extern "C" const unsigned char _binary_f_bc_ttf_start[],_binary_f_bc_ttf_end[],_binary_f_ka_ttf_start[],_binary_f_ka_ttf_end[],_binary_f_pm_ttf_start[],_binary_f_pm_ttf_end[];namespace expo{
namespace etiq{
#include "etiq.inc"
static int lang=0;static map<string,wstring> mine;static mutex m;static atomic<int> stamp{1};
static const int N=NE+NW;static const char* FACE[3]={"Barlow Condensed","Kalam","Permanent Marker"};
static string key(int i){return i<NE?string(E[i].id):"w"+to_string(i-NE);}
static wstring base(int i){return i<NE?(lang?E[i].fr:E[i].en):(lang?W_[i-NE].fr:W_[i-NE].en);}
static wstring text(int i){lock_guard<mutex> l(m);auto a=mine.find(key(i));return a!=mine.end()?a->second:base(i);}
static void set(int i,const wstring& t){lock_guard<mutex> l(m);if(t.empty()||t==base(i))mine.erase(key(i));else mine[key(i)]=t;stamp++;}
static void fonts(){static bool d=false;if(d)return;d=true;DWORD n=0;const unsigned char* a[3][2]={{_binary_f_bc_ttf_start,_binary_f_bc_ttf_end},{_binary_f_ka_ttf_start,_binary_f_ka_ttf_end},{_binary_f_pm_ttf_start,_binary_f_pm_ttf_end}};for(auto& f:a)AddFontMemResourceEx((void*)f[0],DWORD(f[1]-f[0]),nullptr,&n);}
struct Page{int w=0,h=0;vector<unsigned char> px;}; // BGRA : encre + couverture
struct Pen{HDC dc=nullptr;HBITMAP bm=nullptr;HGDIOBJ ob=nullptr;unsigned* px=nullptr;int W,H;
 Pen(int w,int h):W(w),H(h){fonts();BITMAPINFO b={};b.bmiHeader={sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB,0,0,0,0,0};dc=CreateCompatibleDC(nullptr);if(dc)bm=CreateDIBSection(dc,&b,DIB_RGB_COLORS,(void**)&px,nullptr,0);if(bm){ob=SelectObject(dc,bm);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(255,255,255));SetTextAlign(dc,TA_LEFT|TA_BASELINE);}}
 ~Pen(){if(bm){SelectObject(dc,ob);DeleteObject(bm);}if(dc)DeleteDC(dc);}
 HFONT font(int f,int z,float rot){wchar_t n[40];MultiByteToWideChar(CP_UTF8,0,FACE[f],-1,n,40);return CreateFontW(-z,0,int(rot*10),int(rot*10),f==2?400:700,0,0,0,DEFAULT_CHARSET,OUT_TT_PRECIS,0,ANTIALIASED_QUALITY,0,n);}
 // ecrit t dans une boite w x h ; al : l gauche, c centre, r droite, m centre sur plusieurs lignes
 void write(const wstring& t,int f,float x,float y,float w,float h,char al,float rot){if(!bm||t.empty())return;vector<wstring> L;{size_t a=0;for(;;){auto b=t.find(L'\n',a);L.push_back(t.substr(a,b==wstring::npos?b:b-a));if(b==wstring::npos)break;a=b+1;}}
  int z=int(h*1.28f);float wide=0;TEXTMETRICW tm={};for(;z>7;z-=max(1,z/16)){HFONT q=font(f,z,0);auto o=SelectObject(dc,q);wide=0;for(auto& l:L){SIZE s={};GetTextExtentPoint32W(dc,l.c_str(),int(l.size()),&s);wide=max(wide,float(s.cx));}GetTextMetricsW(dc,&tm);SelectObject(dc,o);DeleteObject(q);if(wide<=w)break;}
  HFONT q=font(f,z,rot);auto o=SelectObject(dc,q);float a=rot*.0174533f,c=cosf(a),s=sinf(a),lh=z*1.02f,cap=z*(f==1?.60f:.70f);
  for(size_t i=0;i<L.size();i++){SIZE e={};{HFONT g=font(f,z,0);SelectObject(dc,g);GetTextExtentPoint32W(dc,L[i].c_str(),int(L[i].size()),&e);SelectObject(dc,q);DeleteObject(g);}float dx=al=='l'?0:al=='r'?-float(e.cx):-e.cx*.5f,dy=cap*.5f+(float(i)-(L.size()-1)*.5f)*lh;TextOutW(dc,int(lroundf(x+dx*c+dy*s)),int(lroundf(y-dx*s+dy*c)),L[i].c_str(),int(L[i].size()));}
  SelectObject(dc,o);DeleteObject(q);GdiFlush();}
 void take(Page& p,int x0,int y0,int w,int h,int ink){for(int y=max(0,y0);y<min(H,y0+h);y++)for(int x=max(0,x0);x<min(W,x0+w);x++){unsigned v=px[size_t(y)*W+x];if(!v)continue;auto d=&p.px[(size_t(y)*W+x)*4];unsigned a=max(max(v&255,v>>8&255),v>>16&255);d[0]=ink>>16&255;d[1]=ink>>8&255;d[2]=ink&255;d[3]=(unsigned char)a;}}
};
static const int CW=512,CH_=112,COLS=4,AW=2048,AH=((NE+COLS-1)/COLS)*CH_;static const float SC[3]={1.5f,1.5f,.7060f};
static void fill(Page& p,int w,int h,int ink){p.w=w;p.h=h;p.px.assign(size_t(w)*h*4,0);for(size_t i=0;i<size_t(w)*h;i++){p.px[i*4]=ink>>16&255;p.px[i*4+1]=ink>>8&255;p.px[i*4+2]=ink&255;}}
static void make(Page* o){ // 0 bandes et plaques, 1 a 3 feuilles et planning
 {fill(o[0],AW,AH,0x181212);Pen q(AW,AH);for(int i=0;i<NE;i++){int x=(i%COLS)*CW,y=(i/COLS)*CH_;for(int b=0;b<CH_;b++){auto d=&o[0].px[(size_t(y+b)*AW+x)*4];for(int a=0;a<CW;a++){d[a*4]=E[i].ink>>16&255;d[a*4+1]=E[i].ink>>8&255;d[a*4+2]=E[i].ink&255;}}
   wstring t=text(i);for(auto& c:t)c=towupper(c);float rot=E[i].sheet?0:(i*37%7-3)*.35f;q.write(t,E[i].sheet?0:2,x+CW/2.f,y+CH_/2.f,CW-30.f,E[i].sheet?80.f:70.f,'c',rot);q.take(o[0],x,y,CW,CH_,E[i].ink);}}
 for(int z=0;z<3;z++){int w=int(Z[z].W*SC[z]),h=int(Z[z].H*SC[z]);fill(o[z+1],w,h,0x181212);Pen q(w,h);if(!q.bm)continue;for(int i=0;i<NW;i++){auto& e=W_[i];if(e.zone!=z)continue;memset(q.px,0,size_t(w)*h*4);q.write(text(NE+i),e.font,e.x*SC[z],e.y*SC[z],e.w*SC[z],e.h*SC[z],e.al,e.rot);
    float hw=e.rot>45?e.h*2:e.w,hh=e.rot>45?e.w:e.al=='m'?e.h*5:e.h*2.4f;float ex=e.al=='l'?e.x+e.w/2:e.al=='r'?e.x-e.w/2:e.x;if(e.al=='m')hw*=1.3f;q.take(o[z+1],int((ex-hw/2-20)*SC[z]),int((e.y-hh/2-10)*SC[z]),int((hw+40)*SC[z]),int((hh+20)*SC[z]),e.ink);}}
}
static GLuint tex[4]={};static int done=0;static shared_ptr<array<Page,4>> ready;static int readyAt=0;static atomic<bool> at_work{false};static int up=4;static shared_ptr<array<Page,4>> cur;
static void lost(){for(auto& t:tex)t=0;done=0;up=4;}
static void send(int i,const Page& p){auto mip=proc<void(APIENTRY*)(GLenum)>("glGenerateMipmap");int w=0,h=0;if(tex[i]){glDeleteTextures(1,&tex[i]);tex[i]=0;}stream(tex[i],w,h,p.w,p.h,p.px.data());glBindTexture(GL_TEXTURE_2D,tex[i]);if(mip){mip(GL_TEXTURE_2D);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameterf(GL_TEXTURE_2D,0x84FE,16);glTexParameterf(GL_TEXTURE_2D,0x8501,-.5f);}}
static void draw(float k){
 int now=stamp;if(done!=now&&!at_work.exchange(true))jobs::Worker([now]{auto p=make_shared<array<Page,4>>();make(p->data());{lock_guard<mutex> l(m);ready=p;readyAt=now;}at_work=false;}).detach();
 {lock_guard<mutex> l(m);if(ready){cur=ready;ready=nullptr;done=readyAt;up=0;}}if(up<4&&cur){send(up,(*cur)[up]);if(++up==4)cur=nullptr;}
 glEnable(GL_BLEND);glDepthMask(0);auto q=[&](const float* c,const float* r,const float* u,float w,float h,float u0,float v0,float u1,float v1){auto v=[&](float a,float b,float s,float t){glTexCoord2f(s,t);glVertex3f(c[0]+r[0]*a*w/2+u[0]*b*h/2,c[1]+r[1]*a*w/2+u[1]*b*h/2,c[2]+r[2]*a*w/2+u[2]*b*h/2);};v(-1,-1,u0,v1);v(1,-1,u1,v1);v(1,1,u1,v0);v(-1,1,u0,v0);};
 glColor4f(.62f*k,.62f*k,.62f*k,1);if(tex[0]){glBindTexture(GL_TEXTURE_2D,tex[0]);glBegin(GL_QUADS);for(int i=0;i<NE;i++){float x=float(i%COLS)/COLS,y=float((i/COLS)*CH_)/AH;float w=E[i].w,h=E[i].w*CH_/CW;if(h>E[i].h*1.25f){h=E[i].h*1.25f;w=h*CW/CH_;}q(E[i].c,E[i].r,E[i].u,w,h,x+.5f/AW,y+.5f/AH,x+1.f/COLS-.5f/AW,y+float(CH_)/AH-.5f/AH);}glEnd();}
 for(int z=0;z<3;z++)if(tex[z+1]){glBindTexture(GL_TEXTURE_2D,tex[z+1]);glBegin(GL_QUADS);q(Z[z].c,Z[z].r,Z[z].u,Z[z].w,Z[z].h,0,0,1,1);glEnd();}
 glDepthMask(1);glDisable(GL_BLEND);glColor4f(1,1,1,1);
}
}
