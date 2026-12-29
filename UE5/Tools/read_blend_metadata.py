"""Read metadata from the supplied .blend files as structured data only.

Blender is never launched. Files are opened in binary read mode. No text
datablocks, drivers, embedded Python or other executable data are evaluated.
Uses only Python's standard library and the installed Visual Studio zstd DLL.
"""

import argparse
import csv
import ctypes as ct
import hashlib
import json
import math
from pathlib import Path
import re
import struct
from collections import Counter, namedtuple

PROJECT = Path(__file__).resolve().parents[1]
SOURCES = PROJECT.parent / "tools"
if not (SOURCES / "heroes" / "Players.blend").is_file():
    SOURCES = PROJECT.parent / "Original" / "HouseRunner-main" / "tools"
ZSTD = Path(r"D:\VS2026\Common7\IDE\CommonExtensions\Microsoft\TeamFoundation\Team Explorer\Git\ucrt64\bin\libzstd.dll")
FILES = ["heroes/Players.blend", "fauna/Fauna.blend", "horror/JumpScares.blend"]
HEAD = struct.Struct("<4sIQii")
Block = namedtuple("Block", "code address dna count offset length")
Field = namedtuple("Field", "type offset size pointer count")


def unpack_frames(raw, library):
    """Concatenate Blender's independent zstd frames, including its seek table."""
    if raw.startswith(b"BLENDER"):
        return raw
    zstd = ct.CDLL(str(library.resolve()))
    pointer = ct.c_void_p
    size = ct.c_size_t
    for name, args, value in [
            ("ZSTD_findFrameCompressedSize", [pointer, size], size),
            ("ZSTD_decompressBound", [pointer, size], ct.c_ulonglong),
            ("ZSTD_decompress", [pointer, size, pointer, size], size),
            ("ZSTD_isError", [size], ct.c_uint)]:
        fn = getattr(zstd, name)
        fn.argtypes = args
        fn.restype = value
    result = bytearray()
    data = ct.c_char_p(raw)
    base = ct.cast(data, pointer).value
    pos = 0
    while pos < len(raw):
        src = base + pos
        n = zstd.ZSTD_findFrameCompressedSize(src, len(raw) - pos)
        if zstd.ZSTD_isError(n) or n <= 0 or n > len(raw) - pos:
            raise ValueError(f"Malformed zstd frame at {pos}")
        limit = zstd.ZSTD_decompressBound(src, n)
        if limit > (256 << 20) or limit + len(result) > (1 << 30):
            raise ValueError("Unexpectedly large source")
        if limit:
            out = ct.create_string_buffer(limit)
            decoded = zstd.ZSTD_decompress(out, limit, src, n)
            if zstd.ZSTD_isError(decoded) or decoded > limit:
                raise ValueError(f"Failed zstd decoding at {pos}")
            result.extend(out[:decoded])
        pos += n
    return result


def blocks(data):
    if data[:9] != b"BLENDER-v":
        raise ValueError("Expected a 64-bit little-endian Blender source")
    pos = 12
    while pos + HEAD.size <= len(data):
        code, length, address, dna, count = HEAD.unpack_from(data, pos)
        pos += HEAD.size
        if pos + length > len(data) or count < 0:
            raise ValueError("Truncated block")
        if code == b"ENDB":
            return
        yield Block(code.rstrip(b"\0").decode("ascii"), address, dna, count, pos, length)
        pos += length
    raise ValueError("Missing end block")


