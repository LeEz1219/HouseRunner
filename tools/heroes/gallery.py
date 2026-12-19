"""Typeset and render the full roster from actual Blender rig frames."""
from pathlib import Path
from math import cos,sin,tau
import sys,bpy
from mathutils import Vector,Matrix
from functools import lru_cache
argv=sys.argv[sys.argv.index('--')+1:]
path=Path(argv[0]).resolve()
preview='--preview' in argv
fonts=Path(__file__).resolve().parents[2]/"fonts"
condensed=bpy.data.fonts.load(str(fonts/'BarlowCondensed_700Bold.ttf'))
bold=bpy.data.fonts.load(str(fonts/'DMSans_700Bold.ttf'))
body=bpy.data.fonts.load(str(fonts/'DMSans_400Regular.ttf'))
slots=[[],[],[],[],[],[],[],[]]
for source in bpy.data.scenes:
    if "hr_class" in source:slots[source['hr_class']].append(source)
for row in slots:row.sort(key=lambda s:s['hr_id'])
if any(not row for row in slots):raise ValueError("Expected a scene for every class")
slide=bpy.data.scenes.new('Character roster')
W,H=2640,3500
px=100.
def pt(x,y,z=0):return ((x-W/2)/px,(H/2-y)/px,z/px)
def object_for(data):
    o=bpy.data.objects.new(data.name,data);slide.collection.objects.link(o);return o
def graphic(data,mat):
    o=object_for(data);o.data.materials.append(mat)
    o.visible_shadow=o.visible_diffuse=o.visible_glossy=False
    o.visible_transmission=o.visible_volume_scatter=False
    return o
def lin(h):
    if isinstance(h,str):h=tuple(int(h[i:i+2],16)/255 for i in (0,2,4))
    return tuple(v**2.2 for v in h)
def color(a,b,t):
    def rgb(h):return tuple(int(h[i:i+2],16) for i in (0,2,4))
    return ''.join('%02x'%round(x*(1-t)+y*t) for x,y in zip(rgb(a),rgb(b)))
@lru_cache(None)
def ink(h,halo=None):
    m=bpy.data.materials.new("Chart "+h)
    m.use_nodes=True
    n=m.node_tree.nodes;l=m.node_tree.links.new
    n.clear();e=n.new('ShaderNodeEmission')
    l(e.outputs[0],n.new("ShaderNodeOutputMaterial").inputs[0])
    e.inputs[0].default_value=(*lin(h),1)
    if halo:
        coord=n.new('ShaderNodeTexCoord')
        d=n.new('ShaderNodeVectorMath');d.operation='DISTANCE'
        l(coord.outputs['Generated'],d.inputs[0]);d.inputs[1].default_value=(.5,.5,.5)
        ramp=n.new('ShaderNodeValToRGB');ramp.color_ramp.interpolation='EASE'
        ramp.color_ramp.elements[0].color=(*lin(halo),1.)
        ramp.color_ramp.elements[1].position=.49
        ramp.color_ramp.elements[1].color=(*lin(h),1.)
        l(d.outputs["Value"],ramp.inputs[0]);l(ramp.outputs[0],e.inputs[0])
    return m
def polygon(points,h,z,halo=None):
    data=bpy.data.meshes.new("Plane")
    data.from_pydata([pt(x,y,z) for x,y in points],[],[tuple(reversed(range(len(points))))])
    graphic(data,ink(h,halo))
def rect(x,y,w,h,tint,z=-306,halo=None):
    polygon(((x,y),(x+w,y),(x+w,y+h),(x,y+h)),tint,z,halo)
def ellipse(x,y,w,h,tint,z):
    polygon([(x+cos(i*tau/48)*w,y+sin(i*tau/48)*h) for i in range(48)],tint,z)
def stroke(a,b,tint,width=5,z=-270):
    a,b=Vector(a),Vector(b)
    step=b-a;d=Vector((step.y,-step.x)).normalized()*width/2
    polygon((a+d,b+d,b-d,a-d),tint,z)
def text(s,x,y,size,tint,font=bold,center=False,right=False):
    d=bpy.data.curves.new("Lettering",type='FONT')
    d.body=s;d.size=size/px;d.font=font
    d.align_x='CENTER' if center else 'RIGHT' if right else 'LEFT'
    d.align_y='BOTTOM_BASELINE'
    d.resolution_u=6
    graphic(d,ink(tint)).location=pt(x,y,266)
