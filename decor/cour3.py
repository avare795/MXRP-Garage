# Exterieur : cour de team, clôture, terrain et lisiere. Repere du garage (x, y ; dehors = y<-6 et x<-11)
import bpy,math,random,sys,json,numpy as np
from mathutils import Vector,Matrix,noise as N
VUE,W,SP,OUT=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),sys.argv[4]
MOOD=sys.argv[6];random.seed(5);bpy.ops.wm.read_factory_settings(use_empty=True);sc=bpy.context.scene;D='../dl/ez/package/src/'
LOGO='logos/Logo MXRP MODING sur fond transparent-1.png'
def base(n,c=(.5,.5,.5),r=.6,metal=0,spec=.5):
    m=bpy.data.materials.new(n);m.use_nodes=True;t=m.node_tree;b=t.nodes['Principled BSDF'];b.inputs['Base Color'].default_value=(*c,1);b.inputs['Roughness'].default_value=r;b.inputs['Metallic'].default_value=metal;b.inputs['Specular IOR Level'].default_value=spec;return m,t,b
def nd(t,k,**a):
    n=t.nodes.new('ShaderNode'+k)
    for x,v in a.items():n.inputs[x.replace('_',' ')].default_value=v
    return n
HZ={'soir':(900.,(1.0,.58,.34),.42),'nuit':(900.,(.010,.016,.034),.55),'pluie':(330.,(.50,.54,.59),.50)}[MOOD]
def haze(m,D0=HZ[0],col=HZ[1]):
    t=m.node_tree;o=t.nodes['Material Output'];s=o.inputs[0].links[0].from_socket;lp=nd(t,'LightPath');a=nd(t,'Math');a.operation='DIVIDE';a.inputs[1].default_value=-D0;e=nd(t,'Math');e.operation='EXPONENT';q=nd(t,'Math');q.operation='SUBTRACT';q.inputs[0].default_value=1;x=nd(t,'Math');x.operation='MULTIPLY'
    L=t.links.new;L(lp.outputs['Ray Length'],a.inputs[0]);L(a.outputs[0],e.inputs[0]);L(e.outputs[0],q.inputs[1]);L(q.outputs[0],x.inputs[0]);L(lp.outputs['Is Camera Ray'],x.inputs[1]);em=nd(t,'Emission');em.inputs[0].default_value=(*col,1);em.inputs[1].default_value=HZ[2];mx=nd(t,'MixShader');L(x.outputs[0],mx.inputs[0]);L(s,mx.inputs[1]);L(em.outputs[0],mx.inputs[2]);L(mx.outputs[0],o.inputs[0]);return m
def pos(t):return nd(t,'NewGeometry').outputs['Position']
def noise(t,s,d=8,r=.6,v=None):n=nd(t,'TexNoise',Scale=s,Detail=d,Roughness=r);t.links.new(v or pos(t),n.inputs['Vector']);return n.outputs['Fac']
def ramp(t,f,*st):
    r=nd(t,'ValToRGB');e=r.color_ramp.elements;e[0].position,e[1].position=st[0][0],st[-1][0];e[0].color=(*st[0][1],1);e[1].color=(*st[-1][1],1)
    for p,c in st[1:-1]:e.new(p).color=(*c,1)
    t.links.new(f,r.inputs[0]);return r.outputs[0]
def mix(t,f,a,b,mode='MIX'):
    x=nd(t,'Mix');x.data_type='RGBA';x.blend_type=mode
    (t.links.new(f,x.inputs[0]) if not isinstance(f,(int,float)) else setattr(x.inputs[0],'default_value',f))
    for i,v in((6,a),(7,b)):
        if isinstance(v,tuple):x.inputs[i].default_value=(*v,1)
        else:t.links.new(v,x.inputs[i])
    return x.outputs[2]
def image(t,f,scale,nc=False,vec=None):
    i=nd(t,'TexImage');i.image=bpy.data.images.load(f,check_existing=True)
    if nc:i.image.colorspace_settings.name='Non-Color'
    mp=nd(t,'Mapping');mp.inputs['Scale'].default_value=(scale,)*3;t.links.new(vec or pos(t),mp.inputs[0]);t.links.new(mp.outputs[0],i.inputs[0]);return i
def obj(n,v,f,m,smooth=False):
    me=bpy.data.meshes.new(n);me.from_pydata(v,[],f);me.materials.append(m)
    if smooth:me.polygons.foreach_set('use_smooth',[True]*len(me.polygons))
    o=bpy.data.objects.new(n,me);sc.collection.objects.link(o);return o
def box(m,x,y,z,w,d,h,rz=0,bev=.01):
    bpy.ops.mesh.primitive_cube_add(size=1,location=(x,y,z),rotation=(0,0,rz));o=bpy.context.object;o.scale=(w,d,h);bpy.ops.object.transform_apply(location=False,rotation=False);o.data.materials.append(m)
    if bev:q=o.modifiers.new('b','BEVEL');q.width=bev;q.segments=2
    return o
def cyl(m,a,b,r,n=20):
    a,b=Vector(a),Vector(b);bpy.ops.mesh.primitive_cylinder_add(vertices=n,radius=r,depth=(b-a).length,location=(a+b)/2);o=bpy.context.object;o.rotation_euler=(b-a).to_track_quat('Z','Y').to_euler();o.data.materials.append(m);bpy.ops.object.shade_auto_smooth() if hasattr(bpy.ops.object,'shade_auto_smooth') else None;return o
