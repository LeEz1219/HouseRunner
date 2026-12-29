"""Read-only UE apartment and material integrity check, with a CSV for review."""
import csv
from pathlib import Path
import unreal as ue

root = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
checks = root / "Verification" / "Continuity"
checks.mkdir(exist_ok=True)
def rows(file):
    with file.open(encoding="utf-8-sig") as f:
        return list(csv.DictReader(f))

parts = {f"HRPiece_{row['piece']}": row for row in rows(root / "Verification/Apartment.csv")}
posters = {row['actor']:row for row in rows(root / "Verification/WallSweep/Posters.csv")}
assert len(parts) == 4838 and len(posters) == 25
dormant = {f'HRPiece_{i}' for i in (*range(2352,2395), *range(1148,1170), *range(1725,1733),
                                   *range(1745,1748), *range(1942,1945), *range(2133,2145), *range(4044,4099))}
extras = set(posters) | {f'HRLounge_{i}' for i in range(1300,1306)} | {'HRPad_2290','HRPad_2317'}
dormant.update(f'HRPiece_{i}' for i in range(1085,1128))
sets = {f'HRSet_{i}' for i in range(1400,1410)}
extras.update(sets)
assert len(dormant)==189
assert ue.EditorLoadingAndSavingUtils.load_map('/Game/HouseRunner/Apartment')
actors = ue.get_editor_subsystem(ue.EditorActorSubsystem).get_all_level_actors()
assert len(actors) == 4904, len(actors)
found = set()
albedos = set()
records = []
for actor in actors:
    if not isinstance(actor,ue.StaticMeshActor):
        continue
    tags = set(map(str,actor.get_editor_property('tags')))
    ids = [t for t in tags if t.startswith(('HRPiece_', 'HRLounge_', 'HRPad_', 'HRSet_'))]
    assert len(ids)==1, actor.get_name()
    key, = ids
    assert key not in found, key
    found.add(key)
    c = actor.static_mesh_component
    path = c.static_mesh.get_path_name().split('.')[0]
    pos = actor.get_actor_location()
    if key in sets:
        garnet = int(key.split('_')[1]) < 1405
        assert path.startswith('/Game/HouseRunner/CouchSets/SM_' + ('Garnet_' if garnet else 'Pearl_')),key
        assert {t for t in tags if t.startswith('HRSupport_')} == {
            f'HRSupport_{i}' for i in ((58,) if garnet else (68,902,63,52,61))},key
    if key in parts:
        item = parts[key]
        assert item['asset'] == path, key
        assert max(abs(float(item[axis])-getattr(pos,axis)) for axis in 'xyz')<.02, key
    assert c.get_editor_property('visible') == (key not in dormant), key
    assert actor.get_editor_property('hidden') == (key in dormant), key
    if key in dormant or key in extras:
        assert str(c.get_collision_profile_name())=='NoCollision' and not actor.get_actor_enable_collision(),key
    mats = c.get_materials()
    assert mats and all(m and m.get_path_name().startswith('/Game/HouseRunner/') for m in mats), (key,path)
    if key in posters:
        stem=posters[key]['assetStem']
        mat,=[m for m in mats if m.get_name()=='MI_'+stem]
        texture=ue.MaterialEditingLibrary.get_material_instance_texture_parameter_value(mat,'Albedo')
        assert texture.get_name()=='T_'+stem and path.endswith('/SM_'+stem),key
        albedos.add(texture.get_name())
    records.append([key,path,int(key in dormant),str(c.get_collision_profile_name()),pos.x,pos.y,pos.z,'|'.join(m.get_name() for m in mats)])
assert found==set(parts)|extras and len(albedos)==25
with (checks/'ApartmentFinal.csv').open('w',newline='') as out:
    writer=csv.writer(out)
    writer.writerow(['actor','mesh','retired','collision','x','y','z','materials'])
    writer.writerows(sorted(records))
ue.log(f"PASS Apartment review {len(actors)} actors, {len(records)} meshes, 189 retired, 25 poster albedos, 8 seat and sofa props and 10 fitted garments")
atlas = ue.load_asset('/Game/HouseRunner/Materials/Textures/T_OriginalPrints')
assert atlas.blueprint_get_size_x()==4096 and atlas.blueprint_get_size_y()==4096
assert not atlas.get_editor_property('srgb')
assert atlas.get_editor_property('compression_settings') == ue.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP
ue.log('PASS original print data bound as 4096 square uncompressed, non-sRGB')
families = ['EggshellPaint','Vinyl','Terracotta','BrushedSteel','Condensation','Leaf','Felt','Lacquer','Scale','CutStone']
for name in families:
    size = 1024 if name=='Lacquer' else 2048
    for layer in ('BaseColor','Normal','ORM'):
        tex=ue.load_asset('/Game/HouseRunner/Materials/Textures/T_'+name+'_'+layer)
        assert tex and tex.blueprint_get_size_x()==size and tex.blueprint_get_size_y()==size, name
        assert tex.get_editor_property('srgb')==(layer=='BaseColor'),(name,layer)
ue.log("PASS 30 regenerated textures, dimensions and color space")
