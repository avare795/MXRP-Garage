#pragma once
// Compression des textures en arriere-plan (DXT1 opaque, DXT5 sinon) avec toutes leurs reductions.
// Le pilote le faisait pendant que le jeu attendait : 100 ms par texture.
namespace dxt{using bikes::u8;
static inline int c565(const float* c){auto q=[](float v,int m){int x=int(v*m/255.f+.5f);return x<0?0:x>m?m:x;};return q(c[0],31)<<11|q(c[1],63)<<5|q(c[2],31);}
static inline void from565(int v,int* o){int r=v>>11&31,g=v>>5&63,b=v&31;o[0]=r<<3|r>>2;o[1]=g<<2|g>>4;o[2]=b<<3|b>>2;}
static uint32_t match(const u8 (*p)[4],int a,int b,int* err){int c[4][3];from565(a,c[0]);from565(b,c[1]);for(int j=0;j<3;j++){c[2][j]=(2*c[0][j]+c[1][j])/3;c[3][j]=(c[0][j]+2*c[1][j])/3;}
 int d[3]={c[1][0]-c[0][0],c[1][1]-c[0][1],c[1][2]-c[0][2]},dd=d[0]*d[0]+d[1]*d[1]+d[2]*d[2];static const int M[4]={0,2,3,1};uint32_t r=0;int e=0;for(int i=0;i<16;i++){int k=0;if(dd){int t=(p[i][0]-c[0][0])*d[0]+(p[i][1]-c[0][1])*d[1]+(p[i][2]-c[0][2])*d[2];int z=(t*6+dd)/(2*dd);if(t<0)z=0;k=M[z<0?0:z>3?3:z];}r|=uint32_t(k)<<(2*i);for(int j=0;j<3;j++){int q=p[i][j]-c[k][j];e+=q*q;}}*err=e;return r;}
static void color(const u8 (*p)[4],u8* o){float m[3]={};int lo[3]={255,255,255},hi[3]={};for(int i=0;i<16;i++)for(int j=0;j<3;j++){int v=p[i][j];m[j]+=v;lo[j]=min(lo[j],v);hi[j]=max(hi[j],v);}for(auto& v:m)v/=16;
 int a,b,e;uint32_t ix;if(lo[0]==hi[0]&&lo[1]==hi[1]&&lo[2]==hi[2]){a=b=c565(m);ix=0;}
 else{float c[6]={};for(int i=0;i<16;i++){float r=p[i][0]-m[0],g=p[i][1]-m[1],q=p[i][2]-m[2];c[0]+=r*r;c[1]+=r*g;c[2]+=r*q;c[3]+=g*g;c[4]+=g*q;c[5]+=q*q;}
  float v[3]={float(hi[0]-lo[0]),float(hi[1]-lo[1]),float(hi[2]-lo[2])};if(c[1]<0&&c[0]>=c[3])v[1]=-v[1];else if(c[1]<0)v[0]=-v[0];if((c[0]>=c[3]?c[2]:c[4])*((c[0]>=c[3]?v[0]:v[1])<0?-1:1)<0)v[2]=-v[2];
  for(int k=0;k<4;k++){float x=c[0]*v[0]+c[1]*v[1]+c[2]*v[2],y=c[1]*v[0]+c[3]*v[1]+c[4]*v[2],z=c[2]*v[0]+c[4]*v[1]+c[5]*v[2],n=max(fabsf(x),max(fabsf(y),fabsf(z)));if(n<1e-6f)break;v[0]=x/n;v[1]=y/n;v[2]=z/n;}
  float n2=v[0]*v[0]+v[1]*v[1]+v[2]*v[2],t0=1e9f,t1=-1e9f;for(int i=0;i<16;i++){float t=((p[i][0]-m[0])*v[0]+(p[i][1]-m[1])*v[1]+(p[i][2]-m[2])*v[2])/n2;t0=min(t0,t);t1=max(t1,t);}
  float A[3],B[3];for(int j=0;j<3;j++){A[j]=m[j]+v[j]*t1;B[j]=m[j]+v[j]*t0;}a=c565(A);b=c565(B);ix=match(p,a,b,&e);
  for(int k=0;k<2&&e>0&&a!=b;k++){ // moindres carres sur les poids trouves
   static const float W[4]={1,0,2/3.f,1/3.f};float aa=0,bb=0,ab=0,x[3]={},y[3]={};for(int i=0;i<16;i++){float w=W[ix>>(2*i)&3],u=1-w;aa+=w*w;bb+=u*u;ab+=w*u;for(int j=0;j<3;j++){x[j]+=w*p[i][j];y[j]+=u*p[i][j];}}
   float d=aa*bb-ab*ab;if(fabsf(d)<1e-4f)break;for(int j=0;j<3;j++){A[j]=(x[j]*bb-y[j]*ab)/d;B[j]=(y[j]*aa-x[j]*ab)/d;}int a2=c565(A),b2=c565(B),e2;uint32_t i2=match(p,a2,b2,&e2);if(e2>=e)break;a=a2;b=b2;e=e2;ix=i2;}}
 if(a<b){swap(a,b);ix^=0x55555555;}else if(a==b)ix=0;o[0]=u8(a);o[1]=u8(a>>8);o[2]=u8(b);o[3]=u8(b>>8);memcpy(o+4,&ix,4);}
static void alpha(const u8 (*p)[4],u8* o){int lo=255,hi=0;for(int i=0;i<16;i++){lo=min(lo,int(p[i][3]));hi=max(hi,int(p[i][3]));}o[0]=u8(hi);o[1]=u8(lo);uint64_t r=0;if(hi>lo)for(int i=0;i<16;i++){int z=((hi-p[i][3])*14+(hi-lo))/(2*(hi-lo));int k=z==0?0:z>=7?1:z+1;r|=uint64_t(k)<<(3*i);}for(int j=0;j<6;j++)o[2+j]=u8(r>>(8*j));}
static void pack(bikes::Tex& t){ // dans un fil d'arriere-plan
 if(t.full||t.px.empty()||!t.lv.empty()||t.w<1||t.h<1||t.px.size()<size_t(t.w)*t.h*4)return;bool op=true;for(size_t i=3,n=size_t(t.w)*t.h*4;i<n&&op;i+=4)op=t.px[i]==255;t.opaque=op;int w=t.w,h=t.h;vector<u8> cur;const u8* s=t.px.data();
 for(;;){int bw=(w+3)/4,bh=(h+3)/4,z=op?8:16;vector<u8> o(size_t(bw)*bh*z);for(int y=0;y<bh;y++)for(int x=0;x<bw;x++){u8 p[16][4];for(int j=0;j<4;j++)for(int i=0;i<4;i++)memcpy(p[j*4+i],s+(size_t(min(y*4+j,h-1))*w+min(x*4+i,w-1))*4,4);u8* q=&o[(size_t(y)*bw+x)*z];if(!op){alpha(p,q);q+=8;}color(p,q);}
  t.lv.push_back(move(o));if(w==1&&h==1)break;int W=max(1,w/2),H=max(1,h/2);vector<u8> n(size_t(W)*H*4);for(int y=0;y<H;y++)for(int x=0;x<W;x++){int x1=min(w-1,x*2+1),y1=min(h-1,y*2+1),x0=min(w-1,x*2),y0=min(h-1,y*2);for(int c=0;c<4;c++)n[(size_t(y)*W+x)*4+c]=u8((s[(size_t(y0)*w+x0)*4+c]+s[(size_t(y0)*w+x1)*4+c]+s[(size_t(y1)*w+x0)*4+c]+s[(size_t(y1)*w+x1)*4+c]+2)>>2);}
  cur.swap(n);s=cur.data();w=W;h=H;}
 vector<u8>().swap(t.px);}
template<class M>static void all(M& m){for(auto& t:m.tex)pack(t);}
}