# --- bitume
AS,t,b=base('bitume',r=.86,spec=.3);L=t.links.new
c=ramp(t,noise(t,140,3,.7),(.30,(.045,.046,.048)),(.55,(.095,.096,.098)),(.80,(.21,.21,.205)));big=noise(t,.35,6);c=mix(t,.55,c,ramp(t,big,(.3,(.36,.36,.37)),(.7,(.72,.71,.69))),'MULTIPLY')
v=nd(t,'TexVoronoi',Scale=.42);v.feature='DISTANCE_TO_EDGE';w_=nd(t,'VectorMath');w_.operation='ADD';nn=nd(t,'TexNoise',Scale=1.6,Detail=8);L(pos(t),nn.inputs['Vector']);sc_=nd(t,'VectorMath');sc_.operation='SCALE';sc_.inputs['Scale'].default_value=.7;L(nn.outputs['Color'],sc_.inputs[0]);L(pos(t),w_.inputs[0]);L(sc_.outputs[0],w_.inputs[1]);L(w_.outputs[0],v.inputs['Vector'])
cr=ramp(t,v.outputs['Distance'],(.0,(1,1,1)),(.0045,(0,0,0)));gate=ramp(t,noise(t,.22,2),(.52,(0,0,0)),(.60,(1,1,1)));cr=mix(t,1.,cr,gate,'MULTIPLY');c=mix(t,cr,c,(.018,.018,.019))
st=ramp(t,noise(t,.9,5,.55),(.62,(0,0,0)),(.75,(1,1,1)));c=mix(t,mix(t,.45,(0,0,0),st),c,(.03,.03,.032))
L(c,b.inputs['Base Color']);bu=nd(t,'Bump',Strength=.35,Distance=.006);L(noise(t,150,3),bu.inputs['Height']);L(bu.outputs[0],b.inputs['Normal'])
G=200
obj('cour',[(-34,-19.2,-.02),(24,-19.2,-.02),(24,12,-.02),(-34,12,-.02)],[(0,1,2,3)],AS)
PA,t,b=base('peinture',(.62,.62,.60),.7);tr=nd(t,'BsdfTransparent');mx=nd(t,'MixShader');o_=t.nodes['Material Output'];t.links.new(ramp(t,noise(t,26,6,.75),(.40,(0,0,0)),(.52,(1,1,1))),mx.inputs[0]);t.links.new(tr.outputs[0],mx.inputs[1]);t.links.new(b.outputs[0],mx.inputs[2]);t.links.new(mx.outputs[0],o_.inputs[0])
def line(x0,y0,x1,y1,w=.11,m=PA):
    d=Vector((x1-x0,y1-y0,0)).normalized();n=Vector((-d.y,d.x,0))*w/2;obj('l',[(x0-n.x,y0-n.y,-.017),(x0+n.x,y0+n.y,-.017),(x1+n.x,y1+n.y,-.017),(x1-n.x,y1-n.y,-.017)],[(0,1,2,3)],m)
YL,_,_=base('jaune_sol',(.62,.40,.03),.7)
for k in range(8):line(2.2+k*2.7,-18.6,2.2+k*2.7,-13.8)
line(-5.35,-6.6,-5.35,-9.4);line(-.05,-6.6,-.05,-9.4)
# --- metal, beton, bois
def tole(n,col,p=.085):
    m,t,b=base(n,col,.45,.0);g=pos(t);s=nd(t,'SeparateXYZ');t.links.new(g,s.inputs[0]);d=ramp(t,noise(t,1.2,7,.65),(.35,tuple(q*.78 for q in col)),(.7,tuple(min(1,q*1.12) for q in col)));t.links.new(d,b.inputs['Base Color']);return m
