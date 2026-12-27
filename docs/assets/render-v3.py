
import bpy,math,sys
from pathlib import Path
from mathutils import Vector,Matrix
import bmesh
root=Path(__file__).resolve().parents[2]
cad=root/'3d print case/v3'; out=root/'docs/assets'
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
sc=bpy.context.scene;sc.render.engine='CYCLES';sc.cycles.samples=26;sc.cycles.use_denoising=True;sc.render.threads_mode='FIXED';sc.render.threads=4
sc.render.resolution_x=1440;sc.render.resolution_y=900;sc.render.resolution_percentage=100
sc.render.image_settings.file_format='JPEG';sc.render.image_settings.quality=92;sc.render.film_transparent=False
sc.world.color=(.14,.15,.16)
sc.view_settings.view_transform='AgX'
def mat(name,color,rough=.42,metal=0):
    m=bpy.data.materials.new(name);m.diffuse_color=(*color,1);m.use_nodes=True;bs=m.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=(*color,1);bs.inputs['Roughness'].default_value=rough;bs.inputs['Metallic'].default_value=metal
    return m
Shell=mat('Matte PLA – warm grey',(.66,.69,.64),.47)
Base=mat('Matte PLA rear stand',(.50,.53,.49),.48)
Glass=mat('Display black glass envelope',(.002,.004,.005),.36)
Glass.node_tree.nodes.get('Principled BSDF').inputs['Specular IOR Level'].default_value=.06
PCB=mat('Illustrative PCB envelope',(.035,.11,.11),.51)
Steel=mat('Illustrative metal fasteners and USB housing',(.45,.49,.50),.28,.85)
Floor=mat('Graphite studio surface',(.045,.061,.057),.75)
# tiny non-geometry procedural finish, kept subtle
ns=Shell.node_tree.nodes;links=Shell.node_tree.links;bs=ns.get('Principled BSDF');tex=ns.new('ShaderNodeTexNoise');tex.inputs['Scale'].default_value=350;tex.inputs['Detail'].default_value=2
bump=ns.new('ShaderNodeBump');bump.inputs['Strength'].default_value=.12;bump.inputs['Distance'].default_value=.0015;links.new(tex.outputs['Fac'],bump.inputs['Height']);links.new(bump.outputs['Normal'],bs.inputs['Normal'])
a=math.radians(40);c=math.cos(a);s=math.sin(a);h=76.8; y0=6+h*c/2;z0=18+h*s/2
S=.01
P=Matrix(((S,0,0,0),(0,c*S,s*S,y0*S),(0,s*S,-c*S,z0*S),(0,0,0,1)))
M=Matrix.Diagonal((S,S,S,1))
normal=Vector((0,s,-c))
def import_stl(name,matrix,material):
    bpy.ops.wm.stl_import(filepath=str(cad/name))
    ob=bpy.context.object;ob.data.transform(matrix)
    bm=bmesh.new();bm.from_mesh(ob.data);bmesh.ops.recalc_face_normals(bm,faces=bm.faces);bm.to_mesh(ob.data);bm.free()
    ob.data.materials.append(material)
    return ob
frame=import_stl('BATDECK-V3-Front-Frame.stl',P,Shell)
stand=import_stl('BATDECK-V3-Rear-Stand.stl',M,Base)
# CAD device envelope from original SCAD, not an asserted exact PCB model.
def posed_box(name,center,dim,material):
    bpy.ops.mesh.primitive_cube_add(size=1)
    ob=bpy.context.object;ob.name=name
    ob.data.transform(Matrix.Translation(Vector(center))@Matrix.Diagonal(Vector((*dim,1))))
    ob.data.transform(P);ob.data.materials.append(material);return ob
glass=posed_box('Glass envelope (approximation from SCAD)',(0,0,(1.61+7.14)/2),(114.4,66.8,7.14-1.61),Glass)
pcb=posed_box('Board envelope (approximation from SCAD)',((55.35-49.6)/2,0,(7.05+12.91)/2),(104.95,62.76,12.91-7.05),PCB)
# actual screen texture is the real firmware native fixture, no photos/private content
screenmat=bpy.data.materials.new('Actual native firmware screenshot');screenmat.use_nodes=True
nodes=screenmat.node_tree.nodes;nodes.clear();o=nodes.new('ShaderNodeOutputMaterial');em=nodes.new('ShaderNodeEmission');tex=nodes.new('ShaderNodeTexImage')
tex.image=bpy.data.images.load(str(out/'dashboard.png'));tex.interpolation='Closest';em.inputs['Strength'].default_value=.92
screenmat.node_tree.links.new(tex.outputs['Color'],em.inputs['Color']);screenmat.node_tree.links.new(em.outputs[0],o.inputs['Surface'])
w=94.0;hh=w*480/800;t=1.58
coords=[P@Vector((-w/2,-hh/2,t)),P@Vector((w/2,-hh/2,t)),P@Vector((w/2,hh/2,t)),P@Vector((-w/2,hh/2,t))]
mesh=bpy.data.meshes.new('Display active area');mesh.from_pydata([tuple(v) for v in coords],[],[(0,1,2,3)]);mesh.update()
uv=mesh.uv_layers.new(name='UVMap')
for i,val in enumerate([(0,0),(1,0),(1,1),(0,1)]):uv.data[i].uv=val
panel=bpy.data.objects.new('Actual native demo screenshot',mesh);bpy.context.collection.objects.link(panel);panel.data.materials.append(screenmat)
# Two approximate connector bodies are inside original right-side reliefs, not PCB engineering geometry.
ports=[]
for v in (-8.6,8.6):
    ports.append(posed_box('USB-C socket body envelope',(54.6,v,9.92),(3.0,8.7,3.1),Steel))
# Ground
bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,-.003));ground=bpy.context.object;ground.data.materials.append(Floor)
def look(ob,target):ob.rotation_euler=(Vector(target)-ob.location).to_track_quat('-Z','Y').to_euler()
def area(name,location,power,size,color):
    bpy.ops.object.light_add(type='AREA',location=location);l=bpy.context.object;l.name=name;l.data.energy=power;l.data.shape='DISK';l.data.size=size;l.data.color=color;look(l,(0,.45,.4))
area('Large soft key',(-2.4,-2.3,4.1),1100,4.0,(1.0,.96,.90))
area('Cool rim',(2.6,2.6,3.4),1250,3.0,(.81,.93,1.0))
area('Front fill',(1.0,-4.0,1.8),420,2.3,(1,.98,.94))
bpy.ops.object.camera_add();cam=bpy.context.object;sc.camera=cam;cam.data.type='ORTHO';cam.data.clip_end=300
def render(name,loc,target,scale):
    cam.location=loc;look(cam,target);cam.data.ortho_scale=scale;sc.render.filepath=str(out/(name+'.jpg'))
    bpy.ops.render.render(write_still=True)
# hero view of assembled final V3 with true CAD profile and native UI
render('v3-front',(2.35,-3.5,2.6),(0,.40,.42),2.20)
# right rear optical view: show both connector reliefs, stand, ventilation.
render('v3-rear',(2.8,3.25,1.85),(0,.43,.41),2.05)
# Exploded pose along CAD panel normal: rear stand remains exactly bed-aligned.
frame.location=-normal*.48
for ob in [glass,pcb,panel,*ports]:ob.location=-normal*.23
# use a slightly different camera to show assembly layers distinctly
render('v3-exploded',(3.9,-2.1,2.45),(0,.25,.57),2.58)
print('RENDERED EXACT V3',frame.name,stand.name)

