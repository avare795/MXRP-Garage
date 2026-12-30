import sys
exec(open('scene.py').read())
cr=lambda a,b:a[:,0]*b[:,1]-a[:,1]*b[:,0]
from mathutils.bvhtree import BVHTree
import pickle,time
T0=time.time()
def log(*a):print('%5d'%(time.time()-T0),*a,flush=True)
# regrouper : sol / coque / meuble / objets+supports
if 'supports' in OB:
    bpy.ops.object.select_all(action='DESELECT');OB['supports'].select_set(True);OB['objets'].select_set(True);bpy.context.view_layer.objects.active=OB['objets'];bpy.ops.object.join();del OB['supports']
for g_,xs_ in(('meuble',(-5.4,-.8)),('coque',(-8,-5.21,-2.5,-.19,2.4))):
    bm=bmesh.new();bm.from_mesh(OB[g_].data)
    for x_ in xs_:bmesh.ops.bisect_plane(bm,geom=bm.verts[:]+bm.edges[:]+bm.faces[:],dist=1e-5,plane_co=(x_,0,0),plane_no=(1,0,0));bmesh.ops.split_edges(bm,edges=[e for e in bm.edges if abs(e.verts[0].co.x-x_)<1e-4 and abs(e.verts[1].co.x-x_)<1e-4 and len(e.link_faces)==2 and e.calc_face_angle(1)<.01])
    bm.to_mesh(OB[g_].data);bm.free()
o=OB['meuble'];bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
bpy.context.tool_settings.mesh_select_mode=(False,False,True)
for lim,nm in((-5.4,'meuble3'),(-.8,'meuble2')):
    bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
    for p in o.data.polygons:p.select=p.center.x<lim
    bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.separate(type='SELECTED');bpy.ops.object.mode_set(mode='OBJECT');q=[x for x in bpy.context.selected_objects if x!=o][0];q.name=nm;OB[nm]=q
OB={k:v for k,v in OB.items() if len(v.data.polygons)}
rng=np.random.default_rng(1)
allv=[];allf=[];o0=0;own=[]
for g,o in OB.items():
    me=o.data
    bm=bmesh.new();bm.from_mesh(me);bmesh.ops.triangulate(bm,faces=bm.faces);bm.to_mesh(me);bm.free()
    v=np.empty(len(me.vertices)*3,'f4');me.vertices.foreach_get('co',v);f=np.empty(len(me.polygons)*3,'i4');me.polygons.foreach_get('vertices',f);allv.append(v.reshape(-1,3));allf.append(f.reshape(-1,3)+o0);o0+=len(me.vertices);own.append((g,len(me.polygons)))
AV=np.concatenate(allv);AF=np.concatenate(allf);tree=BVHTree.FromPolygons(AV.tolist(),AF.tolist());log('tris',len(AF))
P=AV[AF];C=P.mean(1);N=np.cross(P[:,1]-P[:,0],P[:,2]-P[:,0]);A_=np.linalg.norm(N,axis=1)/2;N/=np.maximum(np.linalg.norm(N,axis=1,keepdims=True),1e-12)
E=np.array([(2.57,-1.79,.88),(2.99,-2.06,2.0),(1.5,-2.6,1.4),(-1.5,-3.4,1.6),(-5,-3.2,1.6),(2.6,1.2,1.5),(-1.5,.2,1.6),(-8.7,-3.4,1.6),(3.6,-4.6,1.6),(.4,.6,1.5),(2.5,-2.6,1.2),(3.2,-3.2,1.5),(1.2,-4.6,2.1),(3.9,-4.6,2.1),(2.6,-4.5,1.1),(1.2,-4.5,.8),(1.5,-4.3,1.7),(3.6,-4.4,1.9),(3.4,-.6,1.7),(3.4,1.4,1.7),(-.5,-4.8,1.7),(-3,-4.6,1.5),(-6,-4.2,1.8),(-9,-4.0,1.5),(-9.8,-1,1.6),(-9.5,1.6,1.7),(-7.5,1.7,1.7),(-4.5,1.7,1.7),(-1.6,1.6,1.7),(1,1.5,1.7),(-6,0,2.4)])
seen=np.zeros(len(AF),bool)
for e in E:
    k=np.where(~seen&(((e-C)*N).sum(1)>0))[0]
    for i in k:
        for q in(C[i],P[i,0]*.8+C[i]*.2,P[i,1]*.8+C[i]*.2,P[i,2]*.8+C[i]*.2):
            d=q+N[i]*.001-e;L=np.linalg.norm(d)
            h=tree.ray_cast(Vector(e),Vector(d/L),L-.0005)
            if h[0] is None or h[2]==i:seen[i]=True;break
