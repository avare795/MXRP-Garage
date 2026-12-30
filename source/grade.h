// Fidelite de l'image : les mods graphiques (exposition, contraste, teinte...) deforment les couleurs du garage.
// On glisse une image sur ~1000 des pastilles de couleur connue dans la scene, on relit ce qu'elles deviennent apres
// les effets, et on applique l'inverse a l'image finie, juste avant l'interface. Sans mod : rien ne change.
namespace grade{
static int mode=1;static float clar=1;static bool again=false;static string state;
static const int G=24,PX=16;static bool partial=false;static float lut[3][256];static float sat=1;static bool active=false,sent=false,done=false;
static unsigned long long due=90;static int tries=0;static GLuint tex=0,lt=0,prog=0;static int tw=0,th=0;static bool have=false;
static float level(int i){float t=float(i)/(G-1);return t*t*(1.6f-.6f*t);}
static void tint(int i,float*c){if(i<G){c[0]=c[1]=c[2]=level(i);return;}static const float k[6][3]={{.60f,.22f,.22f},{.22f,.55f,.22f},{.22f,.28f,.62f},{.62f,.55f,.25f},{.25f,.55f,.60f},{.55f,.42f,.32f}};for(int j=0;j<3;j++)c[j]=k[i-G][j];}
static int round_=0,nextR=0;static void spot(int i,int&x,int&y,int w,int h){static const float c[5][2]={{.5f,.5f},{.36f,.62f},{.64f,.40f},{.55f,.72f},{.40f,.30f}};x=int(w*c[round_][0])-15*PX/2+(i%15)*PX;y=int(h*c[round_][1])-PX+(i/15)*PX;}
static bool wanted(){return mode&&!off&&!riding&&slot<0;}
static void patches(){ // dans la scene, avant les effets
 if(!wanted()||done||!have||frames<due)return;GLint v[4];glGetIntegerv(GL_VIEWPORT,v);GLint pr=0;glGetIntegerv(0x8B8D,&pr);auto use=proc<void(APIENTRY*)(GLuint)>("glUseProgram");if(!use)return;use(0);
 glPushAttrib(GL_ALL_ATTRIB_BITS);glDisable(GL_LIGHTING);glDisable(GL_BLEND);glDisable(GL_FOG);glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);auto at=proc<void(APIENTRY*)(GLenum)>("glActiveTexture");
 for(int k=0;k<4;k++){at(0x84C0+k);glDisable(GL_TEXTURE_2D);glDisable(0x8513);}GLint db[8]={},nb=0;auto dbs=proc<void(APIENTRY*)(GLsizei,const GLenum*)>("glDrawBuffers");if(sceneFbo&&dbs){for(int k=0;k<8;k++){glGetIntegerv(0x8825+k,&db[k]);if(db[k])nb=k+1;}if(nb>1)glDrawBuffer(0x8CE0);}glEnable(GL_SCISSOR_TEST);GLfloat cc[4];glGetFloatv(GL_COLOR_CLEAR_VALUE,cc);glColorMask(1,1,1,0);
 for(int i=0;i<G+6;i++){int x,y;float c[3];spot(i,x,y,vp[2],vp[3]);tint(i,c);glScissor(vp[0]+x,vp[1]+y,PX,PX);glClearColor(c[0],c[1],c[2],1);glClear(GL_COLOR_BUFFER_BIT);}
 glPopAttrib();if(nb>1){GLenum q[8];for(int k=0;k<8;k++)q[k]=GLenum(db[k]);dbs(nb,q);}use(pr);sent=true;}
