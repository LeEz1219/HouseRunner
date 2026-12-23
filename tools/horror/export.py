"""HouseRunner • export the evaluated meshes, material slots and keyframed joints."""
import bpy, struct, sys
from pathlib import Path
from math import isfinite

def srgb(c):
    return c*12.92 if c<.0031308 else 1.055*c**(1/2.4)-.055

def encode(c):
    return max(0,min(255,round(255*c)))

def pack(fmt,*args):
    return struct.pack('<'+fmt,*args)

def export(output):
    scene=bpy.context.scene
    old=scene.frame_current
    scene.frame_set(1)
    roots=sorted([ob for ob in scene.objects if 'scare_id' in ob],key=lambda o:o['scare_id'])
    if [ob['scare_id'] for ob in roots]!=list(range(30)):raise RuntimeError('Require one root for each ID 0 through 29')
    graph=bpy.context.evaluated_depsgraph_get()
    records=[]
    for root in roots:
        parts=sorted([ob for ob in root.children_recursive if ob.type=='MESH'],key=lambda p:p.name)
        if not 1<=len(parts)<=128:raise ValueError(root.name+' must have 1–128 mesh parts')
        geometry=bytearray()
        indices=[]
        for j,p in enumerate(parts):
            ob=p.evaluated_get(graph)
            me=ob.to_mesh()
            me.calc_loop_triangles()
            mats=[(*[encode(srgb(c)) for c in m.diffuse_color[:3]],encode(m.get('emission',0))) if m else (100,100,100,0) for m in me.materials] or [(100,100,100,0)]
            normals=me.corner_normals
            lookup={}
            for tri in me.loop_triangles:
                mat=mats[tri.material_index]
                for i,loop in zip(tri.vertices,tri.loops):
                    n=tuple(round(127*v) for v in normals[loop].vector)
                    key=(i,n,mat)
                    if key not in lookup:
                        xyz=tuple(me.vertices[i].co)
                        if not all(isfinite(v) for v in xyz):raise ValueError(p.name)
                        lookup[key]=len(geometry)//20
                        geometry.extend(pack('3f3bB4B',*xyz,*n,j,*mat))
                    indices.append(lookup[key])
            ob.to_mesh_clear()
        if not indices:raise RuntimeError('Empty creature '+root.name)
        data=bytearray(pack('3I3f',len(geometry)//20,len(indices),len(parts),*root['hue']))+geometry+pack(str(len(indices))+'I',*indices)
        records.append((root,parts,data))
        print(root.name,len(geometry)//20,'vertices',len(indices)//3,'triangles',len(parts),'joints',flush=True)
    try:
        for t in range(1,42):
            scene.frame_set(t)
            for root,parts,data in records:
                inv=root.matrix_world.inverted()
                for p in parts:
                    m=inv@p.matrix_world
                    row=tuple(x for r in m[:3] for x in r)
                    if not all(isfinite(x) and abs(x)<100 for x in row):raise ValueError(p.name+' has an invalid sampled pose')
                    data.extend(pack('12f',*row))
    finally:scene.frame_set(old)
    output=Path(output).resolve()
    output.parent.mkdir(parents=True,exist_ok=True)
    temp=output.with_suffix('.part')
    with open(temp,'wb') as out:
        out.write(pack('8sII',b'HRSCARE1',len(records),41))
        for _,_,data in records:out.write(data)
    temp.replace(output)
    print('Exported',output.stat().st_size,'bytes',flush=True)

if __name__=='__main__':
    export(sys.argv[sys.argv.index('--')+1])
