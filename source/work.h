// Gestes reels : les mains suivent un point de contact pris sur la moto, l'etabli, le tiroir ou la roue.
struct V3{float x=0,y=0,z=0;};
static V3 operator+(V3 a,V3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}static V3 operator-(V3 a,V3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}static V3 operator*(V3 a,float k){return {a.x*k,a.y*k,a.z*k};}
static float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}static V3 cross(V3 a,V3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}static float len(V3 a){return sqrtf(dot(a,a));}static V3 norm(V3 a){float l=len(a);return l<1e-6f?V3{0,0,1}:a*(1/l);}
static V3 mix3(V3 a,V3 b,float t){return a+(b-a)*t;}
static Q qmul(const Q&a,const Q&b){return {a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z};}
static Q unitq(Q q){float l=sqrtf(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w);return l<1e-8f?Q{0,0,0,1}:Q{q.x/l,q.y/l,q.z/l,q.w/l};}
static Q spinq(V3 a,float t){a=norm(a);float s=sinf(t/2);return {a.x*s,a.y*s,a.z*s,cosf(t/2)};}
static Q rotq(V3 a,V3 b){a=norm(a);b=norm(b);V3 c=cross(a,b);float w=1+dot(a,b);if(w<1e-4f){V3 o=norm(cross(a,fabsf(a.x)<.8f?V3{1,0,0}:V3{0,1,0}));return {o.x,o.y,o.z,0};}return unitq({c.x,c.y,c.z,w});}
static V3 turn(const Q& q,V3 v){V3 u{q.x,q.y,q.z};V3 t=cross(u,v)*2;return v+t*q.w+cross(u,t);}
static Q part(const Q& q,float k){return nlerp({0,0,0,1},q,k);} // petite fraction d'une rotation
static Q frameq(V3 a,V3 b,V3 c){ // colonnes orthonormees directes -> quaternion
 float m[3][3]={{a.x,b.x,c.x},{a.y,b.y,c.y},{a.z,b.z,c.z}},t=m[0][0]+m[1][1]+m[2][2];Q q;
 if(t>0){float s=sqrtf(t+1)*2;q={(m[2][1]-m[1][2])/s,(m[0][2]-m[2][0])/s,(m[1][0]-m[0][1])/s,s/4};}
 else{int i=m[0][0]>m[1][1]?(m[0][0]>m[2][2]?0:2):(m[1][1]>m[2][2]?1:2),j=(i+1)%3,k=(i+2)%3;float s=sqrtf(max(1e-9f,1+m[i][i]-m[j][j]-m[k][k]))*2,v[3];v[i]=s/4;v[j]=(m[j][i]+m[i][j])/s;v[k]=(m[k][i]+m[i][k])/s;q={v[0],v[1],v[2],(m[k][j]-m[j][k])/s};}
 return unitq(q);}
