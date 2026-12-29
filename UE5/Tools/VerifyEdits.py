"""UE commandlet check. Only temporary in-memory property changes. Never save."""
import csv
import pathlib
import unreal as ue

root = pathlib.Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
def load(path):
    obj=ue.load_asset(path)
    assert obj, path
    return obj

models=list(csv.DictReader((root/'Verification/CharacterEnhancements.csv').open()))
assert len(models)==103
changed=0
animated=0
for model in models:
    m=load(model['main_mesh'])
    da=load(model['main_mesh'].replace('/SM_','/DA_'))
    assert da.get_editor_property('mesh')==m
    if model['accessory_mesh']:
        assert da.get_editor_property('accessories')==load(model['accessory_mesh'])
    bind=da.get_editor_property('bind_pose')
    offsets=list(da.get_editor_property('joint_offsets'))
    assert len(offsets)==len(bind)>0
    home=offsets[0]
    offsets[0]=ue.Transform(location=[1.75,0,0])
    da.set_editor_property('joint_offsets',offsets)
    assert abs(da.get_editor_property('joint_offsets')[0].translation.x-1.75)<.001
    offsets[0]=home
    da.set_editor_property('joint_offsets',offsets)
    assert da.get_editor_property('joint_offsets')[0].translation.x==home.translation.x
    if int(model['id'])>=33:
        keys=list(da.get_editor_property('samples'))
        assert len(keys)==int(model['motion_samples'])
        one=keys[0]
        other=ue.RunnerJoint()
        other.set_editor_property('center',ue.Vector(11.5,3,4))
        keys[0]=other
        da.set_editor_property('samples',keys)
        assert da.get_editor_property('samples')[0].get_editor_property('center').x==11.5
        keys[0]=one
        da.set_editor_property('samples',keys)
        animated+=1
    changed+=1
    if changed%10==0: ue.SystemLibrary.collect_garbage()
ue.log(f"EDIT RIG PASS {changed} rig offsets, {animated} motion arrays")
rows=list(csv.DictReader((root/'Verification/Apartment.csv').open()))
glass={}
for row in csv.DictReader((root/'Verification/Pieces.csv').open()):
    if '6' not in row['kinds'].split(':'):continue
    i=int(row['piece'])
    mesh=load(rows[i]['asset'])
    slot=mesh.get_material_index('Finish_06')
    assert slot>=0
    group=int(row['group'])
    dest='MI_Room_06' if group in (255,256) else 'MI_Pane' if group in (368,370,406,407,408,967,968) else 'MI_DryGlass'
    glass[dest]=glass.get(dest,0)+1
    assert mesh.get_material(slot).get_name()==dest, (i,mesh.get_material(slot))
ue.log(f"EDIT GLASS PASS {glass}")
material=load('/Game/HouseRunner/Materials/MI_Character')
meshes=[load(rows[x]['asset']) for x in (0,1086,1402,1409,1819,2025,2416,3938,4280)]
meshes.extend(load(m['main_mesh']) for m in models)
for set_name,items in [('Garnet',['Balconette','Tanga']),('Pearl',['Plunge','HighCut'])]:
    for garment in items+['Suspender','LeftStocking','RightStocking']:
        mesh=load('/Game/HouseRunner/CouchSets/SM_'+set_name+'_'+garment)
        slots=mesh.get_editor_property('static_materials')
        assert len(slots)>1 and all(mesh.get_material(i).get_name().startswith('MI_'+set_name+'_') for i in range(len(slots)))
        meshes.append(mesh)
    fabric=load('/Game/HouseRunner/Materials/CouchSets/MI_'+set_name+'_Nylon')
    library=ue.MaterialEditingLibrary
    coverage=library.get_material_instance_scalar_parameter_value(fabric,'Coverage')
    assert 0 < coverage < 1
    library.set_material_instance_scalar_parameter_value(fabric,'Coverage',.67)
    assert abs(library.get_material_instance_scalar_parameter_value(fabric,'Coverage')-.67)<.001
    library.set_material_instance_scalar_parameter_value(fabric,'Coverage',coverage)
    assert abs(library.get_material_instance_scalar_parameter_value(fabric,'Coverage')-coverage)<.001
ue.log('EDIT COUCH PASS 10 sets of slots and 2 nylon coverage edits restored')
for mesh in meshes:
    saved=mesh.get_material(0)
    swap=material if saved!=material else load('/Game/HouseRunner/Materials/MI_Room_03')
    mesh.set_material(0,swap)
    assert mesh.get_material(0)==swap
    mesh.set_material(0,saved)
    assert mesh.get_material(0)==saved
ue.log(f"EDIT SLOT PASS {len(meshes)} native mesh slot swaps restored")
lib=ue.MaterialEditingLibrary
for asset,param in [('MI_Pane','BaseTint'),('MI_Room_03','BaseTint'),('MI_Character','BaseTint')]:
    mi=load('/Game/HouseRunner/Materials/'+asset)
    value=lib.get_material_instance_vector_parameter_value(mi,param)
    lib.set_material_instance_vector_parameter_value(mi,param,ue.LinearColor(.33,.48,.21,1))
    assert abs(lib.get_material_instance_vector_parameter_value(mi,param).r-.33)<.002
    lib.set_material_instance_vector_parameter_value(mi,param,value)
    assert abs(lib.get_material_instance_vector_parameter_value(mi,param).r-value.r)<.002
ue.log('EDIT MATERIAL PASS 3 vector changes restored')
ue.log('PASS RunnerEdits (no package save)')