def portrait(s,x,y,w,h):
    i=s['hr_id']
    bpy.context.window.scene=s
    f=75 if i in (4,12,17,22) else 5
    s.frame_set(f)
    bpy.context.view_layer.update()
    dg=bpy.context.evaluated_depsgraph_get()
    yaw=.52 if i not in (9,12,20,22,28) else .19
    if i in (5,7,8,15,16,17,19,24,29,31):yaw=.83
    if i in (3,7,8,10,13,14,18,20,22,25,29,30):yaw=-yaw
    tilt=.24 if i not in (7,15,16,17,21,22,23) else .42
    rotation=Vector((-sin(yaw),-cos(yaw),-tilt)).to_track_quat('-Z','Y').inverted().to_matrix().to_4x4()
    shape=[]
    lo=Vector((100.,100.,100.));hi=-lo
    for o in s.objects:
        if 'hr_part' not in o:continue
        p=o.evaluated_get(dg)
        matrix=rotation@p.matrix_world
        if max(matrix.to_scale())<.0001:continue
        for vertex in o.data.vertices:
            v=matrix@vertex.co
            for j in range(3):
                if lo[j]>v[j]:lo[j]=v[j]
                if hi[j]<v[j]:hi[j]=v[j]
        shape.append((o,matrix))
    scale=min(w/(hi.x-lo.x),h/(hi.y-lo.y),330/(hi.z-lo.z))/px
    root=Matrix.Translation(Vector(pt(x,y))-(lo+hi)*(.5*scale))@Matrix.Scale(scale,4)
    for o,m in shape:
        piece=object_for(o.data)
        piece.color=o.color[:];piece.matrix_world=root@m

bg='0B111B';white='F0F6FA';muted='ABBCD1';mint='7FEDD9'
hues=['59E0BE','C89CF9','67BDFF','FFB55F','B7DB78','F4987D','89D9EC','FFC68B']
rect(-64,-64,W+128,H+128,bg,-330)
# Header wordmark and key legend
for j in range(3):
    for sign in (-1,1):
        cord=(96,59+j*25)
        stroke(cord,(96+sign*(45-j*8),81+j*25),mint,13)
text("HOUSERUNNER",172,129,114,white,condensed)
text("CHARACTER ROSTER",799,128,68,mint,condensed)
text("DEMO 3.7    /    33 HEROES    /    8 CLASSES",W-61,88,40,white,bold,right=True)
text("Left click   Primary    +   Right click   Secondary     /     X   Ultimate     /     Middle mouse   Class trait",W-62,139,29,muted,body,right=True)
for k,row in enumerate(slots):
    top=190+405*k
    brand=hues[k];base=color(bg,brand,.052)
    left=445;step=(W-left-43)/len(row)
    polygon(((47,top),(W-47,top),(W-47,top+361),(W-72,top+387),(47,top+387)),base,-318)
    rect(47,top,6,387,brand,-298)
    rect(88,top+36,63,40,brand,-271)
    text('%02d'%(k+1),119,top+67,33,bg,bold,True)
    text("CLASS",168,top+66,31,brand)
    first=row[0];words=first["hr_family"].upper().split()
    wrap=len(first["hr_family"])>12
    if wrap:
        text(words[0],86,top+152,75,white,condensed)
        text(words[1],86,top+217,75,white,condensed)
    else:text(' '.join(words),86,top+188,76,white,condensed)
    rect(88,top+247,279,2,color(base,brand,.33),-289)
    text("CLASS TRAIT",88,top+292,27,muted)
    text(first["hr_trait"],87,top+346,49,brand)
    for j,s in enumerate(row):
        x=left+step*(j+.5)
        if j:rect(left+step*j,top+46,1.5,304,color(base,brand,.21),-301)
        glow=color(base,brand,.17)
        rect(x-183,top+5,366,260,base,-310,glow)
        ellipse(x,top+254,104,9,color(base,brand,.36),-298)
        ellipse(x,top+253,102,8,color(base,brand,.10),-297)
        portrait(s,x,top+137,min(348,step-74),232)
        text(s['hr_name'].upper(),x,top+305,56,white,condensed,True)
        text(s["hr_primary"]+"  +  "+s["hr_secondary"],x,top+339,27,muted,bold,True)
        text("X    "+s["hr_ultimate"],x,top+369,26,brand,bold,True)
    print("Assembled",first['hr_family'],flush=True)
text("HOUSERUNNER     /     HERO WORKSHOP",48,H-29,25,muted)
text("Studio poses from the editable Blender rigs",W-48,H-29,25,muted,body,right=True)
camera=slide.camera=object_for(bpy.data.cameras.new("Roster"))
camera.location=(0,0,30);camera.data.type='ORTHO';camera.data.ortho_scale=H/px
slide.render.engine='CYCLES';slide.cycles.samples=4 if preview else 30
slide.cycles.use_denoising=False;slide.cycles.max_bounces=2
slide.cycles.adaptive_threshold=.02
slide.render.resolution_x=W;slide.render.resolution_y=H
slide.render.resolution_percentage=45 if preview else 100
slide.view_settings.view_transform="Standard"
slide.world=bpy.data.worlds.new("Backdrop");slide.world.color=(.33,.38,.49)
for tag,vec,power,rgb in (("Softbox",(.6,-.83,-1),2.54,(1,.86,.72)),("Fill",(-.97,-.25,-.59),1.84,(.57,.77,1.)),("Rim",(.15,-.65,1),3.6,(.67,.86,1.))):
    light=bpy.data.lights.new(tag,"SUN")
    light.energy=power;light.color=rgb;light.angle=.58
    o=object_for(light);o.rotation_euler=Vector(vec).to_track_quat('-Z','Y').to_euler()
slide.render.filepath=str(path)
slide.render.image_settings.file_format="JPEG";slide.render.image_settings.quality=97
bpy.context.window.scene=slide
bpy.ops.render.render(write_still=True,scene=slide.name)
