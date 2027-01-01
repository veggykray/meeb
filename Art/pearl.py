"""Blender 4.3+. Build the editable Transit No. 7 kit, in metres, nose along X.
blender -b -t 8 --factory-startup -P Art/pearl.py
"""
import bpy, bmesh, math, os, random, struct, zlib
from math import sin,cos,pi,tau,radians,sqrt
from mathutils import Vector, Matrix, noise
from pathlib import Path
root=Path(__file__).resolve().parents[1]
out=Path(os.environ.get('PEARL_OUTPUT',str(root/'Saved'/'Transit')))
out.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.use_light_tree=True
scene.cycles.use_adaptive_sampling=False
scene.cycles.samples=int(os.environ.get('SAMPLES','48'))
scene.cycles.use_denoising=False
scene.cycles.max_bounces=3
scene.cycles.diffuse_bounces=0
scene.cycles.glossy_bounces=2
scene.cycles.sample_clamp_indirect=1.6
scene.render.resolution_x=int(os.environ.get('WIDTH','1440'))
scene.render.resolution_y=scene.render.resolution_x*9//16
scene.render.resolution_percentage=100
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.render.image_settings.file_format='PNG'
scene.view_settings.exposure=-.45
scene.world=bpy.data.worlds.new('Night orbit')
scene.world.use_nodes=True
scene.world.node_tree.nodes.get('Background').inputs[0].default_value=(.001,.0025,.009,1)
def collection(name):
    c=bpy.data.collections.new(name);scene.collection.children.link(c);return c
bay=collection('01   |   Enamel pressure cassettes')
glazing=collection('02   |   Observation galleries')
motor=collection('03   |   Interlock   /   rotating assembly')
sky=collection('04   |   Exosphere')
rig=collection('05   |   Photometry')
materials=[];spec=[]
def mat(name,hexcode,metal,rough,glow=0):
    c=tuple((i/255)**2.2 for i in bytes.fromhex(hexcode))
    m=bpy.data.materials.new(name);m.diffuse_color=(*c,1);m.use_nodes=True
    bs=m.node_tree.nodes.get('Principled BSDF')
    for inp,val in [('Base Color',(*c,1)),('Metallic',metal),('Roughness',rough),('Emission Color',(*c,1)),('Emission Strength',glow)]:
        bs.inputs[inp].default_value=val
    if glow: m.cycles.emission_sampling='NONE'
    if not glow:
        n=m.node_tree.nodes.new('ShaderNodeTexNoise');n.inputs['Scale'].default_value=270
        n.inputs['Detail'].default_value=2
        bump=m.node_tree.nodes.new('ShaderNodeBump')
        bump.inputs['Strength'].default_value=.11;bump.inputs['Distance'].default_value=.009
        n.location=(-810,-230);bump.location=(-550,-230)
        m.node_tree.links.new(n.outputs['Fac'],bump.inputs['Height'])
        m.node_tree.links.new(bump.outputs[0],bs.inputs['Normal'])
    materials.append(m);spec.append((c,metal,rough,glow))
    return len(materials)-1