static float inv(int ch,float v){v=clamp(v,0.f,1.f)*255;int i=min(int(v),254);return lut[ch][i]+(lut[ch][i+1]-lut[ch][i])*(v-i);}
static void learn(int W,int H){ // apres les effets
 static float acc[5][G+6][3];float o[G+6][3];for(int i=0;i<G+6;i++){int x,y;spot(i,x,y,vp[2],vp[3]);unsigned char b[6*6*4];int X=int((x+PX/2.)*W/vp[2])-3,Y=int((y+PX/2.)*H/vp[3])-3;glReadPixels(X,Y,6,6,GL_RGBA,GL_UNSIGNED_BYTE,b);
  for(int j=0;j<3;j++){int v[36];for(int k=0;k<36;k++)v[k]=b[k*4+j];sort(v,v+36);float s=0;for(int k=12;k<24;k++)s+=v[k];acc[round_][i][j]=s/12/255;}}
 nextR=(round_+1)%5;if(nextR){partial=true;return;}partial=false;for(int i=0;i<G+6;i++)for(int j=0;j<3;j++){float v[5];for(int k=0;k<5;k++)v[k]=acc[k][i][j];sort(v,v+5);o[i][j]=v[2];}
 {string t="mesure ";for(int i=0;i<G+6;i++){char q[60];float c[3];tint(i,c);snprintf(q,60,"%.0f>%.0f,%.0f,%.0f ",c[0]*255,o[i][0]*255,o[i][1]*255,o[i][2]*255);t+=q;}static int k=0,z=0;bool dark=o[G-1][1]<.02f;if(dark?z++<3:k++<4){note(t);unsigned char c[2][4]={};glReadPixels(W/2,H/2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,c[0]);GLint fb=0,dr=0,sm=0;glGetIntegerv(0x8CAA,&fb);glGetIntegerv(0x8CA6,&dr);glGetIntegerv(0x80A9,&sm);char q[160];snprintf(q,160,"  %dx%d arriere %d avant %d tampons %d %d lissage %d erreur %d",W,H,c[0][1],c[1][1],fb,dr,sm,int(glGetError()));note(q);}}
 if(o[G-1][1]-o[0][1]<.25f){tries++;return;}
 for(int j=0;j<3;j++){float m=0;float y[G];for(int i=0;i<G;i++){m=max(m+(i?.0008f:0),o[i][j]);y[i]=m;}
  for(int k=0;k<256;k++){float v=k/255.f;if(v<=y[0]){lut[j][k]=0;continue;}int i=0;while(i<G-1&&y[i+1]<v)i++;if(i>=G-1){lut[j][k]=1;continue;}lut[j][k]=min(1.f,level(i)+(level(i+1)-level(i))*(v-y[i])/(y[i+1]-y[i]));}
  for(int k=1;k<255;k++)lut[j][k]=min(lut[j][k],lut[j][k-1]+.022f);} // pente bornee : pas de bruit amplifie
 float a=0,b=0,dev=0;for(int i=G;i<G+6;i++){float c[3],x[3];tint(i,c);for(int j=0;j<3;j++)x[j]=inv(j,o[i][j]);float lc=.3f*c[0]+.59f*c[1]+.11f*c[2],lx=.3f*x[0]+.59f*x[1]+.11f*x[2];for(int j=0;j<3;j++){a+=(c[j]-lc)*(x[j]-lx);b+=(x[j]-lx)*(x[j]-lx);}}
 sat=clamp(b>0?a/b:1.f,.6f,1.6f);for(int j=0;j<3;j++)for(int k=8;k<200;k++)dev=max(dev,fabsf(lut[j][k]-k/255.f));active=dev>.025f||fabsf(sat-1)>.06f;tries=0;
 vector<unsigned short> d(256*3);for(int k=0;k<256;k++)for(int j=0;j<3;j++)d[k*3+j]=(unsigned short)(clamp(lut[j][k],0.f,1.f)*65535);if(!lt)glGenTextures(1,&lt);glBindTexture(GL_TEXTURE_2D,lt);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
 glTexImage2D(GL_TEXTURE_2D,0,0x8054,256,1,0,GL_RGB,GL_UNSIGNED_SHORT,d.data());for(int k:{0x2800,0x2801})glTexParameteri(GL_TEXTURE_2D,k,GL_LINEAR);for(int k:{0x2802,0x2803})glTexParameteri(GL_TEXTURE_2D,k,0x812F);
 char q[120];snprintf(q,120,"%s (écart %d %%, couleurs x%.2f)",active?"corrigée":"déjà fidèle, rien à corriger",int(dev*100),sat);if(state!=q){state=q;note(string("image ")+q);}}
