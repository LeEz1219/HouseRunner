"""Render the game model reference plate directly from the source .blend."""
import bpy, sys, os
from mathutils import Vector
from math import pi, sin, cos
from pathlib import Path
import numpy as np

here=Path(__file__).resolve().parent
args=sys.argv[sys.argv.index('--')+1:]
out=Path(args[0]).resolve()
fonts=Path(args[1]).resolve() if len(args)>1 else here.parent.parent/'fonts'
preview='--preview' in args
scene=bpy.context.scene
scene.frame_set(1)
scene.render.engine='CYCLES'
scene.cycles.samples=12 if preview else 24
scene.cycles.use_denoising=False
scene.cycles.max_bounces=2
scene.cycles.diffuse_bounces=1
scene.cycles.glossy_bounces=1
scene.cycles.use_adaptive_sampling=True
scene.cycles.adaptive_threshold=.012
scene.view_settings.view_transform='Standard'
scene.render.film_transparent=False
W,H=2958,3749
scale=240.
scene.render.resolution_x=W
scene.render.resolution_y=H
scene.render.resolution_percentage=50 if preview else 100
scene.render.image_settings.file_format='JPEG' if out.suffix.lower() in ('.jpg','.jpeg') else 'PNG'
scene.render.image_settings.quality=96
scene.render.image_settings.color_mode='RGB'
scene.render.filepath=str(out)
scene.world=bpy.data.worlds.new('Cool studio')
scene.world.color=(.42,.464,.50)
for material in bpy.data.materials:
    if not material.name.startswith('Pigment'):continue
    col=material.diffuse_color[:]
    material.use_nodes=True
    bs=material.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=col
    bs.inputs['Roughness'].default_value=.36 if max(col[:3])<.1 else .52
    bs.inputs['Specular IOR Level'].default_value=.29
def link(obj):
    scene.collection.objects.link(obj);return obj
def create(d):
    return link(bpy.data.objects.new(d.name,d))
theta=.684
S,C=sin(theta),cos(theta)
camera=scene.camera=create(bpy.data.cameras.new('Plate camera'))
camera.data.type='ORTHO'
camera.data.ortho_scale=max(W,H)/scale
camera.location=(0,-C*20,S*20)
camera.rotation_euler=(pi/2-theta,0,0)
def pos(x,y,z=0):
    u,v=(x-W/2)/scale,(H/2-y)/scale
    return (u,v*S-z*C,v*C+z*S)
def at(x,y):
    return Vector(((x-W/2)/scale,(H/2-y)/(S*scale),0))
def light(name,direction,energy,angle,color):
    data=bpy.data.lights.new(name,'SUN')
    data.angle=angle
    data.color=color
    data.energy=energy
    ob=create(data)
    ob.rotation_euler=Vector(direction).to_track_quat('-Z','Y').to_euler()
light('Key',(-.55,.58,-1),2.32,.62,(1.,.953,.91))
light('Rim',(.28,-1,-.56),1.29,.46,(.85,.92,1.))
light('Fill',(.85,.2,-.69),.74,.7,(.97,.99,1.))
def diffuse(name,rgb):
    m=bpy.data.materials.new(name)
    m.use_nodes=True
    ns=m.node_tree.nodes
    ns.clear()
    shader=ns.new('ShaderNodeBsdfDiffuse')
    shader.inputs[0].default_value=(*rgb,1)
    flat=ns.new('ShaderNodeEmission')
    flat.inputs[0].default_value=(.87,.905,.897,1.)
    mix=ns.new('ShaderNodeMixShader')
    mix.inputs[0].default_value=.39
    m.node_tree.links.new(shader.outputs[0],mix.inputs[1])
    m.node_tree.links.new(flat.outputs[0],mix.inputs[2])
    m.node_tree.links.new(mix.outputs[0],ns.new('ShaderNodeOutputMaterial').inputs[0])
    return m
def ink(name,h):
    def conv(x):return x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4
    rgb=tuple(conv(int(h[j:j+2],16)/255) for j in (0,2,4))
    m=bpy.data.materials.new(name)
    m.use_nodes=True
    ns=m.node_tree.nodes
    ns.clear()
    shader=ns.new('ShaderNodeEmission')
    shader.inputs[0].default_value=(*rgb,1)
    m.node_tree.links.new(shader.outputs[0],ns.new('ShaderNodeOutputMaterial').inputs[0])
    return m
