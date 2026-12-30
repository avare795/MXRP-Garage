// Plaques de noms des casiers et du vestiaire, choisies dans les reglages
namespace plates{
static const int W=560,H=150,N=7;static wstring name[N]={L"HUGO",L"AVARE 795",L"KENJI",L"MARC",L"MALIK",L"KARIM",L"ENZO"};static atomic<int> stamp{1};static mutex m;static GLuint tex[N]={};static int done[N]={};
static void lost(){for(int i=0;i<N;i++){tex[i]=0;done[i]=0;}}
static bool paint(int i,vector<unsigned char>& o){
 wstring s;{lock_guard<mutex> l(m);s=name[i];}for(auto& c:s)c=towupper(c);BITMAPINFO b={};b.bmiHeader={sizeof(BITMAPINFOHEADER),W,-H,1,32,BI_RGB,0,0,0,0,0};unsigned* px=nullptr;HDC dc=CreateCompatibleDC(nullptr);if(!dc)return false;HBITMAP bm=CreateDIBSection(dc,&b,DIB_RGB_COLORS,(void**)&px,nullptr,0);if(!bm){DeleteDC(dc);return false;}auto ob=SelectObject(dc,bm);
 auto box=[&](int x,int y,int w,int h,COLORREF c){RECT r={x,y,x+w,y+h};HBRUSH q=CreateSolidBrush(c);FillRect(dc,&r,q);DeleteObject(q);};box(0,0,W,H,RGB(96,100,108));box(5,5,W-10,H-10,RGB(20,22,26));box(0,0,27,H,RGB(176,20,28));SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(238,240,244));
 for(int z=112;z>20;z-=4){HFONT f=CreateFontW(-z,0,0,0,600,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Bahnschrift SemiBold Condensed");auto of=SelectObject(dc,f);SIZE q={};GetTextExtentPoint32W(dc,s.c_str(),int(s.size()),&q);bool ok=q.cx<=W-80;if(ok){RECT r={34,0,W-8,H};DrawTextW(dc,s.c_str(),int(s.size()),&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);}SelectObject(dc,of);DeleteObject(f);if(ok)break;}
 GdiFlush();o.assign((unsigned char*)px,(unsigned char*)px+W*H*4);SelectObject(dc,ob);DeleteObject(bm);DeleteDC(dc);return true;}
static void draw(float k){
 static int sw[N]={},sh[N]={};int now=stamp;for(int i=0;i<N;i++)if(done[i]!=now){vector<unsigned char> o;if(!tex[i])sw[i]=sh[i]=0;if(paint(i,o))stream(tex[i],sw[i],sh[i],W,H,o.data());done[i]=now;break;} // une par image
 glDisable(GL_BLEND);glColor4f(.50f*k,.50f*k,.50f*k,1);const float cx[3]={-.415f,.361f,1.136f};
 for(int i=0;i<N;i++){if(!tex[i])continue;glBindTexture(GL_TEXTURE_2D,tex[i]);float w=i<3?.256f:.241f,h=w*H/W;glBegin(GL_QUADS);auto v=[&](float u,float t){glTexCoord2f(u,t);if(i<3)glVertex3f(cx[i]+(u-.5f)*w,2.10f+(.5f-t)*h,2.6345f);else glVertex3f(4.4645f,1.55f+(.5f-t)*h,.25f+(i-3)*.38f-(u-.5f)*w);};v(0,1);v(1,1);v(1,0);v(0,0);glEnd();}
 glColor4f(1,1,1,1);}
}
