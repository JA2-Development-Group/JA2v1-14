# The paint's finish: the model's own roughness map back, soft ambient occlusion and light worn edges / dark seams
# (from the mesh, baked into one vertex colour). blender -b IN.blend -P paint_finish.py -- OUT.blend ROUGH SPREAD NORMAL AO EDGE CAVITY TEXCON [--hull-only]
# (docs/vehicle-colour-standard.md, section 4)
import bpy,sys,numpy as np
A=sys.argv[sys.argv.index('--')+1:]; OUT=A[0]; R,SP,N,AO,ED,CA,TC=map(float,A[1:8])
sc=bpy.context.scene
mats=[m for m in bpy.data.materials if m.node_tree and any(n.type=='TEX_IMAGE' and n.image and n.image.name.startswith('Image_0') for n in m.node_tree.nodes)]
HO='--hull-only' in A
obs=[o for o in bpy.data.objects if o.type=='MESH' and (not HO or o.name in('Hull','Turret')) and any(s.material in mats for s in o.material_slots)]
for o in obs:
    me=o.data; n=len(me.vertices); co=np.empty(n*3); me.vertices.foreach_get('co',co); co=co.reshape(-1,3); no=np.empty(n*3); me.vertices.foreach_get('normal',no); no=no.reshape(-1,3)
    e=np.empty(len(me.edges)*2,np.int64); me.edges.foreach_get('vertices',e); e=e.reshape(-1,2); a,b=e.T; deg=np.maximum(1,np.bincount(a,minlength=n)+np.bincount(b,minlength=n))
    def avg(v): return np.stack([np.bincount(a,v[b,i],n)+np.bincount(b,v[a,i],n) for i in range(v.shape[1])],1)/deg[:,None]
    s=co; m=no
    for _ in range(6): s=avg(s)
    ln=np.linalg.norm(co[a]-co[b],axis=1); L=((np.bincount(a,ln,n)+np.bincount(b,ln,n))/deg)
    c=((co-s)*no).sum(1)/np.maximum(np.median(L),1e-9)     # + a ridge, - a groove
    c=avg(c[:,None])[:,0]; q=np.percentile(np.abs(c),92); c=np.clip(c/q,-1,1)
    # ambient occlusion, Cycles, to the corners
    at=me.color_attributes.get('ao') or me.color_attributes.new('ao','FLOAT_COLOR','POINT'); me.color_attributes.active_color=at
    import os; ca_=os.path.splitext(bpy.data.filepath)[0]+f'_{o.name}_ao.npy'; have=os.path.exists(ca_)
    sc.render.engine='CYCLES'; sc.cycles.samples=48; sc.cycles.device='CPU'
    if not sc.world: sc.world=bpy.data.worlds.new('w')
    sc.world.light_settings.distance=.12
    for x in bpy.data.objects: x.select_set(False)
    hid=o.hide_render; o.hide_render=False; o.select_set(True); bpy.context.view_layer.objects.active=o
    if not have: bpy.ops.object.bake(type='AO',target='VERTEX_COLORS')
    o.hide_render=hid
    if have: ao=np.load(ca_)
    else: v=np.empty(n*4,np.float32); at.data.foreach_get('color',v); ao=v.reshape(-1,4)[:,0]; ao=avg(ao[:,None])[:,0]; np.save(ca_,ao)
    print(o.name,n,'ao p5,50,95',np.percentile(ao,[5,50,95]).round(2))
    f=(1-AO*(1-np.clip(ao,0,1)))*(1+ED*np.clip(c,0,1)+CA*np.clip(c,-1,0))
    at.data.foreach_set('color',np.repeat(f.astype(np.float32),4)); 
for m in mats:
    t=m.node_tree; B=next(x for x in t.nodes if x.type=='BSDF_PRINCIPLED'); L=t.links.new
    base=B.inputs['Base Color'].links[0].from_socket
    bc=t.nodes.new('ShaderNodeBrightContrast'); hs=None
    # contrast about the texture's own middle, in light: v*(v/mid)^(TC-1)
    lum=t.nodes.new('ShaderNodeRGBToBW'); L(base,lum.inputs[0]); mid=.066
    d=t.nodes.new('ShaderNodeMath'); d.operation='DIVIDE'; d.inputs[1].default_value=mid; L(lum.outputs[0],d.inputs[0])
    p=t.nodes.new('ShaderNodeMath'); p.operation='POWER'; p.inputs[1].default_value=TC-1; L(d.outputs[0],p.inputs[0])
    at=t.nodes.new('ShaderNodeAttribute'); at.attribute_name='ao'; k=t.nodes.new('ShaderNodeMath'); k.operation='MULTIPLY'; L(p.outputs[0],k.inputs[0]); L(at.outputs['Fac'],k.inputs[1])
    vm=t.nodes.new('ShaderNodeVectorMath'); vm.operation='SCALE'; L(base,vm.inputs[0]); L(k.outputs[0],vm.inputs['Scale']); L(vm.outputs[0],B.inputs['Base Color']); t.nodes.remove(bc)
    im=next((i for i in bpy.data.images if i.name.startswith('Image_1')),None); tx=t.nodes.new('ShaderNodeTexImage'); tx.image=im; sp=t.nodes.new('ShaderNodeSeparateColor'); L(tx.outputs[0],sp.inputs[0])
    r=t.nodes.new('ShaderNodeMath'); r.operation='MULTIPLY_ADD'; r.use_clamp=True; r.inputs[1].default_value=SP; r.inputs[2].default_value=R-.5*SP; L(sp.outputs[1],r.inputs[0]); L(r.outputs[0],B.inputs['Roughness'])
    for x in t.nodes:
        if x.type=='NORMAL_MAP': x.inputs[0].default_value=N
bpy.ops.wm.save_as_mainfile(filepath=OUT,compress=False); print('SAVED')
