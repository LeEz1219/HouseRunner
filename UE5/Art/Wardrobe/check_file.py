"""Offline checks for the tailored, baked, indexed GLBs in this staging folder.

Run e.g. python check_file.py Assets/Garnet.glb. JSON goes to stdout.
Exit codes: 0 clean, 1 quality issues, 2 invalid/unreadable input.
All reported coordinates are in pattern space (glTF X,Z,Y in millimetres).
There are no intra-node checks, containment tests or coplanar overlap tests.
"""
import os
os.environ["OPENBLAS_NUM_THREADS"] = os.environ["OMP_NUM_THREADS"] = "1"

from collections import Counter
from hashlib import sha256
from io import BytesIO
from itertools import combinations
import json
from pathlib import Path
import struct
import sys

import numpy as np
from PIL import Image


def require(ok, detail):
    if not ok:
        raise ValueError(detail)


def ref(items, i):
    require(type(i) is int and 0 <= i < len(items), f"Bad reference {i}")
    return items[i]


def read_glb(raw):
    magic, version, size = struct.unpack_from("<4sII", raw)
    require((magic, version, size) == (b"glTF", 2, len(raw)), "Invalid GLB header")
    j, tag = struct.unpack_from("<I4s", raw, 12)
    require(tag == b"JSON" and j % 4 == 0, "Invalid JSON chunk")
    d = json.loads(raw[20:20+j])
    json.dumps(d, allow_nan=False)
    require(d["asset"]["version"] == "2.0", "Expected glTF 2.0")
    n, tag = struct.unpack_from("<I4s", raw, 20+j)
    require(tag == b"BIN\0" and n % 4 == 0 and 28+j+n == size, "Invalid BIN chunk")
    buf, = d["buffers"]
    require("uri" not in buf and 0 <= n-buf["byteLength"] <= 3, "Expected one embedded buffer")
    blob = memoryview(raw)[28+j:28+j+buf["byteLength"]]
    views = []
    for v in d["bufferViews"]:
        start, length = v.get("byteOffset", 0), v["byteLength"]
        require(v["buffer"] == 0 and start >= 0 and start % 4 == 0 and length > 0
                and start+length <= len(blob) and "byteStride" not in v, "Invalid packed view")
        views.append(blob[start:start+length])
    arrays = []
    for a in d["accessors"]:
        v = ref(views, a["bufferView"])
        components, fmt = {("SCALAR",5125):(1,"<u4"), ("VEC2",5126):(2,"<f4"),
                           ("VEC3",5126):(3,"<f4")}[a["type"], a["componentType"]]
        start, count = a.get("byteOffset", 0), a["count"]
        require("sparse" not in a and not a.get("normalized",False) and count > 0
                and start >= 0 and start % 4 == 0 and start+4*count*components <= len(v),
                "Accessor out of bounds or unsupported")
        q = np.frombuffer(v, fmt, count*components, start).reshape(count,components)
        require(np.isfinite(q).all(), "Non-finite accessor")
        if components != 1:
            require(np.array_equal(q.min(0), np.float32(a["min"]))
                    and np.array_equal(q.max(0), np.float32(a["max"])), "Wrong accessor bounds")
        arrays.append(q)
    return d, views, arrays


