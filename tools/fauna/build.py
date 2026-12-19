"""Create a new editable HouseRunner animal library. See README.md before regenerating."""
import bpy, sys
import numpy as np
from mathutils import Matrix
from mathutils import Vector, Euler
from math import sin, cos, pi
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
import export_fauna as ex
import invertebrates
import neighbours

NAMES=['Carpenter Ant','German Cockroach','Silverfish','Earwig','House Centipede','Pill Bug','Carpet Beetle','House Cricket','Jumping Spider','Cellar Spider','Cobweb Spider','Housefly','Mosquito','Yellowjacket','Clothes Moth','Fruit Fly','House Mouse','Brown Rat','House Gecko','Common House Shrew']
NAMES += neighbours.NAMES
MATS={}
def mat(h):
    if h not in MATS:
        m=bpy.data.materials.new('Pigment / '+h.upper())
        m.diffuse_color=tuple(ex.linear(int(h[i:i+2],16)/255) for i in (0,2,4))+(1,)
        m.roughness=.38 if max(m.diffuse_color[:3])<.1 else .53
        MATS[h]=m
    return MATS[h]

class Builder:
    """Rigid-part hierarchy. All dimensions supplied at rest, in animal-local XYZ."""
    def __init__(self, idx):
        self.idx=idx
        self.prefix=f'{idx:02} '
        self.c=bpy.data.collections.new(self.prefix+NAMES[idx])
        bpy.context.scene.collection.children.link(self.c)
        self.root=bpy.data.objects.new(self.prefix+NAMES[idx],None)
        self.c.objects.link(self.root)
        self.root.empty_display_size=.05
        self.root['fauna_species']=idx
        self.root['body_length']=1.0
        self.root.location=((idx%5-2)*2.65,(3.5-idx//5)*2.4,0)
        self.parts={}
    def bone(self,name,pivot,parent=None,motion=None):
        assert name not in self.parts, name
        self.parts[name]=(Vector(pivot),parent,motion,[],[],[])
        return name
    def mesh(self,bone,vertices,faces,color):
        pivot,_,_,v,f,c=self.parts[bone]
        off=len(v)
        v.extend(Vector(x)-pivot for x in vertices)
        f.extend(tuple(i+off for i in face) for face in faces)
        c.extend([color]*len(faces) if isinstance(color,str) else color)
        assert len(c)==len(f)
    def ball(self,bone,center,radii,color,rot=(0,0,0),n=12):
        a,b,c=radii
        k=max(4,n//2)
        r=Euler(rot).to_matrix()
        p=Vector(center)
        v=[p+r@Vector((0,0,-c))]
        for j in range(1,k):
            h=pi*(j/k-.5)
            for i in range(n):
                q=2*pi*i/n
                v.append(p+r@Vector((a*cos(q)*cos(h),b*sin(q)*cos(h),c*sin(h))))
        v.append(p+r@Vector((0,0,c)))
        f=[]
        for i in range(n):
            ia=1+i; ib=1+(i+1)%n
            f.append((0,ib,ia))
            for j in range(k-2):
                f.append((ia,ib,ib+n,ia+n))
                ia+=n;ib+=n
            f.append((ia,ib,len(v)-1))
        self.mesh(bone,v,f,color)
    def tube(self,bone,points,radii,color,n=7):
        ps=[Vector(x) for x in points]
        rs=[radii]*len(points) if isinstance(radii,(float,int)) else radii
        assert len(ps)==len(rs) and len(ps)>1
        v=[]; f=[]
        for j,p in enumerate(ps):
            tangent=(ps[min(j+1,len(ps)-1)]-ps[max(j-1,0)]).normalized()
            if j==0:u=tangent.orthogonal().normalized()
            w=tangent.cross(u).normalized()
            if w.length_squared<.3:w=tangent.orthogonal().normalized()
            u=w.cross(tangent).normalized()
            for i in range(n):
                phi=2*pi*i/n
                v.append(p+max(rs[j],.00015)*(cos(phi)*u+sin(phi)*w))
                if j:
                    ia=(j-1)*n+i; ib=(j-1)*n+(i+1)%n
                    f.append((ia,ib,ib+n,ia+n))
        f.extend([tuple(reversed(range(n))),tuple(range(len(v)-n,len(v)))])
        self.mesh(bone,v,f,color)
    def leaf(self,bone,outline,color):
        vs=[Vector(p) for p in outline]
        m=len(vs)
        center=sum(vs,Vector())/m
        f=[(m,i,(i+1)%m) for i in range(m)]
        normal=(vs[0]-center).cross(vs[1]-center).normalized()
        self.mesh(bone,[p+normal*.00085 for p in vs+[center]],f,color)
        self.mesh(bone,[p-normal*.00085 for p in vs+[center]],[tuple(reversed(x)) for x in f],color)
    def ground_offsets(self):
        # Solve the lowest visible contact for each sampled pose. The vertex
        # pass permits antennae and tails to take over contact during attacks.
        points={n:np.array(v,dtype=np.float32) for n,(_,_,_,v,_,_) in self.parts.items() if v}
        offsets=[]
        for c in range(len(ex.CLIPS)):
            cycle=[]
            for k in range(ex.SAMPLES+1):
                u=k/ex.SAMPLES
                if k==ex.SAMPLES and c<4:u=0.
                matrices={None:Matrix.Identity(4)}
                bottom=1.
                for name,(pivot,parent,motion,v,_,_) in self.parts.items():
                    p=pivot-(self.parts[parent][0] if parent else Vector())
                    rx,ry,rz,x,y,z=motion(c,u) if motion else (0.,)*6
                    M=matrices[name]=matrices[parent]@Matrix.Translation(p+Vector((x,y,z)))@Euler((rx,ry,rz)).to_matrix().to_4x4()
                    if v:
                        bottom=min(bottom,M[2][3]+float(np.min(points[name]@np.array(M[2][:3],dtype=np.float32))))
                airborne=(self.idx in (7,8,22,26) and c in (1,3,4)) or c==5 or ((11<=self.idx<=15 or 32<=self.idx<=37) and c!=0)
                cycle.append(max(0.,.001-bottom) if airborne else .001-bottom)
            offsets.extend(cycle)
        return offsets
    def finish(self):
        objects={None:self.root}
        if not 16<=self.idx<20:
            offsets=self.ground_offsets()
            solver=objects[None]=bpy.data.objects.new(self.prefix+'Ground clearance',None)
            self.c.objects.link(solver)
            solver.parent=self.root
            solver.empty_display_size=.022
            for fi,z in enumerate(offsets):
                solver.location.z=z
                solver.keyframe_insert('location',index=2,frame=fi+1,group='Contact')
            for curve in getattr(solver.animation_data.action,'fcurves',()):
                for key in curve.keyframe_points:key.interpolation='LINEAR'

        for name,(pivot,parent,motion,v,f,c) in self.parts.items():
            mesh=None
            if v:
                mesh=bpy.data.meshes.new(self.prefix+name)
                mesh.from_pydata(v,[],f)
                colors={h:k for k,h in enumerate(dict.fromkeys(c))}
                for h in colors:mesh.materials.append(mat(h))
                mesh.polygons.foreach_set('material_index',[colors[x] for x in c])
                mesh.polygons.foreach_set('use_smooth',[True]*len(f))
                mesh.update()
            o=objects[name]=bpy.data.objects.new(self.prefix+name,mesh)
            self.c.objects.link(o)
            o.parent=objects[parent]
            if not mesh:o.empty_display_size=.035
            base=pivot-(self.parts[parent][0] if parent else Vector())
            o.location=base
            if motion is None:continue
            vals=[]
            for clip in range(len(ex.CLIPS)):
                for frame in range(ex.SAMPLES+1):
                    u=frame/ex.SAMPLES
                    if frame==ex.SAMPLES and clip<4:u=0.
                    rx,ry,rz,x,y,z=motion(clip,u)
                    vals.append((base.x+x,base.y+y,base.z+z,rx,ry,rz))
            # Use editable F-curves. Blender 4.3 and later use native key insertion.
            for d in range(6):
                if all(abs(vv[d])<1e-10 for vv in vals) and d>=3:continue
                if d<3 and all(abs(vv[d]-base[d])<1e-10 for vv in vals):continue
                path='location' if d<3 else 'rotation_euler'
                for fi,vv in enumerate(vals):
                    getattr(o,path)[d%3]=vv[d]
                    o.keyframe_insert(path,index=d%3,frame=fi+1,group=name)
            if o.animation_data:
                o.animation_data.action.name=self.prefix+name+' | locomotion and combat'
                for curve in getattr(o.animation_data.action,'fcurves',()):
                    for key in curve.keyframe_points:key.interpolation='LINEAR'
        print(self.c.name, len(self.parts),'joints',flush=True)

def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
    out=Path(args[0]).resolve() if args else HERE
    out.mkdir(parents=True,exist_ok=True)
    scene=bpy.context.scene
    scene.render.fps=24
    scene.frame_end=(ex.SAMPLES+1)*len(ex.CLIPS)
    scene.name='HouseRunner | Neighbours'
    for j,name in enumerate(ex.CLIPS):
        scene.timeline_markers.new(name,frame=1+j*(ex.SAMPLES+1))
    for i in range(len(NAMES)):
        b=Builder(i)
        if i >= 20:neighbours.build(i,b)
        elif i<16:invertebrates.build(i,b)
        else:
            import vertebrates
            vertebrates.build(i,b)
        b.finish()
    for screen in bpy.data.screens:
        for a in screen.areas:
            if a.type=='VIEW_3D':
                space=a.spaces.active
                space.overlay.show_overlays=False
                space.shading.color_type='MATERIAL'
                space.shading.show_cavity=True
                space.shading.cavity_type='BOTH'
                space.shading.show_specular_highlight=True
                space.region_3d.view_distance=19
                space.region_3d.view_rotation=Vector((-.6,1,-1.6)).to_track_quat('-Z','Y')
                space.region_3d.view_perspective='ORTHO'
    scene.frame_set(1)
    if (HERE/'README.md').exists():bpy.data.texts.new('README.md').write((HERE/'README.md').read_text())
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'Fauna.blend'),compress=True)
    ex.export(out/'fauna.bin')

if __name__=='__main__':main()
