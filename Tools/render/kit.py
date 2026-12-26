# Éléments du panneau modélisés et éclairés en 3D (Blender Cycles). 1 unité = 10 px d'interface.
import bpy, math, os, sys
from mathutils import Vector
TEX=os.path.join(os.path.dirname(os.path.abspath(__file__)),'tex','')
TILT=math.radians(15); OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'out',''); SCALE=2
def reset(samples=200):
    bpy.ops.wm.read_factory_settings(use_empty=True); s=bpy.context.scene
    s.render.engine='CYCLES'; s.cycles.samples=samples; s.cycles.use_denoising=True; s.cycles.denoiser='OPENIMAGEDENOISE'
    s.view_settings.view_transform='Standard'; s.render.film_transparent=True
    s.render.image_settings.file_format='PNG'; s.render.image_settings.color_mode='RGBA'
    w=bpy.data.worlds.new('w'); s.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(1,.96,.92,1); w.node_tree.nodes['Background'].inputs[1].default_value=.10
    light('key',(-26,34,46),(34,34),(1,.93,.84),24000); light('rampe',(14,46,30),(60,8),(1,.97,.92),9000); light('appoint',(40,-40,40),(40,40),(.85,.9,1),3500); light('reflet',(-9,23,58),(22,10),(1,.96,.9),1500)
def light(n,loc,size,col,e):
    d=bpy.data.lights.new(n,'AREA'); d.shape='RECTANGLE'; d.size,d.size_y=size; d.color=col; d.energy=e
    o=bpy.data.objects.new(n,d); o.location=loc; o.rotation_euler=(-Vector(loc)).to_track_quat('-Z','Y').to_euler(); bpy.context.collection.objects.link(o); return o
def mat(n,col,rough,metal=0,coat=0,coatr=.1,sss=0,bump=0,bscale=20,spec=.5,rings=False,aniso=0,emit=None):
    m=bpy.data.materials.new(n); m.use_nodes=True; t=m.node_tree; b=t.nodes['Principled BSDF']; i=b.inputs
    i['Base Color'].default_value=(*col,1); i['Roughness'].default_value=rough; i['Metallic'].default_value=metal
    i['Coat Weight'].default_value=coat; i['Coat Roughness'].default_value=coatr; i['Specular IOR Level'].default_value=spec
    i['Anisotropic'].default_value=aniso
    if sss: i['Subsurface Weight'].default_value=sss; i['Subsurface Radius'].default_value=(.3,.2,.1); i['Subsurface Scale'].default_value=.5
    if aniso:
        g=t.nodes.new('ShaderNodeTangent'); g.direction_type='RADIAL'; g.axis='Z'; t.links.new(g.outputs[0],i['Tangent'])
    if bump:
        co=t.nodes.new('ShaderNodeTexCoord'); src=co.outputs['Object']
        if rings: # tournage : relief fonction du rayon seulement
            l=t.nodes.new('ShaderNodeVectorMath'); l.operation='LENGTH'; f=t.nodes.new('ShaderNodeVectorMath'); f.operation='MULTIPLY'; f.inputs[1].default_value=(1,1,0)
            t.links.new(src,f.inputs[0]); t.links.new(f.outputs[0],l.inputs[0]); src=l.outputs['Value']
        z=t.nodes.new('ShaderNodeTexNoise'); z.inputs['Scale'].default_value=bscale; z.inputs['Detail'].default_value=3
        if rings: z.noise_dimensions='1D'; t.links.new(src,z.inputs['W'])
        else: t.links.new(src,z.inputs['Vector'])
        p=t.nodes.new('ShaderNodeBump'); p.inputs['Strength'].default_value=bump; p.inputs['Distance'].default_value=.02
        t.links.new(z.outputs[0],p.inputs['Height']); t.links.new(p.outputs[0],i['Normal'])
    return m
def mesh(n,v,f,m,smooth=True):
    d=bpy.data.meshes.new(n); d.from_pydata(v,[],f); d.update(); d.materials.append(m)
    if smooth: d.polygons.foreach_set('use_smooth',[True]*len(d.polygons))
    o=bpy.data.objects.new(n,d); bpy.context.collection.objects.link(o); return o
