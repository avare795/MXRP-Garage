import sys
src=open('scene.py').read();exec(src[:src.index('# ------------------------------------------------ coque')])
src2=open('bacs.py').read();exec(src2[src2.index('def rr('):src2.index("CU=mat(")])
WEAR.update(alu_b=.10);CA=mat('alu_b',(.33,.335,.35),.5,noise=.08,scale=40);MA=mat('usine',(.70,.71,.73),.3,.8);CU=mat('laiton',(.62,.42,.16),.35,.8);SK=mat('chiffon',(.05,.16,.38),.95,noise=.15,scale=40);BO=mat('bois',(.42,.27,.15),.6,noise=.25,scale=20);GK=mat('joint',(.16,.13,.10),.9);PI=mat('piston',(.55,.54,.52),.4,noise=.2,scale=60)
cur='m'
def outline(cs,n=80):
    o=[]
    for i in range(n):
        t=i*math.tau/n;d=(math.cos(t),math.sin(t));o.append(max(((cx*d[0]+cz*d[1]+r),(cx,cz,r)) for cx,cz,r in cs)[1]);k=o[-1];o[-1]=(k[0]+k[2]*d[0],k[1]+k[2]*d[1])
    r=[o[0]]
    for p in o[1:]:
        if math.hypot(p[0]-r[-1][0],p[1]-r[-1][1])>.003:r.append(p)
    return r
def slab(m,pts,y0,y1,bev=.004):
    bm=bmesh.new();bm.loops.layers.uv.new('img');f=bm.faces.new([bm.verts.new((p[0],y0,p[1])) for p in pts]);r=bmesh.ops.extrude_face_region(bm,geom=[f]);bmesh.ops.translate(bm,vec=(0,y1-y0,0),verts=[v for v in r['geom'] if isinstance(v,bmesh.types.BMVert)]);bmesh.ops.recalc_face_normals(bm,faces=bm.faces)
    if bev:bmesh.ops.bevel(bm,geom=[e for e in bm.edges if len(e.link_faces)==2 and e.calc_face_angle(0)>1.2],offset=bev,segments=2,profile=.6,affect='EDGES')
    put(bm,m,False)
def bolt(m,p,ax,r=.0045,h=.005):p=Vector(p);ax=Vector(ax).normalized();rod(MA,p,p+ax*.0012,r*1.7,14);rod(m,p+ax*.0012,p+ax*(.0012+h),r*1.15,6)
# berceau
box(BO,0,0,.011,.42,.28,.022,.003)
for y in(-.075,.075):box(BO,0,y,.036,.30,.035,.028,.003)
for x in(-.15,.15):[rod(CH,(x,y,.022),(x,y,.026),.008,12) for y in(-.115,.115)]
B=.05 # bas du carter
cs=[(.062,.105,.082),(-.095,.112,.066),(-.03,.060,.058),(.04,.055,.05)];Q=[(x,z+B-.005) for x,z in outline(cs)]
def sc_(k):c=(sum(p[0] for p in Q)/len(Q),sum(p[1] for p in Q)/len(Q));return [(c[0]+(p[0]-c[0])*k,c[1]+(p[1]-c[1])*k) for p in Q]
slab(CA,Q,-.046,-.001,.006);slab(CA,Q,.001,.046,.006);slab(A2,sc_(.985),-.0012,.0012,0)
for i in range(0,len(Q),5):
    p=sc_(1.035)[i]
    if p[1]>.205 and -.01<p[0]<.12:continue
    rod(CA,(p[0],-.018,p[1]),(p[0],.018,p[1]),.0085,12);bolt(CH,(p[0],-.018,p[1]),(0,-1,0));rod(CH,(p[0],.018,p[1]),(p[0],.022,p[1]),.0045,6)