static V3 colX(const X& m,int k){return {m[k],m[3+k],m[6+k]};}static V3 posX(const X& m){return {m[9],m[10],m[11]};}static V3 dirX(const X& m,V3 v){float a[3]={v.x,v.y,v.z},o[3];bikes::apply(m,a,o,true);return {o[0],o[1],o[2]};}
// Motos exposees : relief et place, tenus a jour par l'affichage
struct Stand{shared_ptr<bikes::Skin> skin;float x=0,z=0,yaw=0,up=0;bool shown=false;float low=-.03f;V3 grip{.37f,1.05f,-.36f},seat{0,.95f,.14f},hold[2],axis[2];float tilt=0,flat=-.03f,bot[2]={};};static Stand stand[4];
static V3 toWorld(int b,V3 p,bool dir=false){auto& s=stand[b];float c=cosf(s.yaw),n=sinf(s.yaw);V3 o{c*p.x+n*p.z,p.y,-n*p.x+c*p.z};return dir?o:o+V3{s.x,s.up,s.z};}
static bool ready(int b){return b>0&&b<4&&stand[b].shown&&stand[b].skin&&stand[b].skin->ok;}
// Objets mobiles : tiroirs des servantes et roue
static float slide[3]={};static bool pulled[3]={};static const float CARTX[3]={-1.5f,-4.5f,-7.5f};
struct Wheel{int home=0,by=-1;V3 c;V3 axis;};static Wheel wheel;static const float WR=.335f;
static V3 homeAt(int h){return h?V3{-7.45f,.331f,-5.17f}:V3{-5.25f,.331f,2.43f};}static V3 homeAxis(int h){return h?V3{0,-.158f,-.987f}:V3{0,-.158f,.987f};}
enum Job{J_NONE,J_NUT,J_SCREW,J_WIPE,J_PALM,J_DRAWER,J_TYPE,J_NOTE,J_LIFT,J_PUT};
struct Goal{bool firm=false;bool on=false;V3 p,loc,la,wa,lb,wb;int axes=0;float roll=0;};
static float bell(float t,float a,float b){t=clamp((t-a)/(b-a),0.f,1.f);return t*t*(3-2*t);}
static V3 gripPt(const X& g,V3 l){float a[3]={l.x,l.y,l.z},o[3];bikes::apply(g,a,o);return {o[0],o[1],o[2]};}
// Jambe : le pied suit un point tenu au sol, le genou garde sa direction
static void leg(const Fig& f,const vector<X>& D,array<Q,RIGN>& q,int U,V3 want,float w){
 int a=f.where[U],b=f.where[U+1],c=f.where[U+2];if(a<0||b<0||c<0)return;V3 S=posX(D[a]),E=posX(D[b])-S,W=posX(D[c])-posX(D[b]);float la=len(E),lb=len(W);if(la<.1f||lb<.1f)return;
 V3 T=want-S;float L=clamp(len(T),fabsf(la-lb)+.03f,(la+lb)*.997f);V3 d=norm(T),e=norm(E+W);V3 n=E-e*dot(E,e);if(len(n)<.004f)n=turn(q[0],V3{0,0,1});n=n-d*dot(n,d);n=norm(n);
 float x=(la*la-lb*lb+L*L)/(2*L),h=sqrtf(max(0.f,la*la-x*x));V3 E2=d*x+n*h,W2=d*L-E2;Q r=rotq(E,E2),k=rotq(W,W2);q[U]=nlerp(q[U],qmul(r,q[U]),w);q[U+1]=nlerp(q[U+1],qmul(k,q[U+1]),w);
}
// Bras a deux segments : epaule fixe, la main vient au contact avec l'orientation demandee
static void arm(const Fig& f,const vector<X>& D,array<Q,RIGN>& q,int side,const Goal& g,float w,float& swivel,float dt){
 int U=side?26:7,bu=f.where[U],bf=f.where[U+1],bh=f.where[U+2];if(bu<0||bf<0||bh<0)return;
 V3 S=posX(D[bu]),E=posX(D[bf]),W=posX(D[bh]),a=E-S,b=W-E;float la=len(a),lb=len(b);if(la<.05f||lb<.05f)return;const X& G=f.grip[side];X H=D[bh];
 V3 off=dirX(H,gripPt(G,g.loc)),A=dirX(H,dirX(G,g.la)),B=dirX(H,dirX(G,g.lb)),K=dirX(H,dirX(G,{0,1,0}));Q id{0,0,0,1};V3 out=norm(posX(D[bu])-posX(D[f.where[side?7:26]]));out.y=0;out=norm(out);
 struct R_{Q u,f,d;V3 E2,W2;float bend,full=0;};
 // Le coude tourne autour de l'axe epaule-main ; le poignet reste dans l'amplitude d'un vrai poignet
 // Travail avec un outil : la main garde la position et l'orientation demandees, le bras la rejoint ; si le poignet devait trop plier, la main se rapproche de l'avant-bras
 Q W0=id;if(g.firm){V3 x=norm(A),z=norm(cross(x,B)),y=cross(z,x),X1=norm(g.wa),Z1=norm(cross(X1,g.wb)),Y1=cross(Z1,X1);Q F0=frameq(x,y,z),F1=frameq(X1,Y1,Z1);W0=unitq(qmul(F1,{-F0.x,-F0.y,-F0.z,F0.w}));if(g.roll!=0)W0=qmul(spinq(g.wa,g.roll),W0);}
 auto firm=[&](float s){R_ r{id,id,id,a,a+b,0};Q hand=W0;for(int k=0;k<5;k++){V3 T=g.p-turn(hand,off)-S;float L=clamp(len(T),fabsf(la-lb)+.03f,(la+lb)*.990f);V3 d=norm(T),n=V3{0,-1.f,0}+out*.42f+a*(.35f/la);n=norm(n-d*dot(n,d));n=turn(spinq(d,side?s:-s),n);
   float c=(la*la-lb*lb+L*L)/(2*L),h=sqrtf(max(0.f,la*la-c*c));r.E2=d*c+n*h;r.W2=d*L;r.u=rotq(a,r.E2);r.f=rotq(b,r.W2-r.E2);r.d=unitq(qmul(hand,{-r.f.x,-r.f.y,-r.f.z,r.f.w}));V3 fo=norm(r.W2-r.E2);float full=acosf(clamp(dot(fo,turn(W0,K)),-1.f,1.f));r.bend=acosf(clamp(dot(fo,turn(hand,K)),-1.f,1.f));if(!k)r.full=full;if(k==4)break;
   const float lim=1.0f;float want=full>lim?(full-lim):0;V3 hn=turn(W0,K),ax=cross(hn,fo);Q to=want>0&&len(ax)>1e-3f?qmul(spinq(norm(ax),want),W0):W0;hand=k?nlerp(hand,to,.6f):to;}
  return r;};
 auto solve=[&](float s,int n_){R_ r{id,id,id,a,a+b,0};for(int k=0;k<n_;k++){const Q was=r.d;
   V3 T=g.p-turn(r.d,turn(r.f,off))-S;float L=clamp(len(T),fabsf(la-lb)+.03f,(la+lb)*.990f);V3 d=norm(T);V3 n=V3{0,-1.f,0}+out*.42f+a*(.35f/la);n=norm(n-d*dot(n,d));n=turn(spinq(d,side?s:-s),n);
   float c=(la*la-lb*lb+L*L)/(2*L),h=sqrtf(max(0.f,la*la-c*c));r.E2=d*c+n*h;r.W2=d*L;r.u=rotq(a,r.E2);r.f=rotq(b,r.W2-r.E2);
   V3 a1=turn(r.f,A),b1=turn(r.f,B);if(g.axes==1)r.d=rotq(a1,g.wa);else if(g.axes==2){V3 x=norm(a1),z=norm(cross(x,b1)),y=cross(z,x),X1=norm(g.wa),Z1=norm(cross(X1,g.wb)),Y1=cross(Z1,X1);Q F0=frameq(x,y,z),F1=frameq(X1,Y1,Z1);r.d=unitq(qmul(F1,{-F0.x,-F0.y,-F0.z,F0.w}));}
   if(g.roll!=0)r.d=qmul(spinq(g.wa,g.roll),r.d);
   {V3 fo=norm(r.W2-r.E2),hn=turn(r.d,turn(r.f,K));r.bend=acosf(clamp(dot(fo,hn),-1.f,1.f));const float lim=1.05f;if(r.bend>lim){V3 ax=cross(hn,fo);if(len(ax)>1e-3f)r.d=qmul(spinq(norm(ax),r.bend-lim),r.d);}}
   if(k)r.d=nlerp(was,r.d,k<4?.6f:.4f);}
  Q hand=unitq(qmul(r.d,r.f));V3 T=g.p-turn(hand,off)-S;float L=clamp(len(T),fabsf(la-lb)+.03f,(la+lb)*.990f);V3 d=norm(T),n=V3{0,-1.f,0}+out*.42f+a*(.35f/la);n=norm(n-d*dot(n,d));n=turn(spinq(d,side?s:-s),n); // le contact passe avant tout : la main garde son orientation, le bras la rejoint exactement
  float c=(la*la-lb*lb+L*L)/(2*L),h=sqrtf(max(0.f,la*la-c*c));r.E2=d*c+n*h;r.W2=d*L;r.u=rotq(a,r.E2);r.f=rotq(b,r.W2-r.E2);r.d=unitq(qmul(hand,{-r.f.x,-r.f.y,-r.f.z,r.f.w}));V3 fo=norm(r.W2-r.E2);r.bend=acosf(clamp(dot(fo,turn(hand,K)),-1.f,1.f));return r;};
 float best=swivel,cost=1e9f;for(int k=-5;k<=6;k++){float s=k*.22f;auto r=g.firm?firm(s):solve(s,4);if(g.firm)r.bend=r.full;float lat=dot(r.E2,out),c=6*max(0.f,r.bend-.45f)*max(0.f,r.bend-.45f)+.55f*s*s+30*max(0.f,.03f-lat)*max(0.f,.03f-lat)*4+9*max(0.f,r.E2.y+.04f)+.9f*(s-swivel)*(s-swivel);if(c<cost){cost=c;best=s;}}
 swivel+=clamp(best-swivel,-2.2f*dt,2.2f*dt);auto r=g.firm?firm(swivel):solve(swivel,12);Q qu=r.u,qf=r.f,qd=r.d;V3 E2=r.E2,W2=r.W2;
 Q hand=qmul(qd,qf);{V3 x=norm(W2-E2);if(qd.w<0)qd={-qd.x,-qd.y,-qd.z,-qd.w};float s=qd.x*x.x+qd.y*x.y+qd.z*x.z;float th=2*atan2f(s,qd.w),k=fabsf(th);if(k>3.14159f)k=3.14159f;float give=.60f*k*(1-bell(k,2.1f,3.10f));qf=qmul(spinq(x,th<0?-give:give),qf);} // une partie de la torsion passe dans l'avant-bras
 auto put=[&](int i,const Q& r){q[i]=nlerp(q[i],qmul(r,q[i]),w);};put(U,qu);put(U+1,qf);for(int i=U+2;i<U+18;i++)put(i,hand);
}