static GLuint build(){auto cs=proc<GLuint(APIENTRY*)(GLenum)>("glCreateShader");auto ss=proc<void(APIENTRY*)(GLuint,GLsizei,const char**,const GLint*)>("glShaderSource");auto co=proc<void(APIENTRY*)(GLuint)>("glCompileShader");auto cp=proc<GLuint(APIENTRY*)()>("glCreateProgram");auto as=proc<void(APIENTRY*)(GLuint,GLuint)>("glAttachShader");auto li=proc<void(APIENTRY*)(GLuint)>("glLinkProgram");auto gi=proc<void(APIENTRY*)(GLuint,GLenum,GLint*)>("glGetProgramiv");
 const char*v="#version 120\nvarying vec2 u;void main(){u=gl_Vertex.xy*.5+.5;gl_Position=vec4(gl_Vertex.xy,0.,1.);}";
 const char*f="#version 120\nvarying vec2 u;uniform sampler2D t;uniform sampler2D l;uniform vec2 px;uniform vec4 k;\n"
 "vec3 L(vec3 c){c=c*(255./256.)+.5/256.;return vec3(texture2D(l,vec2(c.r,.5)).r,texture2D(l,vec2(c.g,.5)).g,texture2D(l,vec2(c.b,.5)).b);}\n"
 "void main(){vec3 c=texture2D(t,u).rgb;vec3 a=texture2D(t,u+vec2(px.x,0.)).rgb,b=texture2D(t,u-vec2(px.x,0.)).rgb,d=texture2D(t,u+vec2(0.,px.y)).rgb,e=texture2D(t,u-vec2(0.,px.y)).rgb;\n"
 "vec3 lo=min(c,min(min(a,b),min(d,e))),hi=max(c,max(max(a,b),max(d,e)));vec3 s=clamp(c+(c-(a+b+d+e)*.25)*k.y,lo,hi);s=mix(s,L(s),k.w);float g=dot(s,vec3(.3,.59,.11));s=max(g+(s-g)*k.x,0.);s=pow(s,vec3(k.z));\n"
 "float n=fract(sin(dot(gl_FragCoord.xy,vec2(12.9898,78.233)))*43758.5453);gl_FragColor=vec4(s+(n-.5)/255.,1.);}";
 GLuint p=cp();for(int i=0;i<2;i++){GLuint s=cs(i?0x8B30:0x8B31);const char*q=i?f:v;ss(s,1,&q,nullptr);co(s);as(p,s);}li(p);GLint ok=0;gi(p,0x8B82,&ok);if(!ok){note("correction d'image : shader refuse");return 0;}return p;}
