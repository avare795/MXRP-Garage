import bpy,bmesh,math,random,os,struct
import numpy as np
from mathutils import Matrix,Vector
random.seed(4)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
LOGO='logos/Logo MXRP MODING sur fond transparent-1.png'
MATS={};WEAR={'anthracite':.16,'noir':.10,'gris':.22,'rouge':.22,'bleu':.2,'jaune':.2,'blanc':.0,'vert':.12}
import json
def mat(n,c,rough=.5,metal=0,emit=0,noise=0,scale=30,bump=0,img=None,alpha=False,spec=.5):
    m=bpy.data.materials.new(n);m.use_nodes=True;t=m.node_tree;b=t.nodes['Principled BSDF'];b.inputs['Base Color'].default_value=(*c,1);b.inputs['Roughness'].default_value=rough;b.inputs['Metallic'].default_value=metal;b.inputs['Specular IOR Level'].default_value=spec
    if emit:b.inputs['Emission Color'].default_value=(*c,1);b.inputs['Emission Strength'].default_value=emit
    if noise:
        g=t.nodes.new('ShaderNodeNewGeometry');x=t.nodes.new('ShaderNodeTexNoise');x.inputs['Scale'].default_value=scale;x.inputs['Detail'].default_value=8;x.inputs['Roughness'].default_value=.62;t.links.new(g.outputs['Position'],x.inputs['Vector'])
        r=t.nodes.new('ShaderNodeValToRGB');r.color_ramp.elements[0].position=.3;r.color_ramp.elements[1].position=.72
        r.color_ramp.elements[0].color=(*[v*(1-noise) for v in c],1);r.color_ramp.elements[1].color=(*[min(1,v*(1+noise)) for v in c],1);t.links.new(x.outputs['Fac'],r.inputs[0]);t.links.new(r.outputs[0],b.inputs['Base Color'])
    if metal>0:
        b.inputs['Metallic'].default_value=0;g=t.nodes.new('ShaderNodeNewGeometry');sp=t.nodes.new('ShaderNodeSeparateXYZ');t.links.new(g.outputs['Normal'],sp.inputs[0]);mr=t.nodes.new('ShaderNodeMapRange');mr.inputs[1].default_value=-1;t.links.new(sp.outputs[2],mr.inputs[0]);r=t.nodes.new('ShaderNodeValToRGB');e=r.color_ramp;e.elements[0].position=0;e.elements[1].position=1
        e.elements[0].color=(*[q*.42 for q in c],1);e.elements[1].color=(*[min(1,q*1.12) for q in c],1)
        for p_,v_ in((.30,.34),(.46,.20),(.52,.62),(.66,.92),(.84,.66)):e.elements.new(p_).color=(*[min(1,q*v_*1.15) for q in c],1)
        t.links.new(mr.outputs[0],r.inputs[0]);x=t.nodes.new('ShaderNodeTexNoise');x.inputs['Scale'].default_value=90;x.inputs['Detail'].default_value=6;t.links.new(g.outputs['Position'],x.inputs['Vector']);mm=t.nodes.new('ShaderNodeMix');mm.data_type='RGBA';mm.blend_type='OVERLAY';mm.inputs[0].default_value=.28;t.links.new(r.outputs[0],mm.inputs[6]);t.links.new(x.outputs['Fac'],mm.inputs[7]);t.links.new(mm.outputs[2],b.inputs['Base Color'])
    elif n in WEAR:
        g=t.nodes.new('ShaderNodeNewGeometry');bv=t.nodes.new('ShaderNodeBevel');bv.samples=6;bv.inputs['Radius'].default_value=.0045;dt=t.nodes.new('ShaderNodeVectorMath');dt.operation='DOT_PRODUCT';t.links.new(bv.outputs[0],dt.inputs[0]);t.links.new(g.outputs['Normal'],dt.inputs[1]);mr=t.nodes.new('ShaderNodeMapRange');mr.inputs[1].default_value=.995;mr.inputs[2].default_value=.90;t.links.new(dt.outputs['Value'],mr.inputs[0])
        x=t.nodes.new('ShaderNodeTexNoise');x.inputs['Scale'].default_value=24;x.inputs['Detail'].default_value=9;x.inputs['Roughness'].default_value=.7;t.links.new(g.outputs['Position'],x.inputs['Vector']);k_=t.nodes.new('ShaderNodeMath');k_.operation='MULTIPLY';t.links.new(mr.outputs[0],k_.inputs[0]);t.links.new(x.outputs['Fac'],k_.inputs[1])
        dr=t.nodes.new('ShaderNodeValToRGB');dr.color_ramp.elements[0].position=.35;dr.color_ramp.elements[1].position=.75;dr.color_ramp.elements[0].color=(*[v*.86 for v in c],1);dr.color_ramp.elements[1].color=(*[min(1,v*1.10+.002) for v in c],1);t.links.new(x.outputs['Fac'],dr.inputs[0])
        mx=t.nodes.new('ShaderNodeMix');mx.data_type='RGBA';t.links.new(k_.outputs[0],mx.inputs[0]);t.links.new(dr.outputs[0],mx.inputs[6]);mx.inputs[7].default_value=(*[min(1,v+WEAR[n]) for v in c],1);t.links.new(mx.outputs[2],b.inputs['Base Color'])
    if img:
        i=t.nodes.new('ShaderNodeTexImage');i.image=img if not isinstance(img,str) else bpy.data.images.load(img);i.extension='CLIP';u=t.nodes.new('ShaderNodeUVMap');u.uv_map='img';t.links.new(u.outputs[0],i.inputs[0])
        if alpha:
            mx=t.nodes.new('ShaderNodeMix');mx.data_type='RGBA';mx.inputs[6].default_value=(*c,1);t.links.new(i.outputs[1],mx.inputs[0]);t.links.new(i.outputs[0],mx.inputs[7]);src=mx.outputs[2]
        else:src=i.outputs[0]
        t.links.new(src,b.inputs['Base Color'])
        if emit:t.links.new(src,b.inputs['Emission Color'])
    MATS[n]=m;return n
W=mat('mur',(.74,.75,.76),.85,noise=.035,scale=2.5);W2=mat('mur_sombre',(.055,.06,.068),.6,noise=.08,scale=4);CE=mat('plafond',(.10,.105,.115),.9)
A=mat('anthracite',(.032,.036,.042),.38,noise=.06,scale=3);A2=mat('noir',(.012,.013,.015),.32);G=mat('gris',(.30,.31,.33),.45);AL=mat('alu',(.62,.63,.65),.32,.75);CH=mat('chrome',(.75,.76,.78),.16,.9);ST=mat('inox',(.55,.56,.58),.28,.8,noise=.06,scale=60)
TOP=mat('plan',(.56,.50,.42),.36,noise=.16,scale=9);RU=mat('caoutchouc',(.018,.018,.019),.85);RD=mat('rouge',(.55,.018,.022),.3);WH=mat('blanc',(.82,.82,.83),.35);YE=mat('jaune',(.75,.45,.02),.45);BL=mat('bleu',(.02,.10,.42),.4);GRN=mat('vert',(.03,.30,.07),.4);PL=mat('plastique',(.05,.055,.065),.5)
LED=mat('led',(1,.97,.92),.5,emit=26);LED2=mat('led_bandeau',(1,.95,.88),.5,emit=9);LEDR=mat('led_rouge',(1,.03,.03),.5,emit=5);SKY=mat('verre_jour',(.80,.90,1),.4,emit=2.2);GL=mat('verre',(.10,.12,.14),.06);WD=mat('lattes',(.20,.12,.07),.5,noise=.25,scale=14);CB=mat('carton',(.46,.32,.19),.85,noise=.08,scale=20);PER=mat('perfo',(.20,.21,.225),.42)
SCR=mat('ecran',(.01,.012,.016),.2,emit=1.4,img=LOGO,alpha=True);LGW=mat('logo_mur',(.012,.013,.015),.4,emit=0,img=LOGO,alpha=True);LGG=mat('logo_plaque',(.032,.036,.042),.38,img=LOGO,alpha=True)
GRP={}
def grp(n):
    if n not in GRP:GRP[n]=(bmesh.new(),[]);GRP[n][0].loops.layers.uv.new('img')
    return GRP[n]
cur='meuble'
X=Matrix.Identity(4)
def put(bm,m,smooth=False,M=None):
    g,ms=grp(cur)
    if m not in ms:ms.append(m)
    k=ms.index(m)
    for f in bm.faces:f.material_index=k;f.smooth=smooth
    bm.transform(X@(M or Matrix.Identity(4)));me=bpy.data.meshes.new('t');bm.to_mesh(me);bm.free();g.from_mesh(me);bpy.data.meshes.remove(me)
def box(m,x,y,z,w,d,h,bev=.003,rz=0,seg=1,rx=0,ry=0):
    bm=bmesh.new();bm.loops.layers.uv.new('img');bmesh.ops.create_cube(bm,size=1);bmesh.ops.scale(bm,vec=(w,d,h),verts=bm.verts)
    b=min(bev,w/3,d/3,h/3)
    if b>.0006:bmesh.ops.bevel(bm,geom=bm.edges[:],offset=b,segments=seg,profile=.6,affect='EDGES')
    put(bm,m,False,Matrix.Translation((x,y,z))@Matrix.Rotation(rz,4,'Z')@Matrix.Rotation(ry,4,'Y')@Matrix.Rotation(rx,4,'X'))
def rod(m,a,b,r,n=16,r2=None,cap=True,bev=0):
    a,b=Vector(a),Vector(b);d=b-a;bm=bmesh.new();bm.loops.layers.uv.new('img');bmesh.ops.create_cone(bm,cap_ends=cap,segments=n,radius1=r,radius2=r if r2 is None else r2,depth=d.length)
    if bev:bmesh.ops.bevel(bm,geom=[e for e in bm.edges if len(e.link_faces)==2 and e.calc_face_angle(0)>1],offset=bev,segments=1,affect='EDGES')
    q=d.to_track_quat('Z','Y').to_matrix().to_4x4();g=put;put(bm,m,True,Matrix.Translation((a+b)/2)@q)
def path(m,pts,r,n=12,closed=False):
    P=[Vector(p) for p in pts];bm=bmesh.new();bm.loops.layers.uv.new('img');rings=[];N=len(P);u=None
    for i,p in enumerate(P):
        t=(P[(i+1)%N if closed else min(i+1,N-1)]-P[i-1 if closed else max(i-1,0)]).normalized()
        if u is None:u=t.orthogonal().normalized()
        u=(u-t*u.dot(t)).normalized();v=t.cross(u);rings.append([bm.verts.new(p+r*(u*math.cos(j*math.tau/n)+v*math.sin(j*math.tau/n))) for j in range(n)])
    for i in range(N if closed else N-1):
        a,b=rings[i],rings[(i+1)%N]
        for j in range(n):bm.faces.new((a[j],a[(j+1)%n],b[(j+1)%n],b[j]))
    if not closed:bm.faces.new(rings[0][::-1]);bm.faces.new(rings[-1])
    put(bm,m,True)
def poly(m,pts,h,M,bev=.0012):
    bm=bmesh.new();bm.loops.layers.uv.new('img');vs=[bm.verts.new((p[0],p[1],0)) for p in pts];f=bm.faces.new(vs);r=bmesh.ops.extrude_face_region(bm,geom=[f]);bmesh.ops.translate(bm,vec=(0,0,h),verts=[v for v in r['geom'] if isinstance(v,bmesh.types.BMVert)]);bmesh.ops.recalc_face_normals(bm,faces=bm.faces)
    put(bm,m,False,M)
def quad(m,p,rep=(0,0,1,1)):
    bm=bmesh.new();u=bm.loops.layers.uv.new('img');f=bm.faces.new([bm.verts.new(q) for q in p])
    for l,t in zip(f.loops,((rep[0],rep[1]),(rep[2],rep[1]),(rep[2],rep[3]),(rep[0],rep[3]))):l[u].uv=t
    put(bm,m)
TXT=mat('textes',(.8,.8,.8),.55,img='../g8/textes.png');TP=mat('adhesif',(.42,.30,.16),.35);TR=json.load(open('../g8/textes.json'))
LAB=[]
def lab(k,c,w,n,up=None,h=None):
    q=TR[k];h=h or w/q[4];up0=up;LAB.append((k,tuple(X@Vector(c)),w,h,tuple((X.to_3x3()@Vector(n)).normalized()),tuple(X.to_3x3()@Vector(up or (0,0,1)))));c=Vector(c);n=Vector(n).normalized();up=Vector(up or (0,0,1)).normalized();r=up.cross(n).normalized();quad(TXT,[c-r*w/2-up*h/2,c+r*w/2-up*h/2,c+r*w/2+up*h/2,c-r*w/2+up*h/2],q[:4])
def band(k,x,y,z0,z1,r,a0=0,n=20):
    q=TR[k];bm=bmesh.new();u=bm.loops.layers.uv.new('img')
    for i in range(n):
        a,b=[a0+math.tau*j/n for j in(i,i+1)];f=bm.faces.new([bm.verts.new((x+r*math.cos(t),y+r*math.sin(t),z)) for t,z in((a,z0),(b,z0),(b,z1),(a,z1))])
        for l,(v,w) in zip(f.loops,((i/n,0),((i+1)/n,0),((i+1)/n,1),(i/n,1))):l[u].uv=(q[0]+(q[2]-q[0])*v,q[1]+(q[3]-q[1])*w)
    put(bm,TXT,True)
