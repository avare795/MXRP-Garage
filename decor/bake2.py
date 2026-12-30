import bpy,sys,time,numpy as np
bpy.ops.wm.open_mainfile(filepath='garage.blend');sc=bpy.context.scene
g,kind,W,H,sp=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4]),int(sys.argv[5]);t=time.time()
o=bpy.data.objects[g]
im=bpy.data.images.new('b',W,H,float_buffer=True,alpha=True);im.colorspace_settings.name='Linear Rec.709'
for s in o.material_slots:
    nt=s.material.node_tree;n=nt.nodes.new('ShaderNodeTexImage');n.image=im;nt.nodes.active=n
o.data.uv_layers.active=o.data.uv_layers['bake']
for u in o.data.uv_layers:
    if u.name=='bake':u.active_render=True
sc.cycles.samples=sp;sc.cycles.use_adaptive_sampling=False;sc.render.bake.view_from='ACTIVE_CAMERA';sc.render.bake.margin=0;sc.cycles.use_denoising=True
sc.cycles.diffuse_bounces=4;sc.cycles.max_bounces=6
bpy.ops.object.select_all(action='DESELECT');o.hide_render=False;o.select_set(True);bpy.context.view_layer.objects.active=o
K={'lum':('DIFFUSE',{'DIRECT','INDIRECT'}),'spec':('GLOSSY',{'DIRECT','INDIRECT','COLOR'}),'alb':('DIFFUSE',{'COLOR'}),'emi':('EMIT',set()),'ao':('AO',set())}[kind]
bpy.ops.object.bake(type=K[0],margin=0,use_clear=True,**({'pass_filter':K[1]} if K[1] else {}))
a=np.empty(W*H*4,'f4');im.pixels.foreach_get(a);np.save('b_%s_%s.npy'%(g,kind),a.reshape(H,W,4).astype('f2'));print(g,kind,W,H,sp,round(time.time()-t),flush=True)