static GLuint srcTex=0,prevTex=0;static void apply(){ // image finie, interface pas encore dessinee
 done=true;GLint v[4];glGetIntegerv(GL_VIEWPORT,v);int W=v[2],H=v[3];if(W<500||H<300)return;auto use=proc<void(APIENTRY*)(GLuint)>("glUseProgram");auto at=proc<void(APIENTRY*)(GLenum)>("glActiveTexture");auto bb=proc<void(APIENTRY*)(GLenum,GLuint)>("glBindBuffer");auto u1=proc<void(APIENTRY*)(GLint,GLint)>("glUniform1i");auto u2=proc<void(APIENTRY*)(GLint,GLfloat,GLfloat)>("glUniform2f");auto u4=proc<void(APIENTRY*)(GLint,GLfloat,GLfloat,GLfloat,GLfloat)>("glUniform4f");auto loc=proc<GLint(APIENTRY*)(GLuint,const char*)>("glGetUniformLocation");if(!use||!at||!bb||!u4)return;
 GLint pr=0,ac=0,pk=0,uk=0,t0=0,t1=0;glGetIntegerv(0x8B8D,&pr);glGetIntegerv(0x84E0,&ac);glGetIntegerv(0x88ED,&pk);glGetIntegerv(0x88EF,&uk);if(!prog){prog=build();if(!prog){mode=0;return;}}
 glPushAttrib(GL_ALL_ATTRIB_BITS);glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);bb(0x88EB,0);bb(0x88EC,0);glPixelStorei(GL_PACK_ALIGNMENT,1);glPixelStorei(GL_PACK_ROW_LENGTH,0);at(0x84C1);glGetIntegerv(GL_TEXTURE_BINDING_2D,&t1);at(0x84C0);glGetIntegerv(GL_TEXTURE_BINDING_2D,&t0);
 glReadBuffer(srcTex?0x8CE0:GL_BACK);glDrawBuffer(GL_BACK);for(int k:{GL_RED_SCALE,GL_GREEN_SCALE,GL_BLUE_SCALE})glPixelTransferf(k,1);for(int k:{GL_RED_BIAS,GL_GREEN_BIAS,GL_BLUE_BIAS})glPixelTransferf(k,0);glPixelTransferi(GL_MAP_COLOR,0);
 bool hide=sent,learnt=false;if(sent){sent=false;learnt=true;learn(W,H);due=frames+(partial?3:tries&&tries<12?20:tries?900:1500);again=false;}
 GLuint keepTex=tex;if(srcTex){tex=srcTex;}else if(!tex||tw!=W||th!=H){if(!tex)glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);glTexImage2D(GL_TEXTURE_2D,0,0x8058,W,H,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);for(int k:{0x2800,0x2801})glTexParameteri(GL_TEXTURE_2D,k,GL_LINEAR);for(int k:{0x2802,0x2803})glTexParameteri(GL_TEXTURE_2D,k,0x812F);tw=W;th=H;have=hide=false;}
 glBindTexture(GL_TEXTURE_2D,tex);
 if(!srcTex){
 if(hide){int x,y,x2,y2;spot(0,x,y,vp[2],vp[3]);spot(29,x2,y2,vp[2],vp[3]);int a=int(float(x)*W/vp[2])-3,b=int(float(y)*H/vp[3])-3,c=int(float(x2+PX)*W/vp[2])+3,d=int(float(y2+PX)*H/vp[3])+3; // les pastilles restent celles de l'image d'avant
  glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,v[0],v[1],W,b);glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,d,v[0],v[1]+d,W,H-d);glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,b,v[0],v[1]+b,a,d-b);glCopyTexSubImage2D(GL_TEXTURE_2D,0,c,b,v[0]+c,v[1]+b,W-c,d-b);}
 else glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,v[0],v[1],W,H);
 }
 have=true;
 if(srcTex||hide||active||fabsf(clar-1)>.01f
#ifdef TOUR
 ||true
#endif
 ){for(int k:{GL_BLEND,GL_DEPTH_TEST,GL_CULL_FACE,GL_ALPHA_TEST,GL_SCISSOR_TEST,GL_STENCIL_TEST,GL_FOG,GL_LIGHTING,0x8DB9})glDisable(k);glDepthMask(0);glColorMask(1,1,1,1);glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
  if(lt){at(0x84C1);glBindTexture(GL_TEXTURE_2D,lt);at(0x84C0);}use(prog);u1(loc(prog,"t"),0);u1(loc(prog,"l"),1);u2(loc(prog,"px"),1.f/W,1.f/H);bool ap=active&&lt;u4(loc(prog,"k"),ap?sat:1,ap?.85f:.25f,1/clar,ap?1:0);
  glBegin(GL_TRIANGLE_STRIP);glVertex2f(-1,-1);glVertex2f(1,-1);glVertex2f(-1,1);glVertex2f(1,1);glEnd();
  
#ifdef TOUR
  if(!hide)tour::shot(W,H);
#endif
  if(srcTex&&hide&&prevTex){int x,y,x2,y2;spot(0,x,y,vp[2],vp[3]);spot(29,x2,y2,vp[2],vp[3]);glEnable(GL_SCISSOR_TEST);glScissor(int(float(x)*W/vp[2])-4,int(float(y)*H/vp[3])-4,int(float(x2+PX-x)*W/vp[2])+8,int(float(y2+PX-y)*H/vp[3])+8);glBindTexture(GL_TEXTURE_2D,prevTex);glBegin(GL_TRIANGLE_STRIP);glVertex2f(-1,-1);glVertex2f(1,-1);glVertex2f(-1,1);glVertex2f(1,1);glEnd();glDisable(GL_SCISSOR_TEST);}}
if(learnt)round_=nextR;
 at(0x84C1);glBindTexture(GL_TEXTURE_2D,t1);at(0x84C0);glBindTexture(GL_TEXTURE_2D,t0);at(ac);bb(0x88EB,pk);bb(0x88EC,uk);use(pr);glPopClientAttrib();glPopAttrib();if(srcTex)tex=keepTex;}
static void watch(int count){ // premier trace de l'interface : projection plane, dans la fenetre
 if(done||!wanted()||lastSeen!=frames||stage<3||armed||ground==1)return;GLint fb=0;glGetIntegerv(0x8CA6,&fb);if(fb)return;float p[16];glGetFloatv(GL_PROJECTION_MATRIX,p);if(fabsf(p[11])>.001f||fabsf(p[15]-1)>.001f||(fabsf(fabsf(p[0])-1)<.0001f&&fabsf(fabsf(p[5])-1)<.0001f))return;
 GLint pr=0;glGetIntegerv(0x8B8D,&pr);static int k=0;if(k++<3){GLint v[4];glGetIntegerv(GL_VIEWPORT,v);char q[160];snprintf(q,160,"interface : n%d p%d vue %d,%d %dx%d proj %.4f %.4f",count,pr,v[0],v[1],v[2],v[3],p[0],p[5]);note(q);}
 apply();}