def parse_dna(buf):
    """Rebuild field offsets from the embedded SDNA schema, never host C layout."""
    pos = 0

    def tag(expected):
        nonlocal pos
        if buf[pos:pos+len(expected)] != expected:
            raise ValueError(f"Missing {expected}")
        pos += len(expected)

    def read(fmt):
        nonlocal pos
        fmt = "<" + fmt
        result = struct.unpack_from(fmt, buf, pos)
        pos += struct.calcsize(fmt)
        return result

    def strings():
        nonlocal pos
        size, = read("I")
        names = []
        for _ in range(size):
            end = buf.index(b"\0", pos)
            names.append(buf[pos:end].decode("utf-8"))
            pos = end + 1
        pos = (pos + 3) & ~3
        return names

    tag(b"SDNANAME")
    names = strings()
    tag(b"TYPE")
    types = strings()
    tag(b"TLEN")
    sizes = read(f"{len(types)}H")
    pos = (pos + 3) & ~3
    tag(b"STRC")
    count, = read("I")
    structs = []
    members = {}
    for _ in range(count):
        ty, n = read("HH")
        structs.append(types[ty])
        fields = members[types[ty]] = {}
        off = 0
        for _ in range(n):
            t, k = read("HH")
            spec = names[k]
            pointer = "*" in spec
            elements = math.prod(map(int, re.findall(r"\[(\d+)\]", spec)))
            width = (8 if pointer else sizes[t]) * elements
            name = re.search(r"[A-Za-z_]\w*", spec).group()
            fields[name] = Field(types[t], off, width, pointer, elements)
            off += width
        if off != sizes[ty]:
            raise ValueError(f"Inconsistent DNA layout for {types[ty]}")
    return structs, members, dict(zip(types, sizes))


class Document:
    def __init__(self, file, dll):
        raw = file.read_bytes()
        self.digest = hashlib.sha256(raw).hexdigest()
        self.data = unpack_frames(raw, dll)
        self.version = self.data[9:12].decode("ascii")
        self.blocks = list(blocks(self.data))
        self.addresses = {b.address: b for b in self.blocks if b.address}
        dna = next(b for b in self.blocks if b.code == "DNA1")
        self.types, self.fields, self.sizes = parse_dna(self.data[dna.offset:dna.offset + dna.length])

    def typename(self, b):
        return self.types[b.dna]

    def get(self, b, field, fmt=None, *, offset=0, ty=None):
        t = ty or self.typename(b)
        for key in field.split("."):
            f = self.fields[t][key]
            offset += f.offset
            t = f.type
        pos = b.offset + offset
        if offset < 0 or offset + f.size > b.length:
            raise ValueError(f"Field outside block: {field}")
        if not fmt and f.type == "char" and f.count > 1 and not f.pointer:
            return self.data[pos:pos+f.size].split(b"\0",1)[0].decode("utf-8",errors="replace")
        if not fmt:
            fmt = "Q" if f.pointer else {1:"b",2:"h",4:"i",8:"q"}[f.size]
        if struct.calcsize("<"+fmt) != f.size:
            raise ValueError(f"Unexpected field size for {field} {f}")
        value = struct.unpack_from("<"+fmt,self.data,pos)
        return value[0] if len(value) == 1 else list(value)

    def id_name(self, b):
        return self.get(b, "id.name")[2:] if b else ""

    def linked(self, b, field):
        return self.addresses.get(self.get(b, field))

    def listbase(self, b, field):
        seen = set()
        link = self.get(b, field + ".first")
        while link:
            if link in seen:
                raise ValueError("Cyclic listbase")
            seen.add(link)
            node = self.addresses[link]
            yield node
            link = self.get(node, "next")

    def items(self, typename):
        return [b for b in self.blocks if self.typename(b) == typename]

    def text(self, b):
        if not b:
            return ""
        return bytes(self.data[b.offset:b.offset + b.length]).split(b"\0", 1)[0].decode("utf-8")

    def properties(self, b):
        group = self.linked(b, "id.properties")
        if not group:
            return {}
        props = {}
        for entry in self.listbase(group, "data.group"):
            name = self.get(entry, "name")
            kind = self.get(entry, "type")
            if kind == 0:
                props[name] = self.text(self.linked(entry, "data.pointer"))
            if kind == 1:
                props[name] = self.get(entry, "data.val")
            if kind in (2, 8):
                where = entry.offset + self.fields["IDProperty"]["data"].offset + self.fields["IDPropertyData"]["val"].offset
                props[name] = struct.unpack_from("<f" if kind == 2 else "<d", self.data, where)[0]
        return props

    def layer(self, mesh, field, key):
        block = self.linked(mesh, field + ".layers")
        for i in range(block.count):
            offset = i * self.sizes["CustomDataLayer"]
            if self.get(block, "name", offset=offset) == key:
                return self.addresses[self.get(block, "data", offset=offset)]
        raise ValueError("Missing mesh attribute " + key)

    def shape(self, mesh):
        vertices = self.layer(mesh, "vdata", "position")
        indices = self.layer(mesh, "ldata", ".corner_vert")
        polygons = self.linked(mesh, "poly_offset_indices")
        nv, nl, nf = [self.get(mesh, k) for k in ("totvert", "totloop", "totpoly")]
        if (nv * 12, nl * 4, (nf + 1) * 4) != (vertices.length, indices.length, polygons.length):
            raise ValueError("Incomplete indexed geometry")
        verts = [struct.unpack_from("<3f", self.data, vertices.offset + i * 12) for i in range(nv)]
        corners = struct.unpack_from(f"<{nl}I", self.data, indices.offset)
        starts = struct.unpack_from(f"<{nf + 1}I", self.data, polygons.offset)
        if starts[0] != 0 or starts[-1] != nl or max(corners) >= nv:
            raise ValueError("Corrupt mesh topology")
        return verts, [corners[a:b] for a, b in zip(starts, starts[1:])]

    def collections(self, scene):
        master = self.linked(scene, "master_collection")
        for link in self.listbase(master, "children"):
            group = self.linked(link, "collection")
            yield group, [self.linked(node, "ob") for node in self.listbase(group, "gobject")]