# cote embrayage (vers l'allee : -y)
slab(CA,[(p[0]*.96-.002,p[1]*.96+.006) for p in Q],-.060,-.044,.005);c=(-.078,.166);slab(CA,outline([(c[0],c[1],.066)],40),-.082,-.058,.006);rod(CA,(c[0],-.089,c[1]),(c[0],-.080,c[1]),.052,48,bev=.003);rod(A2,(c[0],-.0905,c[1]),(c[0],-.0885,c[1]),.040,40);torus(CH,(c[0],-.090,c[1]),(0,1,0),.046,.0012,40,6)
for i in range(7):t=i*math.tau/7+.3;bolt(CH,(c[0]+.058*math.cos(t),-.082,c[1]+.058*math.sin(t)),(0,-1,0))
logo(LGG,(c[0],-.0912,c[1]),.062,(0,-1,0))
c=(.064,.150);slab(CA,outline([(c[0],c[1],.052),(c[0]+.03,c[1]-.05,.030)],40),-.076,-.058,.005);[bolt(CH,(c[0]+a,-.076,c[1]+b_),(0,-1,0)) for a,b_ in((-.045,.01),(.035,.03),(.045,-.045),(.0,.046),(.01,-.062))]
c=(.095,.098);rod(CA,(c[0],-.092,c[1]),(c[0],-.074,c[1]),.027,28,bev=.003);rod(MA,(c[0],-.100,c[1]),(c[0]+.004,-.1,c[1]+.0),.009,12);path(CA,[(c[0]+.018,-.084,c[1]+.01),(c[0]+.040,-.084,c[1]+.018),(c[0]+.056,-.084,c[1]+.020)],.0105,14);torus(CH,(c[0]+.050,-.084,c[1]+.020),(1,0,.1),.0112,.0016,18,6)
rod(CA,(.012,-.086,.110),(.012,-.058,.110),.021,24,bev=.002);[bolt(CH,(.012+.0165*math.cos(t),-.086,.110+.0165*math.sin(t)),(0,-1,0),.003,.003) for t in(.5,2.6,4.7)]
# kick et selecteur
rod(MA,(-.022,-.100,.205),(-.022,-.055,.205),.010,16);path(CH,[(-.022,-.098,.205),(-.032,-.102,.235),(-.075,-.108,.270),(-.125,-.112,.285)],.0072,12);path(A2,[(-.125,-.108,.285),(-.128,-.135,.283),(-.128,-.160,.281)],.0062,10)
# cote allumage
rod(CA,(.062,.044,.155),(.062,.066,.155),.058,40,bev=.005);rod(CA,(.062,.066,.155),(.062,.070,.155),.040,36,bev=.002);[bolt(CH,(.062+.050*math.cos(t),.066,.155+.050*math.sin(t)),(0,1,0)) for t in np.linspace(.4,5.9,5)]
disc(ST,(-.120,.056,.170),(0,1,0),.034,.010,.006,13,0);rod(MA,(-.120,.046,.170),(-.120,.066,.170),.0095,14);path(CH,[(-.05,.050,.075),(-.05,.062,.075),(-.11,.068,.070),(-.155,.070,.078)],.0055,10);rod(RU,(-.155,.064,.078),(-.155,.090,.078),.0075,12)
bolt(CU,(-.02,-.02,B-.004),(0,0,-1));path(A2,[(.03,.06,.20),(.0,.075,.225),(-.05,.075,.24),(-.10,.06,.235),(-.14,.03,.24)],.0036,8)
# cylindre : chemise, conduits d'eau, goujons, piston
z0,z1=.190,.268;cx,cy=.045,0.;R_=.0385
sq=[]
for i in range(72):
    t=i*math.tau/72;d=(math.cos(t),math.sin(t));k=0
    for j in range(400):
        k=j*.0002;px_,py_=abs(k*d[0]),abs(k*d[1]);qx,qy=max(px_-.040,0),max(py_-.036,0)
        if math.hypot(qx,qy)>.017:break
    sq.append((cx+k*d[0],k*d[1]))
def ringslab(m,zz0,zz1,ri):
    n=len(sq);bm=bmesh.new();bm.loops.layers.uv.new('img');V=[]
    for z in(zz0,zz1):V.append([bm.verts.new((p[0],p[1],z)) for p in sq]);V.append([bm.verts.new((cx+ri*math.cos(math.atan2(p[1],p[0]-cx)),ri*math.sin(math.atan2(p[1],p[0]-cx)),z)) for p in sq])
    for i in range(n):
        j=(i+1)%n
        for q in((V[0][i],V[0][j],V[2][j],V[2][i]),(V[1][j],V[1][i],V[3][i],V[3][j]),(V[2][i],V[2][j],V[3][j],V[3][i])):bm.faces.new(q)
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces);put(bm,m,False)
ringslab(CA,z0,z1-.004,R_+.006);ringslab(MA,z1-.004,z1,R_);disc(ST,(cx,cy,(z0+z1)/2),(0,0,1),R_+.0062,R_,z1-z0-.001)
rod(PI,(cx,cy,z1-.050),(cx,cy,z1-.016),R_-.0006,40,bev=.0012);torus(A2,(cx,cy,z1-.0195),(0,0,1),R_-.0004,.0008,40,5);[rod(A2,(cx+a,b_,z1-.0162),(cx+a,b_,z1-.0156),.012 if a<0 else .010,20) for a in(-.015,.016) for b_ in(-.014,.014)]
for a in(-.045,.045):
    for b_ in(-.040,.040):
        rod(MA,(cx+a,b_,z1-.002),(cx+a,b_,z1+.022),.0043,12);rod(CH,(cx+a,b_,z1),(cx+a,b_,z1+.0016),.0092,18);rod(CU,(cx+a,b_,z1+.0016),(cx+a,b_,z1+.0095),.0078,6)
