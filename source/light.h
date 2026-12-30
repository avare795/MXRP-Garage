// Eclairage commun aux motos et aux personnages : memes lampes que le decor (cadres au plafond, allee, portail).
static const char* LIGHT=R"(
uniform vec3 amb;uniform vec3 eye;uniform vec3 jour,soleil;uniform float neon;
const vec3 VS=vec3(.365,.225,-.903);
float rayon(vec3 p){vec2 h=p.xy+VS.xy*(max(p.z+6.,0.)/.903);return mix(1.,smoothstep(-5.24,-5.10,h.x)*(1.-smoothstep(-.30,-.16,h.x))*(1.-smoothstep(3.02,3.14,h.y)),step(-6.,p.z));}
float edge(vec2 q,vec2 c,vec2 h,float w){vec2 d=abs(q-c)-h;return 1.-smoothstep(w*.4,w,abs(max(d.x,d.y)));}
vec3 around(vec3 p,vec3 r,float soft){
 vec3 c=mix(vec3(.30,.31,.33),mix(vec3(.26,.265,.28),vec3(.05,.052,.058),smoothstep(.25,.6,r.y)),smoothstep(-.25,.12,r.y));
 if(r.y>.03){float t=(3.05-p.y)/r.y,fu=1.-smoothstep(5.,13.5,t);if(t<14.){vec2 q=p.xz+r.xz*t;float w=.06+soft*t,k=.06/w;float n=clamp(floor(-q.x/3.+.5),0.,3.);c+=vec3(9.,8.7,8.2)*edge(q,vec2(-3.*n,-.1),vec2(.95,1.45),w)*k*fu*step(q.x,1.5+w);c+=vec3(7.)*k*fu*(1.-smoothstep(.05,.05+w,abs(q.y+3.75)))*step(-11.,q.x)*step(q.x,4.5);}}
 if(r.z<-.03){float t=(-6.-p.z)/r.z;vec2 q=p.xy+r.xy*t;if(t>0.)c+=jour*1.96*smoothstep(.03,.35,-r.z)*smoothstep(-5.2-soft*t,-5.2+soft*t,q.x)*(1.-smoothstep(-.2-soft*t,-.2+soft*t,q.x))*smoothstep(.62-soft*t,.62+soft*t,q.y)*(1.-smoothstep(3.1-soft*t,3.1+soft*t,q.y));}
 c+=soleil*rayon(p)*4.*pow(max(dot(r,VS),0.),mix(90.,14.,clamp(soft*4.,0.,1.)));
 return c;}
vec3 lamps(vec3 p,vec3 n,float wrapv){
 vec3 d=mix(vec3(.30,.30,.31),vec3(.25,.255,.27),.5+.5*n.y);
 for(int i=0;i<4;i++){vec3 l=vec3(-3.*float(i),3.05,-.1)-p;float r=dot(l,l);l*=inversesqrt(r);d+=vec3(1.,.97,.92)*3.3*max((dot(n,l)+wrapv)/(1.+wrapv),0.)*max(l.y,0.)/(r+1.6);}
 {vec3 l=vec3(clamp(p.x,-10.,3.6),3.27,-3.75)-p;float r=dot(l,l);l*=inversesqrt(r);d+=vec3(1.,.97,.92)*1.9*max((dot(n,l)+wrapv)/(1.+wrapv),0.)/(r+1.4);}
 {vec3 l=vec3(clamp(p.x,-5.,-.4),1.9,-6.)-p;float r=dot(l,l);l*=inversesqrt(r);d+=jour*2.6*max((dot(n,l)+wrapv)/(1.+wrapv),0.)/(r+5.);}
 {vec3 l=vec3(clamp(p.x,-10.,3.6),1.9,2.9)-p;float r=dot(l,l);l*=inversesqrt(r);d+=vec3(1.,.95,.88)*.5*max((dot(n,l)+wrapv)/(1.+wrapv),0.)/(r+.8);}
 return d*neon*mix(.55,1.,smoothstep(-.05,.45,p.y))+soleil*rayon(p)*max((dot(n,VS)+wrapv)/(1.+wrapv),0.);}
vec3 safe(vec3 v,vec3 d){float l=dot(v,v);return l>1e-8&&l<1e8?v*inversesqrt(l):d;}
vec3 finish(vec3 c){c=vec3(c.r>0.?min(c.r,40.):0.,c.g>0.?min(c.g,40.):0.,c.b>0.?min(c.b,40.):0.);c*=1.38*amb.x*vec3(1.+amb.y,1.,1.-amb.y);c=c*(1.+c*.12)/(1.+c*.55);return pow(clamp(c,.0001,1.),vec3(1./2.2));}
)";