porcelain=mat('01   Lunar enamel','e1ded6',.28,.28)
white=mat('02   Pale stone','b7c3c7',.32,.31)
navy=mat('03   Carbon blue','162233',.52,.39)
iron=mat('04   Titanium','46596e',.67,.28)
black=mat('05   Seals','070e19',.12,.43)
steel=mat('06   Brushed aluminium','aebdcb',.82,.24)
gold=mat('07   Brass collars','ca854b',.71,.25)
orange=mat('08   Tangerine','fb6d12',.26,.31)
cyan=mat('09   Ion','12ddff',.2,.18,5)
warm=mat('10   Warm diffuser','ffdeab',.12,.18,6)
red=mat('11   Clearance','ff2607',.18,.22,9)
ice=mat('12   Xenon','b3f2ff',.15,.24,7)
blue=mat('13   Reactor liner','0979a4',.4,.24,1.25)
charcoal=mat('14   Graphite','293849',.55,.32)
class Builder:
    def __init__(self):
        self.v=[];self.f=[];self.m=[];self.b=[]
    def push(self,verts,faces,m,bevel=0):
        off=len(self.v);self.v.extend(verts)
        self.f.extend(tuple(off+i for i in f) for f in faces)
        self.m.extend([m]*len(faces));self.b.extend([bevel]*len(verts))
    def prism(self,coords,z0,z1,m,b=0):
        n=len(coords)
        self.push([(x,y,z) for z in (z0,z1) for x,y in coords],
          [tuple(reversed(range(n))),tuple(range(n,2*n))]+[(i,(i+1)%n,((i+1)%n)+n,i+n) for i in range(n)],m,b)
    def plate(self,x0,x1,y0,y1,z0,z1,m,b=0,c=0):
        if c:
            pts=[(x0+c,y0),(x1-c,y0),(x1,y0+c),(x1,y1-c),(x1-c,y1),(x0+c,y1),(x0,y1-c),(x0,y0+c)]
        else:pts=[(x0,y0),(x1,y0),(x1,y1),(x0,y1)]
        self.prism(pts,z0,z1,m,b)
    def cyl(self,p,q,r,m,n=12,b=0,end=None):
        d=(Vector(q)-Vector(p)).normalized()
        t=d.orthogonal().normalized();s=d.cross(t)
        self.push([Vector(c)+(t*cos(i*tau/n)+s*sin(i*tau/n))*radius for c,radius in ((p,r),(q,r if end is None else end)) for i in range(n)],
        [tuple(reversed(range(n))),tuple(range(n,2*n))]+[(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)],m,b)
    def finish(self,name,bend=False):
        data=bpy.data.meshes.new(name)
        for m in materials:data.materials.append(m)
        data.from_pydata(self.v,[],self.f)
        for face,m in zip(data.polygons,self.m):face.material_index=m
        bm=bmesh.new();bm.from_mesh(data);bm.verts.ensure_lookup_table()
        layers={}
        for v,b in zip(bm.verts,self.b):
            if b:layers.setdefault(b,set()).add(v)
        for b,vs in layers.items():
            edges=list({e for v in vs for e in v.link_edges if e.calc_face_angle(0)>.48})
            if edges:bmesh.ops.bevel(bm,geom=edges,offset=b,segments=2,profile=.5,affect='EDGES',clamp_overlap=True)
        if bend:
            # Cut along the arc before forming, keeping all panel seams radial.
            for i in range(-6,7):
                bmesh.ops.bisect_plane(bm,geom=list(bm.verts)+list(bm.edges)+list(bm.faces),
                    plane_co=(0,i*1.22,0),plane_no=(0,1,0),dist=.00001)
            for v in bm.verts:
                x,y,z=v.co;a=y/30
                v.co=(x,(30-z)*sin(a),-(30-z)*cos(a))
        bmesh.ops.triangulate(bm,faces=list(bm.faces))
        bm.normal_update()
        for e in bm.edges:e.smooth=e.calc_face_angle(0)<.64
        for f in bm.faces:f.smooth=True
        bm.to_mesh(data);bm.free();data.update()
        print(name,len(data.vertices),'points',len(data.polygons),'triangles')
        return data
def link(kit,group,x=0,roll=0):
    ob=bpy.data.objects.new(kit.name,kit);group.objects.link(ob);ob.location.x=x;ob.rotation_euler.x=roll
    return ob
