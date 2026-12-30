import bpy,glob,os,numpy as np,pickle
R='../src3/Microsoft-Rocketbox/Assets/Avatars/'
L='Construction_Male_02 Construction_Male_03 Construction_Male_04 Construction_Male_05 Construction_Male_06 Male_Adult_17 Male_Adult_09 Male_Adult_11 Delivery_Male_01 Wood_Male_01 Male_Adult_06 Male_Adult_14 Business_Male_06 Female_Adult_08 Female_Adult_13 Female_Adult_04'.split()
out={}
for n in L:
    p=glob.glob(R+'*/'+n+'/Export/'+n+'.fbx')[0]
    bpy.ops.wm.read_factory_settings(use_empty=True);bpy.ops.import_scene.fbx(filepath=p)
    a=[o for o in bpy.data.objects if o.type=='ARMATURE'][0];a.animation_data_clear();a.data.pose_position='REST';bpy.context.view_layer.update()
    o=[o for o in bpy.data.objects if o.type=='MESH'][0];me=o.data;MW=np.array(o.matrix_world);AM=a.matrix_world
    v=np.array([x.co[:] for x in me.vertices]);v=(MW[:3,:3]@v.T).T+MW[:3,3]
    me.calc_loop_triangles();lt=np.array([t.loops[:] for t in me.loop_triangles]);mi=np.array([t.material_index for t in me.loop_triangles]);lv=np.array([l.vertex_index for l in me.loops])
    cn=np.array([c.vector[:] for c in me.corner_normals]);cn=(np.linalg.inv(MW[:3,:3]).T@cn.T).T;cn/=np.linalg.norm(cn,axis=1,keepdims=True)
    uv=np.array([u.uv[:] for u in me.uv_layers.active.data]);g=[x.name for x in o.vertex_groups]
    W=[[(g[q.group],q.weight) for q in x.groups] for x in me.vertices]
    rest={b.name:np.array(AM@b.matrix_local) for b in a.data.bones};par={b.name:(b.parent.name if b.parent else None) for b in a.data.bones}
    out[n]=dict(v=v,tri=lt,mi=mi,lv=lv,n=cn,uv=uv,W=W,rest=rest,par=par,mats=[m.name for m in me.materials],tex=os.path.dirname(os.path.dirname(p))+'/Textures/')
    print(n,len(v),len(lt),v.min(0).round(2),v.max(0).round(2),flush=True)
pickle.dump(out,open('chars.pkl','wb'))
