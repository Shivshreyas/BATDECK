"""Convert exact V3 printable STLs and simplified panel envelope to a web GLB.
The front frame's transform is copied from the original assembly CAD.
Glass/PCB are illustrative envelopes, not a manufacturer model.
"""
import bpy, math, os, sys, bmesh
from mathutils import Vector, Matrix
from pathlib import Path
root=Path.cwd(); source=root.parent/'3d print case'/'v3'; lite=os.getenv('BATDECK_LITE')=='1';out=root/'dist/assets'/('batdeck-v3-lite.glb' if lite else 'batdeck-v3.glb')
bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete(use_global=False)
c=math.cos(math.radians(40));s=math.sin(math.radians(40));y0=6+76.8*c/2;z0=18+76.8*s/2
pose=Matrix(((1,0,0,0),(0,c,s,y0),(0,s,-c,z0),(0,0,0,1)))
center=Vector((0,43,27))
def mat(name,rgb,rough=.5,metal=0):
    m=bpy.data.materials.new(name);m.diffuse_color=(*rgb,1);m.use_nodes=True
    p=m.node_tree.nodes.get('Principled BSDF');p.inputs['Base Color'].default_value=(*rgb,1);p.inputs['Roughness'].default_value=rough;p.inputs['Metallic'].default_value=metal
    return m
pla=mat('Graphite PLA',(0.115,.135,.14),.6)
glass=mat('Glass',(0.006,.01,.012),.22,.1)
pcb=mat('PCB envelope',(.035,.13,.095),.6)
metal=mat('Connector envelope',(.38,.42,.44),.3,.72)
display=mat('Native LVGL dashboard',(1,1,1),.45)
nodes=display.node_tree.nodes; p=nodes.get('Principled BSDF'); im=nodes.new('ShaderNodeTexImage');im.image=bpy.data.images.load(str(root/'dist/assets/dashboard.png'));display.node_tree.links.new(im.outputs['Color'],p.inputs['Base Color']);display.node_tree.links.new(im.outputs['Color'],p.inputs['Emission Color']);p.inputs['Emission Strength'].default_value=.6
def normalize(obj, transform):
    mesh=obj.data;mesh.transform(transform)
    if transform.to_3x3().determinant()<0:
        bm=bmesh.new();bm.from_mesh(mesh);bmesh.ops.reverse_faces(bm,faces=list(bm.faces));bm.to_mesh(mesh);bm.free()
    for v in mesh.vertices: v.co=(v.co-center)*.01
    mesh.update();return obj
def load(name, path, trans):
    bpy.ops.wm.stl_import(filepath=str(path));o=bpy.context.object;o.name=name
    normalize(o,trans);o.data.materials.append(pla)
    if lite:
        dec=o.modifiers.new('Web fallback simplification','DECIMATE');dec.ratio=.28 if name=='FRAME' else .18
        bpy.context.view_layer.objects.active=o;bpy.ops.object.modifier_apply(modifier=dec.name)
    return o
frame=load('FRAME',source/'BATDECK-V3-Front-Frame.stl',pose)
stand=load('STAND',source/'BATDECK-V3-Rear-Stand.stl',Matrix.Identity(4))
def box(name,size,center_local,mat):
    bpy.ops.mesh.primitive_cube_add(size=1);o=bpy.context.object;o.name=name
    o.dimensions=size;bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    normalize(o,pose@Matrix.Translation(Vector(center_local)));o.data.materials.append(mat)
    return o
box('GLASS',(114.4,66.8,5.5),(0,0,4.37),glass)
box('PCB',(104.95,62.76,4.5),(2.875,0,9.3),pcb)
for i,v in enumerate([-8.6,8.6]):box('PORT_'+str(i+1),(8.5,8.6,3.5),(51.1,v,9.9),metal)
# Screen is front-facing plane in local coordinates, UV maps the native screenshot.
w,h=94.4,56.64;t=1.59
mesh=bpy.data.meshes.new('screen');mesh.from_pydata([(-w/2,-h/2,t),(w/2,-h/2,t),(w/2,h/2,t),(-w/2,h/2,t)],[],[(0,1,2,3)]);mesh.update()
o=bpy.data.objects.new('SCREEN',mesh);bpy.context.collection.objects.link(o)
uv=mesh.uv_layers.new(name='UVMap'); coords=[(0,0),(1,0),(1,1),(0,1)]
for poly in mesh.polygons:
    for loop in poly.loop_indices: uv.data[loop].uv=coords[mesh.loops[loop].vertex_index]
# Local +t points into housing. Reverse face so front is -t before reflection.
bm=bmesh.new();bm.from_mesh(mesh);bmesh.ops.reverse_faces(bm,faces=list(bm.faces));bm.to_mesh(mesh);bm.free()
normalize(o,pose);o.data.materials.append(display)
bpy.ops.export_scene.gltf(filepath=str(out),export_format='GLB',export_apply=True,export_materials='EXPORT')
print('GLB exported:',out,out.stat().st_size)
