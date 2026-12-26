import sys; from kit import *
W,H,C,L=960,690,36,26
def X(x): return x-W/2
def Y(y): return H/2-y
def woodmat(n,strength,rough=.36):
    m=bpy.data.materials.new(n); m.use_nodes=True; t=m.node_tree; b=t.nodes['Principled BSDF']
    a=t.nodes.new('ShaderNodeTexImage'); a.image=bpy.data.images.load(f'{TEX}{n}.png'); a.interpolation='Cubic'
    r=t.nodes.new('ShaderNodeTexImage'); r.image=bpy.data.images.load(f'{TEX}{n}_b.png'); r.image.colorspace_settings.name='Non-Color'
    h=t.nodes.new('ShaderNodeHueSaturation'); h.inputs['Saturation'].default_value=.93; h.inputs['Value'].default_value=1.12*strength
    p=t.nodes.new('ShaderNodeBump'); p.inputs['Strength'].default_value=.35; p.inputs['Distance'].default_value=.03
    t.links.new(a.outputs[0],h.inputs['Color']); t.links.new(h.outputs[0],b.inputs['Base Color']); t.links.new(r.outputs[0],p.inputs['Height']); t.links.new(p.outputs[0],b.inputs['Normal'])
    b.inputs['Roughness'].default_value=rough; b.inputs['Coat Weight'].default_value=.25; b.inputs['Coat Roughness'].default_value=.28
    return m
def plank(n,x0,y0,x1,y1,z0,z1,m,horizontal,rounding=9): # chants arrondis au quart de rond, UV dans le fil
    w=(y1-y0) if horizontal else (x1-x0); l=(x1-x0) if horizontal else (y1-y0); pr=[]
    for i in range(9): a=math.pi/2*i/8; pr.append((rounding*(1-math.cos(a)),z1-rounding+rounding*math.sin(a)))
    pr=[(0,z0)]+pr+[(w-a,b) for a,b in reversed(pr)]+[(w,z0)]
    v=[];f=[];uv=[]; n2=60
    for j in range(n2+1):
        for a,b in pr:
            if horizontal: v.append((X(x0+l*j/n2)/10,Y(y0+a)/10,b/10))
            else: v.append((X(x0+a)/10,Y(y0+l*j/n2)/10,b/10))
            uv.append((a/w,1-j/n2))
    k=len(pr)
    for j in range(n2):
        for i in range(k-1): a=j*k+i; q=(a,a+k,a+k+1,a+1); f.append(q if not horizontal else q[::-1])
    o=mesh(n,v,f,m); u=o.data.uv_layers.new(name='u')
    for lp in o.data.loops: u.data[lp.index].uv=uv[lp.vertex_index]
    return o
def hole(plate,cx,cy,w,h,r,depth):
    c=rrect('trou',w,h,r,-depth,6,mat('trou',(.004,.004,.004),.4),.05,(X(cx),Y(cy)))
    bpy.context.view_layer.objects.active=c; c.select_set(True); bpy.ops.object.convert(target='MESH'); c=bpy.context.object; c.select_set(False)
    m=plate.modifiers.new('b','BOOLEAN'); m.operation='DIFFERENCE'; m.object=c; m.solver='EXACT'; c.hide_render=True
def rim(cx,cy,w,h,r,m,rad=1.1,z=.4):
    c=bpy.data.curves.new('jonc','CURVE'); c.dimensions='3D'; c.bevel_depth=rad/10; c.bevel_resolution=5; s=c.splines.new('POLY'); pts=[]
    for q,(sx,sy) in enumerate(((1,1),(-1,1),(-1,-1),(1,-1))):
        for i in range(13): a=math.pi/2*(q+i/12); pts.append((sx*(w/2-r)+r*math.cos(a),sy*(h/2-r)+r*math.sin(a)))
    s.points.add(len(pts)-1)
    for p,(x,y) in zip(s.points,pts): p.co=((X(cx)+x)/10,(Y(cy)+y)/10,z/10,1)
    s.use_cyclic_u=True; c.materials.append(m); o=bpy.data.objects.new('jonc',c); bpy.context.collection.objects.link(o)
def build(samples):
    reset(samples); s=bpy.context.scene; s.render.film_transparent=False
    for o in list(bpy.data.objects): bpy.data.objects.remove(o)
    s.world.node_tree.nodes['Background'].inputs[1].default_value=.09; s.world.node_tree.nodes['Background'].inputs[0].default_value=(1,.95,.9,1)
    # grande boîte à lumière haut gauche : dégradé doux sur la plaque, filet sur les chants du bois
    light('key',(-46,52,62),(46,40),(1,.93,.84),38000); light('rampe',(10,70,34),(110,10),(1,.97,.93),16000); light('appoint',(70,-40,60),(50,50),(1,.93,.86),6000)
    face=mat('facade',(.0098,.0083,.0072),.40,metal=0,coat=.0,bump=.35,bscale=16)
    p=rrect('facade',W-2*C+4,H-L+4,1,-8,0,face,.3,(X(W/2),Y((H-L)/2)))
    bpy.context.view_layer.objects.active=p; p.select_set(True); bpy.ops.object.convert(target='MESH'); p=bpy.context.object; p.select_set(False)
    blk=mat('jonc',(.012,.011,.010),.22,coat=.4)
    hole(p,480,66,300,88,11,5); rim(480,66,303,91,12.5,blk,1.9,.9)
    for y in (43,97): hole(p,794,y,200,26,4,3); rim(794,y,202,28,5,blk,1.0,.4)
    fond=mat('fond',(.0015,.0015,.0015),.25); mesh('fond',[(-46,20,-.7),(46,20,-.7),(46,34,-.7),(-46,34,-.7)],[(0,1,2,3)],fond)
    # vis à tête fraisée
    n=mat('nickel',(.42,.39,.35),.30,metal=1); d=mat('vide',(.002,.002,.002),.8)
    for x,y,a in ((52,14,.5),(908,14,-.3),(52,649,1.2),(908,649,.15)):
        o=turned('vis',[(4.6,-.2),(4.4,.7),(3.6,1.3),(0.01,1.6)],n,r=.5); o.location=(X(x)/10,Y(y)/10,0)
        for q in (a,a+math.pi/2): c=rrect('f',5.4,1.1,.2,1.2,1.75,d,.02,(X(x),Y(y))); c.rotation_euler=(0,0,q)
    plank('lip',C,H-L,W-C,H+4,-6,9,woodmat('lip',1.0),True,7)
    plank('cheekL',-2,-6,C,H+6,-6,16,woodmat('cheekL',1.0),False); plank('cheekR',W-C,-6,W+2,H+6,-6,16,woodmat('cheekR',1.0),False)
build(int(sys.argv[1]) if len(sys.argv)>1 else 40); shoot('panel',W,H,0)
