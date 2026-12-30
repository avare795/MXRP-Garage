// Ecrans du garage : lit en boucle les videos du dossier Videos (Media Foundation).
#include <initguid.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
namespace tv{
static string pick="*";                    // "*" toutes a la suite, "" eteint, sinon un fichier
static vector<string> list;static fs::path folder;static atomic<bool> dead{false};static bool failed=false;static string info;
static mutex m;static vector<unsigned char> img;static int W=0,H=0;static bool fresh=false;static atomic<unsigned long long> asked{0};static atomic<int> gen{0};static bool started=false;
static void (*say)(const string&)=nullptr;static void (*told)()=nullptr;
static void scan(){
 list.clear();error_code ec;fs::create_directories(folder,ec);
 for(auto& p:fs::directory_iterator(folder,ec)){auto e=bikes::low(bikes::utf(p.path().extension()));if(p.is_regular_file(ec))for(const char* k:{".mp4",".m4v",".mov",".wmv",".avi",".mkv",".webm",".mpg",".mpeg"})if(e==k)list.push_back(bikes::utf(p.path().filename()));}
 sort(list.begin(),list.end());if(list.size()>60)list.resize(60);}
struct MF{HRESULT(WINAPI*start)(ULONG,DWORD)=nullptr;HRESULT(WINAPI*attr)(IMFAttributes**,UINT32)=nullptr;HRESULT(WINAPI*type)(IMFMediaType**)=nullptr;HRESULT(WINAPI*open)(LPCWSTR,IMFAttributes*,IMFSourceReader**)=nullptr;
 bool load(){auto a=LoadLibraryW(L"mfplat.dll"),b=LoadLibraryW(L"mfreadwrite.dll");if(!a||!b)return false;*(void**)&start=(void*)GetProcAddress(a,"MFStartup");*(void**)&attr=(void*)GetProcAddress(a,"MFCreateAttributes");*(void**)&type=(void*)GetProcAddress(a,"MFCreateMediaType");*(void**)&open=(void*)GetProcAddress(b,"MFCreateSourceReaderFromURL");return start&&attr&&type&&open&&SUCCEEDED(start(MF_VERSION,MFSTARTUP_LITE));}};
static atomic<int> tape{0}; // numero de la lecture en cours : le son s'arrete avec elle
static void sound(MF mf,fs::path f,int id){
 CoInitializeEx(nullptr,COINIT_MULTITHREADED);IMFSourceReader* r=nullptr;IMFMediaType *t=nullptr,*c=nullptr;const DWORD A=DWORD(MF_SOURCE_READER_FIRST_AUDIO_STREAM);UINT32 sr=0,ch=0;
 if(SUCCEEDED(mf.open(f.c_str(),nullptr,&r))&&SUCCEEDED(r->SetStreamSelection(DWORD(MF_SOURCE_READER_ALL_STREAMS),FALSE))&&SUCCEEDED(r->SetStreamSelection(A,TRUE))&&SUCCEEDED(mf.type(&t))&&SUCCEEDED(t->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Audio))&&SUCCEEDED(t->SetGUID(MF_MT_SUBTYPE,MFAudioFormat_Float))&&SUCCEEDED(r->SetCurrentMediaType(A,nullptr,t))&&SUCCEEDED(r->GetCurrentMediaType(A,&c))&&SUCCEEDED(c->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,&sr))&&SUCCEEDED(c->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS,&ch))&&sr>=8000&&sr<=192000&&ch>=1&&ch<=8){
  sfx::clearTape();sfx::tapeRate=int(sr);if(say&&id==1)say("tele : son "+to_string(sr)+" Hz, "+to_string(ch)+" voies");
  while(!dead&&tape==id){if(sfx::tapeSize()>sr/3){Sleep(20);continue;}DWORD fl=0;LONGLONG ts=0;IMFSample* s=nullptr;if(FAILED(r->ReadSample(A,0,nullptr,&fl,&ts,&s)))break;if(fl&(MF_SOURCE_READERF_ENDOFSTREAM|MF_SOURCE_READERF_ERROR|MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED)){if(s)s->Release();break;}
   if(!s)continue;IMFMediaBuffer* q=nullptr;BYTE* p=nullptr;DWORD n=0;if(SUCCEEDED(s->ConvertToContiguousBuffer(&q))&&SUCCEEDED(q->Lock(&p,nullptr,&n))){sfx::pushTape((const float*)p,n/4/ch,int(ch));q->Unlock();}if(q)q->Release();s->Release();}}
 else if(say&&id==1)say("tele : video sans son");
 if(c)c->Release();if(t)t->Release();if(r)r->Release();if(tape==id)return;}