static GLuint pf[2]={},pt[2]={};static int pw=0,ph=0,pi_=0;
template<class F> static bool post(int n,F&& real){ // le dernier dessin plein ecran d'un mod graphique : on le recoit dans notre image 16 bits, puis on corrige vers la fenetre
 if(done||busy||stage!=4||n<3||n>6||!wanted()||lastSeen!=frames)return false;GLint d=0,p=0,v[4];glGetIntegerv(0x8CA6,&d);if(d)return false;glGetIntegerv(0x8B8D,&p);if(!p)return false;glGetIntegerv(GL_VIEWPORT,v);if(v[0]||v[1]||v[2]<500||v[3]<300||glIsEnabled(GL_BLEND))return false;
 auto bind=proc<BindF>("glBindFramebuffer");auto gen=proc<void(APIENTRY*)(GLsizei,GLuint*)>("glGenFramebuffers");auto att=proc<void(APIENTRY*)(GLenum,GLenum,GLenum,GLuint,GLint)>("glFramebufferTexture2D");auto chk=proc<GLenum(APIENTRY*)(GLenum)>("glCheckFramebufferStatus");auto at=proc<void(APIENTRY*)(GLenum)>("glActiveTexture");if(!bind||!gen||!att||!chk||!at)return false;
 busy=true;GLint rd=0;glGetIntegerv(0x8CAA,&rd);
 if(pw!=v[2]||ph!=v[3]){pw=v[2];ph=v[3];have=false;GLint t0=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&t0);bool ok=true;for(int i=0;i<2;i++){if(!pt[i])glGenTextures(1,&pt[i]);glBindTexture(GL_TEXTURE_2D,pt[i]);glTexImage2D(GL_TEXTURE_2D,0,0x881A,pw,ph,0,GL_RGBA,GL_FLOAT,nullptr);for(int k:{0x2800,0x2801})glTexParameteri(GL_TEXTURE_2D,k,GL_LINEAR);for(int k:{0x2802,0x2803})glTexParameteri(GL_TEXTURE_2D,k,0x812F);if(!pf[i])gen(1,&pf[i]);bind(0x8D40,pf[i]);att(0x8D40,0x8CE0,GL_TEXTURE_2D,pt[i],0);ok=ok&&chk(0x8D40)==0x8CD5;}glBindTexture(GL_TEXTURE_2D,GLuint(t0));bind(0x8CA9,0);bind(0x8CA8,GLuint(rd));if(!ok){note("correction d'image : tampon refuse");mode=0;busy=false;return false;}note("correction d'image apres les effets, "+to_string(pw)+"x"+to_string(ph));}
 pi_^=1;bind(0x8CA9,pf[pi_]);GLint db=0;glGetIntegerv(GL_DRAW_BUFFER,&db);real();bind(0x8CA9,0);bind(0x8CA8,pf[pi_]);srcTex=pt[pi_];prevTex=have?pt[pi_^1]:0;apply();srcTex=0;bind(0x8CA9,0);bind(0x8CA8,GLuint(rd));busy=false;return true;}
static void last(){ // interface absente ou dans une autre fenetre : corriger au moment d'afficher
 if(done||!wanted()||frames-lastSeen>1||stage<3)return;auto bind=proc<BindF>("glBindFramebuffer");GLint rd=0,dr=0;glGetIntegerv(0x8CAA,&rd);glGetIntegerv(0x8CA6,&dr);if(rd||dr){if(!bind)return;bind(0x8D40,0);}
 GLint v[4];glGetIntegerv(GL_VIEWPORT,v);RECT rc{};HWND w=WindowFromDC(wglGetCurrentDC());if(w&&GetClientRect(w,&rc)&&rc.right>0)glViewport(0,0,rc.right,rc.bottom);static bool once=false;if(!once){once=true;note("correction d'image a l'affichage");}
 apply();glViewport(v[0],v[1],v[2],v[3]);if(rd||dr){bind(0x8CA9,dr);bind(0x8CA8,rd);}}
static void frame(){done=false;if(sent)sent=false;if(again&&due>frames+5)due=frames;}
}