for t in np.linspace(0,math.tau,9)[:-1]:
    a=t+.39;rod(A2,(cx+.0475*math.cos(a),.0475*math.sin(a),z1-.001),(cx+.0475*math.cos(a),.0475*math.sin(a),z1+.0003),.0034,10)
sq0=sq[:]
for k in range(3):sq[:]=[(cx+(p[0]-cx)*1.035,p[1]*1.035) for p in sq0];ringslab(CA,z0+.016+k*.016,z0+.020+k*.016,R_+.01)
sq[:]=sq0
rod(CA,(cx+.05,0,z0+.045),(cx+.082,0,z0+.052),.013,18);torus(CH,(cx+.074,0,z0+.050),(1,0,.2),.0135,.0015,18,6);box(GK,cx,0,z0+.0,.122,.112,.0016,0)
# a cote : culasse sur un chiffon, arbres a cames, couvre-culasse, joints, coupelle, cle dynamometrique
ox=.335
bm=bmesh.new();bm.loops.layers.uv.new('img');n=22;V=[[bm.verts.new((ox+(i/n-.5)*.27+.004*math.sin(j*.9),(j/n-.5)*.30+.005*math.sin(i*.8),  .0045+.0016*math.sin(i*1.3+j*.7)+.0016*math.sin(j*1.9))) for j in range(n+1)] for i in range(n+1)]
for i in range(n):
    for j in range(n):bm.faces.new((V[i][j],V[i+1][j],V[i+1][j+1],V[i][j+1]))
put(bm,SK,True)
hx,hy=ox-.02,.055;box(CA,hx,hy,.040,.135,.115,.062,.006,seg=2);box(MA,hx,hy,.0725,.138,.118,.004,.001);[box(CA,hx,hy+s*.048,.083,.132,.014,.018,.003) for s in(-1,1)];[box(CA,hx+s*.058,hy,.083,.014,.09,.018,.003) for s in(-1,1)]
for s in(-1,1):
    rod(MA,(hx+s*.026,hy-.052,.088),(hx+s*.026,hy+.052,.088),.0075,18)
    for q in(-1,1):
        rod(ST,(hx+s*.026,hy+q*.018-.006,.0885+.002),(hx+s*.026,hy+q*.018+.006,.0885+.002),.0125,20);rod(ST,(hx+s*.026+s*.007,hy+q*.018-.0058,.097),(hx+s*.026+s*.007,hy+q*.018+.0058,.097),.0065,14);box(CA,hx+s*.026,hy+q*.042,.094,.034,.012,.014,.003);[bolt(CH,(hx+s*.026+w_,hy+q*.042,.101),(0,0,1),.003,.004) for w_ in(-.012,.012)]
    disc(ST,(hx+s*.026,hy-.060,.088),(0,1,0),.024,.008,.005,17,4)
rod(A2,(hx-.075,hy,.046),(hx-.062,hy,.046),.022,24);rod(CA,(hx+.062,hy,.046),(hx+.084,hy,.046),.021,24);rod(A2,(hx+.0842,hy,.046),(hx+.0846,hy,.046),.0165,24);rod(WH,(hx,hy,.09),(hx,hy,.112),.006,14)
box(CA,ox+.005,-.085,.020,.125,.085,.034,.012,seg=3);box(RU,ox+.005,-.085,.0045,.129,.089,.005,.001);logo(LGG,(ox+.005,-.085,.0375),.075,(0,0,1));[rod(CA,(ox+.005+a,-.085+b_,.02),(ox+.005+a,-.085+b_,.040),.007,14) for a in(-.05,.05) for b_ in(-.034,.034)]
ox2=-.335;disc(ST,(ox2,.03,.006),(0,0,1),.060,.052,.010);rod(ST,(ox2,.03,.001),(ox2,.03,.004),.056,36);random.seed(4)
for i in range(16):
    a=random.random()*6.3;q=random.random()**.5*.043;p=Vector((ox2+q*math.cos(a),.03+q*math.sin(a),.008+random.random()*.006));e=Vector((random.uniform(-1,1),random.uniform(-1,1),.25)).normalized();rod(CH if i%3 else CU,p-e*.010,p+e*.008,.0028,8);rod(CH if i%3 else CU,p+e*.008,p+e*.013,.005,6)