NL=0
AS=1440/435
def logo(m,c,w,n,pad=.0):
    """logo centre en c, largeur w, face vers n"""
    h=w/AS;c=Vector(c);n=Vector(n);up=Vector((0,0,1)) if abs(n.z)<.9 else Vector((0,1,0));r=up.cross(n).normalized();L=IMG
    quad(m,[c-r*w/2-up*h/2,c+r*w/2-up*h/2,c+r*w/2+up*h/2,c-r*w/2+up*h/2],L)
im=bpy.data.images.load(LOGO);px=np.array(im.pixels[:]).reshape(im.size[1],im.size[0],4);ys,xs=np.where(px[:,:,3]>.15);IMG=(xs.min()/im.size[0],ys.min()/im.size[1],xs.max()/im.size[0],ys.max()/im.size[1])
# ------------------------------------------------ coque
X0,X1,Y0,Y1,ZH=-11.,5.,-6.,3.2,4.1
cur='sol';quad('mur',[(X0,Y0,0),(X1,Y0,0),(X1,Y1,0),(X0,Y1,0)])
cur='coque'
def wall(m,a,b,z0,z1):quad(m,[(b[0],b[1],z0),(a[0],a[1],z0),(a[0],a[1],z1),(b[0],b[1],z1)])
wall(W,(X1,Y1),(X0,Y1),0,ZH);PY0,PY1,PH=-5.21,-3.51,2.30;wall(W,(X0,Y1),(X0,PY1),0,ZH);wall(W,(X0,PY0),(X0,Y0),0,ZH);wall(W,(X0,PY1),(X0,PY0),PH,ZH);wall(W,(X1,Y0),(X1,Y1),0,ZH)
DX0,DX1,DH=-5.2,-.2,3.1
wall(W,(X0,Y0),(DX0,Y0),0,ZH);wall(W,(DX1,Y0),(X1,Y0),0,ZH);wall(W,(DX0,Y0),(DX1,Y0),DH,ZH)
quad(CE,[(X0,Y1,ZH),(X1,Y1,ZH),(X1,Y0,ZH),(X0,Y0,ZH)])
# soubassement sombre + plinthe + filet
def skirt(a,b,n):
    a,b,n=Vector(a),Vector(b),Vector(n);c=(a+b)/2;L=(b-a).length;rz=math.atan2((b-a).y,(b-a).x)
    box(W2,c.x+n.x*.006,c.y+n.y*.006,.6,L,.012,1.2,0,rz);box(AL,c.x+n.x*.010,c.y+n.y*.010,1.207,L,.02,.014,.002,rz);box(A2,c.x+n.x*.012,c.y+n.y*.012,.05,L,.024,.10,.003,rz)
skirt((X0,Y0,0),(DX0-.12,Y0,0),(0,1,0));skirt((DX1+.12,Y0,0),(X1,Y0,0),(0,1,0));skirt((X1,Y0,0),(X1,Y1,0),(-1,0,0));skirt((X0,Y0,0),(X0,PY0-.10,0),(1,0,0));skirt((X0,PY1+.10,0),(X0,-3.3,0),(1,0,0))
# poutres + gaines + chemins de cables
for x in(-9.5,-6.5,-3.5,-.5,2.5):
    for z,h,w in((ZH-.02,.022,.2),(ZH-.17,.28,.014),(ZH-.32,.022,.2)):box(A2 if 0 else G,x,(Y0+Y1)/2,z,w,Y1-Y0,h,.002)
def ring(m,x,y,z,r,ax=(1,0,0),l=.05):a=Vector((x,y,z));rod(m,a-Vector(ax)*l/2,a+Vector(ax)*l/2,r,28)
DZ=3.585;rod(AL,(X0,-4.7,DZ),(X1,-4.7,DZ),.160,40)
for i in range(13):ring(ST,X0+.6+i*1.25,-4.7,DZ,.170,l=.045);ring(ST,X0+.6+i*1.25,-4.7,DZ,.164,l=.09)
for x in(-9.5,-6.5,-3.5,-.5,2.5):
    for s in(-1,1):rod(CH,(x,-4.7+s*.150,DZ),(x,-4.7+s*.150,3.79),.005,8)
for x in(-8.6,-5.2,-1.8,1.6):box(A2,x,-4.535,DZ-.02,.42,.03,.13,.004);[box(G,x,-4.517,DZ-.07+k*.025,.38,.012,.006,0) for k in range(5)]
for y in(-2.9,2.2):
    for s in(-.1,.1):box(G,(X0+X1)/2,y+s,3.66,X1-X0,.012,.05,.002)
    for i in range(40):box(G,X0+.2+i*.4,y,3.645,.018,.2,.01,0)
    for k in range(5):rod(A2 if k%2 else RD if k==2 else PL,(X0,y-.07+k*.034,3.662),(X1,y-.07+k*.034,3.662),.011,8)
# cadres lumineux suspendus au-dessus de chaque moto
for x in(0,-3,-6,-9):
    y=-.1;w,d=1.9,2.9;z=3.05
    for s in(-1,1):
        box(A2,x+s*w/2,y,z,.075,d+.075,.07,.004);box(LED,x+s*w/2,y,z-.037,.05,d,.008,0)
        box(A2,x,y+s*d/2,z,w,.075,.07,.004);box(LED,x,y+s*d/2,z-.037,w-.08,.05,.008,0)
        for q in(-1,1):rod(CH,(x+s*w/2,y+q*d/2*.8,z+.03),(x+s*w/2,y+q*d/2*.8,ZH),.0035,6)
# rampes allee
for x in(-9.5,-6.5,-3.5,-.5,2.5):
    box(A2,x+1.5 if x<2 else 3.75,-3.75,3.47,2.2 if x<2 else 1.6,.09,.06,.004);box(LED,x+1.5 if x<2 else 3.75,-3.75,3.437,2.15 if x<2 else 1.55,.06,.008,0)
# mur du fond gauche : panneau noir a lattes et logo
box(A2,X0+.03,.0-.15,1.75,.05,6.3,3.1,.004)
for i in range(64):
    y=-3.25+i*.1
    if -1.95<y<1.65:continue
    box(WD,X0+.075,y,1.75,.045,.052,3.06,.004)
box(A2,X0+.085,-.15,1.75,.06,3.55,3.06,.006)
pass
for s in(-1,1):box(LED2,X0+.062,-.15+s*1.80,1.75,.012,.014,3.02,0)
box(LED2,X0+.03,-.15,3.325,.03,6.2,.012,0)
# double porte du fond : cadre acier, imposte, bloc secours ; les vantaux tournent (plugin)
for y in(PY0-.05,PY1+.05):box(A2,X0+.0,y,PH/2,.20,.10,PH,.006);box(ST,X0+.102,y,PH/2,.004,.012,PH-.02,0)
box(A2,X0+.0,(PY0+PY1)/2,PH+.05,.20,PY1-PY0+.20,.10,.006);box(CH,X0+.02,(PY0+PY1)/2,.006,.24,PY1-PY0,.012,.003)
box(A2,X0+.05,(PY0+PY1)/2,PH+.235,.07,.46,.19,.012);box(GRN,X0+.088,(PY0+PY1)/2,PH+.235,.008,.42,.15,.004)
for q in(-.13,.13):quad(WH,[(X0+.0925,(PY0+PY1)/2+q+a*.05,PH+.235+b*.035) for a,b in((-1,-1),(1,-1),(1,1),(-1,1))])
cur='porte'
for sg,yh in((1,PY0),(-1,PY1)): # sg : du gond vers le milieu
    LW=(PY1-PY0)/2-.006;yc=yh+sg*(LW/2+.003);xx=X0-.045
    box(A,xx,yc,PH/2+.004,.050,LW-.004,PH-.022,.004)
    for f_ in(-1,1): # relief des deux faces
        xf=xx+f_*.0262
        for w_,h_,yy,zz in((LW-.03,.012,yc,PH-.035),(LW-.03,.012,yc,.335),(.012,PH-.40,yc-(LW/2-.020),PH/2+.16),(.012,PH-.40,yc+(LW/2-.020),PH/2+.16)):box(AL,xf,yy,zz,.004,w_ if h_<.1 else .012,h_,.001)
        box(CH,xf,yc,.175,.004,LW-.05,.27,.0015);[rod(ST,(xf,yc+a*(LW/2-.05),.175+b*.11),(xf+f_*.005,yc+a*(LW/2-.05),.175+b*.11),.006,10) for a in(-1,1) for b in(-1,1)]
        box(A2,xf,yc+sg*.02,1.58,.012,.40,.86,.012,seg=2);box(GL,xf+f_*.0045,yc+sg*.02,1.58,.006,.33,.79,.004)
        for k in range(3):box(A2,xf+f_*.002,yc+sg*.02,1.31+k*.27,.010,.33,.010,.002)
        box(YE,xf+f_*.0005,yc,.40,.003,LW-.05,.035,0)
    xi=xx+.026 # cote atelier : barre anti-panique et ferme-porte
    for a in(-1,1):box(A2,xi+.030,yc+a*(LW/2-.085),1.02,.060,.055,.13,.008,seg=2)
    rod(CH,(xi+.062,yc-(LW/2-.10),1.02),(xi+.062,yc+(LW/2-.10),1.02),.0155,20);box(RD,xi+.0625,yc,1.02,.036,.16,.024,.008,seg=2)
    box(ST,xi+.024,yh+sg*.20,PH-.105,.046,.24,.058,.006,seg=2);rod(CH,(xi+.03,yh+sg*.14,PH-.072),(xi+.03,yh+sg*.36,PH-.060),.0075,10)
    xo=xx-.026;path(CH,[(xo,yh+sg*(LW-.075),.86),(xo-.05,yh+sg*(LW-.075),.88),(xo-.058,yh+sg*(LW-.075),.93),(xo-.058,yh+sg*(LW-.075),1.17),(xo-.05,yh+sg*(LW-.075),1.22),(xo,yh+sg*(LW-.075),1.24)],.011,12)
    for z in(.30,1.15,2.0):rod(CH,(X0-.012,yh+sg*.004,z-.055),(X0-.012,yh+sg*.004,z+.055),.0125,14)
cur='coque'
# portail sectionnel vitre
box(A2,DX0-.06,Y0+.05,DH/2,.12,.2,DH,.006);box(A2,DX1+.06,Y0+.05,DH/2,.12,.2,DH,.006);box(A2,(DX0+DX1)/2,Y0+.05,DH+.06,DX1-DX0+.24,.2,.12,.006)
n=5;ph=DH/n;cols=4;cw=(DX1-DX0)/cols;cur='porte'
for i in range(n):
    z=ph*(i+.5);box(AL,(DX0+DX1)/2,Y0+.02,z-ph/2+.018,DX1-DX0,.045,.034,.004);box(AL,(DX0+DX1)/2,Y0+.02,z+ph/2-.018,DX1-DX0,.045,.034,.004);box(RU,(DX0+DX1)/2,Y0+.02,z+ph/2,DX1-DX0,.03,.006,0)
    for j in range(cols+1):
        xj=min(max(DX0+j*cw,DX0+.02),DX1-.02);box(AL,xj,Y0+.02,z,.042,.045,ph-.02,.004)
        for q in(-1,1):box(ST,xj,Y0+.045,z+q*(ph/2-.05),.075,.006,.05,.001)
    if i==0:box(G,(DX0+DX1)/2,Y0+.012,z,DX1-DX0,.02,ph-.06,0);[box(A,(DX0+DX1)/2,Y0+.024,z-.18+k*.09,DX1-DX0-.05,.006,.012,.002) for k in range(5)]
cur='lum'
for i in range(1,n):
    for j in range(cols):
        z=ph*(i+.5);quad(SKY,[(DX0+j*cw,Y0+.004,z-ph/2+.03),(DX0+(j+1)*cw,Y0+.004,z-ph/2+.03),(DX0+(j+1)*cw,Y0+.004,z+ph/2-.03),(DX0+j*cw,Y0+.004,z+ph/2-.03)][::-1])
cur='porte'
box(CH,-2.7,Y0+.06,.52,.34,.03,.03,.006);[box(A2,-2.7+q*.14,Y0+.045,.52,.03,.03,.05,.004) for q in(-1,1)];cur='coque'
for x in(DX0-.03,DX1+.03):box(G,x,Y0+1.6,DH+.2,.05,3.0,.08,.003)
box(A2,DX1+.45,Y0+.05,1.35,.16,.07,.24,.006);[rod(m,(DX1+.45,Y0+.08,1.43-k*.075),(DX1+.45,Y0+.10,1.43-k*.075),.022,16) for k,m in enumerate((GRN,WH,RD))]
# ------------------------------------------------ meubles : ligne d'etablis du fond
cur='meuble'
YF=2.56;YB=Y1
def drawer(x,z,w,h,m=A):
    box(m,x,YF-.008,z,w-.006,.02,h-.006,.003);box(AL,x,YF-.030,z+h/2-.028,w*.86,.022,.012,.003);box(A2,x,YF-.0195,z+h/2-.028,w*.86,.004,.018,0)
