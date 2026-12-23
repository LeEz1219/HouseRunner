"""Compare reconstructed workshop profiles and actual native poses after a save."""
import bpy,sys
from pathlib import Path
from mathutils import Vector
sys.path.insert(0,str(Path(__file__).resolve().parent))
import build,workshop

def verify(path):
    count=samples=rigs=colors=0
    worst=0.
    for hero,frames in build.read_capture(path):
        scene=next(s for s in bpy.data.scenes if s['hr_id']==hero['id'])
        if hero['name']!=scene["hr_name"]:raise ValueError("Character mismatch")
        bpy.context.window.scene=scene
        tracks={(o["hr_part"],o.data["hr_profile"]):o for o in scene.objects if "hr_part" in o}
        # Animated game lighting and weapon pulses vary throughout a clip.
        # The studio material uses the pigment and finish of each track's first pose.
        seen=set()
        for row in frames:
            for j,p in enumerate(row):
                slot=(j,int(p[15]//8))
                if slot in seen:continue
                seen.add(slot)
                o=tracks[slot]
                base=Vector(workshop.linear(p[12:15]))
                if (Vector(o.color[:3])-base).length>1.e-6 or abs(o['hr_finish']-p[15]%8)>1.e-6:
                    raise ValueError("Unexpected pigment or finish on "+o.name)
                colors+=1
        if seen!=set(tracks):raise ValueError("Unmatched Blender part on "+hero['name'])
        for f in (1,7,15,23,29,38,41,47,57,61,75,91,97,108,120):
            scene.frame_set(f)
            bpy.context.view_layer.update()
            dg=bpy.context.evaluated_depsgraph_get()
            for j,p in enumerate(frames[f-1]):
                o=tracks[j,int(p[15]//8)]
                o=o.evaluated_get(dg)
                pos=Vector(p[:3])*1000
                transform=o.matrix_world
                worst=max(worst,(transform.translation-o.delta_location-pos).length)
                for axis in range(3):
                    # Native capture excludes the separately exported trait layer.
                    base=transform.col[axis].xyz/o.delta_scale[axis]
                    expected=Vector(p[axis*3+3:axis*3+6])*1000
                    worst=max(worst,(base-expected).length)
                count+=1
            samples+=1
        rigs+=1
    print("Compared %d part transforms from %d frames across %d characters, max component error %.7f mm"%(count,samples,rigs,worst))
    print("Verified %d body pigments and finishes against native poses"%colors)
    if worst>.00008:raise ValueError("Unexpected deviation in workshop transform")
    # Check every vertex of each linked profile against the OpenGL mapping.
    verts=0;worst=0.
    for mesh in bpy.data.meshes:
        if "hr_profile" not in mesh:continue
        i=mesh["hr_profile"]
        for k,v in enumerate(mesh.vertices):
            if k in (0,221):src=(0.,0.,-1. if k==0 else 1.)
            else:
                from math import pi,cos,sin
                row,col=divmod(k-1,20)
                lat=pi*((row+1)/12-.5)
                src=(cos(col*pi/10)*cos(lat),sin(col*pi/10)*cos(lat),sin(lat))
            worst=max(worst,(v.co-Vector(workshop.sculpt(src,i))).length)
            verts+=1
    if verts==0 or worst>1.e-6:raise ValueError("Unexpected shader profile")
    print("Verified %d Blender profile vertices against the deformed unit shapes"%verts)
if __name__=="__main__":verify(Path(sys.argv[sys.argv.index("--")+1]))
