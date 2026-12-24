# The M1025's wreck in the Tigr-M's burning (hummers/tigr/wreck/e2_tigr_wreck.py), its detail brought out:
# grey ash, less rust, the windows and gaps burnt black, occlusion and light edges / dark seams from the mesh
# (tools/blender/paint_finish.py). The shape is untouched, so the shadow pass stays.
#   blender -b hummer_wreck.blend -P m1025_wreck_burn.py -- OUT.blend VALUE AO EDGE CAVITY NORMAL
import bpy,sys,os,numpy as np
A=sys.argv[sys.argv.index('--')+1:]; OUT=A[0]; VAL,AO,ED,CA,N=map(float,A[1:6]); sc=bpy.context.scene
o=bpy.data.objects['Hull']; me=o.data; n=len(me.vertices)
co=np.empty(n*3); me.vertices.foreach_get('co',co); co=co.reshape(-1,3); no=np.empty(n*3); me.vertices.foreach_get('normal',no); no=no.reshape(-1,3)
e=np.empty(len(me.edges)*2,np.int64); me.edges.foreach_get('vertices',e); a,b=e.reshape(-1,2).T; deg=np.maximum(1,np.bincount(a,minlength=n)+np.bincount(b,minlength=n))
def avg(v): return np.stack([np.bincount(a,v[b,i],n)+np.bincount(b,v[a,i],n) for i in range(v.shape[1])],1)/deg[:,None]
s=co
for _ in range(6): s=avg(s)
L=np.linalg.norm(co[a]-co[b],axis=1); c=((co-s)*no).sum(1)/np.median(L); c=avg(c[:,None])[:,0]; c=np.clip(c/np.percentile(np.abs(c),92),-1,1)
at=me.color_attributes.new('ao','FLOAT_COLOR','POINT'); me.color_attributes.active_color=at
if os.path.exists('ao.npy'): ao=np.load('ao.npy')
else:
    sc.render.engine='CYCLES'; sc.cycles.samples=48; sc.cycles.device='CPU'
    if not sc.world: sc.world=bpy.data.worlds.new('w')
    sc.world.light_settings.distance=.12
    for x in bpy.data.objects: x.select_set(False)
    o.select_set(True); bpy.context.view_layer.objects.active=o
    bpy.ops.object.bake(type='AO',target='VERTEX_COLORS'); v=np.empty(n*4,np.float32); at.data.foreach_get('color',v); ao=avg(v.reshape(-1,4)[:,:1])[:,0]; np.save('ao.npy',ao)
print('ao',np.percentile(ao,[5,50,95]).round(2))
f=(1-AO*(1-np.clip(ao,0,1)))*(1+ED*np.clip(c,0,1)+CA*np.clip(c,-1,0)); at.data.foreach_set('color',np.repeat(f.astype(np.float32),4))
for s_ in o.material_slots:
    t=s_.material.node_tree; l=t.links.new; B=next(x for x in t.nodes if x.type=='BSDF_PRINCIPLED'); soot=B.inputs['Base Color'].links[0].from_node
    hs=next(x for x in t.nodes if x.type=='HUE_SAT'); base=hs.inputs['Color'].links[0].from_socket; rust=hs.outputs['Color'].links[0].to_node
    hs.inputs['Saturation'].default_value=.15; hs.inputs['Value'].default_value=VAL
    ash=t.nodes.new('ShaderNodeMix'); ash.data_type='RGBA'; ash.inputs['Factor'].default_value=.55; ash.inputs['B'].default_value=(.20,.19,.18,1); rs=next(k.to_socket for k in hs.outputs['Color'].links); l(hs.outputs['Color'],ash.inputs['A']); l(ash.outputs['Result'],rs)
    rr=rust.inputs['Factor'].links[0].from_node.color_ramp.elements; rr[0].position,rr[1].position=.62,.70
    w=t.nodes.new('ShaderNodeRGBToBW'); l(base,w.inputs[0]); p=t.nodes.new('ShaderNodeMapRange'); p.interpolation_type='SMOOTHSTEP'; p.inputs['From Min'].default_value,p.inputs['From Max'].default_value=.03,.09; l(w.outputs[0],p.inputs['Value'])
    q=t.nodes.new('ShaderNodeMix'); q.data_type='RGBA'; l(p.outputs['Result'],q.inputs['Factor']); q.inputs['A'].default_value=(.008,.007,.006,1); l(soot.outputs['Result'],q.inputs['B'])
    k=t.nodes.new('ShaderNodeAttribute'); k.attribute_name='ao'; m=t.nodes.new('ShaderNodeVectorMath'); m.operation='SCALE'; l(q.outputs['Result'],m.inputs[0]); l(k.outputs['Fac'],m.inputs['Scale']); l(m.outputs[0],B.inputs['Base Color'])
    for x in t.nodes:
        if x.type=='NORMAL_MAP': x.inputs[0].default_value=N
bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(OUT),compress=False); print('SAVED')