def base(x,w,kind):
    box(A2,x,(YF+YB)/2+.03,.05,w,YB-YF-.06,.10,.002);box(A,x,(YF+YB)/2,.485,w,YB-YF,.77,.002)
    if kind=='t':
        z=.105
        for h in(.13,.13,.15,.17,.185):drawer(x,.87-(z-.105)-h/2,w,h);z+=h
    else:
        for s in(-1,1):box(A,x+s*w/4,YF-.008,.487,w/2-.006,.02,.759,.003);box(AL,x+s*.045,YF-.03,.70,.014,.022,.22,.003)
def tall(x,w):
    box(A,x,(YF+YB)/2,1.34,w,YB-YF,2.48,.003);box(A2,x,YF+.04,.05,w,.05,.1,0)
    for s in(-1,1):box(A,x+s*w/4,YF-.008,1.34,w/2-.006,.02,2.46,.003);box(AL,x+s*.04,YF-.03,1.25,.014,.022,.5,.003)
def upper(x,w,glass=False):
    z,h,d=2.24,.62,.36;y=YB-d/2;box(A,x,y,z,w,d,h,.002)
    for s in(-1,1):
        if glass:box(A2,x+s*w/4,YB-d-.006,z,w/2-.006,.014,h-.006,.003);box(GL,x+s*w/4,YB-d-.0145,z,w/2-.07,.004,h-.07,0)
        else:box(A,x+s*w/4,YB-d-.006,z,w/2-.006,.018,h-.006,.003)
    box(AL,x,YB-d-.018,z-h/2+.012,w-.02,.014,.018,.002)
def wrench(x,z,L):
    M=Matrix.Translation((x,YB-.052,z))@Matrix.Rotation(math.pi/2,4,'X')@Matrix.Translation((0,0,-.004));w=L*.055;r=L*.10
    pts=[(-w,-L*.36),(-w,L*.30)]+[(-r*math.sin(a)*1.0,L*.38-r*math.cos(a)*.9) for a in np.linspace(.6,2.5,6)]+[(-r*.38,L*.47),(-r*.38,L*.37),(r*.38,L*.37),(r*.38,L*.47)]+[(r*math.sin(a),L*.38-r*math.cos(a)*.9) for a in np.linspace(2.5,.6,6)]+[(w,L*.30),(w,-L*.36)]
    poly(CH,pts,.006,M);a=Vector((x,YB-.048,z-L*.41));path(CH,[a+Vector((math.cos(t)*L*.062,0,math.sin(t)*L*.062)) for t in np.linspace(0,math.tau,14)[:-1]],L*.028,8,True)
def driver(x,z,m,L=.2):
    y=YB-.05;rod(CH,(x,y,z-L*.5),(x,y,z+.0),.0034,8);rod(m,(x,y,z),(x,y,z+L*.47),.0145,14,.0125);rod(A2,(x,y,z-.004),(x,y,z+.012),.0155,14)
def plier(x,z,m,L=.19):
    y=YB-.05
    for s in(-1,1):path(m,[(x+s*.006,y,z+.01),(x+s*.022,y,z-.03),(x+s*.026,y,z-.08),(x+s*.016,y,z-L*.62)],.0068,8);box(CH,x+s*.0065,y,z+.045,.012,.012,.075,.003,ry=-s*.12)
    rod(CH,(x,y-.008,z+.008),(x,y+.008,z+.008),.013,14)
def hammer(x,z,m=RD):
    y=YB-.05;rod(m,(x,y,z-.24),(x,y,z-.06),.014,12,.011);rod(WD,(x,y,z-.06),(x,y,z+.06),.010,12);rod(ST,(x-.055,y,z+.07),(x+.05,y,z+.07),.018,16);rod(ST,(x-.072,y,z+.07),(x-.053,y,z+.07),.022,16)
def tee(x,z,m):
    y=YB-.055;rod(CH,(x,y,z-.17),(x,y,z+.06),.0042,8);rod(m,(x-.05,y,z+.062),(x+.05,y,z+.062),.0115,12)
def bottle(x,y,z,m,r=.034,h=.2,cap=A2):
    global NL
    NL=(NL+1)%6;band('l%d'%NL,x,y,z+h*.12,z+h*.62,r*1.012,-math.pi*.75)
    rod(m,(x,y,z),(x,y,z+h*.76),r,18,bev=.004);rod(m,(x,y,z+h*.76),(x,y,z+h*.86),r,18,r*.45);rod(cap,(x,y,z+h*.86),(x,y,z+h),r*.42,14)
def can(x,y,z,m,r=.031,h=.19):
    global NL
    NL=(NL+1)%6;band('l%d'%NL,x,y,z+h*.16,z+h*.72,r*1.012,-math.pi*.75)
    rod(m,(x,y,z),(x,y,z+h*.82),r,18);rod(CH,(x,y,z+h*.82),(x,y,z+h*.87),r*1.03,18,r*.7);rod(A2 if m!=A2 else WH,(x,y,z+h*.86),(x,y,z+h),r*.62,14)
# rythme : colonne, travees centrees sur les motos
tall(4.35,1.0);tall(-10.55,.88);lab('s0',(4.10,YF-.0195,1.72),.24,(0,-1,0));lab('s1',(4.62,YF-.0195,1.70),.24,(0,-1,0));[box(RD,q_,YF-.022,z_,.018,.006,.018,.003) for q_,z_ in((4.0,1.88),(4.2,1.88),(4.52,1.86),(4.72,1.86))]
xs=-10.11;w=(3.85-xs)/18
kinds='tdtdtt'*3
V0,V1=xs+w*12,xs+w*15;T0=xs+w*10
for i in range(18):
    if i not in(12,13,14):base(xs+w*(i+.5),w,'t' if kinds[i]=='t' else 'd')
for a_,b_ in((xs,V0),(V1,3.85)):box(TOP,(a_+b_)/2,(YF+YB)/2-.012,.892,b_-a_,YB-YF+.03,.042,.005);box(A2,(a_+b_)/2,YB-.012,.95,b_-a_,.024,.075,.002)
# panneau perfore + rails
for a_,b_ in((xs,V0),(V1,3.85)):
    box(PER,(a_+b_)/2,YB-.018,1.455,b_-a_,.03,.93,.002)
    for z in(1.0,1.91):box(AL,(a_+b_)/2,YB-.022,z,b_-a_,.044,.022,.002)
for x in np.arange(xs+.06,3.85,.075):
    if V0-.03<x<V1+.03:continue
    for z in np.arange(1.06,1.88,.15):box(A2,x,YB-.0335,z,.026,.002,.007,0)
for a_,b_ in((xs,V0),(V1,3.85)):box(LED2,(a_+b_)/2,YB-.30,1.922,b_-a_-.1,.02,.010,0);box(A2,(a_+b_)/2,YB-.30,1.93,b_-a_-.06,.035,.008,0)
for i in range(18):
    if i not in(10,11,12,13,14):upper(xs+w*(i+.5),w,glass=i%6 in(2,3))
# tele murale
box(A2,(T0+V0)/2,YB-.02,2.40,V0-T0,.04,.94,.003);box(A2,(T0+V0)/2,YB-.075,2.40,1.50,.07,.865,.008);box(PL,(T0+V0)/2,YB-.112,2.40,1.462,.004,.827,0)
for c,x in enumerate((2.55,-1.62,-4.5,-7.5)): # outils entre les motos, visibles
    for i in range(9):wrench(x-.62+i*.066,1.62-i*.006,.25-i*.012)
    box(A2,x-.36,YB-.045,1.72,.62,.03,.018,.002)
    for i in range(7):driver(x+.10+i*.062,1.63,(RD,A2,RD,YE,RD,A2,BL)[i],.21-.006*i)
    box(A2,x+.29,YB-.045,1.655,.46,.05,.014,.002)
    for i in range(4):plier(x-.58+i*.105,1.28,(RD,A2,RD,YE)[i])
    for i in range(5):tee(x-.08+i*.125,1.33,(A2,RD)[i%2])
    if c%2==0:hammer(x+.62,1.36)
    else:hammer(x+.62,1.36,A2)
for c,x in enumerate((-3,-6,-9)): # derriere les motos : douilles, bouteilles, etagere
    box(AL,x,YB-.11,1.30,1.25,.17,.012,.002);box(AL,x,YB-.198,1.315,1.25,.006,.03,.001)
    for i in range(12):
        (can if (i+c)%3 else bottle)(x-.56+i*.101,YB-.11,1.307,(WH,RD,A2,BL,G,YE)[(i*5+c)%6])
    for i in range(16):rod(CH,(x-.52+i*.069,YB-.06,1.62),(x-.52+i*.069,YB-.06,1.655+i*.001),.010+i*.0008,14)
    box(A2,x,YB-.045,1.615,1.14,.045,.012,.002)
# objets poses
def laptop(x,y,z,rz):
    global X
    X=Matrix.Translation((x,y,z))@Matrix.Rotation(rz,4,'Z');box(AL,0,0,.009,.33,.23,.016,.003);box(A2,0,.02,.0175,.29,.11,.001,0);box(AL,0,.122,.115,.33,.008,.215,.003,rx=-.28);quad(SCR,[(-.155,.09,.022),(.155,.09,.022),(.155,.148,.217),(-.155,.148,.217)],(IMG[0]-.1,-.2,IMG[2]+.1,1.2));X=Matrix.Identity(4)
laptop(-1.9,2.82,.913,math.pi*0+.25)
def vise(x):
    box(ST,x,2.74,.93,.17,.17,.035,.006);box(BL,x,2.74,.985,.09,.15,.09,.012);box(BL,x,2.60,1.03,.13,.05,.07,.008);box(BL,x,2.70,1.03,.13,.05,.07,.008);box(ST,x,2.627,1.055,.13,.006,.03,.001);box(ST,x,2.672,1.055,.13,.006,.03,.001);rod(CH,(x,2.58,.99),(x,2.46,.99),.012);rod(CH,(x-.09,2.47,.99),(x+.09,2.47,.99),.006)
vise(-7.0)
for x,y in((3.55,2.95),(-3.7,2.98),(-8.1,2.96)):rod(BL,(x,y,.914),(x,y,1.13),.09,28);rod(A2,(x,y,1.128),(x,y,1.132),.03,16)
for x in(2.35,-5.2):box(RD,x,2.86,1.0,.44,.22,.17,.012);box(A2,x,2.86,1.10,.16,.03,.03,.006);[box(CH,x+s*.13,2.748,1.04,.03,.006,.04,.002) for s in(-1,1)]
for x in(3.1,-6.2,-9.6):box(CB,x,2.9,1.0,.3,.24,.17,.002);lab({3.1:'e0',-6.2:'e1',-9.6:'e2'}[x],(x,2.7785,1.0),.22,(0,-1,0))
for x in(-2.55,-4.2,1.75):[bottle(x+i*.085,3.0,.913,(A2,RD,WH)[i],.036,.24) for i in range(3)]
# servantes roulantes entre les motos
def cart(x,y,rz,m,top=0):
    global X
    X=Matrix.Translation((x,y,0))@Matrix.Rotation(rz,4,'Z');w,d=.70,.46
    box(A2,0,0,.51,w,d,.74,.012,seg=2);box(m,0,0,.905,w+.02,d+.02,.05,.012,seg=2);box(RU,0,0,.932,w-.05,d-.05,.006,.002)
    z=.86
    for h in(.075,.075,.075,.10,.10,.14,.145):box(m,0,-d/2-.006,z-h/2,w-.05,.022,h-.008,.004);box(AL,0,-d/2-.022,z-.018,w-.09,.014,.014,.003);z-=h
    for s in(-1,1):
        for q in(-1,1):rod(RU,(s*.29-.018,q*.17,.055),(s*.29+.018,q*.17,.055),.055,20);rod(AL,(s*.29-.02,q*.17,.055),(s*.29+.02,q*.17,.055),.025,14);box(CH,s*.29,q*.17,.125,.05,.05,.02,.002)
    path(CH,[(w/2+.0,-.16,.84),(w/2+.05,-.16,.86),(w/2+.06,0,.86),(w/2+.05,.16,.86),(w/2,.16,.84)],.011,10)
    if top:
        for i in range(6):rod(CH,(-.28+i*.045,-.10,.937),(-.28+i*.045,-.10,.985),.017-.001*i,14)
        box(RD,.18,.05,.965,.2,.12,.06,.008);rod(CH,(-.25,.08,.945),(-.02,.12,.945),.008);rod(A2,(-.02,.12,.945),(.07,.135,.945),.014)
    X=Matrix.Identity(4)
