import bpy,glob,os,numpy as np,pickle
from mathutils import Matrix
R='../src3/Microsoft-Rocketbox/Assets/'
def arm(path):
    bpy.ops.wm.read_factory_settings(use_empty=True);bpy.ops.import_scene.fbx(filepath=path);return [o for o in bpy.data.objects if o.type=='ARMATURE'][0]
def rest(a):
    M=a.matrix_world;return {b.name:np.array(M@b.matrix_local) for b in a.data.bones},{b.name:(b.parent.name if b.parent else None) for b in a.data.bones}
out={}
a=arm(R+'Avatars/Professions/Construction_Male_03/Export/Construction_Male_03.fbx');print(a.matrix_world);a.animation_data_clear()
RC,PC=rest(a);print(len(RC),list(RC));out['ref']=(RC,PC)
print('pelvis',RC['Bip01 Pelvis'][:3,3],'tete',RC['Bip01 Head'][:3,3])
for f in sorted(glob.glob(R+'Animations/*/*.fbx')):
    n=os.path.basename(f)[:-8]
    a=arm(f);sc=bpy.context.scene;ac=a.animation_data.action if a.animation_data else None
    fr=ac.frame_range;F=int(round(fr[1]-fr[0]))+1;fps=sc.render.fps
    r,p=rest(a);nb=[k for k in r if k in RC]
    dq=np.zeros((F,len(nb),4,4));
    for i in range(F):
        sc.frame_set(int(fr[0])+i);W=a.matrix_world
        for j,k in enumerate(nb):dq[i,j]=np.array(W@a.pose.bones[k].matrix)
    err=max(np.degrees(np.arccos(np.clip((np.trace(np.linalg.inv(r[k][:3,:3]/np.linalg.norm(r[k][:3,0]))@(RC[k][:3,:3]/np.linalg.norm(RC[k][:3,0])))-1)/2,-1,1))) for k in nb)
    out[n]=(nb,dq,r,fps);print(n,F,fps,'ecart repos',round(err,1),'pelvis',dq[0,nb.index('Bip01 Pelvis'),:3,3].round(2),dq[-1,nb.index('Bip01 Pelvis'),:3,3].round(2),flush=True)
pickle.dump(out,open('anims.pkl','wb'))