def vector_subtract(a, b):
    return [x - y for x, y in zip(a, b)]


def unit(a):
    length = math.hypot(*a)
    if length < 1.e-9:
        raise ValueError("Degenerate mesh")
    return [x / length for x in a]


def smooth_normals(verts, faces):
    """Use polygon areas for face orientation and corner angles for smoothing."""
    normals = [[0.0] * 3 for _ in verts]
    for face in faces:
        points = [verts[i] for i in face]
        area = [0.0, 0.0, 0.0]
        for a, b in zip(points, points[1:] + points[:1]):
            for i in range(3):
                area[i] += (a[i-2] - b[i-2]) * (a[i-1] + b[i-1])
        normal = unit(area)
        for j, i in enumerate(face):
            a = unit(vector_subtract(points[j-1], points[j]))
            b = unit(vector_subtract(points[(j+1) % len(points)], points[j]))
            radians = math.acos(max(-1, min(1, sum(x*y for x, y in zip(a, b)))))
            for k in range(3):
                normals[i][k] += radians * normal[k]
    return [unit(n) for n in normals]


def profile_id(doc, mesh):
    return doc.properties(mesh)["hr_profile"] * 2 + int(doc.id_name(mesh).endswith("glow"))


def export_templates(doc):
    meshes = sorted(doc.items("Mesh"), key=lambda b: profile_id(doc, b))
    if [profile_id(doc, m) for m in meshes] != list(range(14)):
        raise ValueError("The two finishes for each profile are required")
    out = bytearray(struct.pack("<8sI", b"HRPROF01", len(meshes)))
    for mesh in meshes:
        vertices, faces = doc.shape(mesh)
        normals = smooth_normals(vertices, faces)
        indices = [idx for face in faces for j in range(2, len(face)) for idx in (face[0], face[j-1], face[j])]
        if len(vertices) != 222 or len(indices) != 1320 or normals[0][2] >= -0.9:
            raise ValueError("Unexpected topology or winding " + doc.id_name(mesh))
        out.extend(struct.pack("<II", len(vertices), len(indices)))
        # UE's Y mirror reverses winding, preserving the expected clockwise faces.
        for (x,y,z),(nx,ny,nz) in zip(vertices, normals):
            out.extend(struct.pack("<6f",x,-y,z,nx,-ny,nz))
        out.extend(struct.pack(f"<{len(indices)}I",*indices))
    scenes = sorted(doc.items("Scene"), key=lambda b: doc.properties(b)["hr_id"])
    if [doc.properties(s)["hr_id"] for s in scenes] != list(range(33)):
        raise ValueError("Missing hero scene")
    out.extend(struct.pack("<I", len(scenes)))
    for scene in scenes:
        parts = {}
        for group, objects in doc.collections(scene):
            if doc.id_name(group).endswith("/ Body"):
                for part in objects:
                    slot = doc.properties(part)["hr_part"]
                    if slot in parts:
                        raise ValueError("Duplicate rest slot")
                    parts[slot] = profile_id(doc, doc.linked(part, "data"))
        if sorted(parts) != list(range(len(parts))) or not parts:
            raise ValueError("Missing rest slot " + doc.id_name(scene))
        out.extend(struct.pack(f"<{len(parts)+1}I", len(parts), *(parts[i] for i in range(len(parts)))))
    return bytes(out)