cart(-1.5,1.75,0,RD,1);cart(-4.5,1.75,0,A,1);cart(-7.5,1.75,0,RD,1)
# ------------------------------------------------ vestiaire
cur='vestiaire'
NV=mat('tissu_noir',(.022,.023,.026),.95,noise=.18,scale=70);RV=mat('tissu_rouge',(.42,.014,.018),.92,noise=.12,scale=70);BV=mat('tissu_blanc',(.66,.66,.67),.92,noise=.08,scale=70);CS=mat('coussin',(.05,.052,.058),.62,noise=.1,scale=40);VR=mat('verni_noir',(.014,.015,.017),.12);VB=mat('verni_blanc',(.78,.78,.79),.14);VR2=mat('verni_rouge',(.50,.012,.018),.14);LNS=mat('ecran_masque',(.10,.05,.02),.06)
def rings(m,R,smooth=True,close=True):
    bm=bmesh.new();bm.loops.layers.uv.new('img');G=[[bm.verts.new(p) for p in r] for r in R];n=len(R[0])
    for a,b in zip(G,G[1:]):
        for j in range(n):bm.faces.new((a[j],a[(j+1)%n],b[(j+1)%n],b[j]))
    if close:bm.faces.new(G[0][::-1]);bm.faces.new(G[-1])
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces);put(bm,m,smooth)
def shirt(m,x,y,z,seed,trim=None):
    rnd=random.Random(seed);n=40;ph=[rnd.random()*6 for _ in range(4)];R=[]
    prof=[(0,.055,.050),(-.025,.10,.055),(-.05,.185,.060),(-.10,.215,.066),(-.20,.212,.068),(-.32,.205,.066),(-.45,.208,.066),(-.60,.214,.068),(-.70,.217,.070)]
    for dz,a,b in prof:
        f=min(1,-dz/.5);R.append([(x+a*math.cos(t)*(1+.018*f*math.sin(5*t+ph[0])),y+b*math.sin(t)+f*.012*math.sin(7*t+ph[1]+dz*3)+f*.008*math.sin(13*t+ph[2]),z+dz+.006*math.sin(3*t+ph[3])) for t in np.linspace(0,math.tau,n,endpoint=False)])
    rings(m,R)
    for s_ in(-1,1):
        P=[(s_*.165,0,-.055),(s_*.235,-.004,-.13),(s_*.268,-.012,-.27),(s_*.275,-.016,-.42),(s_*.268,-.012,-.57)];Q=[]
        for i,(a,b,c_) in enumerate(P):
            r=(.072,.070,.060,.052,.046)[i];Q.append([(x+a+r*math.cos(t)*(.9 if i else .6),y+b+r*.62*math.sin(t)+.005*math.sin(5*t+i),z+c_+(r*.35*math.cos(t)*-s_ if i<2 else 0)) for t in np.linspace(0,math.tau,22,endpoint=False)])
        rings(trim or m,Q)
    path(CH,[(x-.17,y,z-.035),(x-.05,y,z+.012),(x,y,z+.03),(x+.05,y,z+.012),(x+.17,y,z-.035)],.006,8);path(CH,[(x,y,z+.03),(x,y,z+.075),(x+.012,y,z+.095),(x,y,z+.108)],.0025,6)
def pants(m,x,y,z,seed):
    rnd=random.Random(seed);ph=rnd.random()*6
    for s_ in(-1,1):
        R=[]
        for dz,a,b in((0,.088,.05),(-.10,.092,.06),(-.30,.082,.056),(-.50,.070,.05),(-.66,.066,.048),(-.80,.058,.045)):R.append([(x+s_*(.078+.012*(-dz))+a*math.cos(t),y+b*math.sin(t)+.006*math.sin(6*t+ph+dz*9),z+dz) for t in np.linspace(0,math.tau,24,endpoint=False)])
        rings(m,R)
    path(CH,[(x-.15,y,z+.01),(x+.15,y,z+.01)],.006,8);path(CH,[(x,y,z+.01),(x,y,z+.06),(x+.012,y,z+.08),(x,y,z+.093)],.0025,6)
def helmet(m,m2,x,y,z,rz=0):
    global X
    X=Matrix.Translation((x,y,z))@Matrix.Rotation(rz,4,'Z');bm=bmesh.new();bm.loops.layers.uv.new('img');bmesh.ops.create_uvsphere(bm,u_segments=36,v_segments=22,radius=.128)
    for v in bm.verts:
        p=v.co
        if p.z<0:p.z*=.86
        p.x*=.90;p.y*=1.10
        if p.y<-.02 and p.z<.01:p.y*=1.16;p.z*=1.05
    for f in[f for f in bm.faces if (lambda c:c.y<-.075 and -.045<c.z<.052 and abs(c.x)<.092)(f.calc_center_median())]:bm.faces.remove(f)
    for v in[v for v in bm.verts if not v.link_faces]:bm.verts.remove(v)
    bmesh.ops.solidify(bm,geom=bm.faces[:],thickness=.010);bmesh.ops.recalc_face_normals(bm,faces=bm.faces);put(bm,m,True,Matrix.Translation((0,0,.105)))
    bm=bmesh.new();bm.loops.layers.uv.new('img');bmesh.ops.create_uvsphere(bm,u_segments=28,v_segments=16,radius=.110);[setattr(v.co,'x',v.co.x*.9) for v in bm.verts];put(bm,A2,True,Matrix.Translation((0,-.004,.108)))
    path(m2,[(-.085,-.112,.108),(-.05,-.137,.110),(0,-.146,.111),(.05,-.137,.110),(.085,-.112,.108)],.030,12);path(LNS,[(-.07,-.128,.110),(0,-.152,.112),(.07,-.128,.110)],.0245,12)
    path(m,[(-.088,-.09,.045),(-.055,-.148,.036),(0,-.170,.034),(.055,-.148,.036),(.088,-.09,.045)],.026,12);path(A2,[(-.03,-.186,.040),(.03,-.186,.040)],.011,8)
    bm=bmesh.new();bm.loops.layers.uv.new('img');G=[]
    for i,t in enumerate(np.linspace(0,1,8)):G.append([bm.verts.new((u*(.088-.018*t),-.085-.155*t+.02*u*u,.200+.030*math.sin(t*2.2)-.028*(u*u))) for u in np.linspace(-1,1,13)])
    for a,b in zip(G,G[1:]):
        for j in range(12):bm.faces.new((a[j],a[j+1],b[j+1],b[j]))
    bmesh.ops.solidify(bm,geom=bm.faces[:],thickness=.005);bmesh.ops.recalc_face_normals(bm,faces=bm.faces);put(bm,m2,True);X=Matrix.Identity(4)
def boot(m,x,y,z,s_=1):
    R=[]
    for dz,cy,a,b in((.36,.012,.062,.070),(.28,.012,.060,.068),(.18,.010,.052,.060),(.12,0,.050,.066),(.09,-.03,.050,.100),(.055,-.05,.052,.135),(.022,-.055,.053,.146)):R.append([(x+a*math.cos(t),y+cy+b*math.sin(t),z+dz) for t in np.linspace(0,math.tau,24,endpoint=False)])
    rings(m,R);box(RU,x,y-.052,z+.011,.104,.285,.022,.010,seg=2)
    for dz in(.13,.20,.27):box(A2 if m!=NV else AL,x+s_*.056,y-.02,z+dz,.014,.07,.022,.003);box(G,x,y-.054,z+dz,.07,.016,.05,.006)
zt=2.86;d_=.56;yf=YB-d_
box(A2,(V0+V1)/2,YB-.015,zt/2,V1-V0,.03,zt,.002)
for i in range(4):x=V0+(V1-V0)*i/3;x=min(max(x,V0+.016),V1-.016);box(A,x,YB-d_/2,zt/2,.032,d_,zt,.003)
box(A,(V0+V1)/2,YB-d_/2,zt-.02,V1-V0,d_,.04,.003);box(A,(V0+V1)/2,yf+.012,zt-.13,V1-V0,.024,.20,.003)
logo(LGW,((V0+V1)/2,yf-.002,zt-.13),.50,(0,-1,0))
box(LED2,(V0+V1)/2,yf+.05,zt-.235,V1-V0-.1,.025,.010,0);box(A,(V0+V1)/2,YB-d_/2,2.10,V1-V0,d_-.02,.028,.002);box(LED2,(V0+V1)/2,yf+.045,2.082,V1-V0-.1,.02,.008,0)
for i in range(3):
    a=V0+(V1-V0)*i/3+.04;b=V0+(V1-V0)*(i+1)/3-.04
    for k in range(9):box(WD,a+(b-a)*(k+.5)/9,YB-.038,1.30,.052,.018,1.52,.003)
    rod(CH,(a,YB-.27,1.98),(b,YB-.27,1.98),.0125,16)
box(A,(V0+V1)/2,YB-d_/2,.47,V1-V0,d_,.03,.003);box(WD,(V0+V1)/2,YB-d_/2-.03,.50,V1-V0,d_+.06,.035,.006);box(A2,(V0+V1)/2,YB-d_/2,.03,V1-V0,d_-.05,.06,.002)
for i in range(3):c_=V0+(V1-V0)*(i+.5)/3;box(CS,c_,YB-d_/2-.04,.545,.70,.48,.055,.022,seg=3)
for i,k in enumerate(('HUGO','AVARE 795','KENJI')):
    c_=V0+(V1-V0)*(i+.5)/3;box(A2,c_,yf+.004,2.10,.262,.012,.074,.003);lab('n'+k,(c_,yf-.0035,2.10),.25,(0,-1,0))
c0,c1,c2=[V0+(V1-V0)*(i+.5)/3 for i in range(3)]
if 0:
    pass
# ------------------------------------------------ accessoires
cur='objets'
def tyre(c,ax,R=.335,w=.055,rim=True,kn=46):
    """pneu cross a crampons, axe ax"""
    c=Vector(c);ax=Vector(ax).normalized();u=ax.orthogonal().normalized();v=ax.cross(u);bm=bmesh.new();bm.loops.layers.uv.new('img');prof=[(-.030,R-.095),(-.050,R-.075),(-.056,R-.042),(-.046,R-.016),(-.024,R-.004),(0,R),(.024,R-.004),(.046,R-.016),(.056,R-.042),(.050,R-.075),(.030,R-.095)];n=40;rg=[]
    for i in range(n):
        a=i*math.tau/n;e=u*math.cos(a)+v*math.sin(a);rg.append([bm.verts.new(c+ax*p[0]*w/.055+e*p[1]) for p in prof])
    for i in range(n):
        for j in range(len(prof)-1):bm.faces.new((rg[i][j],rg[(i+1)%n][j],rg[(i+1)%n][j+1],rg[i][j+1]))
    put(bm,RU,True)
    for i in range(kn):
        a=(i+.5)*math.tau/kn;e=u*math.cos(a)+v*math.sin(a);t=ax.cross(e)
        for off,tilt in(((-.018,0),(.018,0)) if i%2 else ((-.042,-.75),(.042,.75))):
            nrm=(e*math.cos(tilt)+ax*math.sin(tilt));side=(ax*math.cos(tilt)-e*math.sin(tilt));p=c+ax*off*w/.055+e*(R+.003-(.016 if tilt else 0))
            bm=bmesh.new();bm.loops.layers.uv.new('img');bmesh.ops.create_cube(bm,size=1);M=Matrix((side*.020,t*.020,nrm*.022)).transposed().to_4x4();M.translation=p;put(bm,RU,False,M)
    if rim:
        rr=R-.092
        path(A2,[c+(u*math.cos(a)+v*math.sin(a))*rr for a in np.linspace(0,math.tau,37)[:-1]],.017,8,True);rod(rim if isinstance(rim,str) else RD,c-ax*.055,c+ax*.055,.026,18);rod(AL,c-ax*.048,c-ax*.040,.05,20);rod(AL,c+ax*.040,c+ax*.048,.05,20)
        for i in range(32):
            a=i*math.tau/32;b=a+(.32 if i%4<2 else -.32);s=1 if i%2 else -1;rod(CH,c+ax*s*.043+(u*math.cos(b)+v*math.sin(b))*.045,c+(u*math.cos(a)+v*math.sin(a))*(rr-.012),.0016,5)
# rack a pneus / roues, mur avant gauche
def rack(x0,x1,y,zs):
    for x in np.linspace(x0,x1,4):
        for q in(0,.46):box(A2,x,y+q,1.15,.045,.045,2.3,.003)
        for z in zs:box(A2,x,y+.23,z,.04,.46,.04,.002)
    for z in zs:
        for q in(.09,.37):rod(AL,(x0,y+q,z+.03),(x1,y+q,z+.03),.016,12)
rack(-10.3,-6.3,-5.85,(.22,.98,1.74))
for k,z in enumerate((.22,.98,1.74)):
    R=.335
    for i in range(21):
        x=-10.12+i*.182
        if any(abs(x-c)<.06 for c in np.linspace(-10.3,-6.3,4)):continue
        tyre((x,-5.62,z+.03+math.sqrt(R*R-.14**2)+.012),(1,0,0),R,.05,rim=(k==1) and (RD if i%2 else AL),kn=44)
box(A2,-8.3,-5.94,2.62,3.3,.03,.42,.004);logo(LGW,(-8.3,-5.922,2.62),1.15,(0,1,0))
cur='bureau'
# etagere a bacs, mur avant droit : chaque bac a son contenu et son nom ecrit sur du scotch
for x in(.75,2.65,4.55):
    for q in(0,.5):
        box(G,x,-5.9+q,1.15,.045,.045,2.3,.003)
        for z in np.arange(.12,2.2,.12):rod(A2,(x,-5.9+q+(.0226 if q else -.0226),z),(x,-5.9+q+(.0232 if q else -.0232),z),.006,8)