log('vues',seen.mean())
dist=np.minimum(np.linalg.norm(C-E[0],axis=1),np.linalg.norm(C-E[2],axis=1)+1)
dens=1/np.clip(dist,2.0,9)**.75
st=0
isT=np.concatenate([np.array([{MATS['textes'].name:3.2}.get(OB[g].data.materials[p.material_index].name,1.) for p in OB[g].data.polygons]) for g,_ in own]);big=isT*(A_>.3);isT=np.where(big>0,np.where(isT>1,2.6,1),isT);dens=np.where(isT>1,isT*.32,dens)
for g,n in own:
    o=OB[g];me=o.data;s=slice(st,st+n);st+=n
    uv=me.uv_layers.new(name='bake');me.uv_layers.active=uv
    bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
    if g=='sol':
        a=np.empty(n*6,'f4');me.uv_layers['img'].data.foreach_get('uv',a);uv.data.foreach_set('uv',a);continue
    bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT');bpy.ops.uv.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=math.radians(60),island_margin=0,area_weight=0,scale_to_bounds=False);bpy.ops.uv.average_islands_scale();bpy.ops.object.mode_set(mode='OBJECT')
    a=np.empty(n*6,'f8');me.uv_layers['bake'].data.foreach_get('uv',a);a=a.reshape(n,3,2);vi=AF[s]
    # ilots : aretes partagees dans l'espace uv
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components
    key=np.concatenate([vi[...,None].astype('f8'),np.round(a*1e6)],2).reshape(-1,3);_,idx=np.unique(key,axis=0,return_inverse=True);idx=idx.reshape(-1);t=np.repeat(np.arange(n),3);m=idx.max()+1
    _,lab=connected_components(coo_matrix((np.ones(len(t)),(t,n+idx)),shape=(n+m,n+m)),directed=False);_,lab=np.unique(lab[:n],return_inverse=True);k=lab.max()+1
    w=np.maximum(A_[s],1e-9);vis=np.zeros(k,bool);np.logical_or.at(vis,lab,seen[s]);dn=np.zeros(k);np.maximum.at(dn,lab,dens[s]*np.where(seen[s],1,.6))
    f=np.where(vis,dn,.05);cu=np.stack([np.bincount(lab,w*a[:,:,j].mean(1),k)/np.bincount(lab,w,k) for j in(0,1)],1)
    if g=='coque':
        up=np.bincount(lab,w*(C[s][:,2]>3.3),k)/np.bincount(lab,w,k);f=f*np.where(up>.8,.55,1)
    a=(a-cu[lab][:,None])*f[lab][:,None,None]+cu[lab][:,None];me.uv_layers['bake'].data.foreach_set('uv',a.astype('f4').ravel())
    bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT');bpy.ops.uv.select_all(action='SELECT');bpy.ops.uv.pack_islands(rotate=True,scale=True,margin_method='FRACTION',margin=.0006 if g!='coque' else .001,shape_method='CONCAVE')
    bpy.ops.object.mode_set(mode='OBJECT')
    a=np.empty(n*6,'f4');me.uv_layers['bake'].data.foreach_get('uv',a);q=a.reshape(n,3,2);ar=np.abs(cr(q[:,1]-q[:,0],q[:,2]-q[:,0]))/2;log(g,'ilots',k,'remplissage',ar.sum(),'px/m@4096 median',np.median(np.sqrt(ar/w)[seen[s]])*4096,q.min(),q.max())
bpy.ops.wm.save_as_mainfile(filepath='garage.blend',compress=True)
# geometrie pour le jeu
geo={}
me=DEH.data;bm=bmesh.new();bm.from_mesh(me);bmesh.ops.triangulate(bm,faces=bm.faces);bm.to_mesh(me);bm.free();me.uv_layers['img'].name='bake';OB['dehors']=DEH
for g,o in OB.items():
    me=o.data;n=len(me.polygons);f=np.empty(n*3,'i4');me.polygons.foreach_get('vertices',f);v=np.empty(len(me.vertices)*3,'f4');me.vertices.foreach_get('co',v);u=np.empty(n*6,'f4');me.uv_layers['bake'].data.foreach_get('uv',u);nn=np.empty(n*9,'f4');me.corner_normals.foreach_get('vector',nn);geo[g]=(v.reshape(-1,3)[f].reshape(n,3,3),nn.reshape(n,3,3),u.reshape(n,3,2))
pickle.dump(geo,open('geo.pkl','wb'));log('ok')
