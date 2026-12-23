# The M1025's paint and dirt (docs/vehicle-colour-standard.md, section 6): the ochre in the paint itself (not in the
# picture's palette, which yellowed the tyres, the rims and the dust as well), grime, dust from the ground up,
# occlusion, light edges and dark seams from the mesh, and dark olive rims under wheel_marks.py's dust.
#   blender -b WHEELS_OR_TURRET.blend -P m1025_paint.py -- OUT.blend [key=value ...]
import bpy,sys,os,numpy as np
A=sys.argv[sys.argv.index('--')+1:]; OUT=A[0]
P=dict(R=1.,G=.935,B=.5,paint=1.,ao=.6,edge=1.,cav=.9,normal=2.5,grime=.45,streak=.3,dust=.8,rr=.045,rg=.05,rb=.032,rim=.9); P.update((k,float(v)) for k,v in (x.split('=') for x in A[1:]))
sc=bpy.context.scene; o=next(bpy.data.objects[n] for n in('Hull','Turret') if n in bpy.data.objects); hull=o.name=='Hull'
me=o.data; n=len(me.vertices); g=lambda w:(lambda a:(me.vertices.foreach_get(w,a),a.reshape(-1,3))[1])(np.empty(n*3)); co,no=g('co'),g('normal')
e=np.empty(len(me.edges)*2,np.int64); me.edges.foreach_get('vertices',e); a,b=e.reshape(-1,2).T; deg=np.maximum(1,np.bincount(a,minlength=n)+np.bincount(b,minlength=n))
def avg(v): return np.stack([np.bincount(a,v[b,i],n)+np.bincount(b,v[a,i],n) for i in range(v.shape[1])],1)/deg[:,None]
s=co
for _ in range(6): s=avg(s)
c=((co-s)*no).sum(1)/np.median(np.linalg.norm(co[a]-co[b],axis=1)); c=avg(c[:,None])[:,0]; c=np.clip(c/np.percentile(np.abs(c),92),-1,1)
at=me.color_attributes.new('ao','FLOAT_COLOR','POINT'); me.color_attributes.active_color=at; f_=f'ao_{o.name}.npy'
if os.path.exists(f_): ao=np.load(f_)
else:
    sc.render.engine='CYCLES'; sc.cycles.samples=32; sc.cycles.device='CPU'
    if not sc.world: sc.world=bpy.data.worlds.new('w')
    sc.world.light_settings.distance=.12
    for x in bpy.data.objects: x.select_set(False)
    o.hide_render=False; o.select_set(True); bpy.context.view_layer.objects.active=o
    bpy.ops.object.bake(type='AO',target='VERTEX_COLORS'); v=np.empty(n*4,np.float32); at.data.foreach_get('color',v); ao=avg(v.reshape(-1,4)[:,:1])[:,0]; np.save(f_,ao)
f=(1-P['ao']*(1-np.clip(ao,0,1)))*(1+P['edge']*np.clip(c,0,1)+P['cav']*np.clip(c,-1,0)); at.data.foreach_set('color',np.repeat(f.astype(np.float32),4))
def tools(t):
    N,L=t.nodes,t.links.new
    def put(s,v):
        if isinstance(v,(int,float)): s.default_value=v
        elif isinstance(v,tuple): s.default_value=(*v,1)
        else: L(v,s)
    def m(op,x,y=0.,z=0.):
        q=N.new('ShaderNodeMath'); q.operation=op
        for i,v in enumerate((x,y,z)): put(q.inputs[i],v)
        return q.outputs[0]
    def ramp(x,lo,hi,a=0.,b=1.):
        q=N.new('ShaderNodeMapRange'); q.interpolation_type='SMOOTHSTEP'; put(q.inputs['Value'],x)
        for k,v in zip(('From Min','From Max','To Min','To Max'),(lo,hi,a,b)): q.inputs[k].default_value=v
        return q.outputs['Result']
    def mix(k,x,y,how='MIX'):
        q=N.new('ShaderNodeMix'); q.data_type='RGBA'; q.blend_type=how; put(q.inputs[0],k); put(q.inputs[6],x); put(q.inputs[7],y); return q.outputs[2]
    def noise(v,scale,w,sc3=None):
        if sc3: q=N.new('ShaderNodeMapping'); q.inputs['Scale'].default_value=sc3; L(v,q.inputs[0]); v=q.outputs[0]
        q=N.new('ShaderNodeTexNoise'); q.noise_dimensions='4D'; L(v,q.inputs['Vector'])
        for k,x in (('Scale',scale),('Detail',7.),('Roughness',.62),('W',w)): q.inputs[k].default_value=x
        return q.outputs[0]
    def bw(x): q=N.new('ShaderNodeRGBToBW'); L(x,q.inputs[0]); return q.outputs[0]
    return N,L,m,ramp,mix,noise,bw