def fillet(p,r,k=5): # profil (rayon, hauteur) en px, coins arrondis
    o=[p[0]]
    for a,b,c in zip(p,p[1:],p[2:]):
        a,b,c=[Vector(q[:2]) for q in(a,b,c)]; q=min(r,(a-b).length*.45,(c-b).length*.45); s,e=b+(a-b).normalized()*q,b+(c-b).normalized()*q
        for j in range(k+1): u=j/k; o.append(tuple(s*(1-u)**2+b*2*u*(1-u)+e*u*u))
    return o+[p[-1]]
def turned(n,prof,m,flutes=0,depth=0,z0=0,z1=0,rot=0,sharp=1.,seg=None,r=.8):
    p=fillet(prof,r); q=[]
    for a,b in zip(p,p[1:]): # subdivision verticale des flancs cannelés
        k=max(1,int(abs(b[1]-a[1])/.8)) if flutes else 1
        q+= [(a[0]+(b[0]-a[0])*j/k,a[1]+(b[1]-a[1])*j/k) for j in range(k)]
    q.append(p[-1]); N=seg or max(128,flutes*16); v=[];f=[]
    for R,z in q:
        w=0 if not flutes else max(0,min(1,(z-z0)/1.2))*max(0,min(1,(z1-z)/1.6)); w=w*w*(3-2*w)
        for j in range(N):
            t=2*math.pi*j/N; c=(.5+.5*math.cos(flutes*(t-rot)))**sharp if flutes else 0
            rr=(R-depth*w*c)/10; v.append((rr*math.sin(t),rr*math.cos(t),z/10))
    for i in range(len(q)-1):
        for j in range(N): a=i*N+j;b=i*N+(j+1)%N; f.append((a,a+N,b+N,b))
    return mesh(n,v,f,m)
def rrect(n,w,h,rad,z0,z1,m,bevel=1.,loc=(0,0),k=8,rot=(0,0,0)):
    c=bpy.data.curves.new(n,'CURVE'); c.dimensions='2D'; c.fill_mode='BOTH'; hh=(z1-z0)/20; c.extrude=max(0,hh-bevel/10); c.bevel_depth=bevel/10; c.bevel_resolution=4
    s=c.splines.new('POLY'); pts=[]; W,H,R=w/20-bevel/10,h/20-bevel/10,max(.01,rad/10-bevel/10)
    for q,(sx,sy) in enumerate(((1,1),(-1,1),(-1,-1),(1,-1))):
        for i in range(k+1): a=math.pi/2*(q+i/k); pts.append((sx*(W-R)+R*math.cos(a),sy*(H-R)+R*math.sin(a),0,1))
    s.points.add(len(pts)-1)
    for a,b in zip(s.points,pts): a.co=b
    s.use_cyclic_u=True; c.materials.append(m); o=bpy.data.objects.new(n,c); o.location=(loc[0]/10,loc[1]/10,(z0+z1)/20); o.rotation_euler=rot; bpy.context.collection.objects.link(o); return o
def catcher():
    o=mesh('sol',[(-60,-60,0),(60,-60,0),(60,60,0),(-60,60,0)],[(0,1,2,3)],mat('sol',(.02,.018,.016),.5)); o.is_shadow_catcher=True; return o
def shoot(name,w,h,tilt=TILT,cy=0):
    s=bpy.context.scene; d=bpy.data.cameras.new('c'); d.type='ORTHO'; d.ortho_scale=max(w,h)/10; o=bpy.data.objects.new('c',d)
    o.location=(0,-60*math.sin(tilt)+cy/10,60*math.cos(tilt)); o.rotation_euler=(tilt,0,0); bpy.context.collection.objects.link(o); s.camera=o
    s.render.resolution_x=int(w*SCALE); s.render.resolution_y=int(h*SCALE); s.render.filepath=OUT+name+'.png'; bpy.ops.render.render(write_still=True)
IVORY=lambda:mat('ivoire',(.80,.715,.545),.27,coat=.35,coatr=.12,sss=.12,bump=.10,bscale=9)
BLACK=lambda:mat('noir',(.012,.0115,.011),.34,bump=.12,bscale=14)
ALU=lambda:mat('alu',(.78,.76,.72),.27,metal=1,aniso=.75,bump=.25,bscale=26,rings=True)