half=pi*30/12
def module(window=False):
    o=Builder();box=o.plate;rod=o.cyl
    # The outer pressure shell and the stepped collar at the bay boundary.
    if not window:box(0,20,-half,half,-1.72,-1.58,black)
    for x0,x1,z0,z1,m,b in [
        (0,2,-1.72,.08,navy,.06),(.12,.48,-.1,.49,steel,.07),
        (.45,1.5,-.2,.68,iron,.1),(.58,1.32,.56,.73,navy,.04),
        (.72,.91,.7,.755,cyan if window else steel,.018),(1.49,1.92,-.1,.48,steel,.06)]:
        box(x0,x1,-half,half,z0,z1,m,b)
    if window:
        # Duplex pressure frame, two service struts and bolted latches.
        for sign in [-1,1]:
            y=sign*(half-.32)
            box(1.7,20,y-.315,y+.315,-1.32,.14,iron,.08)
            box(1.8,20,y-.12,y+.12,.12,.24,steel,.03)
            box(2.15,19.7,y-.045,y+.045,.24,.27,cyan)
            for u in (3,16):
                box(u,u+1.55,y-.54,y+.54,-.12,.39,navy,.085,.17)
                box(u+.27,u+1.24,y-.43,y+.43,.38,.44,gold,.025)
        return o.finish('Panoramic bay',True)
    # Paired shields above the machinery bed.
    box(1.7,20,-half,half,-1.56,-1.43,iron)
    for side in [-1,1]:
        def panel(l,r,a,b,z,h,m,bevel=0,clip=0):
            y0,y1=sorted([a*side,b*side]);box(l,r,y0,y1,z,h,m,bevel,clip)
        panel(1.86,20,1.03,half,-1.56,-.3,navy,.075,.24)
        panel(2.02,19.92,1.26,5.86,-.45,0,porcelain,.115,.40)
        panel(2.02,10.86,5.96,half-.07,-.37,-.06,white,.07,.24)
        panel(10.98,19.91,5.96,half-.07,-.37,-.06,porcelain,.07,.24)
        panel(2,20,1.016,1.16,-.85,-.12,steel,.05)
        panel(2.96,9.92,6.47,7.29,-.12,.036,navy,.045,.21)
        panel(3.15,9.7,6.59,7.17,.025,.083,steel,.025,.12)
        panel(3.32,9.54,6.68,7.08,.08,.11,warm,0,.09)
        # Small access hatch, recessed fasteners and hazard chevrons.
        panel(16.84,19.16,2.1,4.99,-.04,.045,iron,.035,.23)
        panel(16.94,19.05,2.20,4.89,.035,.089,white,.02,.22)
        for n in range(5):
            v=2.75+n*.29
            panel(17.43,18.65,v,v+.13,.09,.13,navy,0,.04)
        for u in [2.78,15.92,19.19]:
            for w in (1.84,5.29):
                rod((u,w*side,-.016),(u,w*side,.037),.113,iron,8)
                rod((u,w*side,.036),(u,w*side,.05),.057,black,6)
        for i in range(3):
            xx=5.0+i*.76
            pts=[(xx,3.09),(xx+.49,3.09),(xx+1.16,4.51),(xx+.67,4.51)]
            o.prism([(x,y*side) for x,y in (pts if side>0 else reversed(pts))],.002,.016,orange)
        panel(4.4,8.36,2.69,2.77,.002,.018,orange)
        # Twin braided pipes and support brackets in the light well.
        y=side*.73
        rod((1.87,y,-.62),(20,y,-.62),.16,steel)
        for x in (3.,4.4,12.,17.7):
            rod((x,y,-.62),(x+.25,y,-.62),.216,iron)
            rod((x+.08,y,-.62),(x+.14,y,-.62),.223,gold)
    def conduit(x0,x1,r,m,n=20):
        rod((x0,0,-.41),(x1,0,-.41),r,m,n)
    conduit(1.7,20,.42,blue)
    conduit(2.05,20,.423,cyan)
    for x in (2.12,16.48):
        conduit(x,x+2.85,.53,steel)
        for l,w,r,m in [(0,.49,.72,navy),(.21,.15,.732,gold),(.6,.18,.59,iron),(1.01,.21,.58,iron),
                        (1.5,.13,.57,iron),(2,.66,.65,iron),(2.18,.17,.68,cyan),(2.66,.22,.71,gold)]:
            conduit(x+l,x+l+w,r,m)
        box(x,x+2.66,-1.12,1.12,-1.4,-.91,black,.035)
    return o.finish('Enamel cassette',True)