def page(obj,mat):
    obj.data.materials.append(mat)
    obj.visible_shadow=False
    obj.visible_diffuse=False
    obj.visible_glossy=False
    obj.visible_transmission=False
dark=ink('Slate','11232c')
accent=ink('Green','96efc2')
secondary=ink('Teal','216356')
rule=ink('Rule','becacb')
paper=ink('White','f5fbf9')
def rect(x,y,w,h,mat,z=10):
    d=bpy.data.meshes.new('Line')
    d.from_pydata([pos(x,y+h,z),pos(x+w,y+h,z),pos(x+w,y,z),pos(x,y,z)],[],[(0,1,2,3)])
    page(create(d),mat)
barlow=bpy.data.fonts.load(str(fonts/'BarlowCondensed_700Bold.ttf'))
regular=bpy.data.fonts.load(str(fonts/'DMSans_400Regular.ttf'))
bold=bpy.data.fonts.load(str(fonts/'DMSans_700Bold.ttf'))
def label(text,x,y,size,mat=dark,font=bold,align='LEFT',spacing=1):
    data=bpy.data.curves.new(text,'FONT')
    data.font=font;data.body=text;data.size=size/scale
    data.align_x=align;data.align_y='TOP_BASELINE'
    data.space_character=spacing
    obj=create(data)
    obj.rotation_euler=camera.rotation_euler
    obj.location=pos(x,y,11)
    page(obj,mat)
roots=sorted((o for o in scene.objects if 'fauna_species' in o),key=lambda o:o['fauna_species'])
ground=bpy.data.meshes.new('Ground')
ground.from_pydata([(-50,-50,0),(50,-50,0),(50,50,0),(-50,50,0)],[],[(0,1,2,3)])
g=create(ground)
g.data.materials.append(diffuse('Ivory',(.524,.56,.562)))
rect(-6,-6,W+12,252,dark)
rect(94,57,11,128,accent,10.5)
label('HOUSERUNNER',137,104,66,accent,barlow,spacing=1.035)
label('Apartment wildlife',133,185,101,paper)
label('MODEL REFERENCE',W-96,114,40,accent,bold,'RIGHT',1.14)
label('40 adversaries    /    v0.2.0',W-96,175,44,paper,regular,'RIGHT')
for j in range(7):rect(84,246+(j+1)*423,2790,1.4,rule)
for j in range(4):rect(84+(j+1)*558,280,1.5,3321,rule)
for i,root in enumerate(roots):
    root.location=(0,0,0)
    yaw=(-.51,-.58,-.49,-.51,-.31,-.74,-.69,-.6,-.88,-.62,-.69,-.68,-.48,-.41,-.7,-.69,-.50,-.46,-.56,-.56,
         -.49,-.69,-.24,-.56,-.65,-.54,-.76,-.61,-.38,-.30,-.45,-.31,-.66,-.72,-.56,-.65,-.66,-.54,-.41,-.71)[i]
    root.rotation_euler.z=yaw
    if 11<=i<=15 or 33<=i<=37:
        # Hold a half-spread wing position for the pinned view.
        for p in root.children_recursive:
            if ' Wing ' in p.name:
                p.animation_data_clear()
                p.rotation_euler.z=-.275*(1 if '+' in p.name else -1)
    bpy.context.view_layer.update()
    pts=[]
    for p in root.children_recursive:
        if p.type!='MESH':continue
        mat=np.asarray(p.matrix_world)
        pts.extend(np.asarray([v.co[:] for v in p.data.vertices])@mat[:3,:3].T+mat[:3,3])
    pts=np.array(pts)
    projected=pts@np.array(((1,0),(0,S),(0,C)))
    low=projected.min(axis=0);high=projected.max(axis=0)
    span=(high-low)*scale
    factor=min(463/span[0],265/span[1])
    root.scale=(factor,)*3
    cx=84+(i%5+.5)*558
    cy=246+i//5*423
    root.location=at(cx,cy+170)-Vector(((low[0]+high[0])*.5,(low[1]+high[1])/(2*S),0))*factor
    label('%02d'%(i+1),cx,cy+349,37,secondary,barlow,'CENTER',1.18)
    label(root.name[3:].upper(),cx,cy+398,52,dark,barlow,'CENTER',1.018)
rect(-6,3629,W+12,126,dark)
label('BLENDER     /     6 ANIMATION CLIPS PER SPECIES',95,3703,36,accent,bold,spacing=1.065)
label('Models shown at different scales',W-96,3703,38,paper,regular,'RIGHT')
bpy.ops.render.render(write_still=True)