static bool watched(){return GetTickCount64()-asked<1200;}
static bool play(MF& mf,const fs::path& f,int g){ // faux si le fichier ne se lit pas
 IMFAttributes* a=nullptr;IMFSourceReader* r=nullptr;IMFMediaType* t=nullptr;bool ok=false;int w=0,h=0,cw=0,ch=0;LONG stride=0;const DWORD V=DWORD(MF_SOURCE_READER_FIRST_VIDEO_STREAM);
 auto size=[&]{IMFMediaType* c=nullptr;if(FAILED(r->GetCurrentMediaType(V,&c)))return false;UINT64 s=0;c->GetUINT64(MF_MT_FRAME_SIZE,&s);w=int(s>>32);h=int(s&0xffffffff);UINT32 st=0;stride=SUCCEEDED(c->GetUINT32(MF_MT_DEFAULT_STRIDE,&st))?LONG(INT32(st)):w*4;MFVideoArea ar={};UINT32 nb=0;cw=w;ch=h;if((SUCCEEDED(c->GetBlob(MF_MT_MINIMUM_DISPLAY_APERTURE,(UINT8*)&ar,sizeof ar,&nb))||SUCCEEDED(c->GetBlob(MF_MT_GEOMETRIC_APERTURE,(UINT8*)&ar,sizeof ar,&nb)))&&nb==sizeof ar&&!ar.OffsetX.value&&!ar.OffsetY.value&&ar.Area.cx>w*.8&&ar.Area.cy>h*.8&&ar.Area.cx<=w&&ar.Area.cy<=h){cw=ar.Area.cx;ch=ar.Area.cy;}
  if(cw==w){IMFMediaType* n=nullptr;if(SUCCEEDED(r->GetNativeMediaType(V,0,&n))){UINT64 z=0;nb=0;ar={};if(SUCCEEDED(n->GetBlob(MF_MT_MINIMUM_DISPLAY_APERTURE,(UINT8*)&ar,sizeof ar,&nb))&&nb==sizeof ar&&!ar.OffsetX.value&&ar.Area.cx>w*.8&&ar.Area.cx<=w&&ar.Area.cy>h*.8&&ar.Area.cy<=h){cw=ar.Area.cx;ch=ar.Area.cy;}else if(SUCCEEDED(n->GetUINT64(MF_MT_FRAME_SIZE,&z))){int a=int(z>>32),b=int(z&0xffffffff);if(a>w*.8&&a<=w&&b>h*.8&&b<=h){cw=a;ch=b;}}n->Release();}}
  c->Release();return w>0&&h>0&&w<=4096&&h<=2304;};
 if(SUCCEEDED(mf.attr(&a,1))&&SUCCEEDED(a->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING,TRUE))&&SUCCEEDED(mf.open(f.c_str(),a,&r))&&SUCCEEDED(r->SetStreamSelection(DWORD(MF_SOURCE_READER_ALL_STREAMS),FALSE))&&SUCCEEDED(r->SetStreamSelection(V,TRUE))&&SUCCEEDED(mf.type(&t))&&SUCCEEDED(t->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Video))&&SUCCEEDED(t->SetGUID(MF_MT_SUBTYPE,MFVideoFormat_RGB32))&&SUCCEEDED(r->SetCurrentMediaType(V,nullptr,t))&&size()){
  int id=++tape;{MF k=mf;fs::path z=f;jobs::Worker([k,z,id]{sound(k,z,id);}).detach();}
  bool said=false;LONGLONG base=-1;double t0=0;LARGE_INTEGER fr;QueryPerformanceFrequency(&fr);auto now=[&]{LARGE_INTEGER c;QueryPerformanceCounter(&c);return double(c.QuadPart)/fr.QuadPart;};vector<unsigned char> b;
  while(!dead&&gen==g){
   if(!watched()){Sleep(120);base=-1;continue;}
   DWORD fl=0;LONGLONG ts=0;IMFSample* s=nullptr;if(FAILED(r->ReadSample(V,0,nullptr,&fl,&ts,&s)))break;
   if(fl&MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED)if(!size()){if(s)s->Release();break;}
   if(fl&(MF_SOURCE_READERF_ENDOFSTREAM|MF_SOURCE_READERF_ERROR)){if(s)s->Release();break;}
   if(!s)continue;IMFMediaBuffer* q=nullptr;BYTE* p=nullptr;DWORD n=0;
   if(SUCCEEDED(s->ConvertToContiguousBuffer(&q))&&SUCCEEDED(q->Lock(&p,nullptr,&n))){size_t L=size_t(abs(stride));
    if(L>=size_t(w)*4&&size_t(n)>=L*h){int k=w>1400?2:1,ow=cw/k,oh=ch/k;if(cw==w&&w%16==0&&!said){ // bourrage vert du decodeur, quand il n'annonce pas la vraie largeur
      int x=w;while(x>w-16){int bad=0;for(int y=0;y<16;y++){auto q=p+L*size_t(y*(h-1)/15)+(x-1)*4;bad+=q[0]<12&&q[2]<12&&q[1]>60;}if(bad<14)break;x--;}cw=x;ow=cw/k;}
     said=true;b.resize(size_t(ow)*oh*4);for(int y=0;y<oh;y++){auto src=p+L*(stride<0?h-1-y*k:y*k);auto dst=&b[size_t(y)*ow*4];if(k==1)memcpy(dst,src,size_t(ow)*4);else for(int x=0;x<ow;x++)memcpy(dst+x*4,src+x*8,4);}
     double at=ts/1e7;if(base<0||fabs(now()-t0-(at-base/1e7))>1.5){base=ts;t0=now();}double w8=(at-base/1e7)-(now()-t0);if(w8>0&&w8<1)Sleep(DWORD(w8*1000));
     {lock_guard<mutex> l(m);img.swap(b);W=ow;H=oh;fresh=true;}ok=true;}
    q->Unlock();}
   if(q)q->Release();s->Release();}}
 ++tape;sfx::clearTape();if(t)t->Release();if(r)r->Release();if(a)a->Release();return ok;
}
static void run(){
 CoInitializeEx(nullptr,COINIT_MULTITHREADED);MF mf;if(!mf.load()){failed=true;info="lecture vidéo absente de ce Windows";if(say)say("tele : Media Foundation absent");return;}
 size_t k=0;int bad=0;string last;while(!dead){vector<string> l;string p;int g;{lock_guard<mutex> x(m);l=list;p=pick;g=gen;}
  if(p.empty()||l.empty()||!watched()){Sleep(200);continue;}string f=p;if(p=="*"||find(l.begin(),l.end(),p)==l.end())f=l[k++%l.size()];
  bool ok=play(mf,folder/fs::u8path(f),g);if(f!=last){last=f;if(say)say("tele : "+f+(ok?" lue, "+to_string(W)+"x"+to_string(H):" illisible"));info=ok?"":f+" ne se lit pas : mets un .mp4";if(told)told();}
  if(ok)bad=0;else if(++bad>=int(l.size())){for(int i=0;i<50&&gen==g&&!dead;i++)Sleep(200);bad=0;}}
}
static void need(){asked=GetTickCount64();if(!started&&!pick.empty()&&!list.empty()){started=true;jobs::Worker(run).detach();}}
}