torus(GK,(ox2+.01,-.085,.0022),(0,0,1),.043,.0016,40,6);torus(CH,(ox2+.02,-.075,.0042),(0,0,1),.039,.0009,40,6)
rod(CH,(ox2-.06,-.150,.012),(.10,-.150,.012),.0075,16);rod(A2,(.10,-.150,.012),(.22,-.150,.012),.0135,18,bev=.002);rod(RD,(.215,-.150,.012),(.232,-.150,.012),.0137,18);rod(CH,(ox2-.075,-.150,.003),(ox2-.075,-.150,.028),.016,22);[torus(A2,(.12+i*.018,-.150,.012),(1,0,0),.0136,.001,16,5) for i in range(5)]
bm,ms=GRP['m'];me=bpy.data.meshes.new('m');bmesh.ops.triangulate(bm,faces=bm.faces);bm.to_mesh(me);[me.materials.append(MATS[m]) for m in ms];o=bpy.data.objects.new('m',me);sc.collection.objects.link(o)
print('triangles',len(me.polygons),flush=True)
sc.render.engine='CYCLES';sc.cycles.use_denoising=True
w=bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=(1,1,1,1)
if sys.argv[1]=='v':
    c=bpy.data.cameras.new('c');C=bpy.data.objects.new('c',c);sc.collection.objects.link(C);sc.camera=C;c.lens=32;C.location=(.18,-.62,.52);C.rotation_euler=(Vector((.02,0,.10))-C.location).to_track_quat('-Z','Y').to_euler();l=bpy.data.lights.new('l','AREA');l.energy=14;l.size=.8;L=bpy.data.objects.new('l',l);sc.collection.objects.link(L);L.location=(-.5,-.5,1.2);L.rotation_euler=(-L.location).to_track_quat('-Z','Y').to_euler();w.node_tree.nodes['Background'].inputs[1].default_value=.5
    bpy.ops.mesh.primitive_plane_add(size=4);bpy.context.object.data.materials.append(MATS[TOP]);sc.cycles.samples=16;sc.render.resolution_x=1200;sc.render.resolution_y=750;sc.render.filepath='/tmp/mot.png';bpy.ops.render.render(write_still=True)

else:
    bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o;me.uv_layers.new(name='bake');me.uv_layers.active=me.uv_layers['bake']
    bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT');bpy.ops.uv.select_all(action='SELECT');bpy.ops.uv.smart_project(angle_limit=math.radians(62),island_margin=0);bpy.ops.uv.average_islands_scale();bpy.ops.uv.pack_islands(rotate=True,scale=True,margin_method='FRACTION',margin=.0025,shape_method='CONCAVE');bpy.ops.object.mode_set(mode='OBJECT')
    im=bpy.data.images.new('b',1024,1024,float_buffer=True,alpha=True);im.colorspace_settings.name='Linear Rec.709'
    for sl in o.material_slots:nt=sl.material.node_tree;n=nt.nodes.new('ShaderNodeTexImage');n.image=im;nt.nodes.active=n
    me.uv_layers['bake'].active_render=True;w.light_settings.distance=.12
    bpy.ops.mesh.primitive_plane_add(size=4,location=(0,0,-.0005));bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
    def bake(t,sp,**k):
        sc.cycles.samples=sp;bpy.ops.object.bake(type=t,margin=0,use_clear=True,**k);a=np.empty(1024*1024*4,'f4');im.pixels.foreach_get(a);return a.reshape(1024,1024,4).copy()
    A_=bake('DIFFUSE',4,pass_filter={'COLOR'});O_=bake('AO',32);n=len(me.polygons);v=np.empty(n*3,'i4');me.polygons.foreach_get('vertices',v);p=np.empty(len(me.vertices)*3,'f4');me.vertices.foreach_get('co',p);u=np.empty(n*6,'f4');me.uv_layers['bake'].data.foreach_get('uv',u);nn=np.empty(n*9,'f4');me.corner_normals.foreach_get('vector',nn)
    np.savez('/tmp/mot.npz',A=A_,O=O_,p=p.reshape(-1,3)[v],n=nn.reshape(-1,3),u=u.reshape(-1,2))