def rr(a,b):return random.uniform(a,b)
def torus(m,c,ax,R_,r,n=20,k=8):
    ax=Vector(ax).normalized();u=ax.orthogonal().normalized();v=ax.cross(u);path(m,[Vector(c)+(u*math.cos(t)+v*math.sin(t))*R_ for t in np.linspace(0,math.tau,n+1)[:-1]],r,k,True)
def tilt():return Vector((rr(-.5,.5),rr(-.5,.5),1)).normalized()
def disc(m,c,ax,R_,ri,h,teeth=0,holes=0):
    n=teeth*2 or 28;ax=Vector(ax).normalized();u=ax.orthogonal().normalized();v=ax.cross(u);bm=bmesh.new();bm.loops.layers.uv.new('img');V_=[]
    for z in(-h/2,h/2):
        for R2 in(R_,ri):V_.append([bm.verts.new(Vector(c)+ax*z+(u*math.cos(i*math.tau/n)+v*math.sin(i*math.tau/n))*(R2*(1-(.09 if teeth and i%2 and R2==R_ else 0)))) for i in range(n)])
    o0,i0,o1,i1=V_
    for i in range(n):
        j=(i+1)%n;bm.faces.new((o0[i],o0[j],o1[j],o1[i]));bm.faces.new((i0[j],i0[i],i1[i],i1[j]));bm.faces.new((o1[i],o1[j],i1[j],i1[i]));bm.faces.new((o0[j],o0[i],i0[i],i0[j]))
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces);put(bm,m,False)
    for i in range(holes):
        t=i*math.tau/holes;p=Vector(c)+(u*math.cos(t)+v*math.sin(t))*(R_*.6+ri*.4);rod(A2,p-ax*(h/2+.0006),p+ax*(h/2+.0006),(R_-ri)*.13,10)
CU=mat('laiton',(.62,.42,.16),.35,.8);FO=mat('mousse',(.62,.50,.24),.95,noise=.12,scale=60);FR=mat('mousse_rouge',(.50,.04,.05),.95,noise=.12,scale=60)
def lathe(m,c,ax,pr,n=22,smooth=True):
    ax=Vector(ax).normalized();u=ax.orthogonal().normalized();v=ax.cross(u);R=[[Vector(c)+ax*h+(u*math.cos(t)+v*math.sin(t))*r for t in np.linspace(0,math.tau,n,endpoint=False)] for h,r in pr];bm=bmesh.new();bm.loops.layers.uv.new('img');G_=[[bm.verts.new(p) for p in r] for r in R]
    for a,b in zip(G_,G_[1:]):
        for q in range(n):bm.faces.new((a[q],a[(q+1)%n],b[(q+1)%n],b[q]))
    bm.faces.new(G_[0][::-1]);bm.faces.new(G_[-1]);bmesh.ops.recalc_face_normals(bm,faces=bm.faces);put(bm,m,smooth)
def pack(k,m,x,y,z,w,d,h,rz=0):
    box(m,x,y,z+h/2,w,d,h,.0015,rz);c,s_=math.cos(rz),math.sin(rz);lab(k,(x-s_*(d/2+.0008),y+c*(d/2+.0008),z+h/2),w*.97,(-s_,c,0),h=h*.94)
def screw(m,p,a,L,r,head='hex'):
    a=a.normalized();rod(m,p-a*L/2,p+a*L/2,r*.62,8);rod(m,p+a*L/2,p+a*(L/2+r*.25),r*1.75,14);rod(m,p+a*(L/2+r*.25),p+a*(L/2+r*1.3),r*1.45,6 if head=='hex' else 14)
def sprocket(m,c,ax,R_,ri,h,T,win=0):
    ax=Vector(ax).normalized();u=ax.orthogonal().normalized();v=ax.cross(u);out=[]
    for i in range(T):
        for f_,q in((.0,.90),(.22,.91),(.40,1.0),(.60,1.0),(.78,.91)):t=(i+f_)*math.tau/T;out.append((t,R_*q))
    inn=[(t,ri) for t,_ in out];bm=bmesh.new();bm.loops.layers.uv.new('img');V=[]
    for z_ in(-h/2,h/2):
        for ring_ in(out,inn):V.append([bm.verts.new(Vector(c)+ax*z_+(u*math.cos(t)+v*math.sin(t))*r) for t,r in ring_])
    n=len(out)
    for i in range(n):
        q=(i+1)%n
        for f_ in((V[0][i],V[0][q],V[2][q],V[2][i]),(V[1][q],V[1][i],V[3][i],V[3][q]),(V[2][i],V[2][q],V[3][q],V[3][i]),(V[0][q],V[0][i],V[1][i],V[1][q])):bm.faces.new(f_)
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces);put(bm,m,False)
    for i in range(win):t=i*math.tau/win;p=Vector(c)+(u*math.cos(t)+v*math.sin(t))*(ri+(R_-ri)*.30);rod(A2,p-ax*(h/2+.0004),p+ax*(h/2+.0004),(R_-ri)*.10,12);t+=math.pi/win;p=Vector(c)+(u*math.cos(t)+v*math.sin(t))*(ri+(R_-ri)*.52);rod(A2,p-ax*(h/2+.0004),p+ax*(h/2+.0004),(R_-ri)*.20,16)