def export_extras(doc):
    """Additional slots may overlap the rest index range but use different profiles."""
    scenes = sorted(doc.items("Scene"), key=lambda b: doc.properties(b)["hr_id"])
    out = bytearray(struct.pack("<8sI",b"HREXTR01",len(scenes)))
    for scene in scenes:
        records = []
        for group, objects in doc.collections(scene):
            if not (doc.id_name(group).endswith("/ Deployed parts") or
                    doc.id_name(group).endswith("keyed ornament")):
                continue
            for obj in objects:
                props = doc.properties(obj)
                charm = "hr_charm" in props
                slot = 0x80000000 | props["hr_charm"] if charm else props["hr_part"]
                mesh_id = profile_id(doc,doc.linked(obj,"data"))
                # One coherent reference pose for each class of objects. All
                # deployed slots are present on the last hover frame (96).
                frame = 97 if charm else 96
                transform = dict(location=doc.get(obj,"loc","3f"),
                                 rotation_quaternion=doc.get(obj,"quat","4f"),
                                 scale=doc.get(obj,"size","3f"))
                _, channels = action_channels(doc,obj)
                for (key,axis), pairs in channels.items():
                    if key not in transform:
                        continue
                    a = max((t,v) for t,v in pairs if t <= frame)
                    b = min((t,v) for t,v in pairs if t >= frame)
                    if a[0] != b[0] and abs(a[1]-b[1]) > 1e-5:
                        raise ValueError("A reference pose requires interpolation")
                    transform[key][axis] = a[1]
                x,y,z = transform["location"]
                qw,qx,qy,qz = unit(transform["rotation_quaternion"])
                scale = transform["scale"]
                color = [max(0,v)**(1/2.2) for v in doc.get(obj,"col","4f")[:3]]
                if min(scale) <= .000011:
                    raise ValueError("No active part " + doc.id_name(obj))
                records.append((slot,mesh_id,x,-y,z,-qx,qy,-qz,qw,*scale,*color,props["hr_finish"],frame))
        out.extend(struct.pack("<I",len(records)))
        for row in sorted(records):
            out.extend(struct.pack("<II14fI",*row))
    return bytes(out)


def write_profile_asset(doc):
    directory = PROJECT / "Content" / "RunnerData" / "assets"
    for target, payload in [(directory/"hero_profiles.bin", export_templates(doc)),
                            (directory/"hero_extras.bin", export_extras(doc))]:
        if target.exists() and target.read_bytes() != payload:
            raise FileExistsError(f"Refusing to replace a different profile bank: {target}")
        if not target.exists():
            with target.open("xb") as stream:
                stream.write(payload)
        print(target.name, len(payload), hashlib.sha256(payload).hexdigest())