panel=module();port=module(True)
def rotor():
    o=Builder()
    def disk(x0,x1,r,m,bevel=0,end=None):
        o.cyl((x0,0,0),(x1,0,0),r,m,64,bevel,end)
    disk(-2.05,2,3.92,navy,.17)
    disk(-2.22,-1.96,3.62,steel,.06)
    disk(-2.38,-2.2,3.34,black,.045)
    disk(-2.45,-2.36,3.02,orange)
    disk(-2.69,-2.43,2.81,iron,.1)
    disk(-3.12,-2.66,1.96,steel,.08,2.45)
    disk(-3.24,-3.09,1.7,black,.035)
    disk(-3.32,-3.22,1.41,red)
    disk(-3.45,-3.3,1.24,iron,.042)
    disk(-3.62,-3.44,.72,ice,.04)
    for j in range(20):
        a=tau*j/20
        o.cyl((-2.73,2.57*sin(a),2.57*cos(a)),(-2.67,2.57*sin(a),2.57*cos(a)),.099,gold,8)
    # Cambered airfoils. Tip warning bands stay aligned with the playable lane.
    for j in range(3):
        R=Matrix.Rotation(j*tau/3,3,'X')
        def point(d,t,u):
            return R@Vector((t*.26+u,1.1*sin((d-3)/25*pi)+t,-d))
        spans=[(3.62,.88),(5.1,1.27),(6.1,1.28),(6.25,1.26),(7,1.39),(10,1.81),
               (14,2.16),(18,2.4),(22,2.51),(24.45,2.6),(25.2,2.65),(25.5,2.68),
               (26.1,2.63),(28.4,2.26),(28.88,1.84)]
        # Cap at each end, strips along the leading edge.
        prof=[(-1,0),(-.945,-.20),(-.8,-.29),(-.56,-.32),(.56,-.32),(.81,-.28),(.97,-.12),(1,0),(.95,.15),(.32,.3),(-.78,.29)]
        rings=[[point(d,t*w,u) for t,u in prof] for d,w in spans]
        n=len(prof)
        for i in range(len(rings)-1):
            for k in range(n):
                h=(k+1)%n
                m=([steel,navy,gold,iron,steel,iron,steel,navy,iron,iron,iron][k])
                if i in (0,2,10):m=navy
                if i in (3,9,11):m=orange
                if i==12:m=red
                if i==13:m=warm
                o.push([rings[i][k],rings[i+1][k],rings[i+1][h],rings[i][h]],[(0,1,2,3)],m)
        o.push(rings[-1],[tuple(reversed(range(n)))],orange)
    return o.finish('Turbine 07')
fan=rotor()
# A linked assembly, aligned with the coordinates used at runtime.
for x in range(-20,800,20):
    for j in range(12):
        window=x in (0,20,40,60,80) and j in (8,9,10)
        link(port if window else panel,glazing if window else bay,x,j*tau/12)
hub=link(fan,motor,83,-pi+.11)
# Far hemisphere with limb scattering, cloud bands, blue terminator and stars.
def heavens():
    v=[];f=[];rgb=[]
    center=Vector((740,-680,362))
    view=(-center).normalized()
    right=view.cross(Vector((0,0,1))).normalized()
    up=right.cross(view)
    sun=(up*.76+right*.58-view*.37).normalized()
    def vertex(pt,c):
        v.append(pt);rgb.append((*c,1));return len(v)-1
    N=128
    for k in range(58):
        t=(1.59*k/57)
        for j in range(N):
            a=j*tau/N
            u=view*cos(t)+(right*cos(a)+up*sin(a))*sin(t)
            mu=max(0,u.dot(sun))
            surf=noise.fractal(u*4.7,1,2.1,6)
            air=noise.fractal(u*16,.85,2.2,4)
            wave=(.5+.5*sin(u.z*64+surf*18+air*11))
            c=Vector((.002,.005,.019))+Vector((.026,.18,.48))*mu**.68
            c+=Vector((.94,.94,1))*max(0,surf+.24*air+.23*wave-.08)*mu*1.95
            c+=Vector((.11,.51,1.35))*(1-max(0,u.dot(view)))**6*(.04+mu*1.95)
            c+=Vector((.35,.8,1))*mu**2*(max(0,1-abs(u.dot(view))))**11
            idx=vertex(center+u*84,c)
            if k:
                q=k*N+(j+1)%N
                f.append((0,q,idx) if k==1 else (idx-N,q-N,q,idx))
    rng=random.Random(974)
    for j in range(2600):
        pt=Vector((rng.uniform(-400,2600),-1150,rng.uniform(-1750,1550)))
        r=rng.uniform(.38,1.65)*(1.8 if j%24==0 else 1)
        c=rng.choice([(.42,.69,1.45),(.16,.28,.69),(.71,.92,1.3),(1,.8,.65)])
        first=len(v)
        for dx,dz in ((-r,0),(0,-r),(r,0),(0,r)):
            vertex(pt+Vector((dx,0,dz)),c)
        f.append(tuple(range(first,first+4)))
    mesh=bpy.data.meshes.new('Limb and stars')
    mesh.from_pydata(v,[],f)
    attr=mesh.color_attributes.new(name='Radiance',type='FLOAT_COLOR',domain='POINT')
    for i,c in enumerate(rgb):attr.data[i].color=c
    m=bpy.data.materials.new('Orbit   /   radiance');m.use_nodes=True
    n=m.node_tree.nodes;n.clear()
    vc=n.new('ShaderNodeAttribute');vc.attribute_name='Radiance'
    glow=n.new('ShaderNodeEmission');glow.inputs[1].default_value=1.8
    m.node_tree.links.new(vc.outputs[0],glow.inputs[0])
    m.node_tree.links.new(glow.outputs[0],n.new('ShaderNodeOutputMaterial').inputs[0])
    m.cycles.emission_sampling='NONE'
    mesh.materials.append(m)
    link(mesh,sky)
    return mesh
