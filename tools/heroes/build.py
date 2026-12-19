"""Build an editable, one-scene-per-hero Blender workshop from native part poses."""
from pathlib import Path
from math import pi
import struct, sys, time
import bpy
from mathutils import Vector, Matrix
sys.path.insert(0,str(Path(__file__).resolve().parent))
from workshop import *
import insignia, export, ultimate

def read_capture(path):
    with path.open("rb") as src:
        def number():return struct.unpack("<I",src.read(4))[0]
        def name():return src.read(number()).decode()
        if src.read(4)!=b"HRW1":raise ValueError("Unsupported capture")
        n=number()
        if number()!=FPS:raise ValueError("Workshop FPS changed")
        timeline=[(name(),number()) for _ in range(number())]
        if sum(n for _,n in timeline[:-1])+1!=TRAIT_START:raise ValueError("Inconsistent trait range")
        for i in range(n):
            hero=dict(id=i,timeline=timeline)
            for kw in ("name","species","primary","secondary","ultimate","family","trait"):hero[kw]=name()
            hero.update({"class":number(),"rank":number(),"accent":struct.unpack("<3f",src.read(12))})
            frames=[]
            for clip,length in timeline:
                for k in range(length):
                    frame=list(struct.iter_unpack("<16f",src.read(64*number())))
                    if not frame:raise ValueError("Empty actor")
                    frames.append(frame)
            yield hero,frames
        if src.read(1):raise ValueError("Trailing capture data")

def direction(obj,point):
    obj.rotation_euler=(Vector(point)-obj.location).to_track_quat('-Z','Y').to_euler()

def studio(scene,hero,frames):
    name=hero["name"]
    # Fit the whole sampled motion, allowing room for a trait ring.
    radius=7.2
    for row in frames:
        for item in row:
            x,y,z=(v*1000 for v in item[:3])
            r=max(sum(v*v for v in item[j:j+3]) for j in (3,6,9))**.5*1000
            radius=max(radius,(x*x+y*y+(z-4.5)**2)**.5+r)
    stage=layer(scene,name+" / Studio")
    data=bpy.data.cameras.new(name+" • 58 mm")
    data.type='ORTHO';data.ortho_scale=2.13*radius
    obj=bpy.data.objects.new(name+" • portrait",data)
    stage.objects.link(obj)
    obj.location=(15,27,14)
    direction(obj,(0,0,4.5));scene.camera=obj
    for tag,xyz,tint,power,size in (
       ("Key",(-6,9,14),(1.,.86,.68),1850,8),
       ("Fill",(11,8,6),(.53,.79,1.),1150,6),
       ("Edge",(-3,-9,12),(.36,.80,1.),2300,5)):
        data=bpy.data.lights.new(name+" • "+tag,"AREA")
        data.color=tint;data.energy=power;data.shape='DISK';data.size=size
        obj=bpy.data.objects.new(name+" • "+tag,data)
        stage.objects.link(obj);obj.location=xyz;direction(obj,(0,0,4.5))

def pose(part,prev):
    m=Matrix((part[3:6],part[6:9],part[9:12])).transposed()
    size=tuple(v.length*1000 for v in m.col)
    if min(size)<.00001 or m.determinant()<=0:raise ValueError("Singular part basis")
    q=smooth_quat(prev,m.to_quaternion())
    return tuple(v*1000 for v in part[:3])+tuple(q)+size,q