def action_channels(doc, obj):
    adt = doc.linked(obj, "adt")
    action = doc.linked(adt, "action") if adt else None
    tracks = {}
    if action:
        for curve in doc.listbase(action, "curves"):
            path = doc.text(doc.linked(curve, "rna_path"))
            index = doc.get(curve, "array_index")
            keys = doc.linked(curve, "bezt")
            count = doc.get(curve,"totvert")
            if not keys or keys.count != count or keys.length != count * doc.sizes["BezTriple"]:
                raise ValueError("Invalid keyframe data")
            vec = doc.fields["BezTriple"]["vec"].offset + 12
            pairs = [struct.unpack_from("<2f",doc.data,keys.offset + vec + j * doc.sizes["BezTriple"])
                     for j in range(count)]
            if not all(math.isfinite(t) and math.isfinite(v) for t, v in pairs):
                raise ValueError("Invalid keyframe")
            if (path, index) in tracks:
                raise ValueError(f"Duplicate animation track on {doc.id_name(obj)}")
            tracks[path,index] = pairs
    return doc.id_name(action), tracks


def matrix(location, rotation, scale):
    """XYZ Euler transform with column scales, output as row-major 3 by 4."""
    x, y, z = map(math.cos, rotation)
    a, b, c = map(math.sin, rotation)
    u, v, w = scale
    return (u*y*z, v*(a*b*z-x*c), w*(x*b*z+a*c), location[0],
            u*y*c, v*(a*b*c+x*z), w*(x*b*c-a*z), location[1],
            -u*b,  v*y*a,         w*x*y,          location[2])


def product(l, r):
    out = []
    for i in (0,4,8):
        for j in range(4):
            x = l[i]*r[j] + l[i+1]*r[j+4] + l[i+2]*r[j+8]
            out.append(x + l[i+3] if j == 3 else x)
    return out


def local_transforms(doc, obj, keys, times):
    if doc.get(obj,"rotmode") != 1:
        raise ValueError("Expected XYZ Euler rigid objects")
    channels = [doc.get(obj, field, "3f") for field in ("loc", "rot", "size")]
    animated = []
    for (path, idx), values in keys.items():
        axis = ("location","rotation_euler","scale").index(path)
        animated.append((axis,idx,dict(values)))
    for t in times:
        for axis, idx, track in animated:
            channels[axis][idx] = track[t]
        yield matrix(*channels)


def crosscheck(doc, path, groups, curves):
    """Compare independently read geometry and evaluated rigid transforms to the game export."""
    is_fauna = path.name == "fauna.bin"
    data = path.read_bytes()
    if is_fauna:
        magic, count, clips, frames = struct.unpack_from("<8sIII",data)
        if magic != b"HRFAUNA1" or clips != 6 or frames != 16:
            raise ValueError("Invalid wildlife header")
        offset = 20
        times = [1+17*c+i for c in range(clips) for i in range(frames)]
    else:
        magic, count, frames = struct.unpack_from("<8sII",data)
        if magic != b"HRSCARE1" or frames != 41:
            raise ValueError("Invalid apparition header")
        offset = 16
        times = list(range(1,42))
    if count != len(groups):
        raise ValueError("Missing models")
    max_error = 0
    high_errors = 0
    total_parts = 0
    unmatched = 0
    triangles = 0
    for idx in range(count):
        nv, ni, nj = struct.unpack_from("<III",data,offset)
        offset += 12 if is_fauna else 24
        raw = groups[idx]
        parts = sorted((b for b in raw if doc.get(b,"type") == 1), key=doc.id_name)
        if nj != len(parts):
            raise ValueError(f"Unexpected joint count {idx}")
        locations = [set() for _ in range(nj)]
        for _ in range(nv):
            point = struct.unpack_from("<3f",data,offset)
            joint = struct.unpack_from("<I",data,offset+36)[0] if is_fauna else data[offset+15]
            locations[joint].add(point)
            offset += 40 if is_fauna else 20
        offset += ni*4
        expected_triangles = 0
        cache = {}
        root_field = "fauna_species" if is_fauna else "scare_id"
        root = next(b for b in raw if doc.properties(b).get(root_field) == idx)

        def relative(part):
            if part.address not in cache:
                parent = doc.linked(part,"parent")
                local = list(local_transforms(doc,part,curves[part.address],times))
                cache[part.address] = local if parent == root else [
                    product(a,b) for a,b in zip(relative(parent),local)]
            return cache[part.address]

        for j, part in enumerate(parts):
            m = doc.linked(part,"data")
            positions, faces = doc.shape(m)
            expected_triangles += sum(len(face)-2 for face in faces)
            if set(positions) != locations[j]:
                unmatched += 1
            for frame, calculated in enumerate(relative(part)):
                asset = struct.unpack_from("<12f",data,offset+48*(frame*nj+j))
                error = max(abs(a-b) for a,b in zip(asset,calculated))
                max_error = max(error,max_error)
                high_errors += int(error > 1e-4)
        if expected_triangles != ni//3:
            raise ValueError(f"Face count disagreement for model {idx}: {expected_triangles} vs {ni//3}")
        offset += 48*nj*len(times)
        total_parts += nj
        triangles += expected_triangles
    if offset != len(data):
        raise ValueError("Invalid bank length")
    return dict(file=path.name,sha256=hashlib.sha256(data).hexdigest(),parts=total_parts,
                triangles=triangles,position_set_mismatches=unmatched,
                sampled_rigid_matrices=total_parts*len(times),matrix_max_abs_error=max_error,
                matrices_above_1e_4=high_errors)