def materials(d, views, out):
    images = out["textures"] = []
    for img in d["images"]:
        block = ref(views, img["bufferView"])
        require("uri" not in img and img["mimeType"] == "image/png", "Expected embedded PNG")
        with Image.open(BytesIO(block)) as im:
            require(im.format == "PNG" and im.mode == "RGBA", "Expected RGBA PNG")
            im.verify()
        with Image.open(BytesIO(block)) as im:
            alpha = im.getchannel("A")
            low, high = alpha.getextrema()
            mean = sum(i*n for i,n in enumerate(alpha.histogram()))/(im.width*im.height)
            images.append(dict(name=img["name"], pixels=list(im.size), alpha8=[low, high],
                               meanAlpha8=round(mean, 3), sha256=sha256(block).hexdigest()))
    textures = []
    for tex in d["textures"]:
        ref(d["samplers"], tex["sampler"])
        textures.append(ref(images, tex["source"]))
    mats = out["materials"] = {}
    for m in d["materials"]:
        name, pbr = m["name"], m["pbrMetallicRoughness"]
        require(name not in mats, "Non-unique material names")
        mode = m.get("alphaMode", "OPAQUE")
        color = pbr["baseColorFactor"]
        require(len(color)==4 and all(0<=x<=1 for x in color+[pbr["roughnessFactor"],pbr["metallicFactor"]]),
                "Invalid material factor")
        low, high, mean, label = 255, 255, 255, None
        if "baseColorTexture" in pbr:
            tex = pbr["baseColorTexture"]
            require(tex.get("texCoord",0)==0, "Expected UV0")
            im = ref(textures, tex["index"])
            low, high = im["alpha8"]
            mean, label = im["meanAlpha8"], im["name"]
        alpha = [round(a*color[3]/255,5) for a in [low,mean,high]]
        sheer = name in {"Nylon", "Doubled", "Tulle", "Embroidery"}
        if not m.get("doubleSided") or (sheer and (mode!="BLEND" or not label
                or not 0<alpha[1]<1 or low==high)) or (not sheer and (mode!="OPAQUE" or alpha[0]!=1)):
            out["issues"].append(f"{name} sidedness or coverage")
        mats[name] = dict(mode=mode, texture=label, alphaMinMeanMax=alpha)
    return list(mats)


def mm(x):
    return np.round(x, 5).tolist()


def bounds(tris):
    low = tris.min((0,1))
    high = tris.max((0,1))
    return dict(minMM=mm(low), maxMM=mm(high), sizeMM=mm(high-low))


