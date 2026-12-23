"""Shared mesh profiles and Blender animation primitives for the hero workshop."""
from math import pi, sin, cos
from functools import lru_cache
import bpy
from mathutils import Vector, Matrix, Quaternion

FPS, TRAIT_START, TRAIT_COUNT = 12, 97, 24
ULT_START, ULT_COUNT = 53, FPS
PROFILES = ["Orb", "Point", "Claw", "Armor", "Rim", "Fin", "Hook"]

def linear(rgb):
    return tuple(max(0., min(1.,v))**2.2 for v in rgb)

def sculpt(p, k):
    # Same deformed shared topology as shaders/beast.vert in High mode.
    x,y,z=p
    if k==0:return p
    if k==3:return tuple(a*(1.275-.275*a*a) for a in p)
    taper={1:.54,4:.126,5:.34}.get(k,.80)
    bow={2:.48,5:.245,6:.96}.get(k,0.)
    radius=(1-taper*z)*(1+(.55 if k==4 else 0.)*z*z)
    return (x*radius,y*radius+bow*(1-z*z),z*(1+(.44 if k==4 else 0.)*(1-z*z)))

@lru_cache(None)
def finish(glow):
    m=bpy.data.materials.new("Workshop • glow" if glow else "Workshop • satin")
    m.use_nodes=True
    nt=m.node_tree
    color=nt.nodes.new("ShaderNodeObjectInfo")
    color.location=(-360,200)
    bsdf=nt.nodes.get("Principled BSDF")
    bsdf.inputs["Roughness"].default_value=.26 if glow else .38
    bsdf.inputs["Metallic"].default_value=.11
    nt.links.new(color.outputs["Color"],bsdf.inputs["Base Color"])
    if glow:
        nt.links.new(color.outputs["Color"],bsdf.inputs["Emission Color"])
        bsdf.inputs["Emission Strength"].default_value=1.8
    return m

@lru_cache(None)
def mesh(profile, glow):
    n,h=20,12
    verts=[sculpt((0.,0.,-1.),profile)]
    for j in range(1,h):
        lat=pi*(j/h-.5)
        for i in range(n):
            a=2*pi*i/n
            verts.append(sculpt((cos(a)*cos(lat),sin(a)*cos(lat),sin(lat)),profile))
    verts.append(sculpt((0.,0.,1.),profile))
    faces=[]
    for i in range(n):
        a=i+1;b=(i+1)%n+1
        faces.append((0,b,a))
        for j in range(h-2):
            faces.append((a,b,b+n,a+n))
            a+=n;b+=n
        faces.append((a,b,len(verts)-1))
    data=bpy.data.meshes.new(PROFILES[profile]+(" • glow" if glow else " • satin"))
    data.from_pydata(verts,[],faces)
    data.update()
    data.polygons.foreach_set("use_smooth",[True]*len(faces))
    data["hr_profile"]=profile
    data.materials.append(finish(glow))
    return data

def create(group, name, profile, rgb, shine):
    obj=bpy.data.objects.new(name,mesh(profile,shine>1.))
    group.objects.link(obj)
    obj.rotation_mode='QUATERNION'
    obj.color=(*linear(rgb),1.)
    obj["hr_finish"]=shine
    return obj

def key(action,path,axis,co,kind=1):
    curve=action.fcurves.new(data_path=path,index=axis)
    points=curve.keyframe_points
    n=len(co)//2
    points.add(n)
    points.foreach_set("co",co)
    points.foreach_set("interpolation",[kind]*n)
    curve.update()
    return curve

def play(obj,samples,start):
    """Apply translation, quaternion and scale tracks, dropping constant channels."""
    action=bpy.data.actions.new(obj.name+" • pose")
    obj.animation_data_create().action=action
    for name,dim,idx in (("location",3,0),("rotation_quaternion",4,3),("scale",3,7)):
        setattr(obj,name,samples[0][idx:idx+dim])
        for j in range(dim):
            col=[row[idx+j] for row in samples]
            if max(col)-min(col)<1.e-5:continue
            co=[]
            for i,v in enumerate(col):
                # Skip interiors of constant plateaus, e.g. folded hardware.
                if 0<i<len(col)-1 and abs(v-col[i-1])<1.e-6 and abs(v-col[i+1])<1.e-6:continue
                co.extend((start+i,v))
            key(action,name,j,co)
    return action

def smooth_quat(previous,current):
    if previous is not None and previous.dot(current)<0:current.negate()
    return current

def layer(scene,name):
    c=bpy.data.collections.new(name)
    scene.collection.children.link(c)
    return c