def inspect_source(filename, dll):
    doc = Document(SOURCES / filename,dll)
    hero = filename == FILES[0]
    wildlife = filename == FILES[1]
    objects = []
    models = {}
    tracks = {}
    curve_counts = Counter()
    groups = {}
    meshes = doc.items("Mesh")
    kinds = {0:"Empty",1:"Mesh",10:"Light",11:"Camera"}
    for scene in doc.items("Scene"):
        scene_info = doc.properties(scene)
        markers = [(doc.get(m,"name"),doc.get(m,"frame")) for m in doc.listbase(scene,"markers")]
        for collection, members in doc.collections(scene):
            group_name = doc.id_name(collection)
            idx = scene_info["hr_id"] if hero else int(group_name[:2])
            groups.setdefault(idx,[]).extend(members)
            model = models.setdefault(idx,dict(source=Path(filename).name,source_id=idx,
                ue_index=idx + (0 if hero else 33 if wildlife else 73),
                name=scene_info["hr_name"] if hero else re.sub(r"^\d+\W+","",group_name),
                scene=doc.id_name(scene),fps=doc.get(scene,"r.frs_sec") / doc.get(scene,"r.frs_sec_base","f"),
                first_frame=doc.get(scene,"r.sfra"),last_frame=doc.get(scene,"r.efra"),
                markers=" / ".join(f"{frame} {label}" for label,frame in markers),
                mesh_objects=0,rest=0,deployed=0,ornaments=0,actions=0,curves=0,keys=0))
            sorted_parts = sorted((b for b in members if doc.get(b,"type")==1),key=doc.id_name)
            joints = {part.address:i for i,part in enumerate(sorted_parts)}
            for obj in members:
                props = doc.properties(obj)
                is_mesh = doc.get(obj,"type")==1
                mesh = doc.linked(obj,"data") if is_mesh else None
                action_name,channels = action_channels(doc,obj)
                if not hero:
                    tracks[obj.address] = channels
                curve_counts.update(path for path,axis in channels)
                keys = sum(len(v) for v in channels.values())
                model["mesh_objects"] += bool(is_mesh)
                model["rest"] += bool(is_mesh and group_name.endswith("/ Body"))
                model["deployed"] += bool(is_mesh and group_name.endswith("/ Deployed parts"))
                model["ornaments"] += int("hr_charm" in props)
                model["actions"] += bool(action_name)
                model["curves"] += len(channels)
                model["keys"] += keys
                objects.append(dict(ue_index=model["ue_index"],model=model["name"],collection=group_name,
                    object=doc.id_name(obj),kind=kinds[doc.get(obj,"type")],parent=doc.id_name(doc.linked(obj,"parent")),
                    mesh=doc.id_name(mesh),vertices=doc.get(mesh,"totvert") if mesh else "",
                    polygons=doc.get(mesh,"totpoly") if mesh else "",
                    slot=props.get("hr_part","") if hero else joints.get(obj.address,""),
                    ornament=props.get("hr_charm",""),profile=profile_id(doc,mesh) if hero and mesh else "",
                    finish=props.get("hr_finish",""),action=action_name,keys=keys,curves=len(channels),
                    channels=" ".join(sorted(set(path for path,axis in channels))),
                    local_xyz=" ".join(f"{v:.7g}" for v in doc.get(obj,"loc","3f")),
                    local_scale=" ".join(f"{v:.7g}" for v in doc.get(obj,"size","3f")),
                    rot_mode=doc.get(obj,"rotmode"),
                    rotation=" ".join(f"{v:.7g}" for v in (doc.get(obj,"quat","4f") if doc.get(obj,"rotmode")==0
                                                            else doc.get(obj,"rot","3f")))))
    inventory = dict(file=filename,version=doc.version,sha256=doc.digest,decoded_bytes=len(doc.data),
                     models=len(models),blocks=len(doc.blocks),
                     block_types=dict(sorted(Counter(doc.typename(b) for b in doc.blocks).items())),
                     objects=Counter(item["kind"] for item in objects),
                     object_actions=sum(m["actions"] for m in models.values()),
                     custom_layers=Counter(doc.get(b,"name",offset=i*doc.sizes["CustomDataLayer"])
                                           for b in doc.items("CustomDataLayer") for i in range(b.count)),
                     raw_vertices=sum(doc.get(m,"totvert") for m in meshes),
                     raw_polygons=sum(doc.get(m,"totpoly") for m in meshes),
                     armatures=len(doc.items("bArmature")),bones=len(doc.items("Bone")),
                     curve_channels=curve_counts,keys=sum(m["keys"] for m in models.values()))
    if len(objects) != len(doc.items("Object")) or inventory["keys"] != sum(b.count for b in doc.items("BezTriple")):
        raise ValueError("Incomplete animation/object inventory")
    if hero:
        inventory["profile_order"] = [doc.id_name(m) for m in sorted(meshes,key=lambda m: profile_id(doc,m))]
        inventory["profile_sha256"] = hashlib.sha256(export_templates(doc)).hexdigest()
        inventory["extras_sha256"] = hashlib.sha256(export_extras(doc)).hexdigest()
        inventory["hero_slots"] = {k:sum(m[k] for m in models.values()) for k in ("rest","deployed","ornaments")}
    else:
        bank = "fauna/fauna.bin" if wildlife else "horror/scares.bin"
        inventory["bank_comparison"] = crosscheck(doc,PROJECT/"Content"/"RunnerData"/"assets"/bank,groups,tracks)
    return inventory,[models[i] for i in sorted(models)],objects


def audit(dll):
    summaries,characters,objects = [],[],[]
    for file in FILES:
        report,models,parts = inspect_source(file,dll)
        summaries.append(report)
        characters.extend(models)
        objects.extend(parts)
        print(file,report["models"],"models",report.get("bank_comparison",report.get("hero_slots")))
    directory = PROJECT / "Verification" / "Blend"
    directory.mkdir(parents=True,exist_ok=True)
    (directory/"Summary.json").write_text(json.dumps(summaries,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
    for name,rows in [("Characters.csv",characters),("Objects.csv",objects)]:
        with (directory/name).open("w",newline="",encoding="utf-8-sig") as stream:
            writer = csv.DictWriter(stream,fieldnames=list(rows[0]))
            writer.writeheader()
            writer.writerows(rows)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--zstd",type=Path,default=ZSTD)
    parser.add_argument("--profiles",action="store_true",help="Create or verify the UE hero profile and extra part banks")
    args = parser.parse_args()
    if args.profiles:
        write_profile_asset(Document(SOURCES/FILES[0],args.zstd))
    else:
        audit(args.zstd)