CONT=tole('conteneur',(.30,.025,.022));CONT2=tole('conteneur2',(.035,.05,.075));BARD=tole('bardage',(.20,.215,.23));CON,t,b=base('beton',r=.9);t.links.new(ramp(t,noise(t,6,9,.7),(.3,(.26,.255,.245)),(.7,(.46,.45,.43))),b.inputs['Base Color'])
BK,_,_=base('noir',(.012,.012,.014),.28);BKM,_,_=base('noir_mat',(.02,.02,.021),.7);WHT,_,_=base('blanc',(.72,.72,.72),.35);RED,_,_=base('rouge',(.50,.012,.016),.32);CHR,_,_=base('acier',(.55,.56,.58),.3,1);RUB,_,_=base('pneu',(.018,.018,.018),.85);ORA,_,_=base('orange',(.80,.13,.01),.55);WOOD,t,b=base('bois',r=.85);t.links.new(ramp(t,noise(t,9,7),(.3,(.20,.13,.07)),(.7,(.42,.29,.17))),b.inputs['Base Color']);VIT,_,_=base('vitre',(.02,.025,.03),.05);LAMP,t,b=base('feu',(.7,.02,.02),.3)
def ondule(m,x0,y0,x1,y1,z0,z1,p=.09,a=.028):
    d=Vector((x1-x0,y1-y0,0));L_=d.length;d.normalize();n=Vector((-d.y,d.x,0));v=[];f=[];k=int(L_/p);pr=((0,0),(.18,1),(.5,1),(.68,0))
    for i in range(k):
        for u,h in pr:q=Vector((x0,y0,0))+d*(i+u)*p+n*h*a;v+=[(q.x,q.y,z0),(q.x,q.y,z1)]
    for i in range(len(v)//2-1):f.append((2*i,2*i+2,2*i+3,2*i+1))
    return obj('tole',v,f,m)
def container(m,cx,cy,rz,z=0,L_=6.06,l=2.44,h=2.59,doors=True):
    before=set(sc.collection.all_objects)
    for s in(-1,1):ondule(m,-L_/2+.1,s*(l/2-.035)*1,L_/2-.1,s*(l/2-.035),.16,h-.12,.278,.030*-s)
    box(m,0,0,h-.03,L_-.1,l-.06,.05)
    for sx in(-1,1):
        for sy in(-1,1):box(m,sx*(L_/2-.08),sy*(l/2-.08),h/2,.16,.16,h);[box(m,sx*(L_/2-.09),sy*(l/2-.08),q,.18,.17,.12) for q in(.06,h-.06)]
        box(m,sx*(L_/2-.06),0,.08,.12,l,.16);box(m,sx*(L_/2-.06),0,h-.06,.12,l,.12)
    for sy in(-1,1):box(m,0,sy*(l/2-.05),.08,L_,.10,.16);box(m,0,sy*(l/2-.04),h-.05,L_,.08,.10)
    ondule(m,-L_/2+.06,-l/2+.1,-L_/2+.06,l/2-.1,.16,h-.12,.278,.03);box(m,L_/2-.05,-.59,h/2,.05,1.12,h-.28);box(m,L_/2-.05,.59,h/2,.05,1.12,h-.28)
    for y in(-.95,-.28,.28,.95):cyl(CHR,(L_/2+.0,y,.18),(L_/2+.0,y,h-.16),.018,10);box(CHR,L_/2+.01,y+.10,1.15,.02,.22,.035)
    M=Matrix.Translation((cx,cy,z-.02))@Matrix.Rotation(rz,4,'Z');bpy.context.view_layer.update()
    for o in set(sc.collection.all_objects)-before:o.matrix_world=M@o.matrix_world
# logo
im=bpy.data.images.load(LOGO);px=np.array(im.pixels[:]).reshape(im.size[1],im.size[0],4);ys,xs=np.where(px[:,:,3]>.15);U=(xs.min()/im.size[0],ys.min()/im.size[1],xs.max()/im.size[0],ys.max()/im.size[1]);AS_=(xs.max()-xs.min())/(ys.max()-ys.min())
LG,t,b=base('logo',r=.4);ti=nd(t,'TexImage');ti.image=im;tr=nd(t,'BsdfTransparent');mx=nd(t,'MixShader');t.links.new(ti.outputs[0],b.inputs['Base Color']);t.links.new(ti.outputs[1],mx.inputs[0]);t.links.new(tr.outputs[0],mx.inputs[1]);t.links.new(b.outputs[0],mx.inputs[2]);t.links.new(mx.outputs[0],t.nodes['Material Output'].inputs[0])
def logo(c,w,r):
    c,r=Vector(c),Vector(r);h=w/AS_;o=obj('logo',[tuple(c-r*w/2-Vector((0,0,h/2))),tuple(c+r*w/2-Vector((0,0,h/2))),tuple(c+r*w/2+Vector((0,0,h/2))),tuple(c-r*w/2+Vector((0,0,h/2)))],[(0,1,2,3)],LG);u=o.data.uv_layers.new()
    for i,q in enumerate(((U[0],U[1]),(U[2],U[1]),(U[2],U[3]),(U[0],U[3]))):u.data[i].uv=q
# semi-remorque du team, garee en travers de la cour ; face visible = +y
def roue(x,y,r=.50,w=.28):cyl(RUB,(x,y-w/2,r-.02),(x,y+w/2,r-.02),r,40);cyl(CHR,(x,y+w/2-.02,r-.02),(x,y+w/2+.012,r-.02),r*.58,28);cyl(BKM,(x,y+w/2,r-.02),(x,y+w/2+.05,r-.02),r*.20,20);[cyl(CHR,(x+math.cos(a)*r*.38,y+w/2,r-.02+math.sin(a)*r*.38),(x+math.cos(a)*r*.38,y+w/2+.03,r-.02+math.sin(a)*r*.38),.022,8) for a in np.linspace(0,math.tau,11)[:-1]]
tx,ty=-8.6,-17.0
box(BK,tx,ty,2.55,12.4,2.5,2.95,bev=.07);box(BKM,tx,ty,1.02,12.2,2.3,.16);box(RED,tx,ty+1.256,1.35,12.3,.012,.10,bev=.002);box(CHR,tx,ty+1.256,4.0,12.4,.02,.05,bev=.004)
box(BKM,tx+.6,ty+1.18,.66,5.2,.05,.62,bev=.02)
for x in(tx-4.9,tx-3.65,tx-2.4):roue(x,ty+1.05);box(BKM,x,ty+.95,1.10,1.12,.55,.05)
for x in(tx+3.9,):box(CHR,x,ty+1.0,.48,.13,.13,.95);box(CHR,x,ty+1.0,.02,.32,.3,.04)
logo((tx+.2,ty+1.268,2.75),6.6,(-1,0,0))
box(VIT,tx+4.6,ty+1.262,2.75,1.7,.015,.8,bev=.006);box(CHR,tx+4.6,ty+1.258,2.75,1.8,.012,.9,bev=.005)
for x in np.arange(tx-5.8,tx+6,1.3):box(ORA,x,ty+1.262,1.18,.10,.02,.035,bev=.004)
# auvent, tables, caisses
container(CONT,8.6,-16.6,math.pi+.0);container(CONT2,8.9,-16.5,math.pi,2.61);container(CONT2,15.2,-15.6,math.pi/2+.03)
for k,(x,y) in enumerate(((3.9,-14.9),(4.35,-15.25),(3.95,-15.6))):
    for q in range(4-k):bpy.ops.mesh.primitive_torus_add(major_radius=.265,minor_radius=.075,location=(x+random.uniform(-.02,.02),y,.06+q*.125),major_segments=40,minor_segments=12);bpy.context.object.data.materials.append(RUB)
def cone(x,y):cyl(ORA,(x,y,-.01),(x,y,.02),.17,4);bpy.ops.mesh.primitive_cone_add(vertices=24,radius1=.115,radius2=.02,depth=.44,location=(x,y,.24));bpy.context.object.data.materials.append(ORA);bpy.ops.mesh.primitive_cone_add(vertices=24,radius1=.080,radius2=.055,depth=.10,location=(x,y,.27));bpy.context.object.data.materials.append(WHT)
for p in((6.6,-13.1),(2.6,-15.6),(-15.4,-13.4),(-13.9,-13.0)):cone(*p)
def palette(x,y,n,rz=0):
    for q in range(n):
        for k in range(7):a=-.55+k*.183;box(WOOD,x+math.cos(rz)*a,y+math.sin(rz)*a,.12+q*.145,.10,.8,.022,rz,.002)
        for k in(-1,0,1):box(WOOD,x-math.sin(rz)*k*.35,y+math.cos(rz)*k*.35,.055+q*.145,1.2,.09,.09,rz,.003)
palette(-15.6,-15.4,5,.08);palette(-17.2,-15.2,2,-.1)
# --- bordure, grillage, terrain
box(CON,-5,-19.28,.05,60,.16,.17,bev=.02)
GAL,_,_=base('galva',(.36,.37,.38),.45,.6)
for i in range(24):x=-34+i*2.5;cyl(GAL,(x,-19.75,-.1),(x,-19.75,2.05),.03,10)
for z in(.12,2.0):cyl(GAL,(-34,-19.75,z),(24,-19.75,z),.016,8)
MA,t,b=base('maille',(.33,.34,.35),.5,.5);uvw=pos(t);s=nd(t,'SeparateXYZ');t.links.new(uvw,s.inputs[0])
def mt(op,a,b_=None):
    n=nd(t,'Math');n.operation=op
    for i,q in enumerate((a,b_)):
        if q is None:continue
        if isinstance(q,(int,float)):n.inputs[i].default_value=q
        else:t.links.new(q,n.inputs[i])
    return n.outputs[0]
p1=mt('ADD',s.outputs[0],s.outputs[2]);p2=mt('SUBTRACT',s.outputs[0],s.outputs[2]);f1=mt('LESS_THAN',mt('PINGPONG',mt('MULTIPLY',p1,1/.075),.5),.036);f2=mt('LESS_THAN',mt('PINGPONG',mt('MULTIPLY',p2,1/.075),.5),.036);tr=nd(t,'BsdfTransparent');mx=nd(t,'MixShader');t.links.new(mt('MAXIMUM',f1,f2),mx.inputs[0]);t.links.new(tr.outputs[0],mx.inputs[1]);t.links.new(b.outputs[0],mx.inputs[2]);t.links.new(mx.outputs[0],t.nodes['Material Output'].inputs[0])
obj('maille',[(-34,-19.75,.1),(24,-19.75,.1),(24,-19.75,2.0),(-34,-19.75,2.0)],[(0,1,2,3)],MA)
P=[(-46,-34),(-30,-27),(-14,-26),(0,-28),(14,-26),(30,-31),(38,-42),(20,-52),(4,-42),(-12,-46),(-28,-58),(-46,-50)]
def cat(p,n=50):
    o=[];k=len(p)
    for i in range(k):
        a,b,c,d=[np.array(p[(i+j-1)%k],float) for j in range(4)]
        for u in np.linspace(0,1,n,endpoint=False):o.append(.5*((2*b)+(-a+c)*u+(2*a-5*b+4*c-d)*u*u+(-a+3*b-3*c+d)*u**3))
    return np.array(o)
T=cat(P);S=np.cumsum(np.r_[0,np.linalg.norm(np.diff(T,axis=0),axis=1)]);KJ=[(s,w,a) for s,w,a in((22,3.6,1.7),(40,4.6,2.3),(54,2.4,1.0),(59,2.4,1.0),(64,2.4,1.0),(69,2.4,1.0),(92,5.0,2.6),(120,4,1.9),(150,4.5,2.3),(176,2.6,1.1),(181,2.6,1.1),(186,2.6,1.1),(215,5,2.6),(240,4,1.8))]
def height(x,y):
    d=np.hypot(T[:,0]-x,T[:,1]-y);i=int(d.argmin());e=d[i];s=S[i];tr=max(0,1-max(0,e-3.0)/1.4);k=min(1,max(0,(-20-y)/9))
    h=N.noise(Vector((x*.04,y*.04,1)))*1.1*k+N.noise(Vector((x*.35,y*.35,4)))*.05*k;j=0
    if e<11:
        for c,w,a in KJ:q=abs(s-c)/w;j+=a*(1 if q<.22 else max(0,1-(q-.22)/.78))
    r=math.hypot(x,y+20);hl=0 if r<95 else (r-95)**1.12*.055*(1+.7*N.noise(Vector((x*.010,y*.010,7))))
    return h*(1-.6*tr)+j*max(0,1-max(0,e-3.0)/3.0)+.6*math.exp(-((e-4.8)/1.0)**2)*(1 if e<9 else 0)*k-.1*tr+hl-.05,max(tr,min(1,j*max(0,1-max(0,e-3)/3)*1.4))
GR,t,b=base('terrain',r=.95,spec=.15);L=t.links.new;at=nd(t,'VertexColor');at.layer_name='c'
ga=image(t,D+'app/public/grass.jpg',.28).outputs[0];gb=image(t,D+'app/public/grass.jpg',.043).outputs[0];gc=mix(t,.5,ga,gb);gc=mix(t,1.,gc,ramp(t,noise(t,.10,5),(.3,(.62,.66,.52)),(.7,(1.05,.98,.72))),'MULTIPLY')
da=image(t,D+'app/public/dirt_color.jpg',.33).outputs[0];dc=mix(t,1.,da,ramp(t,noise(t,.5,6),(.3,(.80,.66,.52)),(.7,(1.25,1.0,.78))),'MULTIPLY')
fa=nd(t,'Math');fa.operation='ADD';L(at.outputs[0],fa.inputs[0]);nz=nd(t,'Math');nz.operation='MULTIPLY_ADD';L(noise(t,1.8,6,.7),nz.inputs[0]);nz.inputs[1].default_value=.9;nz.inputs[2].default_value=-.45;L(nz.outputs[0],fa.inputs[1]);c=mix(t,ramp(t,fa.outputs[0],(.38,(0,0,0)),(.55,(1,1,1))),gc,dc);L(c,b.inputs['Base Color']);bu=nd(t,'Bump',Strength=.6,Distance=.08);L(noise(t,9,8,.7),bu.inputs['Height']);L(bu.outputs[0],b.inputs['Normal']);haze(GR)
xs_=np.unique(np.r_[np.linspace(-260,-62,50),np.linspace(-60,52,330),np.linspace(55,260,50)]);ys_=np.unique(np.r_[np.linspace(-19.36,-64,190),np.linspace(-65,-330,60)])[::-1]
vs=[];cs=[]
for y in ys_:
    for x in xs_:h,tr=height(x,y);vs.append((x,y,h));cs.append((tr,0,0,1))
nx=len(xs_);fs=[(j*nx+i,(j+1)*nx+i,(j+1)*nx+i+1,j*nx+i+1) for j in range(len(ys_)-1) for i in range(nx-1)]
o=obj('terrain',vs,fs,GR,True);ca=o.data.color_attributes.new('c','FLOAT_COLOR','POINT');ca.data.foreach_set('color',np.array(cs,'f4').ravel())
if o.data.polygons[0].normal.z<0:o.data.flip_normals()
# cote ouest de la cour : herbe, haie, batiment voisin
WG,t,b=base('herbe',r=.95,spec=.15);t.links.new(mix(t,.5,image(t,D+'app/public/grass.jpg',.30).outputs[0],image(t,D+'app/public/grass.jpg',.05).outputs[0]),b.inputs['Base Color'])
ondule(BARD,-23.0,16,-23.0,-9.5,.35,5.6,.32,.035);box(CON,-23.05,3.2,.16,.24,25.6,.38);box(BKM,-23.0,3.2,5.68,.3,25.8,.18)
box(BKM,-22.93,-1.2,1.5,.08,3.4,3.05);ondule(BARD,-22.88,.4,-22.88,-2.8,.02,2.9,.10,.018)
box(BKM,-22.9,-5.6,1.08,.08,1.06,2.16);box(BARD,-22.86,-5.6,1.06,.04,.94,2.06)
for y in(5.4,8.2):box(BKM,-22.93,y,2.6,.06,1.8,1.1);box(VIT,-22.90,y,2.6,.03,1.66,.96)
logo((-22.80,-1.2,4.2),3.6,(0,1,0))
container(CONT,-19.6,6.6,math.pi/2);palette(-18.9,1.9,4,.1)
for q in range(4):bpy.ops.mesh.primitive_torus_add(major_radius=.265,minor_radius=.075,location=(-20.9,-3.2+.01*q,.06+q*.125));bpy.context.object.data.materials.append(RUB)
cone(-14.4,-1.4);line(-13,-2.9,-21,-2.9);line(-13,-5.9,-21,-5.9)
ondule(BARD,-11.05,-6.0,-17.2,-6.0,.0,4.6,.32,.03);box(BKM,-14.1,-6.0,4.66,6.4,.2,.12)
obj('h1',[(24,-19.4,-.03),(260,-19.4,-.03),(260,90,-.03),(24,90,-.03)],[(0,1,2,3)],WG);obj('h2',[(-260,-19.4,-.03),(-34,-19.4,-.03),(-34,90,-.03),(-260,90,-.03)],[(0,1,2,3)],WG);obj('h3',[(-34,12,-.03),(24,12,-.03),(24,90,-.03),(-34,90,-.03)],[(0,1,2,3)],WG)
# banderoles, portique de depart, mats
for k,x in enumerate((-21,-16.8,-12.6,3.5,7.7,11.9)):
    y=-23.4;z=height(x,y)[0];box((BK,RED,WHT)[k%3],x,y,z+.62,3.9,.05,.95,0,.02)
    if k%3!=2:logo((x,y+.035,z+.62),2.1,(-1,0,0))
def mast(x,y):z=height(x,y)[0];cyl(GAL,(x,y,z),(x,y,z+9),.09,12);box(BKM,x,y+.12,z+9,1.9,.22,.5);[box(WHT,x+q*.45,y+.24,z+9,.36,.05,.34) for q in(-1.5,-.5,.5,1.5)]
mast(-26,-30);mast(17,-29.5);mast(-2,-49)
i0=int(np.searchsorted(S,150));pt=T[i0];z=height(pt[0]+7,pt[1])[0]
for s in(-1,1):box(BKM,pt[0]+s*6,pt[1],z+2.4,.35,.35,5.2)
box(BK,pt[0],pt[1],z+4.6,13,.4,1.5);logo((pt[0],pt[1]+.21,z+4.6),4.6,(-1,0,0))
for i in range(0,len(T),11):
    d=T[(i+1)%len(T)]-T[i];d/=np.linalg.norm(d);n=np.array([-d[1],d[0]])
    for s in(-1,1):p=T[i]+n*s*5.6;z=height(*p)[0];box(WHT if (i//11)%2 else RED,p[0],p[1],z+.4,.06,.06,.85,0,0)
# --- arbres
def feuille(n,tint=(1,1,1)):
    m,t,b=base('f_'+n,r=.7,spec=.08);i=nd(t,'TexImage');i.image=bpy.data.images.load(D+'lib/assets/leaves/%s_color.png'%n,check_existing=True);L=t.links.new;oi=nd(t,'ObjectInfo');hs=nd(t,'HueSaturation');hs.inputs['Saturation'].default_value=1.45;mr=nd(t,'MapRange');mr.inputs['To Min'].default_value=.75;mr.inputs['To Max'].default_value=1.25;L(oi.outputs['Random'],mr.inputs[0]);L(mr.outputs[0],hs.inputs['Value']);L(i.outputs[0],hs.inputs['Color']);c=mix(t,1.,hs.outputs[0],tint,'MULTIPLY');L(c,b.inputs['Base Color']);tl=nd(t,'BsdfTranslucent');L(c,tl.inputs[0]);m1=nd(t,'MixShader');m1.inputs[0].default_value=.45;L(b.outputs[0],m1.inputs[1]);L(tl.outputs[0],m1.inputs[2]);tr=nd(t,'BsdfTransparent');mx=nd(t,'MixShader');gt=nd(t,'Math');gt.operation='GREATER_THAN';gt.inputs[1].default_value=.45;L(i.outputs[1],gt.inputs[0]);L(gt.outputs[0],mx.inputs[0]);L(tr.outputs[0],mx.inputs[1]);L(m1.outputs[0],mx.inputs[2]);L(mx.outputs[0],t.nodes['Material Output'].inputs[0]);return haze(m)
def ecorce(n):
    m,t,b=base('e_'+n,r=.9,spec=.2);i=nd(t,'TexImage');i.image=bpy.data.images.load(D+'lib/assets/bark/%s_color_1k.jpg'%n,check_existing=True);t.links.new(i.outputs[0],b.inputs['Base Color']);return haze(m)
FL={k:feuille(k,q) for k,q in(('oak',(.95,1.25,.16)),('ash',(.80,1.15,.14)),('aspen',(.62,1.0,.22)),('pine',(.55,.85,.22)))};EC={k:ecorce(k) for k in('oak','birch','pine')}
def tree(n):
    d=json.load(open('../dl/ez/t_%s.json'%n));ms=[]
    P_=[];F_=[];UV_=[];MI=[];o=0
    for k,key in enumerate('bl'):
        g=d[key];p=np.array(g['p'],'f4').reshape(-1,3)[:,[0,2,1]]*np.array([1,-1,1],'f4');P_.append(p);f=np.array(g['i']).reshape(-1,3);F_.append(f+o);o+=len(p);UV_.append(np.array(g['u'],'f4').reshape(-1,2));MI+=[k]*len(f)
    p=np.vstack(P_);f=np.vstack(F_);u=np.vstack(UV_);h=p[:,2].max();p/=h;me=bpy.data.meshes.new(n);me.from_pydata(p.tolist(),[],f.tolist());me.materials.append(EC[d['bark']] if d['bark'] in EC else EC['oak']);me.materials.append(FL[d['leaf']]);me.polygons.foreach_set('material_index',MI);l=me.uv_layers.new();l.data.foreach_set('uv',u[f.ravel()].ravel());me.polygons.foreach_set('use_smooth',[True]*len(me.polygons));return me
TR={n:tree(n) for n in('Oak_Large','Oak_Medium','Ash_Large','Ash_Medium','Aspen_Medium','Aspen_Large','Pine_Large','Pine_Medium','Bush_1','Bush_2')}
def inst(n,x,y,h,z=None):
    o=bpy.data.objects.new(n,TR[n]);o.location=(x,y,(height(x,y)[0] if z is None else z)-.1);s=h;o.scale=(s*random.uniform(.9,1.1),s*random.uniform(.9,1.1),s);o.rotation_euler=(0,0,random.random()*6.3);sc.collection.objects.link(o)
fe=['Oak_Large','Oak_Medium','Ash_Large','Ash_Medium','Aspen_Large','Aspen_Medium'];
for i in range(330): # lisiere
    x=-150+300*random.random();y=-66-6*N.noise(Vector((x*.05,1,1)))-26*random.random()**1.5;inst(random.choice(fe+['Pine_Large']*2),x,y,random.uniform(9,16))
for i in range(260):x=-150+300*random.random();inst(random.choice(('Bush_1','Bush_2')),x,-63-5*N.noise(Vector((x*.05,1,1)))+random.uniform(-3,2),random.uniform(1.6,3.4))
for i in range(300):x=random.uniform(-230,230);y=random.uniform(-110,-230);inst(random.choice(fe+['Pine_Large','Pine_Medium']*2),x,y,random.uniform(10,17))
for x,y,h,n in((-36,-24,9,'Oak_Large'),(-42,-28,11,'Ash_Large'),(26,-22.5,8,'Aspen_Large'),(33,-25,10,'Oak_Medium'),(9,-62,12,'Pine_Large'),(-20,-61,13,'Pine_Medium')):inst(n,x,y,h)
for i in range(26):inst(random.choice(fe),random.uniform(-44,-29),-14+i*1.6,random.uniform(8,12),0)
for i in range(70):a=random.uniform(-17,70);inst(random.choice(fe),29+random.uniform(0,30),a,random.uniform(8,13),0);inst(random.choice(('Bush_1','Bush_2')),26.5+random.uniform(0,2),a,random.uniform(1.6,3),0)
for i in range(110):inst(random.choice(fe),random.uniform(-80,24),random.uniform(34,80),random.uniform(8,14),0)
# --- ciel, soleil
w=bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;t=w.node_tree;L=t.links.new;sk=nd(t,'TexSky')
try:sk.sky_type='MULTIPLE_SCATTERING'
except Exception:sk.sky_type='NISHITA'
sk.sun_elevation=math.radians(40);sk.sun_disc=False
SA=math.radians(38) # azimut du soleil : 0 = +x, vers +y
sk.sun_rotation=math.pi/2-SA
tc=nd(t,'TexCoord');sp=nd(t,'SeparateXYZ');L(tc.outputs['Generated'],sp.inputs[0]);dv=nd(t,'VectorMath');dv.operation='DIVIDE';ad=nd(t,'Math');ad.operation='ADD';ad.inputs[1].default_value=.12;L(sp.outputs[2],ad.inputs[0]);cb=nd(t,'CombineXYZ');[L(ad.outputs[0],cb.inputs[i]) for i in range(3)];L(tc.outputs['Generated'],dv.inputs[0]);L(cb.outputs[0],dv.inputs[1])
cn=nd(t,'TexNoise',Scale=.95,Detail=12,Roughness=.56,Distortion=.35);L(dv.outputs[0],cn.inputs['Vector']);cr=nd(t,'ValToRGB');cr.color_ramp.elements[0].position=.50;cr.color_ramp.elements[1].position=.74;L(cn.outputs['Fac'],cr.inputs[0])
fd=nd(t,'MapRange');fd.inputs['From Min'].default_value=.02;fd.inputs['From Max'].default_value=.22;L(sp.outputs[2],fd.inputs[0]);ml=nd(t,'Math');ml.operation='MULTIPLY';L(cr.outputs[0],ml.inputs[0]);L(fd.outputs[0],ml.inputs[1]);ml2=nd(t,'Math');ml2.operation='MULTIPLY';ml2.inputs[1].default_value=.85;L(ml.outputs[0],ml2.inputs[0])
sm=nd(t,'VectorMath');sm.operation='SCALE';sm.inputs['Scale'].default_value=float(sys.argv[5]) if len(sys.argv)>5 else .16;hs_=nd(t,'HueSaturation');hs_.inputs['Saturation'].default_value=1.0;L(sk.outputs[0],hs_.inputs['Color']);L(hs_.outputs[0],sm.inputs[0]);mi=nd(t,'Mix');mi.data_type='RGBA';L(ml2.outputs[0],mi.inputs[0]);L(sm.outputs[0],mi.inputs[6]);mi.inputs[7].default_value=(.95,.97,1.0,1);L(mi.outputs[2],t.nodes['Background'].inputs[0]);t.nodes['Background'].inputs[1].default_value=1
su=bpy.data.lights.new('s','SUN');su.energy=4.0;su.angle=.012;su.color=(1,.94,.84);so=bpy.data.objects.new('s',su);sc.collection.objects.link(so);e=math.radians(40);so.rotation_euler=Vector((math.cos(e)*math.cos(SA),math.cos(e)*math.sin(SA),math.sin(e))).to_track_quat('Z','Y').to_euler()

def dirsun(az,el):so.rotation_euler=Vector((math.cos(el)*math.cos(az),math.cos(el)*math.sin(az),math.sin(el))).to_track_quat('Z','Y').to_euler()
bg=t.nodes['Background']
def lampe(k,x,y,z,e,c,tx,ty,**a):
    l=bpy.data.lights.new('p',k);l.energy=e;l.color=c
    for q,v in a.items():setattr(l,q,v)
    o=bpy.data.objects.new('p',l);sc.collection.objects.link(o);o.location=(x,y,z);o.rotation_euler=(Vector((x,y,z))-Vector((tx,ty,0))).to_track_quat('Z','Y').to_euler();return o
if MOOD=='soir':
    az=math.radians(-68);sk.sun_elevation=math.radians(3.2);sk.sun_rotation=math.pi/2-az;dirsun(az,math.radians(9));su.energy=3.4;su.color=(1,.50,.20);su.angle=.03;mi.inputs[7].default_value=(1.0,.50,.34,1);sm.inputs['Scale'].default_value=.30;hs_.inputs['Saturation'].default_value=1.25;L(mix(t,1.,mi.outputs[2],(1.32,.93,.66),'MULTIPLY'),bg.inputs[0])
elif MOOD=='nuit':
    dirsun(math.radians(-150),math.radians(45));su.energy=.05;su.color=(.55,.70,1)
    rs=nd(t,'ValToRGB');e_=rs.color_ramp.elements;e_[0].position=0;e_[0].color=(.020,.026,.046,1);e_[1].position=.55;e_[1].color=(.0022,.0040,.0125,1);L(sp.outputs[2],rs.inputs[0])
    vo=nd(t,'TexVoronoi',Scale=230.);L(tc.outputs['Generated'],vo.inputs['Vector']);st=nd(t,'ValToRGB');q_=st.color_ramp.elements;q_[0].position=.055;q_[0].color=(1,1,1,1);q_[1].position=.11;q_[1].color=(0,0,0,1);L(vo.outputs['Distance'],st.inputs[0]);wn=nd(t,'SeparateColor');L(vo.outputs['Color'],wn.inputs[0]);p_=nd(t,'Math');p_.operation='POWER';p_.inputs[1].default_value=2.6;L(wn.outputs[0],p_.inputs[0]);f_=nd(t,'Math');f_.operation='MULTIPLY';L(p_.outputs[0],f_.inputs[0]);L(fd.outputs[0],f_.inputs[1]);g_=mix(t,f_.outputs[0],(0,0,0),st.outputs[0]);L(mix(t,1.,rs.outputs[0],g_,'ADD'),bg.inputs[0])
    GLOW,_,b_=base('proj',(1,1,1));b_.inputs['Emission Color'].default_value=(1,.96,.86,1);b_.inputs['Emission Strength'].default_value=26
    for x,y,tx,ty in((-24,-38,-8,-33),(13,-41,3,-34),(-6,-57,-4,-40)):
        z=height(x,y)[0];cyl(BKM,(x,y,z),(x,y,z+11),.10,12);d=Vector((tx-x,ty-y,0)).normalized();rz=math.atan2(d.y,d.x)+math.pi/2
        for i in(-1,0,1):box(BKM,x+math.cos(rz)*i*.62,y+math.sin(rz)*i*.62,z+11,.54,.16,.42,rz);box(GLOW,x+math.cos(rz)*i*.62+d.x*.10,y+math.sin(rz)*i*.62+d.y*.10,z+11,.46,.03,.34,rz,0)
        lampe('SPOT',x+d.x*.3,y+d.y*.3,z+11,9000,(1,.95,.84),tx,ty,spot_size=2.0,spot_blend=.7,shadow_soft_size=.35)
    lampe('AREA',-2.7,-6.4,3.9,150,(1,.90,.74),-2.7,-10.5,shape='RECTANGLE',size=4.,size_y=.2);lampe('AREA',-11.4,-4.36,3.2,55,(1,.90,.74),-14,-4.36,shape='RECTANGLE',size=1.6,size_y=.2)
elif MOOD=='pluie':
    su.energy=.0;rs=nd(t,'ValToRGB');e_=rs.color_ramp.elements;e_[0].position=.0;e_[0].color=(.50,.54,.59,1);e_[1].position=.6;e_[1].color=(.27,.31,.37,1);nn=nd(t,'TexNoise',Scale=.7,Detail=9,Roughness=.55,Distortion=.5);L(dv.outputs[0],nn.inputs['Vector']);nr=nd(t,'MapRange');nr.inputs['From Min'].default_value=.3;nr.inputs['From Max'].default_value=.7;nr.inputs['To Min'].default_value=.74;nr.inputs['To Max'].default_value=1.12;L(nn.outputs['Fac'],nr.inputs[0]);L(sp.outputs[2],rs.inputs[0]);L(mix(t,1.,rs.outputs[0],nr.outputs[0],'MULTIPLY'),bg.inputs[0])
    for m_ in bpy.data.materials:
        for b_ in(m_.node_tree.nodes if m_.node_tree else ()):
            if b_.type!='BSDF_PRINCIPLED':continue
            r_=b_.inputs['Roughness']
            if not r_.links:r_.default_value*=.55
            if m_==AS:
                T_=m_.node_tree;ln=T_.links.new;fl=ramp(T_,noise(T_,.55,5,.55),(.47,(0,0,0)),(.56,(1,1,1)));src=b_.inputs['Base Color'].links[0].from_socket;ln(mix(T_,1.,src,(.50,.51,.53),'MULTIPLY'),b_.inputs['Base Color']);mm=nd(T_,'MapRange');mm.inputs['To Min'].default_value=.32;mm.inputs['To Max'].default_value=.02;ln(fl,mm.inputs[0]);ln(mm.outputs[0],r_)
# batiment : seulement son ombre
o=box(BKM,-3,-1.4,2.3,16,9.1,4.6);o.visible_camera=False
c=bpy.data.cameras.new('c');cam=bpy.data.objects.new('c',c);sc.collection.objects.link(cam);sc.camera=cam
sc.render.engine='CYCLES';sc.cycles.samples=SP;sc.cycles.use_denoising=True;sc.cycles.max_bounces=5;sc.cycles.transparent_max_bounces=24;sc.cycles.adaptive_threshold=.03;sc.cycles.caustics_reflective=False
if VUE[:3]=='sol':
    c.type='ORTHO';cam.location=(-2.7,-10.03,8) if VUE=='sol' else (-15.05,-3.0,8);cam.rotation_euler=(0,0,0);c.ortho_scale=16 if VUE=='sol' else 8;sc.render.resolution_x=W;sc.render.resolution_y=W//2 if VUE=='sol' else W;c.clip_end=8.4
    for o in sc.objects:
        if o.type=='MESH' and o.name not in('cour',) and not o.name.startswith('l') :o.visible_camera=False
else:
    if VUE=='sud':cam.location=(-2.7,-6.05,1.6);cam.rotation_euler=(math.pi/2,0,math.pi)
    else:cam.location=(-11.1,-4.36,1.6);cam.rotation_euler=(math.pi/2,0,math.pi/2)
    c.type='PANO';p=c if hasattr(c,'panorama_type') else c.cycles;p.panorama_type='EQUIRECTANGULAR';p.longitude_min=-math.pi/2;p.longitude_max=math.pi/2;p.latitude_min=math.radians(-12);p.latitude_max=math.radians(38);sc.render.resolution_x=W;sc.render.resolution_y=round(W*50/180);c.clip_end=2000
sc.view_settings.view_transform='AgX';sc.view_settings.look='AgX - Medium High Contrast';sc.view_settings.exposure={'soir':.35,'nuit':1.5,'pluie':.75}[MOOD]
pass
sc.render.filepath=OUT;bpy.ops.render.render(write_still=True)