def assemble(scene,hero,frames):
    # A disappearing wing or engine gets its own track. Some heroes reuse
    # a slot for different profiles in the air, so include the profile ID.
    name=hero["name"]
    groups=(layer(scene,name+" / Body"),layer(scene,name+" / Deployed parts"))
    tracks={}
    for k,row in enumerate(frames):
        for i,part in enumerate(row):
            profile=int(part[15]//8)
            slot=(i,profile)
            if slot not in tracks:tracks[slot]=[None]*len(frames)
            tracks[slot][k]=part
    # Pulse the hero's living highlights in a travelling wave synchronized
    # with the trait. These are editable Blender Delta Scale F-curves. Their
    # animation survives arbitrary combinations of locomotion and attacks.
    fixed=[(k,v[0]) for k,v in tracks.items() if all(q is not None for q in v)]
    def light_score(record):
        _,p=record
        return (p[15]%8>1.,max(p[12:15])-min(p[12:15]),max(p[12:15]))
    fixed.sort(key=light_score,reverse=True)
    lit={k for k,_ in fixed[:min(18,max(5,sum(p[15]%8>1 for k,p in fixed)))]}
    width=max(abs(p[0]) for _,p in fixed)*1000
    height=max(p[2] for _,p in fixed)*1000
    for (i,profile),rows in tracks.items():
        first=next(p for p in rows if p is not None)
        gloss=first[15]%8
        namePart="%s · %03d %s"%(name,i+1,PROFILES[profile])
        obj=create(groups[rows[0] is None],namePart,profile,first[12:15],gloss)
        obj["hr_part"]=i;obj["hr_base"]=list(obj.color)
        samples=[]
        previous=None;last,_=pose(first,None)
        for part in rows:
            if part is not None:
                last,previous=pose(part,previous);samples.append(last)
            else:samples.append((*last[:7],.00001,.00001,.00001))
        action=play(obj,samples,1)
        if rows[ULT_START-1] is not None:
            ultimate.body_curves(action,hero,i,samples[ULT_START-1][:3],(i,profile) in lit,width,height)
    return len(tracks)

def scene_for(hero,frames,world):
    i=hero["id"]
    title="%02d  %s   •   %s"%(i+1,hero["name"],hero["family"])
    scene=bpy.data.scenes.new(title)
    scene.use_fake_user=True
    scene["hr_id"]=i;scene["hr_name"]=hero["name"]
    scene["hr_family"]=hero["family"];scene["hr_trait"]=hero["trait"]
    scene["hr_role"]=hero["species"]
    scene["hr_class"]=hero["class"];scene["hr_accent"]=list(hero["accent"])
    for slot in ("primary","secondary","ultimate"):scene["hr_"+slot]=hero[slot]
    scene.render.fps=FPS
    scene.render.resolution_x=scene.render.resolution_y=1080
    scene.render.resolution_percentage=100
    scene.render.engine='CYCLES';scene.cycles.samples=32;scene.cycles.use_denoising=False
    scene.world=world
    scene.unit_settings.system='METRIC'
    scene.unit_settings.length_unit='MILLIMETERS'
    scene.unit_settings.scale_length=.001
    scene.frame_start=1;scene.frame_end=len(frames)
    frame=1
    for clip,count in hero["timeline"]:
        title=hero.get(clip.lower(),clip)
        scene.timeline_markers.new(title,frame=frame);frame+=count
    studio(scene,hero,frames)
    objects=assemble(scene,hero,frames)
    insignia.build(scene,hero)
    # The render state is stored separately per scene. Keep the default
    # opening pose uncluttered, with the new ornaments in the last 24 frames.
    scene.frame_current=1
    return scene,objects

def start_view():
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type!='VIEW_3D':continue
            view=area.spaces.active
            view.overlay.show_overlays=False
            view.shading.type='SOLID'
            view.shading.light='STUDIO'
            view.shading.color_type='OBJECT'
            view.shading.show_cavity=True
            view.shading.cavity_type='WORLD'
            view.shading.background_type='WORLD'
            region=view.region_3d
            region.view_distance=18.
            region.view_location=(0.,0.,4.4)
            region.view_rotation=Vector((-.53,-1.,-.29)).to_track_quat('-Z','Y')
            region.view_perspective='ORTHO'

def build(source,dest,bank):
    before=time.time()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    empty=bpy.context.scene
    world=bpy.data.worlds.new("Midnight studio")
    world.color=(.018,.028,.043)
    world.use_nodes=True
    world.node_tree.nodes["Background"].inputs["Color"].default_value=(.018,.028,.043,1.)
    first=None
    total=0
    for info,frames in read_capture(source):
        scene,n=scene_for(info,frames,world)
        if first is None:first=scene
        total+=n
        print("%s    %d body parts    %.2f s"%(scene.name,n,time.time()-before),flush=True)
    bpy.context.window.scene=first
    bpy.data.scenes.remove(empty)
    start_view()
    notes=Path(__file__).with_name("README.md")
    if notes.exists():bpy.data.texts.new("START HERE").write(notes.read_text())
    export.export(bank)
    bpy.ops.wm.save_as_mainfile(filepath=str(dest),compress=True,check_existing=False)
    print("Saved",len(bpy.data.scenes),"scenes with",total,"animated body parts in",round(time.time()-before,2),"s")

if __name__=="__main__":
    build(*[Path(arg).resolve() for arg in sys.argv[sys.argv.index("--")+1:]])
