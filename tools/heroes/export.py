"""Export editable Blender trait ornaments and optional body edits to the game."""
import sys, struct, os
from pathlib import Path
import bpy
from mathutils import Quaternion, Vector
sys.path.insert(0,str(Path(__file__).resolve().parent))
from workshop import TRAIT_START, TRAIT_COUNT, ULT_START, ULT_COUNT, FPS

def rgb(obj):
    return tuple(max(0.,min(1.,x))**(1/2.2) for x in obj.color[:3])

def ornament(obj):
    if obj.parent or obj.constraints or obj.rotation_mode!='QUATERNION':
        raise ValueError("Bake local quaternion keys with no parent or constraint on "+obj.name)
    if not 0<=obj.data['hr_profile']<=6 or not .04<=obj['hr_finish']<=7:
        raise ValueError("Invalid surface profile on "+obj.name)
    mat=8*obj.data["hr_profile"]+obj["hr_finish"]
    action=obj.animation_data.action if obj.animation_data else None
    tracks={}
    if action:
        tracks={(f.data_path,f.array_index):f for f in action.fcurves}
    def vec(name,frame):
        actual=getattr(obj,name)
        return tuple(tracks[name,j].evaluate(frame) if (name,j) in tracks else v for j,v in enumerate(actual))
    for frame in range(TRAIT_START,TRAIT_START+TRAIT_COUNT):
        p=vec('location',frame)
        s=vec('scale',frame)
        q=Quaternion(vec("rotation_quaternion",frame))
        if not all(abs(x)<=24 for x in p) or not all(.00001<x<=20 for x in s) or not q.magnitude>.001:
            raise ValueError("Invalid transform on "+obj.name)
        q.normalize()
        axes=[tuple(x*scale for x in v) for v,scale in zip(q.to_matrix().col,s)]
        yield struct.pack("<16f",*p,*axes[0],*axes[1],*axes[2],*rgb(obj),mat)

def body_edit(obj,gestures,ultimate):
    action=obj.animation_data.action if obj.animation_data else None
    curves={} if not action else {(f.data_path,f.array_index):f for f in action.fcurves
                                  if f.data_path in ("delta_location","delta_scale")}
    def read(path,frame):
        return [curves[path,i].evaluate(frame) if (path,i) in curves else v for i,v in enumerate(getattr(obj,path))]
    move=read("delta_location",1);size=read("delta_scale",1)
    if not all(abs(x)<=20 for x in move) or not all(.001<x<=6 for x in size):
        raise ValueError("Invalid part delta on "+obj.name)
    def sample(target,start,count):
        row=bytearray(struct.pack("<II",obj["hr_part"],obj.data["hr_profile"]))
        moving=False
        for f in range(start,start+count):
            delta=[a-b for a,b in zip(read("delta_location",f),move)]
            scale=[a/b for a,b in zip(read("delta_scale",f),size)]
            moving|=any(abs(x)>1.e-6 for x in delta) or any(abs(x-1)>1.e-6 for x in scale)
            if not all(abs(x)<=20 for x in delta) or not all(.001<x<=6 for x in scale):
                raise ValueError("Invalid keyed part delta on "+obj.name)
            row.extend(struct.pack("<6f",*delta,*scale))
        if moving:target.append(row)
    if curves:
        sample(gestures,TRAIT_START,TRAIT_COUNT)
        sample(ultimate,ULT_START,ULT_COUNT)
    change=any(abs(x)>1.e-6 for x in move) or any(abs(x-1)>1.e-6 for x in size)
    tint=any(abs(a-b)>1.e-5 for a,b in zip(obj.color,obj["hr_base"]))
    if not (change or tint):return None
    return struct.pack("<3I9f",obj["hr_part"],obj.data["hr_profile"],int(tint),*move,*size,*rgb(obj))

def export(path):
    scenes=sorted((s for s in bpy.data.scenes if "hr_id" in s),key=lambda s:s["hr_id"])
    if len(scenes)==0:raise ValueError("Missing workshop scenes")
    bank=bytearray(struct.pack("<4s3I",b'HSG1',len(scenes),TRAIT_COUNT,FPS))
    signatures=set()
    keys=bytearray(b"KEY1")
    bursts=bytearray(b"ULT1")
    burst_count=0
    total=changes=animated=0
    for i,scene in enumerate(scenes):
        title=scene["hr_name"]
        if scene["hr_id"]!=i or len(title.encode())>31:raise ValueError("Hero index mismatch")
        charms=sorted([o for o in scene.objects if "hr_charm" in o],key=lambda o:(o["hr_charm"],o.name))
        gestures=[];ultimate=[]
        edits=[body_edit(o,gestures,ultimate) for o in scene.objects if "hr_part" in o]
        bursts.extend(struct.pack("<I",len(ultimate)))
        for g in ultimate:bursts.extend(g)
        burst_count+=len(ultimate)
        keys.extend(struct.pack("<I",len(gestures)))
        for g in gestures:keys.extend(g)
        animated+=len(gestures)
        edits=[e for e in edits if e is not None]
        if not 1<=len(charms)<=128 or len(edits)>1024:raise ValueError("Invalid entry count for "+title)
        bank.extend(struct.pack("<32sII",title.encode(),len(charms),len(edits)))
        for e in edits:bank.extend(e)
        motions=[list(ornament(o)) for o in charms]
        if all(m[0]==m[1] for m in motions):raise ValueError("Static ornament on "+title)
        data=b''.join(item for frame in zip(*motions) for item in frame)
        if data in signatures:raise ValueError("Duplicate ornament on "+title)
        signatures.add(data)
        bank.extend(data)
        total+=len(charms);changes+=len(edits)
    bank.extend(keys)
    bank.extend(bursts)
    print("Exported %d trait and %d ultimate body gestures"%(animated,burst_count))
    path=Path(path)
    part=path.with_name(path.name+".tmp")
    part.write_bytes(bank);os.replace(part,path)
    print("Exported %d heroes, %d unique moving sets, %d ornaments, %d edited parts, %d bytes"%
          (len(scenes),len(signatures),total,changes,len(bank)),flush=True)

if __name__=="__main__":export(sys.argv[sys.argv.index("--")+1])