for mat in [s.material for s in o.material_slots]:
    t=mat.node_tree; N,L,m,ramp,mix,noise,bw=tools(t); B=next(x for x in N if x.type=='BSDF_PRINCIPLED'); base=B.inputs['Base Color'].links[0].from_socket
    pos=N.new('ShaderNodeTexCoord').outputs['Object']; lum=bw(base)
    paint=ramp(lum,.05,.16)                                            # 0 the windows, rubber and gaps
    col=mix(paint,base,mix(1.,base,tuple(P[k]*P['paint'] for k in 'RGB'),'MULTIPLY'))
    col=mix(m('MULTIPLY',ramp(noise(pos,5.,2.3),.44,.66),P['grime']),col,(.075,.055,.032))   # grime in patches
    col=mix(m('MULTIPLY',ramp(noise(pos,9.,7.1,(1,1,.12)),.5,.66),P['streak']),col,(.06,.045,.028))  # run down the walls
    if hull:
        z=N.new('ShaderNodeSeparateXYZ'); L(pos,z.inputs[0]); h=m('ADD',z.outputs[2],m('MULTIPLY',m('SUBTRACT',noise(pos,7.,4.4),.5),.35))
        col=mix(ramp(h,-.33,-.06,P['dust'],0.),col,(.17,.115,.062))     # dust thrown up from the ground
    k=N.new('ShaderNodeAttribute'); k.attribute_name='ao'; v=N.new('ShaderNodeVectorMath'); v.operation='SCALE'; L(col,v.inputs[0]); L(k.outputs['Fac'],v.inputs['Scale']); L(v.outputs[0],B.inputs['Base Color'])
    for x in N:
        if x.type=='NORMAL_MAP': x.inputs[0].default_value=P['normal']
for w in [x for x in bpy.data.objects if x.name.startswith('wheel_')]:
    t=w.data.materials[0].node_tree; N,L,m,ramp,mix,noise,bw=tools(t); im=next(x for x in N if x.type=='TEX_IMAGE' and x.image.name.startswith('Image_0')); outs=[l.to_socket for l in im.outputs[0].links]
    q=N.new('ShaderNodeSeparateXYZ'); L(N.new('ShaderNodeTexCoord').outputs['Object'],q.inputs[0]); r=m('SQRT',m('ADD',m('MULTIPLY',q.outputs[0],q.outputs[0]),m('MULTIPLY',q.outputs[2],q.outputs[2])))
    lum=bw(im.outputs[0]); c0=mix(m('MULTIPLY',m('MULTIPLY',ramp(r,.098,.104,1.,0.),ramp(lum,.05,.16)),P['rim']),im.outputs[0],mix(1.,(P['rr']/.3,P['rg']/.3,P['rb']/.3),im.outputs[0],'MULTIPLY'))
    for x in outs: L(c0,x)
bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(OUT),compress=False,copy=True); print('SAVED',OUT)