space=heavens()
def light(name,p,target,power,size,color):
    lamp=bpy.data.lights.new(name,'AREA');lamp.energy=power*.063
    lamp.shape='DISK';lamp.size=size;lamp.color=color
    obj=bpy.data.objects.new(name,lamp);rig.objects.link(obj);obj.location=p
    obj.rotation_euler=(Vector(target)-obj.location).to_track_quat('-Z','Y').to_euler()
for x in range(-10,301,40):
    light('Ceiling bounce',(x,5,22),(x+4,7,-24),37000,19,(.72,.82,1))
    light('Wall wash',(x,8,-23),(x+7,10,18),24000,13,(1,.7,.48))
    light('Skylight',(x,-23,5),(x+6,26,-4),52000,15,(.52,.79,1))
light('Blade edge',(58,-15,19),(84,0,0),85000,11,(1,.83,.62))
light('Halo',(104,7,10),(75,1,-7),165000,10,(.25,.74,1))
def camera(name,pos,look,fov):
    data=bpy.data.cameras.new(name);data.angle=radians(fov);data.clip_end=5000
    obj=bpy.data.objects.new(name,data);rig.objects.link(obj);obj.location=pos
    obj.rotation_euler=(Vector(look)-obj.location).to_track_quat('-Z','Y').to_euler()
    return obj
cam=camera('Flight',(0,0,-19.7),(110,0,-12.4),96)
cam2=camera('Service gallery',(7,4,-16),(56,30,-17),79)
scene.camera=cam
scene.frame_end=240;scene.render.fps=60
# Gate angle follows the simulation's start angle and 1.22 rad/s.
hub.rotation_euler.x=-pi+.11;hub.keyframe_insert(data_path='rotation_euler',frame=1)
hub.rotation_euler.x+=239*1.22/60;hub.keyframe_insert(data_path='rotation_euler',frame=240)
for fc in hub.animation_data.action.fcurves:
    for key in fc.keyframe_points:key.interpolation='LINEAR'
scene.frame_set(1)
scene.use_nodes=True
nt=scene.node_tree;nt.nodes.clear()
# Depth haze limited to the central bore. Observation bay remains clear.
scene.view_layers[0].use_pass_z=True
scene.view_layers[0].use_pass_diffuse_color=True
img=nt.nodes.new('CompositorNodeRLayers');img.location=(-1050,0)
def mathnode(mode,src,b):
    n=nt.nodes.new('CompositorNodeMath');n.operation=mode
    nt.links.new(src,n.inputs[0]);n.inputs[1].default_value=b
    return n.outputs[0]
