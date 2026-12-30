import bpy,sys,time,numpy as np
bpy.ops.wm.open_mainfile(filepath='garage.blend');sc=bpy.context.scene
g,kind,W,H,sp=sys.argv[1],'lum',int(sys.argv[2]),int(sys.argv[2]),int(sys.argv[3]);t=time.time()
o=bpy.data.objects[g]
im=bpy.data.images.new('b',W,H,float_buffer=True,alpha=True);im.colorspace_settings.name='Linear Rec.709'
for s in o.material_slots:
    nt=s.material.node_tree;n=nt.nodes.new('ShaderNodeTexImage');n.image=im;nt.nodes.active=n
o.data.uv_layers.active=o.data.uv_layers['bake']
for u in o.data.uv_layers:
    if u.name=='bake':u.active_render=True

import math
from mathutils import Vector
for n in('lum','porte'):
    if n in bpy.data.objects:bpy.data.objects[n].hide_render=True
for m_ in bpy.data.materials:
    if m_.node_tree:
        for n_ in m_.node_tree.nodes:
            if n_.type=='BSDF_PRINCIPLED':n_.inputs['Emission Strength'].default_value=0
            if n_.type=='EMISSION':n_.inputs['Strength'].default_value=0
for n_ in sc.world.node_tree.nodes:
    if n_.type=='BACKGROUND':n_.inputs['Strength'].default_value=0
A_,E_=math.radians(-68),math.radians(13)
su=bpy.data.lights.new('s','SUN');su.energy=1;su.angle=.02;so=bpy.data.objects.new('s',su);sc.collection.objects.link(so);so.rotation_euler=Vector((math.cos(E_)*math.cos(A_),math.cos(E_)*math.sin(A_),math.sin(E_))).to_track_quat('Z','Y').to_euler()
sc.cycles.samples=sp;sc.cycles.use_adaptive_sampling=False;sc.render.bake.view_from='ACTIVE_CAMERA';sc.render.bake.margin=0;sc.cycles.use_denoising=True
sc.cycles.diffuse_bounces=4;sc.cycles.max_bounces=6
bpy.ops.object.select_all(action='DESELECT');o.hide_render=False;o.select_set(True);bpy.context.view_layer.objects.active=o
K={'lum':('DIFFUSE',{'DIRECT','INDIRECT'}),'spec':('GLOSSY',{'DIRECT','INDIRECT','COLOR'}),'alb':('DIFFUSE',{'COLOR'}),'emi':('EMIT',set()),'ao':('AO',set())}[kind]
bpy.ops.object.bake(type=K[0],margin=0,use_clear=True,**({'pass_filter':K[1]} if K[1] else {}))
a=np.empty(W*H*4,'f4');im.pixels.foreach_get(a);np.save('s_%s.npy'%g,a.reshape(H,W,4).astype('f2'));print(g,kind,W,H,sp,round(time.time()-t),flush=True)
