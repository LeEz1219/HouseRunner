"""Validate the Blender pose bank using Python 3 and NumPy or Blender's interpreter."""
from pathlib import Path
import struct
import sys
import numpy as np

def require(passed,reason):
    if not passed:
        raise ValueError(reason)

def validate(path):
    vertices = triangles = parts = 0
    with Path(path).open('rb') as f:
        header=struct.unpack('<8s3I',f.read(20))
        require(header==(b'HRFAUNA1',40,6,16),'invalid header')
        _,na,nc,nk=header
        bank=set()
        for i in range(na):
            nv,ni,nj=struct.unpack('<3I',f.read(12))
            require(0<nv<=1_000_000 and 0<ni<=6_000_000 and ni%3==0 and 0<nj<=128,'mesh limits exceeded')
            data=np.fromfile(f,dtype=np.dtype([('xyz','<3f'),('n','<3f'),('col','<3f'),('p','<u4')]),count=nv)
            tri=np.fromfile(f,dtype='<u4',count=ni).reshape(-1,3)
            mats=np.fromfile(f,dtype='<f',count=nc*nk*nj*12).reshape(nc,nk,nj,3,4)
            require(np.isfinite(mats).all() and np.isfinite(data['xyz']).all(),'non-finite coordinates')
            r=mats[...,:3]
            require(np.allclose(r@np.swapaxes(r,-1,-2),np.eye(3),atol=2e-5),'non-rigid matrix')
            require(np.allclose(np.linalg.det(r),1.,atol=2e-5),'unexpected reflection')
            require(np.allclose(np.linalg.norm(data['n'],axis=-1),1.,atol=2e-5),'non-unit normal')
            require(((data['col']>=0)&(data['col']<=1)).all(),'invalid material color')
            require(tri.max()<nv and data['p'].max()<nj,'out-of-range index')
            require(len(np.unique(data['p']))==nj,'unused mesh object')
            for clip in mats:
                require(np.max(abs(clip-clip[0]))>.0001,'static clip')
                bank.add(clip.tobytes())
            local_z=mats[:,:,data['p']][...,2,:]
            z=np.sum(local_z[...,:3]*data['xyz'],axis=-1)+local_z[...,3]
            require(z.min()>=-1.e-5,f'species {i} below floor at {np.unravel_index(z.argmin(),z.shape)}')
            print(f'{i:02}   {nv:5} vertices    {ni//3:5} triangles   {nj:3} parts    min Z {z.min():.6f}')
            vertices+=nv
            triangles+=ni//3
            parts+=nj
        require(f.read(1)==b'','unexpected trailing bytes')
        require(len(bank)==na*nc,'repeated clip data')
    print(f'Validated {na} species, {len(bank)} distinct clips, {na*nc*nk} poses, {vertices} vertices, {triangles} triangles, {parts} parts')

if __name__=='__main__':
    args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:]
    if not args:raise SystemExit('Usage: python3 validate_fauna.py path/to/fauna.bin')
    validate(args[0])