def fill(k,x,y,z): # contenu du bac k : x,y au centre, z au fond ; pieces posees, jamais en l'air
    w,d=.185,.165;z0=z+.0285
    if k in(0,1):
        L_,r=((.026,.0042),(.042,.0056))[k]
        for i in range(150):
            q=rr(0,1);X_,Y_=x+rr(-w,w),y+rr(-d,d);pile=.040*max(0,1-abs(X_-x)/.2)*max(.25,1-abs(Y_-y+.02)/.19);a=Vector((rr(-1,1),rr(-1,1),rr(-.22,.22)));screw(CH if i%7 else CU,Vector((X_,Y_,z0+.005+pile*q)),a,L_,r)
    elif k==2:
        for i in range(170):X_,Y_=x+rr(-w,w),y+rr(-d,d);pile=.034*max(.1,1-abs(X_-x)/.2);a=Vector((rr(-.6,.6),rr(-.6,.6),1)).normalized();q=Vector((X_,Y_,z0+.004+pile*rr(0,1)));R_=.0085 if i%3 else .0062;disc(CH if i%6 else CU,q,a,R_,R_*.55,R_*.85,0,0);
    elif k==3:
        for i in range(190):X_,Y_=x+rr(-w,w),y+rr(-d,d);pile=.026*max(.1,1-abs(X_-x)/.2);R_=rr(.0075,.0135);disc(CH if i%5 else CU,(X_,Y_,z0+.002+pile*rr(0,1)),Vector((rr(-.45,.45),rr(-.45,.45),1)),R_,R_*.5,.0016)
    elif k==4: # joints en sachets et toriques a plat
        for i in range(5):px,py=x-.145+i*.072,y-.07;box(TRP,px,py,z0+.003+i*.002,.085,.12,.003,.001,rr(-.15,.15));[torus((A2,GRN,A2)[q%3],(px,py+(-.03+q*.03),z0+.0062+i*.002),(0,0,1),.012+.003*q,.0014,18,6) for q in range(3)]
        for i in range(9):torus((A2,CU,RD)[i%3],(x+rr(-.15,.15),y+rr(.02,.13),z0+.002+i*.0016),(rr(-.06,.06),rr(-.06,.06),1),rr(.022,.040),.0018,26,6)
    elif k==5: # roulements ranges a plat, par piles
        for i in range(5):
            for q in range(3):
                for h in range(1+(i+q)%3):c_=(x-.148+i*.074,y-.10+q*.085,z0+.007+h*.0135);disc(CH,c_,(0,0,1),.026,.0205,.012);disc(BL if (i+q)%2 else A2,c_,(0,0,1),.0205,.0160,.0105);disc(CH,c_,(0,0,1),.0160,.0115,.012)
    elif k==6: # bougies dans leur porte-bougies
        box(A,x,y-.02,z0+.012,.36,.20,.022,.003)
        for i in range(7):
            for q in range(3):
                p=Vector((x-.150+i*.050,y-.085+q*.065,z0+.023));rod(CH,p-Vector((0,0,.004)),p+Vector((0,0,.004)),.0055,12);rod(CH,p+Vector((0,0,.004)),p+Vector((0,0,.014)),.0098,6);lathe(WH,p+Vector((0,0,.014)),(0,0,1),[(0,.0070),(.006,.0068),(.007,.0062),(.010,.0066),(.012,.0058),(.030,.0048)],14);rod(CH,p+Vector((0,0,.044)),p+Vector((0,0,.052)),.0030,10)
    elif k==7: # joints spi : par paires empiles
        for i in range(4):
            for q in range(2):
                for h in range(3):c_=(x-.132+i*.088,y-.085+q*.105,z0+.006+h*.0125);lathe((A2,GRN,A2,BL)[(i+q)%4],c_,(0,0,1),[(-.005,.0365),(.005,.0365),(.0055,.034),(.0035,.0275),(-.005,.0270)],30);disc(CH,(c_[0],c_[1],c_[2]+.0058),(0,0,1),.0290,.0272,.0014)
    elif k==8: # plaquettes : boites, et deux paires sorties
        for i in range(4):pack('kPL',WH,x-.138+(i%3)*.004,y-.115+.0,z0+i*.030,.105,.075,.029,rr(-.03,.03))
        for i in range(3):pack('kPL',WH,x-.020,y-.115,z0+i*.030,.105,.075,.029,rr(-.03,.03))
        for i in range(4):
            c_=Vector((x-.13+i*.085,y+.085,z0+.004));q=rr(-.12,.12)
            for f_ in(0,1):
                zz=c_.z+f_*.0115;M=Matrix.Translation((c_.x,c_.y,zz))@Matrix.Rotation(q,4,'Z');poly(ST,[(-.036,-.020),(.030,-.022),(.040,-.010),(.040,.012),(.026,.022),(-.030,.020),(-.038,.008)],.0032,M);poly((A2,FR,A2,FO)[i],[(-.029,-.016),(.024,-.017),(.030,-.007),(.030,.009),(.021,.016),(-.024,.015)],.0055,M@Matrix.Translation((0,0,.0032)))
    elif k==9: # disques a plat, empiles avec leurs intercalaires
        for h,(R_,ox) in enumerate(((.112,0),(.112,.008),(.106,-.006),(.106,.004),(.112,.0))):
            sprocket(ST,(x+ox-.03,y-.005,z0+.003+h*.0085),(0,0,1),R_,.062,.0032,12,10)
            if h<4:disc(CB,(x+ox-.03,y-.005,z0+.0072+h*.0085),(0,0,1),.095,.066,.004)
        for q in range(2):disc(CH,(x+.150,y-.06+q*.10,z0+.004),(0,0,1),.030,.018,.006)
    elif k==10: # leviers : corps, lame galbee, boule
        for i in range(9):
            p=Vector((x-.165+i*.041,y-.120,z0+.012+.004*(i%2)));m=(AL,A2,AL,RD)[i%4];P_=[p+Vector((dx,dy,dz)) for dx,dy,dz in((0,0,0),(.006,.030,.001),(.012,.070,.002),(.013,.115,.002),(.008,.160,.002),(.000,.205,.001),(-.006,.235,.001))]
            path(m,P_[:3],.0072,10);path(m,P_[2:],.0052,10);bm=bmesh.new();bm.loops.layers.uv.new('img');bmesh.ops.create_uvsphere(bm,u_segments=14,v_segments=8,radius=.0088);put(bm,m,True,Matrix.Translation(P_[-1]));box(m,p.x,p.y+.006,p.z,.020,.026,.012,.003);rod(A2,p-Vector((0,0,.0068)),p+Vector((0,0,.0068)),.0045,12)
    elif k==11: # poignees par paires, cote gaz avec tube
        for i in range(8):
            q=i//4;p=Vector((x-.150+(i%4)*.092+(.02 if q else 0),y-.140,z0+.019+.036*q));m=(A2,RD,A2,BL)[i%4]
            lathe(m,p,(0,1,0),[(0,.0162),(.006,.0170),(.112,.0165),(.116,.0190),(.118,.0290),(.123,.0295),(.125,.0270)],22);[torus(m,p+Vector((0,.016+j*.0075,0)),(0,1,0),.0164,.0013,18,5) for j in range(12)]
            if i%2:rod(WH,p+Vector((0,.124,0)),p+Vector((0,.142,0)),.0138,18);rod(A2,p+Vector((0,.1421,0)),p+Vector((0,.1424,0)),.0115,18)
            else:rod(A2,p-Vector((0,.0004,0)),p-Vector((0,.0002,0)),.0120,18)
    elif k==12: # cables enroules et attaches
        for i in range(4):
            c_=Vector((x-.090+(i%2)*.180,y-.055+.012*(i//2),z0+.006+(i//2)*.022))
            for j in range(4):torus(A2 if i%2 else G,c_+Vector((rr(-.002,.002),rr(-.002,.002),j*.0048)),(rr(-.03,.03),rr(-.03,.03),1),.074-j*.0022,.0026,34,6)
            for t in(.4,2.6,4.7):p=c_+Vector((.071*math.cos(t),.071*math.sin(t),.007));torus(RD if i%2 else WH,p,(-math.sin(t),math.cos(t),0),.0115,.0014,14,5)
            p=c_+Vector((.066,.045,.010));rod(CH,p,p+Vector((.012,.055,.004)),.0036,10);rod(CU,p+Vector((.012,.055,.004)),p+Vector((.013,.063,.0045)),.0052,12)
    elif k==13: # durites de frein : tresse, raccords banjo
        for i in range(6):
            q=i*.055;P_=[(x-.150+q,y-.135,z0+.006),(x-.160+q,y-.060,z0+.010),(x-.120+q,y+.010,z0+.012),(x-.135+q,y+.080,z0+.010),(x-.105+q,y+.130,z0+.007)];m=(ST,A2,ST,RD)[i%4]
            C_=[Vector(p) for p in P_];S_=[C_[0].lerp(C_[1],t) for t in np.linspace(0,1,1)]
            for a in range(4):
                p0,p1,p2,p3=C_[max(a-1,0)],C_[a],C_[a+1],C_[min(a+2,4)]
                for t in np.linspace(0,1,6)[1:]:S_.append(.5*((2*p1)+(p2-p0)*t+(2*p0-5*p1+4*p2-p3)*t*t+(3*p1-p0-3*p2+p3)*t**3))
            path(m,S_,.0040,10)
            for e,f_ in((C_[0],C_[1]),(C_[4],C_[3])):v_=(e-f_).normalized();rod(CH,e-v_*.004,e+v_*.014,.0056,6);disc(CH,e+v_*.021,(0,0,1),.0092,.0050,.0085)
    elif k==14: # rayons en bottes tenues par un elastique
        for b_ in range(3):
            for i in range(19):t=i*2.4;q=.0024*math.sqrt(i);p=Vector((x-.115+b_*.115+q*math.cos(t)*2.2,y,z0+.013+q*math.sin(t)*2.2));rod(CH,p-Vector((0,.135,0)),p+Vector((0,.135,0)),.0016,6);rod(CU if b_==1 else CH,p+Vector((0,.128,0)),p+Vector((0,.141,0)),.0030,6)
            for q in(-.07,.07):torus(A2 if b_%2 else RD,(x-.115+b_*.115,y+q,z0+.013),(0,1,0),.0245,.0016,20,5)
    elif k==15: # repose-pieds : cadre ajoure, dents, chape
        for i in range(4):
            cx_,cy_,q=x-.128+i*.085,y+.005,rr(-.10,.10);M0=Matrix.Translation((cx_,cy_,z0+.016))@Matrix.Rotation(q,4,'Z');m=(ST,A2,ST,RD)[i]
            def bb(mm,a,b_,c_,w_,d_,h_):
                p=M0@Vector((a,b_,c_));box(mm,p.x,p.y,p.z,w_,d_,h_,.0015,q)
            for s in(-1,1):bb(m,s*.0285,0,0,.006,.098,.022)
            for q2 in(-.046,-.016,.016,.046):bb(m,0,q2,0,.054,.0055,.020)
            for s in(-1,1):
                for j in range(8):p=M0@Vector((s*.0285,-.042+j*.012,.011));rod(m,p,p+Vector((0,0,.0065)),.0032,4,.0008)
            for q2 in(-.046,.046):
                for j in(-.014,0,.014):p=M0@Vector((j,q2,.010));rod(m,p,p+Vector((0,0,.0065)),.0032,4,.0008)
            bb(m,0,-.062,-.001,.026,.028,.018);a_=M0@Vector((-.016,-.070,-.001));b_=M0@Vector((.016,-.070,-.001));rod(CH,a_,b_,.0052,12)
    elif k==16: # filtres a air : mousse sur cage
        for i in range(3):
            c_=(x-.128+i*.128,y-.03,z0);m=(FO,FR,FGR)[i];lathe(m,c_,(0,0,1),[(.004,.0585),(.020,.0590),(.050,.0550),(.085,.0490),(.100,.0430),(.108,.0330),(.112,.0180)],30);torus(A2,(c_[0],c_[1],z0+.005),(0,0,1),.0585,.0050,34,8);torus(m,(c_[0],c_[1],z0+.052),(0,0,1),.0548,.0014,30,5)
    elif k==17: # filtres a huile : boites et cartouches
        for i in range(3):
            for h in range(2):pack('kFH',WH,x-.128+i*.090,y-.110,z0+h*.052,.082,.060,.051,rr(-.03,.03))
        for i in range(5):
            c_=(x-.148+i*.074,y+.075,z0);rod(A2,c_,(c_[0],c_[1],z0+.004),.0235,22);[rod(PLI,(c_[0]+.0205*math.cos(t),c_[1]+.0205*math.sin(t),z0+.004),(c_[0]+.0205*math.cos(t),c_[1]+.0205*math.sin(t),z0+.044),.0030,6) for t in np.linspace(0,math.tau,22,endpoint=False)];rod(PLI,(c_[0],c_[1],z0+.004),(c_[0],c_[1],z0+.044),.0195,20);disc(A2,(c_[0],c_[1],z0+.046),(0,0,1),.0235,.0095,.004)
    elif k==18: # chaines : boites, une chaine sortie
        for i in range(2):
            for h in range(2):pack('kCH',WH,x-.105+i*.0,y-.115,z0+h*.052,.150,.085,.051,rr(-.02,.02)) if i==0 else pack('kCH',WH,x+.070,y-.115,z0+h*.052,.150,.085,.051,rr(-.02,.02))
        c_=Vector((x-.02,y+.065,z0+.0085));n_=0;th=0;R_=.018
        while R_<.068:
            p=c_+Vector((R_*math.cos(th)*1.5,R_*math.sin(th),0));box(CU,p.x,p.y,p.z,.0115,.0085,.0145,.002,th+math.pi/2);box(CH,p.x,p.y,p.z+.0076,.0125,.0062,.0016,.0005,th+math.pi/2);st_=.0125/(R_*1.25);th+=st_;R_+=.0165*st_/math.tau
    elif k==19: # pignons : piles a plat
        for i in range(4):
            for q in range(2):
                for h in range(1+(i*q+i)%3):c_=(x-.135+i*.090,y-.075+q*.105,z0+.005+h*.0098);sprocket((ST,CH,A2)[(i+h)%3],c_,(rr(-.02,.02),rr(-.02,.02),1),.0365+.002*(i%2),.0115,.0082,13+i%2);disc(ST,(c_[0],c_[1],c_[2]+.0044),(0,0,1),.0185,.0118,.0020)
    elif k==20: # couronnes : pile a plat
        for h,(m,ox,oy) in enumerate(((AL,0,0),(RD,.006,.003),(A2,-.005,-.004),(BL,.004,.002),(AL,-.003,.004))):sprocket(m,(x+ox-.02,y+oy,z0+.004+h*.0072),(0,0,1),.116,.070,.0060,50,6)
        for i in range(2):sprocket(A2 if i else RD,(x+.02,y+.0,z0+.048+i*.0072),(0,0,1),.106,.066,.0060,48,6)
    elif k==21: # chambres a air en boite, une pliee
        for h in range(2):pack('kCA',WH,x-.085,y-.105,z0+h*.062,.185,.105,.061,rr(-.02,.02))
        pack('kCA',WH,x+.110,y-.105,z0,.150,.105,.061,.03)
        for i in range(5):P_=[(x-.13+t*.26,y+.075+.036*math.sin(t*math.pi)*(1 if i%2 else -1)*.6,z0+.010+i*.0105) for t in np.linspace(0,1,9)];path(RU,P_,.0115,10)
        for s in(-1,1):torus(RU,(x+s*.132,y+.075,z0+.031),(0,1,0),.0215,.0105,18,8)
        torus(YE,(x+.02,y+.075,z0+.030),(1,0,0),.050,.0022,24,5);rod(CU,(x+.06,y+.110,z0+.035),(x+.062,y+.145,z0+.040),.0036,10)
    elif k==22: # valves
        for i in range(70):
            X_,Y_=x+rr(-w,w),y+rr(-d,d);p=Vector((X_,Y_,z0+.004+.022*rr(0,1)*max(.1,1-abs(X_-x)/.2)));a=Vector((rr(-1,1),rr(-1,1),rr(-.15,.15))).normalized();rod(CU,p,p+a*.030,.0030,8);rod(CH,p+a*.004,p+a*.008,.0062,6);rod((A2,RD,BL,AL)[i%4],p+a*.028,p+a*.040,.0042,10)
    else: # disques d'embrayage : garnis et lisses empiles, ressorts
        for q in(-1,1):
            for h in range(9):
                c_=(x+q*.088+rr(-.002,.002),y-.045+rr(-.002,.002),z0+.0025+h*.0042)
                if h%2==0:
                    sprocket(CU,c_,(0,0,1),.079,.055,.0022,12);[box(PLI if q<0 else A,c_[0]+.066*math.cos(t),c_[1]+.066*math.sin(t),c_[2],.017,.0135,.0036,.0004,t) for t in np.linspace(0,math.tau,22,endpoint=False)]
                else:disc(CH,c_,(0,0,1),.0725,.054,.0018,0)
        for i in range(6):lathe(CH,(x-.150+i*.060,y+.120,z0),(0,0,1),[(0,.0125),(.003,.0135),(.030,.0135),(.033,.0125)],16);[torus(ST,(x-.150+i*.060,y+.120,z0+.003+k*.0048),(.08,0,1),.0138,.0017,18,5) for k in range(7)]
TRP=mat('sachet',(.55,.57,.60),.15);PLI=mat('papier_filtre',(.62,.55,.38),.9);FGR=mat('mousse_verte',(.10,.34,.10),.95,noise=.12,scale=60)
random.seed(21)
for k,z in enumerate((.18,.70,1.22,1.74,2.26)):
    box(G,2.65,-5.65,z,3.84,.52,.03,.003);box(AL,2.65,-5.388,z,3.84,.006,.034,.001)
    if k==4:
        for i in range(7):
            x=1.02+i*.545;w_,h_=.43+.04*(i%3),.27+.05*(i%2);box(CB,x,-5.65,z+.015+h_/2,w_,.4,h_,.003);box(TP,x,-5.65,z+.016+h_,.05,.402,.0015,0);box(TP,x,-5.4492,z+.015+h_-.05,.05,.0015,.10,0);lab('c%d'%i,(x,-5.4478,z+.015+h_*.42),.27,(0,1,0))
        continue
    if k==0: # bidons d'essence moules, mallettes d'outillage
        for i in range(5):
            x=4.18-i*.40;m=RD if i%2 else WH;y=-5.62;zz=z+.016
            R_=[]
            for hh,wx,dy in((0,.112,.078),(.012,.122,.086),(.10,.124,.088),(.22,.124,.088),(.262,.118,.083),(.285,.095,.070)):
                n=40;e=5.0;R_.append([bmesh and (x+wx*math.copysign(abs(math.cos(t))**(2/e),math.cos(t)),y+dy*math.copysign(abs(math.sin(t))**(2/e),math.sin(t)),zz+hh) for t in np.linspace(0,math.tau,n,endpoint=False)])
            bm=bmesh.new();bm.loops.layers.uv.new('img');G2=[[bm.verts.new(p) for p in r] for r in R_]
            for a_,b_ in zip(G2,G2[1:]):
                for q in range(40):bm.faces.new((a_[q],a_[(q+1)%40],b_[(q+1)%40],b_[q]))
            bm.faces.new(G2[0][::-1]);bm.faces.new(G2[-1]);put(bm,m,True)
            path(m,[(x-.075,y,zz+.272),(x-.070,y,zz+.318),(x-.045,y,zz+.330),(x+.005,y,zz+.330),(x+.025,y,zz+.318),(x+.030,y,zz+.276)],.0125,12)
            rod(m,(x+.075,y,zz+.268),(x+.075,y,zz+.300),.027,22);lathe(A2,(x+.075,y,zz+.298),(0,0,1),[(0,.032),(.004,.0335),(.024,.0335),(.028,.030)],24);[rod(A2,(x+.075+.0335*math.cos(t),y+.0335*math.sin(t),zz+.302),(x+.075+.0335*math.cos(t),y+.0335*math.sin(t),zz+.322),.0016,5) for t in np.linspace(0,math.tau,18,endpoint=False)]
            for s in(-1,1):
                for q in(.060,.100,.140,.180):box(m,x+s*.085,y+.0885,zz+q+.02,.040,.004,.010,.0018)
            lab('f%d'%i,(x,y+.0893,zz+.226),.19,(0,1,0))
        for i in range(4):
            x=2.10-i*.35;m=(A2,RD,BL,A2)[i];zz=z+.016;y=-5.62;box(m,x,y,zz+.060,.31,.34,.118,.014,seg=3);box(m,x,y,zz+.176,.31,.34,.106,.014,seg=3);box(RU,x,y,zz+.121,.300,.330,.006,0)
            for s in(-1,1):box(CH,x+s*.095,y+.172,zz+.124,.034,.006,.044,.002);box(CH,x+s*.095,y+.176,zz+.136,.026,.006,.012,.002)
            path(A2,[(x-.060,y+.170,zz+.074),(x-.056,y+.196,zz+.074),(x+.056,y+.196,zz+.074),(x+.060,y+.170,zz+.074)],.0085,10);[box(m,x-.10+j*.05,y+.1705,zz+.196,.006,.003,.055,.001) for j in range(5)] if 0 else None
            lab('m%d'%i,(x,y+.1708,zz+.186),.20,(0,1,0))
        continue
    for i in range(8):
        n_=((0,1,2,3,4,6,17,16),(10,11,12,15,8,9,13,7),(5,14,22,21,18,19,20,23))[k-1][i];x=4.308-i*.474;m=((G,G,G,G,RD,RD,RD,RD),(BL,BL,BL,BL,RD,RD,RD,A),(A,A,A,A,BL,BL,BL,G))[k-1][i];y=-5.65;w_,d_=.43,.44
        box(m,x,y,z+.022,w_,d_,.012,.002);box(m,x,y-d_/2+.006,z+.105,w_,.012,.17,.003)
        for s in(-1,1):box(m,x+s*(w_/2-.006),y,z+.095,.012,d_,.15,.003)
        box(m,x,y+d_/2-.006,z+.062,w_,.012,.088,.004);box(m,x,y+d_/2-.002,z+.107,w_,.024,.010,.003)
        lab('b%d'%n_,(x+random.uniform(-.02,.02),y+d_/2+.0012,z+.058),.25,(0,1,0),up=(random.uniform(-.04,.04),0,1));fill(n_,x,y,z+.0)
    for q,t in enumerate((('VISSERIE','MOTEUR'),('COMMANDES','FREINS ET FOURCHE'),('ROUES','TRANSMISSION'))[k-1]):xx=4.308-.474*(1.5+4*q);box(A2,xx,-5.383,z-.022,.262,.006,.070,.002);lab('z'+t,(xx,-5.3795,z-.022),.255,(0,1,0))
# mur de droite : bureau, ecran, casiers
box(A2,X1-.05,-1.0,1.85,.06,1.75,1.0,.006);box(PL,X1-.084,-1.0,1.85,.004,1.70,.955,0)
box(TOP,X1-.36,-1.0,.75,.68,2.1,.04,.005)
for y in(-1.98,-.02):box(A,X1-.36,y,.365,.62,.04,.73,.003)
box(A,X1-.36,-.32,.45,.6,.52,.56,.003);[box(A,X1-.665,-.32,.63-k*.18,.02,.5,.17,.003) for k in range(3)];[box(AL,X1-.68,-.32,.69-k*.18,.02,.3,.012,.002) for k in range(3)]
X=Matrix.Translation((X1-.4,-1.35,.77))@Matrix.Rotation(-math.pi/2,4,'Z');box(AL,0,0,.009,.33,.23,.016,.003);box(A2,0,.02,.0175,.29,.11,.001,0);box(AL,0,.122,.115,.33,.008,.215,.003,rx=-.28);X=Matrix.Identity(4)
for y,z in((-.72,.77),):box(WH,X1-.35,y,z+.012,.21,.3,.022,.001);rod(RD,(X1-.35,y-.1,z+.03),(X1-.3,y+.05,z+.03),.005,8)
def stool(x,y):
    rod(A2,(x,y,.62),(x,y,.70),.18,28,bev=.012);rod(CH,(x,y,.1),(x,y,.62),.024)
    for i in range(5):a=i*math.tau/5;e=Vector((math.cos(a),math.sin(a),0));box(A2,x+e.x*.14,y+e.y*.14,.09,.28,.04,.03,.004,rz=a);rod(RU,Vector((x,y,.035))+e*.27-Vector((0,0,.0)),Vector((x,y,.036))+e*.30,.034,12)
    path(CH,[(x+math.cos(a)*.17,y+math.sin(a)*.17,.28) for a in np.linspace(0,math.tau,24)[:-1]],.008,8,True)
stool(3.75,-1.2);stool(-1.9,1.2-3.4+.0) if 0 else None
for i in range(4):
    y=.28+i*.38;box(A2,X1-.528,y-.03,1.55,.008,.246,.072,.002);lab('n'+('MARC','MALIK','KARIM','ENZO')[i],(X1-.5335,y-.03,1.55),.235,(-1,0,0));box(A,X1-.26,y,1.0,.5,.37,1.95,.004);box(A if i%2 else RD,X1-.516,y,1.0,.016,.355,1.9,.003);box(CH,X1-.53,y+.13,1.05,.02,.02,.12,.003);[box(A2,X1-.525,y,1.72+k*.03,.004,.2,.010,0) for k in range(4)]
# coin avant droit : tableau de planning, rampe murale, bornes
box(LED,X1-.9,-3.6,3.5,.06,3.6,.012,0);box(A2,X1-.9,-3.6,3.535,.10,3.66,.06,.004)
box(AL,X1-.02,-3.75,1.86,.03,2.5,1.16,.006);box(WH,X1-.036,-3.75,1.86,.006,2.42,1.08,0)
lab('plan',(X1-.0405,-3.75,1.86),2.42,(-1,0,0),h=1.08);random.seed(8)
box(AL,X1-.05,-3.75,1.27,.06,1.2,.015,.002);[rod(m,(X1-.055,-3.5+k*.16,1.285),(X1-.055,-3.38+k*.16,1.285),.008,8) for k,m in enumerate((RD,BL,A2))]
box(A2,X1-.30,-3.75,.44,.5,1.9,.05,.006);box(A2,X1-.03,-3.75,.70,.05,1.9,.34,.02,seg=2);[box(CH,X1-.30,-3.75+s*.8,.22,.45,.05,.42,.003) for s in(-1,1)]
cur='objets'
# extincteur, compresseur, balai, caisse, chariot de carburant
rod(RD,(DX1+.75,Y0+.12,.75),(DX1+.75,Y0+.12,1.2),.075,24,bev=.012);rod(A2,(DX1+.75,Y0+.12,1.2),(DX1+.75,Y0+.12,1.27),.03);path(A2,[(DX1+.75,Y0+.12,1.25),(DX1+.86,Y0+.14,1.2),(DX1+.87,Y0+.14,.95)],.011,8)
# compresseur d'atelier : cuve, essieu et roues, pied, tete bicylindre, moteur, courroie sous grille, manometres, flexible
def compresseur(x,y):
    zc=.415;r=.185;L=.34
    lathe(RD,(x,y,zc),(1,0,0),[(-L-.075,.020),(-L-.070,.075),(-L-.052,.125),(-L-.028,.160),(-L,.183),(-L+.004,r),(-L+.016,r+.0015),(-L+.022,r),(L-.022,r),(L-.016,r+.0015),(L-.004,r),(L,.183),(L+.028,.160),(L+.052,.125),(L+.070,.075),(L+.075,.020)],48)
    lab('comp',(x-.02,y+r+.0012,zc+.0),.30,(0,1,0))
    # essieu : supports soudes sous la cuve, axe traversant, moyeux, roues sur l'axe
    ax=x-.25;az=.135
    for q in(-1,1):poly(A2,[(-.055,.11),(.055,.11),(.028,-.022),(-.028,-.022)],.008,Matrix.Translation((ax,y+q*.135+.004,az+.02))@Matrix.Rotation(math.pi/2,4,'X'));box(A2,ax,y+q*.105,.255,.13,.07,.012,.002)
    rod(CH,(ax,y-.285,az),(ax,y+.285,az),.0105,16)
    for q in(-1,1):
        c_=(ax,y+q*.235,az);lathe(RU,c_,(0,1,0),[(-.030,.082),(-.036,.092),(-.037,.112),(-.030,.127),(-.016,.1335),(0,.135),(.016,.1335),(.030,.127),(.037,.112),(.036,.092),(.030,.082)],44)
        for k in range(26):t=k*math.tau/26;e=Vector((math.cos(t),0,math.sin(t)));box(RU,ax+e.x*.1345,y+q*.235,az+e.z*.1345,.0085,.052,.006,.001,ry=-t+math.pi/2)
        lathe(AL,c_,(0,1,0),[(-.026,.084),(-.024,.078),(-.010,.070),(-.008,.030),(-.030,.026),(-.032,.012),(.032,.012),(.030,.026),(.008,.030),(.010,.070),(.024,.078),(.026,.084)],36)
        for k in range(5):t=k*math.tau/5+.3;rod(A2,(ax+.050*math.cos(t),y+q*(.235+.0085),az+.050*math.sin(t)),(ax+.050*math.cos(t),y+q*(.235+.0125),az+.050*math.sin(t)),.010,14)
        rod(CH,(ax,y+q*.268,az),(ax,y+q*.292,az),.0165,6);rod(CH,(ax,y+q*.266,az),(ax,y+q*.270,az),.022,20)
    # pied avant
    box(A2,x+.245,y,.235,.10,.16,.012,.002);[box(A2,x+.245,y+q*.062,.128,.055,.010,.205,.002) for q in(-1,1)];[rod(RU,(x+.245,y+q*.062,.0),(x+.245,y+q*.062,.034),.027,20,.022) for q in(-1,1)]
    # platine
    for q in(-.2,.2):box(A2,x+q,y,zc+r+.004,.030,.20,.045,.003)
    zt=zc+r+.030;box(A2,x,y,zt,.60,.25,.010,.003)
    # moteur electrique : carcasse a ailettes, capot, boite a bornes
    mx=x-.165;mz=zt+.093;rod(BL,(mx,y-.105,mz),(mx,y+.095,mz),.074,36)
    for k in range(22):t=k*math.tau/22;box(BL,mx+.079*math.cos(t),y-.005,mz+.079*math.sin(t),.012,.175,.0035,0,ry=-t)
    lathe(A2,(mx,y+.095,mz),(0,1,0),[(0,.080),(.012,.082),(.048,.078),(.060,.062)],32);[box(BKG,mx,y+.1555,mz-.040+k*.016,.10*math.sqrt(max(.05,1-((k*.016-.040)/.062)**2)),.002,.005,0) for k in range(6)]
    box(A2,mx,y-.0,mz+.092,.095,.085,.040,.006,seg=2);[box(A2,mx+q*.05,y,zt+.010,.030,.17,.014,.002) for q in(-1,1)]
    # tete : carter, deux cylindres en V, ailettes, culasses, filtre
    hx=x+.135;hz=zt+.075;lathe(ST,(hx,y-.09,hz),(0,1,0),[(0,.050),(.008,.062),(.150,.062),(.158,.050)],32);box(ST,hx,y-.01,zt+.018,.16,.15,.026,.004)
    for s_ in(-1,1):
        d=Vector((s_*math.sin(.62),0,math.cos(.62)));b=Vector((hx,y-.012,hz));rod(ST,b+d*.045,b+d*.165,.036,28)
        for k in range(8):p=b+d*(.066+k*.0112);rod(ST,p-d*.0018,p+d*.0018,.052,28)
        p=b+d*.158;rod(A2,p,p+d*.026,.050,28);[rod(CH,p+d*.026+(Vector((d.z,0,-d.x))*math.cos(t)+Vector((0,1,0))*math.sin(t))*.038,p+d*.033+(Vector((d.z,0,-d.x))*math.cos(t)+Vector((0,1,0))*math.sin(t))*.038,.0055,6) for t in np.linspace(.4,math.tau+.4,6)[:-1]]
    pL=Vector((hx,y-.012,hz))+Vector((math.sin(.62),0,math.cos(.62)))*.172;pR=Vector((hx,y-.012,hz))+Vector((-math.sin(.62),0,math.cos(.62)))*.172
    path(CU,[pL+Vector((0,-.048,0)),pL+Vector((.0,-.078,.012)),(hx+.03,y-.112,hz+.15),(hx-.03,y-.112,hz+.15),pR+Vector((0,-.078,.012)),pR+Vector((0,-.048,0))],.0085,12)
    path(CU,[(hx,y-.112,hz+.15),(hx+.02,y-.128,hz+.05),(hx+.055,y-.130,zt-.03),(hx+.050,y-.135,zc+.12)],.0085,12)
    rod(A2,pL+Vector((0,.050,.0)),pL+Vector((0,.095,.0)),.030,24);rod(CH,pL+Vector((0,.095,0)),pL+Vector((0,.099,0)),.022,20)
    # volant, courroie, carter grillage
    fy=y+.115;disc(A2,(hx,fy,hz),(0,1,0),.098,.078,.026);[box(A2,hx+.045*math.cos(t),fy,hz+.045*math.sin(t),.075,.014,.016,.003,ry=-t) for t in np.linspace(0,math.tau,6)[:-1]];rod(CH,(hx,fy-.05,hz),(hx,fy+.018,hz),.016,16)
    disc(A2,(mx,fy+.050,mz),(0,1,0),.034,.012,.024) if 0 else None
    O_=[(hx+.112*math.cos(t),hz+.112*math.sin(t)) for t in np.linspace(-math.pi/2,math.pi/2,16)]+[(mx+.100*math.cos(t),mz+.100*math.sin(t)) for t in np.linspace(math.pi/2,math.pi*1.5,16)]
    path(A2,[(a,fy+.052,b_) for a,b_ in O_],.0065,8,True);path(A2,[(a,fy-.022,b_) for a,b_ in O_],.0055,8,True)
    for k in range(0,32,2):a,b_=O_[k];rod(A2,(a,fy-.022,b_),(a,fy+.052,b_),.0028,6)
    def dans(px,pz):
        for i_ in range(33):
            u_=i_/32;cx_=hx+(mx-hx)*u_;cz=hz+(mz-hz)*u_;rr_=.112+(.100-.112)*u_
            if (px-cx_)**2+(pz-cz)**2<rr_*rr_:return True
        return False
    st=.0165
    for d_ in(-1,1): # croisillons
        for k in range(-24,25):
            pts=[]
            for q in np.linspace(-.42,.42,85):
                px=(hx+mx)/2+q;pz=(hz+mz)/2+d_*q+k*st*1.414
                pts.append((px,pz,dans(px,pz)))
            seg=[p for p in pts if p[2]]
            if len(seg)>2:rod(A2,(seg[0][0],fy+.052,seg[0][1]),(seg[-1][0],fy+.052,seg[-1][1]),.0016,5)
    rod(RD,(hx,fy+.050,hz),(hx,fy+.056,hz),.030,24)
    # pressostat, manometres, sortie, purge, soupape
    px,py,pz=x+.31,y+.075,zc+r-.012;rod(CU,(px-.01,py,zc+.13),(px-.01,py,pz+.045),.010,12);box(A2,px-.01,py,pz+.075,.075,.062,.075,.008,seg=2);box(RD,px-.01,py,pz+.119,.026,.026,.016,.005)
    for q in(-1,1):
        c_=Vector((px+.045,py+q*.045,pz+.055));rod(CU,(px-.01,py+q*.030,pz+.045),c_-Vector((.004,0,0)),.0065,10);rod(A2,c_-Vector((.012,0,0)),c_+Vector((.012,0,0)),.0285,28);rod(WH,c_+Vector((.0122,0,0)),c_+Vector((.0126,0,0)),.0245,28);rod(RD,c_+Vector((.0135,0,0)),c_+Vector((.0135,.012,.012)),.0012,5)
        for t in np.linspace(-2.2,2.2,9):e=Vector((0,math.sin(t),math.cos(t)));rod(A2,c_+Vector((.0131,0,0))+e*.0175,c_+Vector((.0131,0,0))+e*.0220,.0009,4)
    rod(CU,(px+.02,py-.02,pz+.018),(px+.075,py-.02,pz+.018),.0095,12);rod(CH,(px+.075,py-.02,pz+.018),(px+.105,py-.02,pz+.018),.0125,16)
    rod(CU,(x+.03,y,zc-r-.022),(x+.03,y,zc-r+.004),.009,8);rod(CU,(x+.03,y-.0,zc-r-.020),(x+.03,y+.030,zc-r-.020),.004,8)
    # poignee : deux tubes soudes a la cuve, barre et grip caoutchouc
    for q in(-1,1):path(CH,[(x+.27,y+q*.120,zc+.115),(x+.36,y+q*.128,zc+.225),(x+.435,y+q*.130,zc+.335),(x+.475,y+q*.130,zc+.420)],.0125,14);box(A2,x+.262,y+q*.118,zc+.120,.07,.035,.010,.002,ry=.75)
    path(CH,[(x+.475,y-.130,zc+.420),(x+.480,y-.124,zc+.430),(x+.480,y+.124,zc+.430),(x+.475,y+.130,zc+.420)],.0125,14);rod(RU,(x+.480,y-.095,zc+.430),(x+.480,y+.095,zc+.430),.0175,20);[torus(RU,(x+.480,y-.085+k*.0170,zc+.430),(0,1,0),.0172,.0018,20,5) for k in range(11)]
    # flexible enroule sur la poignee
    for k in range(5):torus(RD,(x+.445+.010*(k%2),y-.050+k*.025,zc+.275+.004*k),(0,1,0),.108-.002*k,.0072,44,8)
    path(RD,[(px+.105,py-.02,pz+.018),(px+.150,py-.03,pz-.02),(x+.50,y+.02,zc+.10),(x+.52,y+.045,zc+.19),(x+.545,y+.048,zc+.26)],.0072,10)
BKG=mat('noir_grille',(.006,.006,.007),.6)
cur='bureau';compresseur(-5.72,-5.56);cur='objets'
# enrouleur d'air
for x in(-1.5,-4.5,-7.5):
    rod(A2,(x-.05,.9,3.62),(x+.05,.9,3.62),.19,28,bev=.01);rod(RD,(x-.04,.9,3.62),(x+.04,.9,3.62),.165,28);box(A2,x,.9,3.85,.04,.06,.4,.003);path(RD,[(x,.75,3.55),(x,.74,3.2),(x,.74,2.45)],.008,8);rod(CH,(x,.74,2.33),(x,.74,2.46),.012,12)
# panneau de stand et bidon d'huile
box(WH,-10.62,1.9,.9,.03,.6,.8,.004) if 0 else None
# supports des motos exposees (repris du decor precedent)
d=open('/mnt/user-data/uploads/Codex/2026-12-27/je/work/stand16.map','rb').read();n=4022;p=68;V=np.frombuffer(d,'f4',n*3,p).reshape(-1,3);UV=np.frombuffer(d,'f4',n*2,p+12*n).reshape(-1,2);FC=np.frombuffer(d,'i4',4884*3,72+80*n).reshape(-1,3)
import zlib
i=d.rfind(b'Matrix_Stand');sz=struct.unpack_from('<i',d,i+132)[0];tx=np.frombuffer(zlib.decompress(d[i+144:i+144+sz],-15),'u1').reshape(4096,4096,4)[::4,::4]
ti=bpy.data.images.new('support',1024,1024);ti.pixels[:]=(tx.astype('f4')/255).ravel();ti.pack();MATX=mat('support',(.1,.1,.1),.45,img=ti)
cur='supports'
for k in():
    bm=bmesh.new();u=bm.loops.layers.uv.new('img');vs=[bm.verts.new((v[0]+k,v[2],v[1])) for v in V]
    for f in FC:
        try:fa=bm.faces.new([vs[a] for a in f])
        except ValueError:continue
        for l,a in zip(fa.loops,f):l[u].uv=UV[a]
    put(bm,MATX,True)
OB={}
for g,(bm,ms) in GRP.items():
    bmesh.ops.remove_doubles(bm,verts=bm.verts,dist=1e-6) if g=='supports' else None
    if g=='supports':bmesh.ops.recalc_face_normals(bm,faces=bm.faces)
    me=bpy.data.meshes.new(g);bm.to_mesh(me)
    for m in ms:me.materials.append(MATS[m])
    o=bpy.data.objects.new(g,me);sc.collection.objects.link(o);OB[g]=o;print(g,len(me.polygons),flush=True)
# ------------------------------------------------ sol : epoxy clair, tapis, filets
m=bpy.data.materials.new('sol');m.use_nodes=True;MATS['sol']=m;OB['sol'].data.materials[0]=m;t=m.node_tree;b=t.nodes['Principled BSDF'];b.inputs['Specular IOR Level'].default_value=.55
fi=bpy.data.images.load('../g5/sol.png');i_=t.nodes.new('ShaderNodeTexImage');i_.image=fi;u_=t.nodes.new('ShaderNodeUVMap');u_.uv_map='img';t.links.new(u_.outputs[0],i_.inputs[0]);t.links.new(i_.outputs[0],b.inputs['Base Color']);j_=t.nodes.new('ShaderNodeTexImage');j_.image=bpy.data.images.load('../g5/sol_r.png');j_.image.colorspace_settings.name='Non-Color';t.links.new(u_.outputs[0],j_.inputs[0]);t.links.new(j_.outputs[0],b.inputs['Roughness'])
bm=bmesh.new();u=bm.loops.layers.uv.new('img');T_=4096.
def face_(vs,uv):
    f=bm.faces.new([bm.verts.new(v) for v in vs])
    for l,q in zip(f.loops,uv):l[u].uv=q
def zone(px,py,w,h,a,b):return ((px+.5+a*(w-1))/T_,1-(py+.5+(1-b)*(h-1))/T_) # a : gauche a droite, b : bas en haut
def dome(cx,cy,ang,R,px,py,w,h,r0,lim=None):
    na=73;H_=1.6+R*math.tan(math.radians(37.5));az=np.linspace(-math.pi/2,math.pi/2,na)
    def d_(t):return (math.cos(ang)*math.cos(t)-math.sin(ang)*math.sin(t),math.sin(ang)*math.cos(t)+math.cos(ang)*math.sin(t))
    def P(t,r,z):
        d=d_(t);q=r
        if lim is not None and d[1]<-1e-4:q=min(r,(cy-lim)/-d[1])
        return (cx+d[0]*q,cy+d[1]*q,z)
    def uv(t,p):r=math.hypot(p[0]-cx,p[1]-cy);el=math.degrees(math.atan2(p[2]-1.6,r));return zone(px,py,w,h,(t+math.pi/2)/math.pi,min(1,max(0,(el+12)/50)))
    rows=[(r,-.03) for r in np.geomspace(r0,R,9)]+[(R,z) for z in np.linspace(.4,H_,10)]
    for (r0_,z0),(r1_,z1) in zip(rows,rows[1:]):
        for k in range(na-1):
            a,b=az[k],az[k+1];q=[P(a,r0_,z0),P(b,r0_,z0),P(b,r1_,z1),P(a,r1_,z1)]
            if max(math.dist(q[0],q[3]),math.dist(q[1],q[2]))<1e-5:continue
            face_(q,[uv(a,q[0]),uv(b,q[1]),uv(b,q[2]),uv(a,q[3])])
# sens du balayage : l'angle croit de gauche a droite de l'image
def sol_(x0,y0,x1,y1,nx,ny,px,py,w,h,X0_,Y0_,X1_,Y1_):
    for a in range(nx):
        for b in range(ny):
            q=[(x0+(x1-x0)*(a+i_)/nx,y0+(y1-y0)*(b+j_)/ny) for i_,j_ in((0,0),(1,0),(1,1),(0,1))];face_([(x_,y_,-.02) for x_,y_ in q],[zone(px,py,w,h,(x_-X0_)/(X1_-X0_),(y_-Y0_)/(Y1_-Y0_)) for x_,y_ in q])
# vue vers -y : la gauche de l'image est +x, donc angle direct de +x vers -x en passant par -y = sens horaire
def miroir(f):return f
_z=zone
def zone(px,py,w,h,a,b):return _z(px,py,w,h,a,b)
Dm=dome
def dome2(cx,cy,vue,R,px,py,w,h,r0,lim=None):
    global zone
    z0=zone;zone=lambda px,py,w,h,a,b:_z(px,py,w,h,1-a,b)
    try:Dm(cx,cy,vue,R,px,py,w,h,r0,lim)
    finally:zone=z0
sol_(-10.7,-14.03,5.3,-6.03,12,6,0,2032,4096,2048,-10.7,-14.03,5.3,-6.03)
dome2(-2.7,-6.05,-math.pi/2,12.5,0,0,4096,1138,5.6)
sol_(-19.05,-6.0,-11.05,1.0,6,6,3205,1140,889,889,-19.05,-7.0,-11.05,1.0)
dome2(-11.1,-4.36,math.pi,9.0,0,1140,3200,889,3.0,-5.99)
bm.normal_update()
for f in list(bm.faces): # toutes les faces regardent l'interieur
    c_=f.calc_center_median();o_=Vector((-2.7,-6.05,1.6)) if c_.y<-6.02 else Vector((-11.1,-4.36,1.6))
    if f.normal.dot(o_-c_)<0:f.normal_flip()
me=bpy.data.meshes.new('dehors');bm.to_mesh(me);me.materials.append(MATS[mat('dehors',(1,1,1),1)]);DEH=bpy.data.objects.new('dehors',me);sc.collection.objects.link(DEH);DEH.hide_render=True;LUM=OB.pop('lum')
# lumieres et camera
wo=bpy.data.worlds.new('w');sc.world=wo;wo.use_nodes=True;wo.node_tree.nodes['Background'].inputs[0].default_value=(.7,.8,1,1);wo.node_tree.nodes['Background'].inputs[1].default_value=.25
c=bpy.data.cameras.new('c');CAM=bpy.data.objects.new('c',c);sc.collection.objects.link(CAM);sc.camera=CAM;c.sensor_width=36;c.lens=18/math.tan(math.radians(37.5));c.clip_start=.02
def look(e,f):CAM.location=e;CAM.rotation_euler=Vector(f).to_track_quat('-Z','Y').to_euler()
look((3.2,-3.2,1.48),(-.64,.76,.02))
sc.render.engine='CYCLES';sc.cycles.use_denoising=True;sc.cycles.max_bounces=6;sc.cycles.diffuse_bounces=4;sc.cycles.glossy_bounces=3;sc.cycles.caustics_reflective=False;sc.cycles.sample_clamp_indirect=4
sc.view_settings.view_transform='AgX';sc.view_settings.look='AgX - Medium High Contrast';sc.view_settings.exposure=.35
