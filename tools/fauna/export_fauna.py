"""Export the current Fauna.blend to the rigid-hierarchy runtime format."""
import bpy, struct, sys
from pathlib import Path
from math import isfinite
SAMPLES=16
CLIPS=['Rest','Patrol','Alert','Chase','Attack','Hurt']
def linear(c):return c/12.92 if c<=.04045 else ((c+.055)/1.055)**2.4
def srgb(c):return 12.92*c if c<=.0031308 else 1.055*c**(1/2.4)-.055
def pack(fmt,*xs):return struct.pack('<'+fmt,*xs)

def export(output):
    scene=bpy.context.scene
    old=scene.frame_current
    scene.frame_set(1)
    roots=sorted((o for o in scene.objects if 'fauna_species' in o),key=lambda o:o['fauna_species'])
    if [o['fauna_species'] for o in roots]!=list(range(40)):raise ValueError('Need exactly 40 species roots indexed 0 to 39')
    graph=bpy.context.evaluated_depsgraph_get()
    records=[]
    for root in roots:
        parts=sorted((p for p in root.children_recursive if p.type=='MESH'),key=lambda p:p.name)
        if not 0<len(parts)<=128:raise ValueError(root.name+' must have 1..128 mesh parts')
        inds=[];verts=bytearray();lookup={}
        for j,p in enumerate(parts):
            ob=p.evaluated_get(graph)
            me=ob.to_mesh()
            me.calc_loop_triangles()
            colors=[tuple(srgb(max(0,min(c,1))) for c in m.diffuse_color[:3]) if m else (.5,)*3 for m in me.materials] or [(.5,)*3]
            normals=me.corner_normals
            for tri in me.loop_triangles:
                col=colors[tri.material_index]
                for ix,loop in zip(tri.vertices,tri.loops):
                    no=tuple(normals[loop].vector)
                    key=j,ix,no,col
                    if key not in lookup:
                        xyz=tuple(me.vertices[ix].co)
                        if not all(isfinite(x) for x in xyz+no):raise ValueError(p.name+' has invalid geometry')
                        lookup[key]=len(lookup)
                        verts.extend(pack('9fI',*xyz,*no,*col,j))
                    inds.append(lookup[key])
            ob.to_mesh_clear()
        if not inds:raise ValueError(root.name+' has no triangles')
        data=bytearray(pack('3I',len(lookup),len(inds),len(parts)))+verts+pack(f'{len(inds)}I',*inds)
        records.append((root,parts,data))
        print(f'{root.name}: {len(lookup)} verts, {len(inds)//3} tris, {len(parts)} parts',flush=True)
    try:
        for clip in range(len(CLIPS)):
            for frame in range(SAMPLES):
                scene.frame_set(1+clip*(SAMPLES+1)+frame)
                for root,parts,data in records:
                    inv=root.matrix_world.inverted()
                    for p in parts:
                        m=inv@p.matrix_world
                        R=m.to_3x3()
                        if not R.is_orthogonal or abs(R.determinant()-1.)>.0001 or any(abs(x-1.)>.0001 for x in m.to_scale()):
                            raise ValueError('Apply scale and clear shear on '+p.name)
                        values=tuple(x for row in m[:3] for x in row)
                        if not all(isfinite(v) for v in values):raise ValueError(p.name+' transform invalid')
                        data.extend(pack('12f',*values))
    finally:scene.frame_set(old)
    output=Path(output).resolve()
    output.parent.mkdir(parents=True,exist_ok=True)
    temp=output.with_suffix('.part')
    with temp.open('wb') as f:
        f.write(pack('8s3I',b'HRFAUNA1',len(records),len(CLIPS),SAMPLES))
        for _,_,data in records:f.write(data)
    temp.replace(output)
    print('Saved',output,output.stat().st_size,'bytes',flush=True)

if __name__=='__main__':
    if '--' not in sys.argv:raise SystemExit('Pass -- /path/to/fauna.bin')
    export(Path(sys.argv[sys.argv.index('--')+1]))