class Mesh:
    """Triangle soup for one named garment, with small packed bounding volume tree."""
    def __init__(self, src, arrays, matnames, out):
        self.name = src["name"]
        stats = out["nodes"][self.name] = dict(vertices=0, badNormals=0, degenerateGeometry=0,
                                              degenerateUV=0)
        self.mats, faces, counts = [], [], []
        for prim in src["primitives"]:
            mat = ref(matnames, prim["material"])
            require(prim.get("mode",4)==4, "Expected triangle list")
            p,n,uv = (ref(arrays, prim["attributes"][a]) for a in ["POSITION","NORMAL","TEXCOORD_0"])
            k = ref(arrays, prim["indices"])
            require(p.shape==n.shape==(len(p),3) and uv.shape==(len(p),2)
                    and k.shape[1]==1 and k.size%3==0 and k.max()<len(p), "Invalid indices/attributes")
            k = k.reshape(-1,3)
            tris = (p[:,[0,2,1]].astype(float)*1000)[k]
            v = uv.astype(float)[k]
            edges = v[:,1:] - v[:,:1]
            area = np.linalg.norm(np.cross(tris[:,1]-tris[:,0],tris[:,2]-tris[:,0]),axis=1)
            det = abs(edges[:,0,0]*edges[:,1,1]-edges[:,1,0]*edges[:,0,1])
            stats["vertices"] += len(p)
            for key, mask in [("badNormals",abs(np.linalg.norm(n,axis=1)-1)>1e-4),
                              ("degenerateGeometry",area<=1e-8), ("degenerateUV",det<=1e-12)]:
                if mask.any():
                    indices = np.flatnonzero(mask)
                    stats[key] += len(indices)
                    out["issues"].append(f"{self.name}/{mat} {key}: {len(indices)}, first {indices[0]}")
            self.mats.append(mat)
            counts.append(len(k))
            faces.append(tris)
        self.tris = np.concatenate(faces)
        self.ends = np.cumsum(counts)
        stats.update(triangles=len(self.tris), **bounds(self.tris))
        self.lo, self.hi = self.tris.min(1), self.tris.max(1)
        self.levels = None

    def build(self):
        if self.levels is not None:
            return
        n = len(self.tris)
        leaves = 1 << ((n-1)//16).bit_length()
        ids = np.arange(leaves*((n+leaves-1)//leaves), dtype=np.int32).reshape(1,-1)
        center = (self.lo+self.hi)*.5
        # Split each cluster into two equal halves along its widest centroid axis.
        while len(ids)<leaves:
            c = center[np.minimum(ids,n-1)]
            axis = np.ptp(c,axis=1).argmax(1)
            keys = c[np.arange(len(c))[:,None], np.arange(ids.shape[1]), axis[:,None]]
            order = np.argpartition(keys, ids.shape[1]//2, axis=1)
            ids = np.take_along_axis(ids,order,axis=1).reshape(2*len(ids),-1)
        self.ids = np.where(ids<n, ids, -1)
        lo, hi = self.lo[self.ids].min(1), self.hi[self.ids].max(1)
        self.levels = [(lo,hi)]
        while len(lo)>1:
            lo, hi = np.minimum(lo[0::2],lo[1::2]), np.maximum(hi[0::2],hi[1::2])
            self.levels.append((lo,hi))
        self.levels.reverse()

    def material(self, indices):
        return np.asarray(self.mats)[np.searchsorted(self.ends,indices,side="right")]


def candidates(a,b,gap=0.):
    if np.any(a.lo.min(0)>b.hi.max(0)+gap) or np.any(b.lo.min(0)>a.hi.max(0)+gap):
        return
    a.build()
    b.build()
    i = j = np.array([0],dtype=np.int32)
    for depth in range(1,max(len(a.levels),len(b.levels))):
        if depth < len(a.levels):
            i,j = np.r_[2*i,2*i+1], np.r_[j,j]
        if depth < len(b.levels):
            i,j = np.r_[i,i], np.r_[2*j,2*j+1]
        al, ah = a.levels[min(depth,len(a.levels)-1)]
        bl, bh = b.levels[min(depth,len(b.levels)-1)]
        keep = ((al[i]<=bh[j]+gap) & (bl[j]<=ah[i]+gap)).all(1)
        i,j = i[keep],j[keep]
        if not len(i):
            return
    for start in range(0,len(i),256):
        x,y = a.ids[i[start:start+256]],b.ids[j[start:start+256]]
        keep = (x[:,:,None]>=0) & (y[:,None,:]>=0)
        for k in range(3):
            keep &= a.lo[x,k,None] <= b.hi[y,k][:,None,:]+gap
            keep &= a.hi[x,k,None]+gap >= b.lo[y,k][:,None,:]
        row,r,s = np.nonzero(keep)
        if len(row):
            yield x[row,r],y[row,s]


def dot(a,b):
    return np.einsum("...i,...i->...",a,b)


def edge_face(edges, faces, hits, points):
    """Strictly straddle the face, then require the crossing inside all three edges."""
    e1,e2 = faces[:,1]-faces[:,0], faces[:,2]-faces[:,0]
    n = np.cross(e1,e2)
    dist = dot(edges-faces[:,:1],n[:,None,:])
    eps = np.linalg.norm(n,axis=1)*1e-7
    rows = np.flatnonzero((~hits) & (dist.min(1)<-eps) & (dist.max(1)>eps))
    if not len(rows):
        return
    for k in range(3):
        k2 = (k+1)%3
        d0,d1 = dist[rows,k],dist[rows,k2]
        keep = (~hits[rows]) & (d0*d1<0) & (np.minimum(abs(d0),abs(d1))>eps[rows])
        idx = rows[keep]
        if not len(idx):
            continue
        ratio = d0[keep]/(d0[keep]-d1[keep])
        p = edges[idx,k]+ratio[:,None]*(edges[idx,k2]-edges[idx,k])
        delta = p-faces[idx,0]
        axis = n[idx]
        u = dot(np.cross(delta,e2[idx]),axis)
        v = dot(np.cross(e1[idx],delta),axis)
        limit = dot(axis,axis)
        tol = 1e-8*limit
        hit = (u>tol) & (v>tol) & (u+v<limit-tol)
        hits[idx[hit]] = True
        points[idx[hit]] = p[hit]


def crossings(a,b):
    pairs = Counter()
    lo,hi = np.full(3,np.inf),np.full(3,-np.inf)
    info = dict(nodes=[a.name,b.name], crossingPairs=0)
    for i,j in candidates(a,b):
        ta,tb = a.tris[i],b.tris[j]
        hit = np.zeros(len(i),dtype=bool)
        points = np.empty((len(i),3))
        edge_face(ta,tb,hit,points)
        edge_face(tb,ta,hit,points)
        if hit.any():
            if not info["crossingPairs"]:
                q = np.flatnonzero(hit)[0]
                info.update(firstFaces=[int(i[q]),int(j[q])], firstMM=mm(points[q]))
            info["crossingPairs"] += int(hit.sum())
            pairs.update(f"{x}/{y}" for x,y in zip(a.material(i[hit]),b.material(j[hit])))
            lo = np.minimum(lo,points[hit].min(0))
            hi = np.maximum(hi,points[hit].max(0))
    if pairs:
        info.update(materialPairs=pairs, hitMinMM=mm(lo), hitMaxMM=mm(hi))
    return info


def form_contact(garment, form, limit=2.):
    """Closest garment vertex to a Form triangle. This is a sample, not continuous distance."""
    low=limit
    for i,j in candidates(garment,form,limit):
        a,b,c=form.tris[j].transpose(1,0,2)
        x,y=b-a,c-a
        n=np.cross(x,y)
        dn=dot(n,n)
        for p in garment.tris[i].transpose(1,0,2):
            r=p-a
            u,v=dot(np.cross(r,y),n),dot(np.cross(x,r),n)
            ok=(u>=0)&(v>=0)&(u+v<=dn)
            dsq=np.where(ok,dot(r,n)**2/dn,np.inf)
            for q,h in ((a,b-a),(b,c-b),(c,a-c)):
                offset=p-q
                offset-=np.clip(dot(offset,h)/dot(h,h),0.,1.)[:,None]*h
                dsq=np.minimum(dsq,dot(offset,offset))
            low=min(low,float(np.sqrt(dsq.min())))
    return round(low,4) if low<limit else None


def check(path):
    raw = path.read_bytes()
    out = dict(file=path.name, sha256=sha256(raw).hexdigest(), issues=[],
               axesMM="pattern X,Y,Z = glTF X,Z,Y * 1000", nodes={})
    d,views,arrays = read_glb(raw)
    mats = materials(d, views, out)
    nodes = d["nodes"]
    require(nodes and sorted(ref(d["scenes"], d["scene"])["nodes"]) == list(range(len(nodes)))
            and sorted(node["mesh"] for node in nodes) == list(range(len(d["meshes"]))),
            "Expected one root node per mesh")
    meshes = []
    for node in nodes:
        src = ref(d["meshes"], node["mesh"])
        require(not set(node).intersection(("children","matrix","translation","rotation","scale"))
                and node["name"] == src["name"] and node["name"] not in out["nodes"],
                "Expected unique matching names and baked coordinates")
        meshes.append(Mesh(src, arrays, mats, out))
    out["triangles"] = sum(len(m.tris) for m in meshes)
    if meshes[-1].name=="Form":
        out["sampledFormClearanceMM_upTo2"]={m.name: form_contact(m,meshes[-1]) for m in meshes[:-1]}
    out["comparisons"] = [crossings(a,b) for a,b in combinations(meshes,2)]
    out["crossingPairs"] = sum(pair["crossingPairs"] for pair in out["comparisons"])
    if out["crossingPairs"]:
        out["issues"].append("Strict inter-node crossings")
    out["ok"] = not out["issues"]
    return out


if __name__ == "__main__":
    try:
        path = Path(sys.argv[1]).resolve()
        require(path.suffix.lower()==".glb" and path.is_relative_to(Path(__file__).resolve().parent),
                "Expected a staged GLB")
        result = check(path)
        print(json.dumps(result, indent=2, allow_nan=False))
        sys.exit(0 if result["ok"] else 1)
    except Exception as exc:
        print(json.dumps(dict(ok=False,error=f"{type(exc).__name__}: {exc}")))
        sys.exit(2)
