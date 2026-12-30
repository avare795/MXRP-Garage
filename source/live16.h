#include <GL/gl.h>
#pragma comment(lib,"opengl32.lib")
static int refresh(){
 ofstream log(dir/"actualisation.txt");
 if(!wglGetCurrentContext()){log<<"Pas de contexte";return -1;}
 auto mip=(void(APIENTRY*)(GLenum))wglGetProcAddress("glGenerateMipmap");
 if(!mip)return -1;
 GLint old=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&old);
 GLint buf=0;for(auto id:{0x88ED,0x88EF}){glGetIntegerv(id,&buf);if(buf){log<<"PBO";return -1;}}
 ifstream in(dir/"live.bin",ios::binary);
 struct Entry{int w,h;streampos p;GLuint tex=0;};Entry list[16]={};
 for(auto& e:list){
 in.read((char*)&e.w,4);in.read((char*)&e.h,4);
 if(!in||e.w<32||e.h<32||e.w>2048||e.h>1024)return -1;
 e.p=in.tellg();in.seekg(e.w*e.h*4,ios::cur);
 }
 vector<unsigned char> data(2048*1024*4); vector<unsigned char> before(data.size());
 
 for(auto i:{GL_PACK_ROW_LENGTH,GL_PACK_SKIP_ROWS,GL_PACK_SKIP_PIXELS,GL_UNPACK_ROW_LENGTH,GL_UNPACK_SKIP_ROWS,GL_UNPACK_SKIP_PIXELS}){GLint a=0;glGetIntegerv(i,&a);if(a)return -1;}
 int count=0,seen=0;
 for(unsigned id=1;id<=65535 && count<16;id++){
 if(!glIsTexture(id))continue;
 seen++;glBindTexture(GL_TEXTURE_2D,id);GLint now=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&now);if(now!=id)continue;int w=0,hg=0;
 glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&w);glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_HEIGHT,&hg);
 bool fit=false;for(auto& e:list)if(e.w==w&&e.h==hg)fit=true;
 if(!fit)continue;
 auto pix=data.data();glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,pix);
 int v[6];for(int j=0;j<6;j++)v[j]=pix[j*16+8];
 if(abs(v[0]-23)>12||abs(v[1]-85)>12||abs(v[4]-151)>12||abs(v[5]-49)>12)continue;
 int x=(v[2]-32+17)/35,y=(v[3]-34+17)/35,k=y*5+x;
 if(x<0||x>=5||k<0||k>=16||abs(v[2]-32-x*35)>12||abs(v[3]-34-y*35)>12)continue;
 auto& e=list[k];if(e.tex||e.w!=w||e.h!=hg)continue;
 e.tex=id;count++;
 }
 log<<seen<<" textures, "<<count<<" supports\n";
 for(auto& e:list)if(e.tex){
 in.seekg(e.p);in.read((char*)data.data(),e.w*e.h*4);
 if(!in){count=-1;break;}
 glBindTexture(GL_TEXTURE_2D,e.tex);
 glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,before.data());
 if(!memcmp(data.data(),before.data(),e.w*e.h*4))continue;
 log<<"Mise a jour "<<e.w<<"x"<<e.h<<endl;
 glTexSubImage2D(GL_TEXTURE_2D,0,0,0,e.w,e.h,GL_RGBA,GL_UNSIGNED_BYTE,data.data());
 GLint w=0;glGetTexLevelParameteriv(GL_TEXTURE_2D,1,GL_TEXTURE_WIDTH,&w);if(w)mip(GL_TEXTURE_2D);
 }
 glBindTexture(GL_TEXTURE_2D,old);glFinish();log<<"OK"<<endl;
 return count;
}