z=img.outputs['Depth']
fog=mathnode('SUBTRACT',z,32.)
fog=mathnode('DIVIDE',fog,300.)
fog=mathnode('MAXIMUM',fog,0.)
fog=mathnode('MINIMUM',fog,1.)
mask=nt.nodes.new('CompositorNodeEllipseMask')
mask.x=.5;mask.y=.451;mask.width=.32;mask.height=.27
blur=nt.nodes.new('CompositorNodeBlur');blur.filter_type='GAUSS';blur.size_x=int(scene.render.resolution_x*.09);blur.size_y=blur.size_x
nt.links.new(mask.outputs[0],blur.inputs[0])
fac=nt.nodes.new('CompositorNodeMath');fac.operation='MULTIPLY'
nt.links.new(blur.outputs[0],fac.inputs[0]);nt.links.new(fog,fac.inputs[1])
mix=nt.nodes.new('CompositorNodeMixRGB');mix.blend_type='ADD'
nt.links.new(fac.outputs[0],mix.inputs[0]);den=nt.nodes.new('CompositorNodeBilateralblur');den.iterations=1;den.sigma_color=.14;den.sigma_space=1.55
nt.links.new(img.outputs[0],den.inputs[0]);nt.links.new(img.outputs['DiffCol'],den.inputs[1])
combine=nt.nodes.new('CompositorNodeMixRGB')
nt.links.new(mathnode('GREATER_THAN',z,490.),combine.inputs[0])
nt.links.new(den.outputs[0],combine.inputs[1]);nt.links.new(img.outputs[0],combine.inputs[2])
nt.links.new(combine.outputs[0],mix.inputs[1])
mix.inputs[2].default_value=(.38,1.28,2.2,1)
glare=nt.nodes.new('CompositorNodeGlare');glare.glare_type='FOG_GLOW';glare.quality='HIGH';glare.threshold=1.25;glare.size=7
comp=nt.nodes.new('CompositorNodeComposite');comp.location=(300,10)
nt.links.new(mix.outputs[0],glare.inputs[0]);nt.links.new(glare.outputs[0],comp.inputs[0])
# Pack the evaluated Blender geometry once. Metres, mirrored Y for Unreal.
# Uncompressed header: counts. Vertex: float3 position, signed normal,
# linear RGB, glow/10, roughness and metalness. Indices: uint16.
def bake(data,stem):
    dest=root/'Content'/'Transit'
    dest.mkdir(parents=True,exist_ok=True)
    data.calc_loop_triangles()
    skycols=data.color_attributes.get('Radiance')
    normals=data.corner_normals
    verts={};idx=[]
    def byte(t):return round(255*min(1,max(0,t)))
    for tri in data.loop_triangles:
        for vi,li in zip(tri.vertices,tri.loops):
            x,y,z=data.vertices[vi].co
            nx,ny,nz=normals[li].vector
            if skycols:
                c=skycols.data[vi].color
                energy=max(.01,*c[:3])
                rgb=[v/energy for v in c[:3]]
                e=1.8*energy;mt=0;rough=1.
            else:
                rgb,mt,rough,e=spec[tri.material_index]
            key=struct.pack('<3f3b6B',x,-y,z,round(nx*127),-round(ny*127),round(nz*127),
                            *map(byte,rgb),byte(e/10),byte(rough),byte(mt))
            idx.append(verts.setdefault(key,len(verts)))
    assert len(verts)<65536
    raw=struct.pack('<II',len(verts),len(idx))+b''.join(verts)+struct.pack('<%dH'%len(idx),*idx)
    blob=struct.pack('<4sI',b'PT07',len(raw))+zlib.compress(raw,9)
    (dest/(stem+'.ptm')).write_bytes(blob)
    print(stem,len(verts),len(idx)//3,len(blob))
for data,stem in [(panel,'Cassette'),(port,'Gallery'),(fan,'Rotor'),(space,'Orbit')]:
    bake(data,stem)

if os.getenv('SAVE'):
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'Pearl_Transit.blend'),compress=True)
if not os.getenv('SKIP_RENDER'):
    scene.render.filepath=str(out/'Flight.png')
    bpy.ops.render.render(write_still=True)
